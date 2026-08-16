/**
 * @file    zc_speaker_comp.c
 * @brief   扬声器测试组件实现
 *
 * 纯软件逻辑：输出测试正弦（DAC / PWM 占空比调制 / I2S PCM），通过
 * zc_dac_api.h / zc_pwm_api.h / zc_i2s_api.h 访问硬件，可选 ADC 回采功放电流
 * 做开路/短路判定。定点 Q12（1.0=4096），避免强制要求目标芯片具备浮点单元。
 */
#include "zc_speaker_comp.h"
#include "zc_dac_api.h"
#include "zc_pwm_api.h"
#include "zc_i2s_api.h"
#include "zc_adc_api.h"
#include "zc_timer_api.h"
#include <string.h>

#define Q12_ONE        4096
#define SIN_TABLE_SIZE 256
/* I2S 16-bit 有符号 PCM 的测试幅度（约 -12 dBFS，避免满幅削波） */
#define I2S_PCM_AMPLITUDE 8192

/** @brief 0~2π 范围内 256 点正弦查表，Q12 定点（峰值 4096） */
static const int16_t s_sin_table[SIN_TABLE_SIZE] = {
    0,101,201,301,401,501,601,700,799,897,995,1092,1189,1285,1380,1474,
    1567,1660,1751,1842,1931,2019,2106,2191,2276,2359,2440,2520,2598,2675,2751,2824,
    2896,2967,3035,3102,3166,3229,3290,3349,3406,3461,3513,3564,3612,3659,3703,3745,
    3784,3822,3857,3889,3920,3948,3973,3996,4017,4036,4052,4065,4076,4085,4091,4095,
    4096,4095,4091,4085,4076,4065,4052,4036,4017,3996,3973,3948,3920,3889,3857,3822,
    3784,3745,3703,3659,3612,3564,3513,3461,3406,3349,3290,3229,3166,3102,3035,2967,
    2896,2824,2751,2675,2598,2520,2440,2359,2276,2191,2106,2019,1931,1842,1751,1660,
    1567,1474,1380,1285,1189,1092,995,897,799,700,601,501,401,301,201,101,
    0,-101,-201,-301,-401,-501,-601,-700,-799,-897,-995,-1092,-1189,-1285,-1380,-1474,
    -1567,-1660,-1751,-1842,-1931,-2019,-2106,-2191,-2276,-2359,-2440,-2520,-2598,-2675,-2751,-2824,
    -2896,-2967,-3035,-3102,-3166,-3229,-3290,-3349,-3406,-3461,-3513,-3564,-3612,-3659,-3703,-3745,
    -3784,-3822,-3857,-3889,-3920,-3948,-3973,-3996,-4017,-4036,-4052,-4065,-4076,-4085,-4091,-4095,
    -4096,-4095,-4091,-4085,-4076,-4065,-4052,-4036,-4017,-3996,-3973,-3948,-3920,-3889,-3857,-3822,
    -3784,-3745,-3703,-3659,-3612,-3564,-3513,-3461,-3406,-3349,-3290,-3229,-3166,-3102,-3035,-2967,
    -2896,-2824,-2751,-2675,-2598,-2520,-2440,-2359,-2276,-2191,-2106,-2019,-1931,-1842,-1751,-1660,
    -1567,-1474,-1380,-1285,-1189,-1092,-995,-897,-799,-700,-601,-501,-401,-301,-201,-101,
};

static zc_speaker_cfg_t s_cfg;
static uint8_t          s_inited;
static uint32_t         s_phase;   /* 相位累加器，16.8 定点，高 8 位为查表索引 */

