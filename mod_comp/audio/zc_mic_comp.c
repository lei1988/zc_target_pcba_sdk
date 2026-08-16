/**
 * @file    zc_mic_comp.c
 * @brief   麦克风测试组件实现
 *
 * 纯软件逻辑：模拟麦克风走 ADC 采样，I2S 数字麦克风走 zc_i2s_recv；PDM 麦克风
 * 因仓库当前无独立 PDM 契约，作为前置依赖（init 返回 -1，见《测试计划.md》5.2）。
 * 采样数据去偏置后计算 RMS/峰值/过零估频。
 */
#include "zc_mic_comp.h"
#include "zc_adc_api.h"
#include "zc_i2s_api.h"
#include <string.h>

/* 单次自检最大采样点数（静态缓冲上限） */
#define MIC_MAX_BLOCK 512

static zc_mic_cfg_t s_cfg;
static uint8_t      s_inited;

/* 整数开方（牛顿迭代），用于 RMS 计算 */
static uint32_t isqrt(uint64_t x)
{
    uint64_t g;

    if (x == 0) return 0;
    g = x;
    for (;;) {
        uint64_t g2 = (g + x / g) / 2;
        if (g2 >= g) break;
        g = g2;
    }
    return (uint32_t)g;
}

int zc_mic_init(const zc_mic_cfg_t *cfg)
{
    if (!cfg) return -1;
    if (cfg->type != ZC_MIC_TYPE_ANALOG &&
        cfg->type != ZC_MIC_TYPE_I2S &&
        cfg->type != ZC_MIC_TYPE_PDM) {
        return -1;
    }
    /* PDM：仓库当前无独立 PDM 契约，前置依赖未就绪，暂不支持 */
    if (cfg->type == ZC_MIC_TYPE_PDM) return -1;

    s_cfg = *cfg;

    if (s_cfg.type == ZC_MIC_TYPE_ANALOG) {
        zc_adc_cfg_t adc = {0};
        adc.id         = s_cfg.adc_id;
        adc.channel    = s_cfg.adc_ch;
        adc.vref_mv    = s_cfg.adc_vref_mv;
        adc.sampletime = ZC_ADC_SAMPLETIME_144;
        zc_adc_init(&adc);
    } else {
        zc_i2s_cfg_t i2s = {0};
        i2s.id         = s_cfg.i2s_id;
        i2s.mode       = ZC_I2S_MODE_SLAVE_RX;
        i2s.standard   = ZC_I2S_STD_PHILIPS;
        i2s.dataformat = ZC_I2S_DATAFORMAT_16B;
        i2s.audio_freq = s_cfg.sample_rate_hz;
        zc_i2s_init(&i2s);
    }

    s_inited = 1;
    return 0;
}

/* 采集 len 个样本到 buf（去偏置，有符号） */
static int mic_collect(int16_t *buf, uint16_t len)
{
    uint16_t i;

    if (s_cfg.type == ZC_MIC_TYPE_ANALOG) {
        int32_t bias = (int32_t)(s_cfg.adc_vref_mv / 2);
        for (i = 0; i < len; i++) {
            uint32_t mv = 0;
            zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv);
            buf[i] = (int16_t)((int32_t)mv - bias);
        }
        return 0;
    } else {
        /* I2S：16-bit 有符号 PCM，直接按 int16 解释 */
        return zc_i2s_recv(s_cfg.i2s_id, (uint16_t *)buf, len, 1000);
    }
}

int zc_mic_read_block(int16_t *buf, uint16_t len)
{
    if (!s_inited || !buf || len == 0) return -1;
    return mic_collect(buf, len);
}

/* 计算 RMS（mV） */
static int32_t compute_rms(const int16_t *buf, uint16_t len)
{
    int64_t  sum = 0;
    uint16_t i;
    for (i = 0; i < len; i++) {
        sum += (int32_t)buf[i] * (int32_t)buf[i];
    }
    return (int32_t)isqrt((uint64_t)sum / len);
}

/* 计算峰值（mV） */
static int32_t compute_peak(const int16_t *buf, uint16_t len)
{
    int32_t  peak = 0;
    uint16_t i;
    for (i = 0; i < len; i++) {
        int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
        if (a > peak) peak = a;
    }
    return peak;
}

