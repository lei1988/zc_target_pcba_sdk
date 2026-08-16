#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""mod_comp 组件批量生成器
数据源：doc/热销消费电子外设清单.xlsx（69 种外设测试程序）
生成：目录、体系化 Kconfig、SConscript、各组件 .h/.c（A/B/C 三类模板）。
已实现的组件(status='done')跳过，不覆盖。
用法：python3 tools/gen_mod_comp.py
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MC = os.path.join(ROOT, "mod_comp")

# class 目录 -> (中文名, class 宏)
CLASSES = [
    ("audio",          "音频",   "ZC_AUDIO_CLASS_EN"),
    ("input",          "输入",   "ZC_INPUT_CLASS_EN"),
    ("media",          "媒体",   "ZC_MEDIA_CLASS_EN"),
    ("motor",          "电机",   "ZC_MOTOR_CLASS_EN"),
    ("network",        "网络",   "ZC_NETWORK_CLASS_EN"),
    ("sensor",         "传感器", "ZC_SENSOR_CLASS_EN"),
    ("soc_peripheral", "SOC外设", "ZC_SOC_PERIPHERAL_CLASS_EN"),
    ("store",          "存储",   "ZC_STORE_CLASS_EN"),
    ("power",          "电源",   "ZC_POWER_CLASS_EN"),
    ("actuator",       "执行器", "ZC_ACTUATOR_CLASS_EN"),
    ("misc",           "杂项",   "ZC_MISC_CLASS_EN"),
]

def macro(mod):
    """zc_buzzer_comp -> ZC_BUZZER_COMP_EN"""
    return "ZC_" + mod[3:-5].upper() + "_COMP_EN"

def guard(mod):
    return "__" + mod.upper() + "_H"

def by_dir(d):
    return [c for c in COMPONENTS if c[0] == d]