int zc_speaker_init(const zc_speaker_cfg_t *cfg)
{
    if (!cfg) return -1;
    if (cfg->type != ZC_SPEAKER_TYPE_DAC &&
        cfg->type != ZC_SPEAKER_TYPE_PWM &&
        cfg->type != ZC_SPEAKER_TYPE_I2S) {
        return -1;
    }
    if (cfg->sample_rate_hz == 0 || cfg->freq_hz == 0) return -1;
    if (cfg->type == ZC_SPEAKER_TYPE_DAC && cfg->amplitude_mv > cfg->dac_vref_mv / 2) {
        return -1;
    }

    s_cfg = *cfg;

    if (s_cfg.type == ZC_SPEAKER_TYPE_DAC) {
        zc_dac_cfg_t dac = {0};
        dac.id      = s_cfg.dac_id;
        dac.channel = s_cfg.dac_ch;
        dac.align   = ZC_DAC_ALIGN_12B_R;
        dac.vref_mv = s_cfg.dac_vref_mv;
        zc_dac_init(&dac);
    } else if (s_cfg.type == ZC_SPEAKER_TYPE_PWM) {
        zc_pwm_cfg_t pwm = {0};
        pwm.timer_id = s_cfg.pwm_timer;
        pwm.channel  = s_cfg.pwm_channel;
        pwm.freq_hz  = s_cfg.pwm_carrier_hz;
        pwm.duty_pct = 0;
        zc_pwm_init(&pwm);
    } else {
        zc_i2s_cfg_t i2s = {0};
        i2s.id         = s_cfg.i2s_id;
        i2s.mode       = ZC_I2S_MODE_MASTER_TX;
        i2s.standard   = ZC_I2S_STD_PHILIPS;
        i2s.dataformat = ZC_I2S_DATAFORMAT_16B;
        i2s.audio_freq = s_cfg.i2s_sample_rate_hz;
        zc_i2s_init(&i2s);
    }

    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        zc_adc_cfg_t adc = {0};
        adc.id         = s_cfg.adc_id;
        adc.channel    = s_cfg.adc_ch;
        adc.vref_mv    = s_cfg.adc_vref_mv;
        adc.sampletime = ZC_ADC_SAMPLETIME_144;
        zc_adc_init(&adc);
    }

    s_inited = 1;
    s_phase  = 0;
    return 0;
}

int zc_speaker_enable(void)
{
    if (!s_inited) return -1;
    if (s_cfg.type == ZC_SPEAKER_TYPE_PWM) {
        zc_pwm_start(s_cfg.pwm_timer, s_cfg.pwm_channel);
    }
    /* DAC / I2S 在输出循环内产生波形，无需额外动作 */
    return 0;
}

int zc_speaker_disable(void)
{
    if (!s_inited) return -1;

    if (s_cfg.type == ZC_SPEAKER_TYPE_DAC) {
        /* 回到中点，静音 */
        zc_dac_set_mv(s_cfg.dac_id, s_cfg.dac_ch, s_cfg.dac_vref_mv / 2);
    } else if (s_cfg.type == ZC_SPEAKER_TYPE_PWM) {
        zc_pwm_stop(s_cfg.pwm_timer, s_cfg.pwm_channel);
    } else {
        /* I2S：发送一小段静音 */
        uint16_t mute[64] = {0};
        zc_i2s_send(s_cfg.i2s_id, mute, 64, 100);
    }
    return 0;
}

/* 采样一次驱动电流（mA），未配置电流采样时返回 0 */
static int32_t speaker_sample_ma(void)
{
    uint32_t mv = 0;
    if (s_cfg.adc_shunt_mohm == 0 || s_cfg.adc_id == 0) return 0;
    zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv);
    return (int32_t)((mv * 1000u) / s_cfg.adc_shunt_mohm);
}

/* DAC / PWM 路径：按 sample_rate 逐点输出正弦，期间回采电流取平均 */
static int32_t speaker_output_dac_pwm(uint32_t dur_ms)
{
    uint32_t samples   = (uint32_t)(((uint64_t)dur_ms * s_cfg.sample_rate_hz) / 1000);
    uint32_t step      = (uint32_t)(((uint64_t)s_cfg.freq_hz << 8) / s_cfg.sample_rate_hz);
    uint32_t period_us = 1000000u / s_cfg.sample_rate_hz;
    int64_t  current_sum = 0;
    uint32_t current_cnt = 0;
    uint32_t i;

    for (i = 0; i < samples; i++) {
        int32_t s = s_sin_table[(s_phase >> 8) & (SIN_TABLE_SIZE - 1)];

        if (s_cfg.type == ZC_SPEAKER_TYPE_DAC) {
            uint32_t mv = s_cfg.dac_vref_mv / 2 +
                          (uint32_t)((s * (int32_t)s_cfg.amplitude_mv) / Q12_ONE);
            zc_dac_set_mv(s_cfg.dac_id, s_cfg.dac_ch, mv);
        } else {
            /* PWM 模拟音频：占空比在 50% 附近按正弦调制 */
            int32_t duty = 50 + (s * 49) / Q12_ONE;
            zc_pwm_set_duty(s_cfg.pwm_timer, s_cfg.pwm_channel, (uint8_t)duty);
        }

        s_phase += step;

        if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
            current_sum += speaker_sample_ma();
            current_cnt++;
        }
        zc_delay_us(period_us);
    }

    if (current_cnt == 0) return 0;
    return (int32_t)(current_sum / (int64_t)current_cnt);
}

