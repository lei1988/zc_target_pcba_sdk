/**
 * @file    board_app.c
 * @brief   隆丰电子 PCBA 测试组件组装入口
 *
 * 把 board_config.h 中的引脚/参数宏转换为各 mod_comp 测试模块的配置结构体，
 * 完成初始化。board.c 只负责时钟与 GPIO，本文件负责"接线"到具体测试逻辑，
 * 保持 mod_comp/ 内部代码不感知任何板级细节。
 */
#include "board.h"

#ifdef ZC_BL_MOTOR_COMP_EN
#include "zc_bl_motor_comp.h"
#endif

#ifdef ZC_LIGHT_COMP_EN
#include "zc_light_comp.h"
#endif

void board_app_init(void)
{
#ifdef ZC_BL_MOTOR_COMP_EN
    {
        zc_bl_motor_cfg_t motor_cfg = {0};

        motor_cfg.pwm_timer   = BOARD_MOTOR_TIM;
        motor_cfg.ch_u        = BOARD_MOTOR_CH_U;
        motor_cfg.ch_v        = BOARD_MOTOR_CH_V;
        motor_cfg.ch_w        = BOARD_MOTOR_CH_W;
        motor_cfg.pwm_freq_hz = BOARD_MOTOR_PWM_FREQ_HZ;

        motor_cfg.adc_id      = BOARD_MOTOR_ADC_ID;
        motor_cfg.adc_ch_ia   = BOARD_MOTOR_IA_CHANNEL;
        motor_cfg.adc_ch_ib   = BOARD_MOTOR_IB_CHANNEL;
        motor_cfg.adc_vref_mv = BOARD_MOTOR_ADC_VREF_MV;

        motor_cfg.en_pin      = BOARD_MOTOR_EN_PIN;
        motor_cfg.fault_pin   = BOARD_MOTOR_FAULT_PIN;

        motor_cfg.pi_kp       = BOARD_MOTOR_PI_KP;
        motor_cfg.pi_ki       = BOARD_MOTOR_PI_KI;
        motor_cfg.iq_ref      = BOARD_MOTOR_IQ_REF;

        zc_bl_motor_init(&motor_cfg);
    }
#endif

#ifdef ZC_LIGHT_COMP_EN
    {
        zc_light_cfg_t light_cfg = {0};

        light_cfg.i2c_id   = BOARD_LIGHT_I2C_ID;
        light_cfg.dev_addr = BOARD_LIGHT_I2C_ADDR;

        zc_light_init(&light_cfg);
    }
#endif
}