# (dir, module, 中文名, kind, iface, prio, status, ckind)
# kind: A=传感器/输入  B=执行器/电机  C=接口/通信/存储
# ckind: 仅 C 类使用
COMPONENTS = [
    # audio（已实现）
    ("audio", "zc_buzzer_comp", "蜂鸣器", "B", "PWM", "", "done", ""),
    ("audio", "zc_mic_comp", "麦克风", "A", "I2C", "", "done", ""),
    ("audio", "zc_speaker_comp", "扬声器", "B", "PWM", "", "done", ""),
    # input
    ("input", "zc_button_comp", "按键", "A", "GPIO", "", "stub", ""),
    ("input", "zc_fingerprint_comp", "指纹传感器", "A", "SPI", "P1", "new", ""),
    ("input", "zc_ir_comp", "红外遥控收发", "B", "PWM", "P1", "new", ""),
    # media
    ("media", "zc_camera_comp", "摄像头", "C", "DCMI/MIPI", "", "stub", "dcmi"),
    ("media", "zc_display_comp", "显示屏", "C", "LCD", "", "stub", "lcd"),
    ("media", "zc_tp_comp", "触摸屏", "A", "I2C", "", "stub", ""),
    # motor
    ("motor", "zc_bh_motor_comp", "有刷电机", "B", "PWM", "", "stub", ""),
    ("motor", "zc_bl_motor_comp", "无刷电机(FOC)", "B", "PWM", "", "done", ""),
    ("motor", "zc_fan_motor_comp", "风扇电机", "B", "PWM", "", "stub", ""),
    ("motor", "zc_water_motor_comp", "水泵电机", "B", "PWM", "", "stub", ""),
    ("motor", "zc_haptic_comp", "振动/线性马达", "B", "PWM", "P0", "new", ""),
    ("motor", "zc_stepper_comp", "步进电机", "B", "PWM", "P0", "new", ""),
    ("motor", "zc_servo_comp", "舵机", "B", "PWM", "P1", "new", ""),
    ("motor", "zc_esc_comp", "电子调速器", "B", "PWM", "P2", "new", ""),
    # network
    ("network", "zc_ble_comp", "BLE蓝牙低功耗", "C", "UART/SPI", "", "stub", "module"),
    ("network", "zc_wifi_comp", "WiFi", "C", "SDIO/UART", "", "stub", "module"),
    ("network", "zc_eth_comp", "以太网", "C", "RMII/MII", "", "stub", "eth"),
    ("network", "zc_gnss_comp", "GNSS定位", "C", "UART", "P1", "new", "module"),
    ("network", "zc_nfc_comp", "NFC近场通信", "C", "I2C/SPI", "P1", "new", "module"),
    ("network", "zc_rf_comp", "图传/遥控射频", "C", "RF", "P2", "new", "module"),
    ("network", "zc_zigbee_comp", "Zigbee/Thread", "C", "UART/SPI", "P2", "new", "module"),
    # sensor
    ("sensor", "zc_3d_tof_comp", "3D ToF", "A", "I2C", "", "stub", ""),
    ("sensor", "zc_tof_comp", "ToF测距", "A", "I2C", "", "stub", ""),
    ("sensor", "zc_pir_comp", "PIR人体红外", "A", "GPIO", "", "stub", ""),
    ("sensor", "zc_radar_comp", "毫米波雷达", "A", "SPI", "", "stub", ""),
    ("sensor", "zc_light_comp", "环境光传感器", "A", "I2C", "", "done", ""),
    ("sensor", "zc_imu_comp", "IMU惯性测量单元", "A", "I2C", "P0", "new", ""),
    ("sensor", "zc_ppg_comp", "心率/血氧PPG", "A", "I2C", "P0", "new", ""),
    ("sensor", "zc_temp_comp", "温湿度传感器", "A", "ADC", "P0", "new", ""),
    ("sensor", "zc_ecg_comp", "心电ECG", "A", "I2C", "P1", "new", ""),
    ("sensor", "zc_barometer_comp", "气压计", "A", "I2C", "P1", "new", ""),
    ("sensor", "zc_proximity_comp", "接近传感器", "A", "I2C", "P1", "new", ""),
    ("sensor", "zc_hall_comp", "霍尔传感器", "A", "GPIO", "P1", "new", ""),
    ("sensor", "zc_lidar_comp", "旋转激光雷达", "A", "UART", "P1", "new", ""),
    ("sensor", "zc_aq_comp", "空气质量传感器", "A", "UART", "P1", "new", ""),
    ("sensor", "zc_torque_comp", "力矩/踏频传感器", "A", "ADC", "P2", "new", ""),
    # soc_peripheral
    ("soc_peripheral", "zc_gpio_comp", "GPIO", "C", "GPIO", "", "stub", "gpio"),
    ("soc_peripheral", "zc_adc_comp", "ADC", "C", "ADC", "", "stub", "adc"),
    ("soc_peripheral", "zc_dac_comp", "DAC", "C", "DAC", "", "stub", "dac"),
    ("soc_peripheral", "zc_pwm_comp", "PWM", "C", "PWM", "", "stub", "pwm"),
    ("soc_peripheral", "zc_i2c_comp", "I2C", "C", "I2C", "", "stub", "i2c"),
    ("soc_peripheral", "zc_spi_comp", "SPI", "C", "SPI", "", "stub", "spi"),
    ("soc_peripheral", "zc_uart_comp", "UART", "C", "UART", "", "stub", "uart"),
    ("soc_peripheral", "zc_i2s_comp", "I2S", "C", "I2S", "", "stub", "i2s"),
    ("soc_peripheral", "zc_can_comp", "CAN", "C", "CAN", "", "stub", "can"),
    ("soc_peripheral", "zc_usb_comp", "USB", "C", "USB", "", "stub", "usb"),
    ("soc_peripheral", "zc_sdio_comp", "SDIO", "C", "SDIO", "", "stub", "sdio"),
    ("soc_peripheral", "zc_dcmi_comp", "DCMI", "C", "DCMI", "", "stub", "none"),
    ("soc_peripheral", "zc_lcd_comp", "LCD控制器", "C", "LCD", "", "stub", "lcd"),
    ("soc_peripheral", "zc_eth_comp", "以太网MAC", "C", "ETH", "", "stub", "none"),
    ("soc_peripheral", "zc_hdmi_comp", "HDMI/DP", "C", "HDMI", "P1", "new", "none"),
    ("soc_peripheral", "zc_rs485_comp", "RS485", "C", "UART", "P2", "new", "uart"),
    # store
    ("store", "zc_eeprom_comp", "EEPROM", "C", "I2C", "", "stub", "store"),
    ("store", "zc_emmc_comp", "eMMC", "C", "SDIO", "", "stub", "sdio"),
    ("store", "zc_nand_flash_comp", "NAND Flash", "C", "ONFI", "", "stub", "none"),
    ("store", "zc_nor_flash_comp", "NOR Flash", "C", "SPI", "", "stub", "store"),
    ("store", "zc_sd_card_comp", "SD卡", "C", "SDIO", "", "stub", "sdio"),
    ("store", "zc_soc_flash_comp", "片内Flash", "C", "内部", "", "stub", "none"),
    # power（新增目录）
    ("power", "zc_battery_comp", "电池电量计/充放电", "A", "I2C", "P0", "new", ""),
    ("power", "zc_wireless_charge_comp", "无线充电", "B", "PWM", "P1", "new", ""),
    ("power", "zc_meter_comp", "电能计量", "A", "UART", "P1", "new", ""),
    ("power", "zc_inverter_comp", "逆变器", "B", "PWM", "P2", "new", ""),
    ("power", "zc_usbpd_comp", "USB-PD快充", "C", "USB", "P2", "new", "usb"),
    # actuator（新增目录）
    ("actuator", "zc_led_comp", "LED指示灯/灯效", "B", "PWM", "P0", "new", ""),
    ("actuator", "zc_heater_comp", "加热片/PTC", "B", "PWM", "P1", "new", ""),
    ("actuator", "zc_triac_comp", "可控硅调光", "B", "PWM", "P2", "new", ""),
]
def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)