/* I2S 路径：构造 PCM 正弦分块发送，期间回采电流取平均 */
static int32_t speaker_output_i2s(uint32_t dur_ms)
{
    uint32_t samples = (uint32_t)(((uint64_t)dur_ms * s_cfg.i2s_sample_rate_hz) / 1000);
    uint32_t step    = (uint32_t)(((uint64_t)s_cfg.freq_hz << 8) / s_cfg.i2s_sample_rate_hz);
    static uint16_t pcm[256];
    int64_t  current_sum = 0;
    uint32_t current_cnt = 0;
    uint32_t sent = 0;

    while (sent < samples) {
        uint32_t chunk = samples - sent;
        uint32_t i;
        if (chunk > 256) chunk = 256;

        for (i = 0; i < chunk; i++) {
            int32_t s = s_sin_table[(s_phase >> 8) & (SIN_TABLE_SIZE - 1)];
            pcm[i] = (uint16_t)(int16_t)((s * I2S_PCM_AMPLITUDE) / Q12_ONE);
            s_phase += step;
        }

        zc_i2s_send(s_cfg.i2s_id, pcm, (uint16_t)chunk, 1000);

        if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
            current_sum += speaker_sample_ma();
            current_cnt++;
        }
        sent += chunk;
    }

    if (current_cnt == 0) return 0;
    return (int32_t)(current_sum / (int64_t)current_cnt);
}

int zc_speaker_self_test(const zc_speaker_selftest_cfg_t *cfg,
                         zc_speaker_selftest_report_t *rep)
{
    int32_t avg_ma = 0;

    if (!cfg || !rep) return -1;

    memset(rep, 0, sizeof(*rep));

    /* 步骤 1：预检 */
    rep->step = ZC_SPEAKER_STEP_CHECK;
    if (!s_inited) {
        rep->code = ZC_SPEAKER_SELFTEST_FAIL_NOT_INIT;
        return 0;
    }

    /* 步骤 2：使能输出 + 输出测试正弦，并回采电流 */
    rep->step = ZC_SPEAKER_STEP_DRIVE;
    zc_speaker_enable();
    if (s_cfg.type == ZC_SPEAKER_TYPE_I2S) {
        avg_ma = speaker_output_i2s(cfg->duration_ms);
    } else {
        avg_ma = speaker_output_dac_pwm(cfg->duration_ms);
    }
    rep->drive_ma = avg_ma;

    /* 步骤 3：判定开路/短路（未配置电流采样时只验证流程可执行） */
    rep->step = ZC_SPEAKER_STEP_JUDGE;
    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {
        if (avg_ma < s_cfg.min_ma) {
            rep->code = ZC_SPEAKER_SELFTEST_FAIL_OPEN;
        } else if (avg_ma > s_cfg.max_ma) {
            rep->code = ZC_SPEAKER_SELFTEST_FAIL_SHORT;
        } else {
            rep->code = ZC_SPEAKER_SELFTEST_PASS;
        }
    } else {
        rep->code = ZC_SPEAKER_SELFTEST_PASS;
    }

    /* 步骤 4：无论结果如何，最终关闭输出（安全关断） */
    zc_speaker_disable();
    rep->duration_ms = cfg->duration_ms;
    rep->step = ZC_SPEAKER_STEP_DONE;

    return 0;
}