int zc_mic_read_rms_mv(int32_t *rms_mv)
{
    static int16_t buf[MIC_MAX_BLOCK];
    if (!s_inited || !rms_mv) return -1;
    if (mic_collect(buf, MIC_MAX_BLOCK) != 0) return -1;
    *rms_mv = compute_rms(buf, MIC_MAX_BLOCK);
    return 0;
}

/* 过零计数估频（Hz），需要 s_cfg.sample_rate_hz 有效 */
static uint32_t estimate_freq(const int16_t *buf, uint16_t len)
{
    int64_t  sum = 0;
    int32_t  mean;
    uint32_t crossings = 0;
    uint16_t i;

    if (s_cfg.sample_rate_hz == 0) return 0;

    for (i = 0; i < len; i++) sum += buf[i];
    mean = (int32_t)(sum / len);

    for (i = 1; i < len; i++) {
        int32_t a = buf[i - 1] - mean;
        int32_t b = buf[i] - mean;
        if ((a < 0 && b >= 0) || (a >= 0 && b < 0)) {
            crossings++;
        }
    }
    /* 每个完整周期两次过零：freq = crossings / 2 / (len / fs) */
    return (crossings * s_cfg.sample_rate_hz) / (2u * len);
}

int zc_mic_self_test(const zc_mic_selftest_cfg_t *cfg,
                     zc_mic_selftest_report_t *rep)
{
    static int16_t buf[MIC_MAX_BLOCK];
    uint16_t n;

    if (!cfg || !rep) return -1;

    memset(rep, 0, sizeof(*rep));

    /* 步骤 1：预检 */
    rep->step = ZC_MIC_STEP_CHECK;
    if (!s_inited) {
        rep->code = ZC_MIC_SELFTEST_FAIL_NOT_INIT;
        return 0;
    }

    n = (cfg->sample_count > MIC_MAX_BLOCK) ? MIC_MAX_BLOCK : (uint16_t)cfg->sample_count;
    if (n == 0) return -1;

    /* 步骤 2：采样 */
    rep->step = ZC_MIC_STEP_SAMPLE;
    if (mic_collect(buf, n) != 0) {
        rep->code = ZC_MIC_SELFTEST_FAIL_COMM;
        return 0;
    }

    rep->rms_mv      = compute_rms(buf, n);
    rep->peak_mv     = compute_peak(buf, n);
    rep->est_freq_hz = estimate_freq(buf, n);

    /* 通道一致性：I2S 立体声按奇偶分离，其余按单通道处理 */
    if (s_cfg.type == ZC_MIC_TYPE_I2S && s_cfg.channels >= 2) {
        int64_t  sum_l = 0, sum_r = 0;
        uint32_t cnt_l = 0, cnt_r = 0;
        uint16_t i;
        for (i = 0; i + 1 < n; i += 2) {
            sum_l += (int32_t)buf[i] * (int32_t)buf[i]; cnt_l++;
            sum_r += (int32_t)buf[i + 1] * (int32_t)buf[i + 1]; cnt_r++;
        }
        rep->ch_rms_mv[0] = (int32_t)isqrt((uint64_t)sum_l / cnt_l);
        rep->ch_rms_mv[1] = (int32_t)isqrt((uint64_t)sum_r / cnt_r);
    } else {
        rep->ch_rms_mv[0] = rep->rms_mv;
    }

    /* 步骤 3：判定（幅度过低=无响应，过高=过载，否则通过） */
    rep->step = ZC_MIC_STEP_JUDGE;
    if (rep->rms_mv < cfg->sig_min_mv) {
        rep->code = ZC_MIC_SELFTEST_FAIL_NO_SIGNAL;
    } else if (rep->rms_mv > cfg->sig_max_mv) {
        rep->code = ZC_MIC_SELFTEST_FAIL_OVERLOAD;
    } else {
        rep->code = ZC_MIC_SELFTEST_PASS;
    }

    rep->step = ZC_MIC_STEP_DONE;
    return 0;
}