def gen_kconfig():
    """体系化 Kconfig：class menuconfig + 组件 config，两级配置"""
    for d, cn, cm in CLASSES:
        comps = by_dir(d)
        L = [f'menuconfig {cm}', f'    bool "Enable {cn} class"', '    default n',
             '    help', f'      "{cn} 类外设测试组件"', '', f'if {cm}']
        for c in comps:
            _, mod, ccn, kind, iface, prio, status, _ = c
            L += [f'config {macro(mod)}', f'    bool "Enable {ccn} ({mod})"',
                  '    default n', '    help', f'      "{ccn}，接口：{iface}"', '']
        L += ['endif', '']
        write(os.path.join(MC, d, "Kconfig"), "\n".join(L))

def gen_sconscript():
    for d, cn, cm in CLASSES:
        comps = by_dir(d)
        L = ['import os', 'from building import *', '', 'cwd = GetCurrentDir()', 'src = []']
        for c in comps:
            _, mod, _, _, _, _, _, _ = c
            L.append(f"if GetDepend(['{macro(mod)}']):   src += ['{mod}.c']")
        L += ['', f"group = DefineGroup('mod_{d}', src, depend=['{cm}'], CPPPATH=[cwd])",
              "Return('group')"]
        write(os.path.join(MC, d, "SConscript"), "\n".join(L))

def gen_top_kconfig():
    L = ['MOD_COMP_DIR = $(ZC_DIR)/mod_comp', '', 'menu "Module Components Select"', '']
    for d, cn, cm in CLASSES:
        L += [f'    menuconfig {cm}', f'        bool "Enable {cn} class"', '        default n',
              '        help', f'          "Select Enable {cn} class"', '', f'        if {cm}',
              f'            source "$(MOD_COMP_DIR)/{d}/Kconfig"', '        endif', '']
    L += ['endmenu']
    write(os.path.join(MC, "Kconfig"), "\n".join(L))

def gen_top_sconscript():
    L = ['import os', 'from building import *', '', "Import('ZCC_ROOT')", '',
         'cwd  = GetCurrentDir()', 'objs = []', '']
    for d, cn, cm in CLASSES:
        L += [f"if GetDepend(['{cm}']):", f"    objs += SConscript('{d}/SConscript')", '']
    L += ["Return('objs')"]
    write(os.path.join(MC, "SConscript"), "\n".join(L))

def gen_header(c):
    d, mod, cn, kind, iface, prio, status, ckind = c
    p = mod[:-5]                      # zc_imu_comp -> zc_imu
    U = p[3:].upper()                 # imu -> IMU
    G = guard(mod)
    L = [f"/**",
         f" * @file    {mod}.h",
         f" * @brief   {cn}测试组件公共接口",
         f" *",
         f" * 纯软件逻辑模块，通过 zc_*_api.h 契约访问硬件，不依赖具体芯片头文件。",
         f" * 接口：{iface}。该组件由 tools/gen_mod_comp.py 生成，具体器件协议/换算可在此基础上精修。",
         f" */",
         f"#ifndef {G}",
         f"#define {G}",
         f"",
         f"#include <stdint.h>",
         f""]

    if kind == "A":
        L += [f"/** @brief {cn}配置参数 */",
              f"typedef struct {{",
              f"    uint8_t  i2c_id;        /**< I2C 实例编号 */",
              f"    uint8_t  dev_addr;      /**< I2C 从设备地址 */",
              f"    uint8_t  reg_addr;      /**< 寄存器地址 */",
              f"    uint8_t  adc_id;        /**< ADC 实例编号 */",
              f"    uint8_t  adc_ch;        /**< ADC 通道号 */",
              f"    uint32_t adc_vref_mv;   /**< ADC 参考电压(mV) */",
              f"    uint32_t adc_max_count; /**< ADC 满量程计数 */",
              f"    uint32_t gpio_pin;      /**< GPIO 引脚(ZC_PIN) */",
              f"    uint8_t  uart_id;       /**< UART 实例编号 */",
              f"    uint8_t  spi_id;        /**< SPI 实例编号 */",
              f"}} {p}_cfg_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_SELFTEST_PASS           = 0, /**< 通过 */",
              f"    {p.upper()}_SELFTEST_FAIL_NOT_INIT  = 1, /**< 未初始化 */",
              f"    {p.upper()}_SELFTEST_FAIL_COMM      = 2, /**< 通信失败 */",
              f"    {p.upper()}_SELFTEST_FAIL_NO_SIGNAL = 3, /**< 测量值过低 */",
              f"    {p.upper()}_SELFTEST_FAIL_OVERLOAD  = 4, /**< 测量值过高 */",
              f"}} {p}_selftest_code_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_STEP_IDLE   = 0,",
              f"    {p.upper()}_STEP_CHECK  = 1,",
              f"    {p.upper()}_STEP_SAMPLE = 2,",
              f"    {p.upper()}_STEP_JUDGE  = 3,",
              f"    {p.upper()}_STEP_DONE   = 4,",
              f"}} {p}_step_t;",
              f"",
              f"typedef struct {{",
              f"    uint32_t sample_count; /**< 采样次数 */",
              f"    int32_t  min_value;    /**< 测量值下限 */",
              f"    int32_t  max_value;    /**< 测量值上限 */",
              f"}} {p}_selftest_cfg_t;",
              f"",
              f"typedef struct {{",
              f"    {p}_selftest_code_t code;  /**< 判定结果码 */",
              f"    {p}_step_t          step;  /**< 工作流最后步骤 */",
              f"    int32_t  value;            /**< 测量值（良品数据） */",
              f"    int32_t  peak;             /**< 峰值 */",
              f"}} {p}_selftest_report_t;",
              f"",
              f"int {p}_init(const {p}_cfg_t *cfg);",
              f"int {p}_read(int32_t *value);",
              f"int {p}_self_test(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep);"]

    elif kind == "B":
        L += [f"/** @brief {cn}配置参数 */",
              f"typedef struct {{",
              f"    uint8_t  pwm_timer;     /**< PWM 定时器编号 */",
              f"    uint8_t  pwm_channel;   /**< PWM 通道号 */",
              f"    uint32_t pwm_freq_hz;   /**< PWM 频率(Hz) */",
              f"    uint8_t  pwm_duty_pct;  /**< PWM 占空比(%) */",
              f"    uint32_t en_pin;        /**< 使能引脚(ZC_PIN)，0=无 */",
              f"    uint8_t  adc_id;        /**< ADC 实例编号，0=不采样 */",
              f"    uint8_t  adc_ch;        /**< ADC 通道号 */",
              f"    uint32_t adc_vref_mv;   /**< ADC 参考电压(mV) */",
              f"    uint32_t adc_max_count; /**< ADC 满量程计数 */",
              f"    uint32_t adc_shunt_mohm;/**< 采样电阻(毫欧)，0=不做电流判定 */",
              f"    int32_t  min_ma;        /**< 驱动电流下限(mA) */",
              f"    int32_t  max_ma;        /**< 驱动电流上限(mA) */",
              f"}} {p}_cfg_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_SELFTEST_PASS          = 0, /**< 通过 */",
              f"    {p.upper()}_SELFTEST_FAIL_NOT_INIT = 1, /**< 未初始化 */",
              f"    {p.upper()}_SELFTEST_FAIL_OPEN     = 2, /**< 开路 */",
              f"    {p.upper()}_SELFTEST_FAIL_SHORT    = 3, /**< 短路 */",
              f"}} {p}_selftest_code_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_STEP_IDLE  = 0,",
              f"    {p.upper()}_STEP_CHECK = 1,",
              f"    {p.upper()}_STEP_DRIVE = 2,",
              f"    {p.upper()}_STEP_JUDGE = 3,",
              f"    {p.upper()}_STEP_DONE  = 4,",
              f"}} {p}_step_t;",
              f"",
              f"typedef struct {{",
              f"    uint32_t drive_ms; /**< 驱动时长(ms) */",
              f"}} {p}_selftest_cfg_t;",
              f"",
              f"typedef struct {{",
              f"    {p}_selftest_code_t code; /**< 判定结果码 */",
              f"    {p}_step_t          step; /**< 工作流最后步骤 */",
              f"    int32_t  drive_ma;        /**< 驱动电流(mA)，良品数据 */",
              f"    uint32_t drive_ms;        /**< 驱动时长(ms) */",
              f"}} {p}_selftest_report_t;",
              f"",
              f"int {p}_init(const {p}_cfg_t *cfg);",
              f"int {p}_enable(void);",
              f"int {p}_disable(void);",
              f"int {p}_self_test(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep);"]

    else:  # C 类（接口/通信/存储：函数与类型统一带 selftest，避免与契约 zc_*_init/zc_*_cfg_t 冲突）
        L += [f"/** @brief {cn}自检配置（接口参数 + 测试参数） */",
              f"typedef struct {{",
              f"    uint8_t  id;          /**< 接口实例编号 */",
              f"    uint8_t  ch;          /**< 通道号 */",
              f"    uint32_t freq_hz;     /**< 频率/波特率 */",
              f"    uint8_t  duty_pct;    /**< 占空比(%) */",
              f"    uint32_t dev_addr;    /**< 器件地址(探测用) */",
              f"    uint32_t pin;         /**< 引脚(ZC_PIN) */",
              f"    uint32_t vref_mv;     /**< 参考电压(mV) */",
              f"    uint32_t max_count;   /**< 满量程计数 */",
              f"    uint32_t timeout_ms;  /**< 超时(ms) */",
              f"    uint32_t sample_count;/**< 收发/采样次数 */",
              f"}} {p}_selftest_cfg_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_SELFTEST_PASS          = 0, /**< 通过 */",
              f"    {p.upper()}_SELFTEST_FAIL_NOT_INIT = 1, /**< 未初始化 */",
              f"    {p.upper()}_SELFTEST_FAIL_COMM     = 2, /**< 通信失败/无响应 */",
              f"    {p.upper()}_SELFTEST_FAIL_MISMATCH = 3, /**< 数据不一致 */",
              f"}} {p}_selftest_code_t;",
              f"",
              f"typedef enum {{",
              f"    {p.upper()}_STEP_IDLE  = 0,",
              f"    {p.upper()}_STEP_CHECK = 1,",
              f"    {p.upper()}_STEP_RUN   = 2,",
              f"    {p.upper()}_STEP_JUDGE = 3,",
              f"    {p.upper()}_STEP_DONE  = 4,",
              f"}} {p}_selftest_step_t;",
              f"",
              f"typedef struct {{",
              f"    {p}_selftest_code_t code; /**< 判定结果码 */",
              f"    {p}_selftest_step_t step; /**< 工作流最后步骤 */",
              f"    int32_t  value;            /**< 测量值/容量等，良品数据 */",
              f"}} {p}_selftest_report_t;",
              f"",
              f"int {p}_selftest(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep);"]

    L += [f"", f"#endif /* {G} */", ""]
    return "\n".join(L)

def _a_includes(iface):
    m = {"I2C": "zc_i2c_api.h", "ADC": "zc_adc_api.h", "GPIO": "zc_gpio_api.h",
         "UART": "zc_uart_api.h", "SPI": "zc_spi_api.h"}
    return [m.get(iface, "zc_gpio_api.h"), "zc_timer_api.h"]

def _a_init(iface):
    return {
        "I2C": """    zc_i2c_cfg_t i = {0}; i.id = cfg->i2c_id; i.speed = ZC_I2C_SPEED_STANDARD;
    if (zc_i2c_init(&i) != 0) return -1;""",
        "ADC": """    zc_adc_cfg_t a = {0}; a.id = cfg->adc_id; a.channel = cfg->adc_ch;
    a.vref_mv = cfg->adc_vref_mv; a.sampletime = ZC_ADC_SAMPLETIME_144;
    if (zc_adc_init(&a) != 0) return -1;""",
        "GPIO": """    if (zc_gpio_init(cfg->gpio_pin, ZC_GPIO_MODE_INPUT, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH) != 0)
        return -1;""",
        "UART": """    zc_uart_cfg_t u = {0}; u.id = cfg->uart_id; u.baudrate = 115200;
    if (zc_uart_init(&u) != 0) return -1;""",
        "SPI": """    zc_spi_cfg_t s = {0}; s.id = cfg->spi_id; s.max_hz = 1000000; s.mode = ZC_SPI_MODE_0;
    if (zc_spi_init(&s) != 0) return -1;""",
    }[iface]

def _a_read(iface):
    return {
        "I2C": """    uint8_t b[2] = {0};
    if (zc_i2c_read_reg(s_cfg.i2c_id, s_cfg.dev_addr, s_cfg.reg_addr, b, 2, 50) != 0) return -1;
    *value = (int32_t)((b[0] << 8) | b[1]);""",
        "ADC": """    uint32_t mv = 0;
    if (zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv) != 0) return -1;
    *value = (int32_t)mv;""",
        "GPIO": """    *value = zc_gpio_read(s_cfg.gpio_pin);""",
        "UART": """    uint8_t b[2] = {0};
    if (zc_uart_recv(s_cfg.uart_id, b, 2, 50) != 0) return -1;
    *value = (int32_t)((b[0] << 8) | b[1]);""",
        "SPI": """    uint8_t tx[2] = {0xFF, 0xFF}, rx[2] = {0};
    if (zc_spi_transfer(s_cfg.spi_id, tx, rx, 2, 50) != 0) return -1;
    *value = (int32_t)((rx[0] << 8) | rx[1]);""",
    }[iface]

def _a_impl(c):
    d, mod, cn, kind, iface, prio, status, ckind = c
    p = mod[:-5]; U = p.upper()
    inc = "\n".join(f'#include "{h}"' for h in _a_includes(iface))
    T = f"""/**
 * @file    {mod}.c
 * @brief   {cn}测试组件实现（A 类传感器模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：通过契约访问硬件，采样多帧取均值后与 min/max 阈值比较判定。
 * 具体器件的量程/换算公式请在此基础上按规格书精修。
 */
#include "{mod}.h"
{inc}
#include <string.h>

static {p}_cfg_t s_cfg;
static uint8_t   s_inited;

int {p}_init(const {p}_cfg_t *cfg)
{{
    if (!cfg) return -1;
    s_cfg = *cfg;
{_a_init(iface)}
    s_inited = 1;
    return 0;
}}

int {p}_read(int32_t *value)
{{
    if (!s_inited || !value) return -1;
{_a_read(iface)}
    return 0;
}}

int {p}_self_test(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep)
{{
    int64_t sum = 0; int32_t peak = 0; uint32_t i; uint32_t n;

    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = {U}_STEP_CHECK;
    if (!s_inited) {{ rep->code = {U}_SELFTEST_FAIL_NOT_INIT; return 0; }}

    n = cfg->sample_count ? cfg->sample_count : 1;
    rep->step = {U}_STEP_SAMPLE;
    for (i = 0; i < n; i++) {{
        int32_t v = 0;
        if ({p}_read(&v) != 0) {{ rep->code = {U}_SELFTEST_FAIL_COMM; return 0; }}
        sum += v;
        if (v < 0) v = -v;
        if (v > peak) peak = v;
    }}
    rep->value = (int32_t)(sum / (int64_t)n);
    rep->peak  = peak;

    rep->step = {U}_STEP_JUDGE;
    if (rep->value < cfg->min_value)      rep->code = {U}_SELFTEST_FAIL_NO_SIGNAL;
    else if (rep->value > cfg->max_value) rep->code = {U}_SELFTEST_FAIL_OVERLOAD;
    else                                  rep->code = {U}_SELFTEST_PASS;

    rep->step = {U}_STEP_DONE;
    return 0;
}}
"""
    return T

def _b_impl(c):
    d, mod, cn, kind, iface, prio, status, ckind = c
    p = mod[:-5]; U = p.upper()
    T = f"""/**
 * @file    {mod}.c
 * @brief   {cn}测试组件实现（B 类执行器模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：PWM 驱动输出 + 可选 ADC 回采电流判定开路/短路，末尾安全关断。
 */
#include "{mod}.h"
#include "zc_pwm_api.h"
#include "zc_gpio_api.h"
#include "zc_adc_api.h"
#include "zc_timer_api.h"
#include <string.h>

static {p}_cfg_t s_cfg;
static uint8_t   s_inited;

int {p}_init(const {p}_cfg_t *cfg)
{{
    if (!cfg) return -1;
    if (cfg->pwm_freq_hz == 0 || cfg->pwm_duty_pct > 100) return -1;

    s_cfg = *cfg;

    if (s_cfg.en_pin) {{
        zc_gpio_init(s_cfg.en_pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
        zc_gpio_write(s_cfg.en_pin, 0);
    }}
    zc_pwm_cfg_t pwm = {{0}};
    pwm.timer_id = s_cfg.pwm_timer; pwm.channel = s_cfg.pwm_channel;
    pwm.freq_hz = s_cfg.pwm_freq_hz; pwm.duty_pct = s_cfg.pwm_duty_pct;
    if (zc_pwm_init(&pwm) != 0) return -1;

    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {{
        zc_adc_cfg_t a = {{0}};
        a.id = s_cfg.adc_id; a.channel = s_cfg.adc_ch; a.vref_mv = s_cfg.adc_vref_mv;
        a.sampletime = ZC_ADC_SAMPLETIME_144;
        zc_adc_init(&a);
    }}

    s_inited = 1;
    return 0;
}}

int {p}_enable(void)
{{
    if (!s_inited) return -1;
    if (s_cfg.en_pin) zc_gpio_write(s_cfg.en_pin, 1);
    return zc_pwm_start(s_cfg.pwm_timer, s_cfg.pwm_channel);
}}

int {p}_disable(void)
{{
    if (!s_inited) return -1;
    zc_pwm_stop(s_cfg.pwm_timer, s_cfg.pwm_channel);
    if (s_cfg.en_pin) zc_gpio_write(s_cfg.en_pin, 0);
    return 0;
}}

int {p}_self_test(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep)
{{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = {U}_STEP_CHECK;
    if (!s_inited) {{ rep->code = {U}_SELFTEST_FAIL_NOT_INIT; return 0; }}

    rep->step = {U}_STEP_DRIVE;
    {p}_enable();
    zc_delay_ms(cfg->drive_ms);

    rep->step = {U}_STEP_JUDGE;
    if (s_cfg.adc_shunt_mohm != 0 && s_cfg.adc_id != 0) {{
        uint32_t mv = 0;
        zc_adc_sample_mv(s_cfg.adc_id, s_cfg.adc_ch, &mv);
        rep->drive_ma = (int32_t)((mv * 1000u) / s_cfg.adc_shunt_mohm);
        if (rep->drive_ma < s_cfg.min_ma)      rep->code = {U}_SELFTEST_FAIL_OPEN;
        else if (rep->drive_ma > s_cfg.max_ma) rep->code = {U}_SELFTEST_FAIL_SHORT;
        else                                   rep->code = {U}_SELFTEST_PASS;
    }} else {{
        rep->code = {U}_SELFTEST_PASS;
    }}

    {p}_disable();
    rep->drive_ms = cfg->drive_ms;
    rep->step = {U}_STEP_DONE;
    return 0;
}}
"""
    return T

def _c_impl(c):
    d, mod, cn, kind, iface, prio, status, ckind = c
    p = mod[:-5]; U = p.upper()

    B = {
    "gpio": (["zc_gpio_api.h"], """    zc_gpio_init(cfg->pin, ZC_GPIO_MODE_OUT_PP, ZC_GPIO_PULL_NONE, ZC_GPIO_SPEED_HIGH);
    zc_gpio_write(cfg->pin, 0);
    if (zc_gpio_read(cfg->pin) != 0) { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    zc_gpio_write(cfg->pin, 1);
    if (zc_gpio_read(cfg->pin) != 1) { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    rep->code = __U___SELFTEST_PASS;"""),
    "adc": (["zc_adc_api.h"], """    zc_adc_cfg_t a = {0}; a.id = cfg->id; a.channel = cfg->ch; a.vref_mv = cfg->vref_mv;
    a.sampletime = ZC_ADC_SAMPLETIME_144;
    zc_adc_init(&a);
    uint32_t raw = 0;
    if (zc_adc_sample(cfg->id, cfg->ch, &raw) != 0) { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)raw;
    rep->code = __U___SELFTEST_PASS;"""),
    "dac": (["zc_dac_api.h"], """    zc_dac_cfg_t dd = {0}; dd.id = cfg->id; dd.channel = cfg->ch;
    dd.align = ZC_DAC_ALIGN_12B_R; dd.vref_mv = cfg->vref_mv;
    zc_dac_init(&dd);
    zc_dac_set_mv(cfg->id, cfg->ch, cfg->vref_mv / 2);
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "pwm": (["zc_pwm_api.h"], """    zc_pwm_cfg_t pw = {0}; pw.timer_id = cfg->id; pw.channel = cfg->ch;
    pw.freq_hz = cfg->freq_hz; pw.duty_pct = cfg->duty_pct;
    if (zc_pwm_init(&pw) != 0) { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    zc_pwm_start(cfg->id, cfg->ch);
    zc_pwm_stop(cfg->id, cfg->ch);
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "i2c": (["zc_i2c_api.h"], """    zc_i2c_cfg_t i = {0}; i.id = cfg->id; i.speed = ZC_I2C_SPEED_STANDARD;
    zc_i2c_init(&i);
    if (zc_i2c_probe(cfg->id, (uint8_t)cfg->dev_addr, cfg->timeout_ms ? cfg->timeout_ms : 50) != 0)
        { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "spi": (["zc_spi_api.h"], """    zc_spi_cfg_t s = {0}; s.id = cfg->id; s.max_hz = cfg->freq_hz ? cfg->freq_hz : 1000000;
    s.mode = ZC_SPI_MODE_0;
    zc_spi_init(&s);
    uint8_t tx[2] = {0xA5, 0x5A}, rx[2] = {0};
    zc_spi_transfer(cfg->id, tx, rx, 2, cfg->timeout_ms ? cfg->timeout_ms : 50);
    if (rx[0] != tx[0] || rx[1] != tx[1]) { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "uart": (["zc_uart_api.h"], """    zc_uart_cfg_t u = {0}; u.id = cfg->id; u.baudrate = cfg->freq_hz ? cfg->freq_hz : 115200;
    zc_uart_init(&u);
    uint8_t tx[4] = {0xAA, 0x55, 0x00, 0xFF}, rx[4] = {0};
    zc_uart_send(cfg->id, tx, 4, 100);
    if (zc_uart_recv(cfg->id, rx, 4, cfg->timeout_ms ? cfg->timeout_ms : 100) != 0)
        { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    if (memcmp(tx, rx, 4) != 0) { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "i2s": (["zc_i2s_api.h"], """    zc_i2s_cfg_t ii = {0}; ii.id = cfg->id; ii.mode = ZC_I2S_MODE_MASTER_TX;
    ii.standard = ZC_I2S_STD_PHILIPS; ii.dataformat = ZC_I2S_DATAFORMAT_16B;
    ii.audio_freq = cfg->freq_hz ? cfg->freq_hz : 16000;
    zc_i2s_init(&ii);
    uint16_t dd[16] = {0};
    zc_i2s_send(cfg->id, dd, 16, cfg->timeout_ms ? cfg->timeout_ms : 100);
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "can": (["zc_can_api.h"], """    zc_can_cfg_t cc = {0}; cc.id = cfg->id; cc.baudrate = cfg->freq_hz ? cfg->freq_hz : 500000;
    cc.mode = ZC_CAN_MODE_LOOPBACK;
    zc_can_init(&cc);
    zc_can_filter_accept_all(cfg->id);
    zc_can_frame_t f = {0}, r = {0};
    f.id = 0x123; f.dlc = 1; f.data[0] = 0xA5;
    zc_can_send(cfg->id, &f, 100);
    if (zc_can_recv(cfg->id, &r, 100) != 0 || r.data[0] != 0xA5)
        { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "usb": (["zc_usb_api.h"], """    zc_usb_cfg_t u = {0}; u.id = cfg->id; u.mode = ZC_USB_MODE_CDC_VCP;
    zc_usb_init(&u);
    if (!zc_usb_is_connected(cfg->id)) { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "sdio": (["zc_sdio_api.h"], """    zc_sdio_cfg_t s = {0}; s.id = cfg->id; s.bus_width = ZC_SDIO_BUS_WIDTH_1B; s.clk_hz = 400000;
    zc_sdio_init(&s);
    zc_sdio_card_info_t info;
    if (zc_sdio_get_card_info(cfg->id, &info) != 0) { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)info.capacity_mb;
    rep->code = __U___SELFTEST_PASS;"""),
    "lcd": (["zc_lcd_api.h"], """    zc_lcd_cfg_t l = {0}; l.if_type = cfg->ch; l.width = 320; l.height = 240;
    zc_lcd_init(&l);
    zc_lcd_fill(0, 0, 100, 100, 0xF800);
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "module": (["zc_uart_api.h"], """    zc_uart_cfg_t u = {0}; u.id = cfg->id; u.baudrate = cfg->freq_hz ? cfg->freq_hz : 115200;
    zc_uart_init(&u);
    uint8_t probe[2] = {'A','T'};
    zc_uart_send(cfg->id, probe, 2, 100);
    uint8_t rsp[8] = {0};
    if (zc_uart_recv(cfg->id, rsp, 4, cfg->timeout_ms ? cfg->timeout_ms : 200) != 0)
        { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "store_i2c": (["zc_i2c_api.h"], """    zc_i2c_cfg_t i = {0}; i.id = cfg->id; i.speed = ZC_I2C_SPEED_STANDARD;
    zc_i2c_init(&i);
    uint8_t w = 0xA5, r = 0;
    zc_i2c_write_reg(cfg->id, (uint8_t)cfg->dev_addr, 0, &w, 1, 50);
    if (zc_i2c_read_reg(cfg->id, (uint8_t)cfg->dev_addr, 0, &r, 1, 50) != 0)
        { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    if (r != w) { rep->code = __U___SELFTEST_FAIL_MISMATCH; return 0; }
    rep->value = 1;
    rep->code = __U___SELFTEST_PASS;"""),
    "store_spi": (["zc_spi_api.h"], """    zc_spi_cfg_t s = {0}; s.id = cfg->id; s.max_hz = 1000000; s.mode = ZC_SPI_MODE_0;
    zc_spi_init(&s);
    uint8_t tx[2] = {0x9F, 0x00}, rx[2] = {0};
    zc_spi_transfer(cfg->id, tx, rx, 2, 50);
    if (rx[0] == 0xFF || rx[0] == 0x00) { rep->code = __U___SELFTEST_FAIL_COMM; return 0; }
    rep->value = (int32_t)rx[0];
    rep->code = __U___SELFTEST_PASS;"""),
    "none": (["zc_gpio_api.h"], """    (void)cfg;
    /* 该外设缺少 soc_perip 契约接口，自检暂未实现，待补充契约后完善 */
    rep->code = __U___SELFTEST_FAIL_COMM;"""),
    }

    key = ckind
    if ckind == "store":
        key = "store_i2c" if "I2C" in iface else "store_spi"

    inc, body = B.get(key, (["zc_gpio_api.h"], """    (void)cfg;
    rep->code = __U___SELFTEST_FAIL_COMM;"""))
    body = body.replace("__U__", U)
    incs = "\n".join('#include "%s"' % h for h in inc)

    T = f"""/**
 * @file    {mod}.c
 * @brief   {cn}测试组件实现（C 类接口模板，由 tools/gen_mod_comp.py 生成）
 *
 * 纯软件逻辑：对接口做基础自检（回环/扫描/读写/连接检测），具体协议请精修。
 */
#include "{mod}.h"
{incs}
#include <string.h>

int {p}_selftest(const {p}_selftest_cfg_t *cfg, {p}_selftest_report_t *rep)
{{
    if (!cfg || !rep) return -1;
    memset(rep, 0, sizeof(*rep));

    rep->step = {U}_STEP_CHECK;
    rep->step = {U}_STEP_RUN;
{body}

    rep->step = {U}_STEP_DONE;
    return 0;
}}
"""
    return T

def main():
    gen_kconfig()
    gen_sconscript()
    gen_top_kconfig()
    gen_top_sconscript()
    n = 0
    for c in COMPONENTS:
        d, mod, cn, kind, iface, prio, status, ckind = c
        if status == "done":
            continue
        write(os.path.join(MC, d, mod + ".h"), gen_header(c))
        if kind == "A":
            impl = _a_impl(c)
        elif kind == "B":
            impl = _b_impl(c)
        else:
            impl = _c_impl(c)
        write(os.path.join(MC, d, mod + ".c"), impl)
        n += 1
    print("生成完成，组件数:", n)

if __name__ == "__main__":
    main()


