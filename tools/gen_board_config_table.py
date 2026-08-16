#!/usr/bin/env python3
"""
gen_board_config_table.py
从 board_config.h 自动生成 Markdown 格式的外设配置存档表。

用法：
    python tools/gen_board_config_table.py user/board/stm32f429_customer_a/board_config.h

输出：
    同目录下生成 board_config.md
"""

import re
import sys
import os
from datetime import datetime


def parse_board_config(h_file: str) -> dict:
    """解析 board_config.h，提取所有 #define 宏及其注释。"""
    defines = {}
    with open(h_file, encoding='utf-8') as f:
        for line in f:
            line = line.rstrip()
            m = re.match(r'\s*#define\s+(\w+)\s+(.*)', line)
            if not m:
                continue
            name  = m.group(1)
            value = m.group(2).strip()
            # 提取行末注释
            comment = ''
            cm = re.search(r'/\*\s*(.*?)\s*\*/', value)
            if cm:
                comment = cm.group(1)
                value   = value[:value.index('/*')].strip()
            defines[name] = {'value': value, 'comment': comment}
    return defines


def pin_to_str(pin_macro: str, d: dict) -> str:
    """ZC_PEx → 'PE9' 格式的字符串。"""
    if pin_macro not in d:
        return pin_macro
    val = d[pin_macro]['value']
    # ZC_PXN 格式
    m = re.match(r'ZC_P([A-K])(\d+)', pin_macro)
    if m:
        return f'P{m.group(1)}{m.group(2)}'
    return val


def get(d: dict, key: str, fallback: str = '—') -> str:
    if key not in d:
        return fallback
    entry = d[key]
    val   = entry['value']
    note  = entry['comment']
    return f"`{val}`" + (f" *{note}*" if note else '')


def generate_markdown(h_file: str) -> str:
    d = parse_board_config(h_file)

    def ppin(key):
        if key not in d:
            return '—'
        val     = d[key]['value']
        comment = d[key]['comment']
        m = re.match(r'ZC_P([A-K])(\d+)', val)
        pin_str = f'P{m.group(1)}{m.group(2)}' if m else val
        return f'`{pin_str}`' + (f' *{comment}*' if comment else '')

    def val(key, fallback='—'):
        if key not in d:
            return fallback
        v = d[key]['value']
        c = d[key]['comment']
        return f'`{v}`' + (f' {c}' if c else '')

    lines = []
    lines += [
        f"# 外设配置表",
        f"",
        f"> **自动生成** — 源文件：`{os.path.basename(h_file)}`  ",
        f"> 生成时间：{datetime.now().strftime('%Y-%m-%d %H:%M')}  ",
        f"> **请勿手动修改**，修改引脚配置后重新运行 `tools/gen_board_config_table.py`",
        f"",
        f"---",
        f"",
    ]

    # ── 1. 电机 ─────────────────────────────────────────────────
    lines += [
        f"## 1. 电机控制（FOC + SVPWM）",
        f"",
        f"### 1.1 PWM 输出（定时器）",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| 定时器 | TIM{d.get('BOARD_MOTOR_TIM', {}).get('value', '?')} |",
        f"| 载波频率 | {d.get('BOARD_MOTOR_PWM_FREQ_HZ', {}).get('value', '?')} Hz |",
        f"| 死区时间 | {d.get('BOARD_MOTOR_DEADTIME_NS', {}).get('value', '?')} ns |",
        f"",
        f"| 信号 | 引脚 | 说明 |",
        f"|------|------|------|",
        f"| UH（上桥）| {ppin('BOARD_MOTOR_UH_PIN')} | TIM1_CH1 正相 |",
        f"| UL（下桥）| {ppin('BOARD_MOTOR_UL_PIN')} | TIM1_CH1N 互补 |",
        f"| VH（上桥）| {ppin('BOARD_MOTOR_VH_PIN')} | TIM1_CH2 正相 |",
        f"| VL（下桥）| {ppin('BOARD_MOTOR_VL_PIN')} | TIM1_CH2N 互补 |",
        f"| WH（上桥）| {ppin('BOARD_MOTOR_WH_PIN')} | TIM1_CH3 正相 |",
        f"| WL（下桥）| {ppin('BOARD_MOTOR_WL_PIN')} | TIM1_CH3N 互补 |",
        f"",
        f"### 1.2 电流采样（ADC）",
        f"",
        f"| 信号 | 引脚 | ADC 通道 | 说明 |",
        f"|------|------|---------|------|",
        f"| Ia | {ppin('BOARD_MOTOR_IA_PIN')} | CH{d.get('BOARD_MOTOR_IA_CHANNEL', {}).get('value', '?')} | A 相电流 |",
        f"| Ib | {ppin('BOARD_MOTOR_IB_PIN')} | CH{d.get('BOARD_MOTOR_IB_CHANNEL', {}).get('value', '?')} | B 相电流 |",
        f"| Ic | {ppin('BOARD_MOTOR_IC_PIN')} | CH{d.get('BOARD_MOTOR_IC_CHANNEL', {}).get('value', '?')} | C 相电流（备用）|",
        f"| VBUS | {ppin('BOARD_MOTOR_VBUS_PIN')} | CH{d.get('BOARD_MOTOR_VBUS_CHANNEL', {}).get('value', '?')} | 母线电压 |",
        f"",
        f"### 1.3 转速反馈（编码器）",
        f"",
        f"| 信号 | 引脚 | 说明 |",
        f"|------|------|------|",
        f"| ENC_A | {ppin('BOARD_MOTOR_ENC_A_PIN')} | TIM{d.get('BOARD_MOTOR_ENC_TIM', {}).get('value', '?')}_CH1 |",
        f"| ENC_B | {ppin('BOARD_MOTOR_ENC_B_PIN')} | TIM{d.get('BOARD_MOTOR_ENC_TIM', {}).get('value', '?')}_CH2 |",
        f"",
        f"### 1.4 控制信号",
        f"",
        f"| 信号 | 引脚 | 说明 |",
        f"|------|------|------|",
        f"| 驱动器使能 | {ppin('BOARD_MOTOR_EN_PIN')} | 高电平有效 |",
        f"| 故障输入 | {ppin('BOARD_MOTOR_FAULT_PIN')} | 低电平触发外部中断 |",
        f"",
        f"---",
        f"",
    ]

    # ── 2. 显示屏 ─────────────────────────────────────────────────
    lines += [
        f"## 2. 显示屏（RGB888 LTDC）",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| 分辨率 | {d.get('BOARD_LCD_WIDTH', {}).get('value', '?')} × {d.get('BOARD_LCD_HEIGHT', {}).get('value', '?')} |",
        f"| 像素时钟 | {d.get('BOARD_LCD_CLK_HZ', {}).get('value', '?')} Hz |",
        f"| 像素格式 | RGB888 |",
        f"",
        f"| 信号 | 引脚 |  信号 | 引脚 |",
        f"|------|------|-------|------|",
        f"| HSYNC | {ppin('BOARD_LCD_HSYNC_PIN')} | VSYNC | {ppin('BOARD_LCD_VSYNC_PIN')} |",
        f"| DE    | {ppin('BOARD_LCD_DE_PIN')}    | CLK   | {ppin('BOARD_LCD_CLK_PIN')}   |",
        f"| R2 | {ppin('BOARD_LCD_R2_PIN')} | R3 | {ppin('BOARD_LCD_R3_PIN')} |",
        f"| R4 | {ppin('BOARD_LCD_R4_PIN')} | R5 | {ppin('BOARD_LCD_R5_PIN')} |",
        f"| R6 | {ppin('BOARD_LCD_R6_PIN')} | R7 | {ppin('BOARD_LCD_R7_PIN')} |",
        f"| G2 | {ppin('BOARD_LCD_G2_PIN')} | G3 | {ppin('BOARD_LCD_G3_PIN')} |",
        f"| G4 | {ppin('BOARD_LCD_G4_PIN')} | G5 | {ppin('BOARD_LCD_G5_PIN')} |",
        f"| G6 | {ppin('BOARD_LCD_G6_PIN')} | G7 | {ppin('BOARD_LCD_G7_PIN')} |",
        f"| B2 | {ppin('BOARD_LCD_B2_PIN')} | B3 | {ppin('BOARD_LCD_B3_PIN')} |",
        f"| B4 | {ppin('BOARD_LCD_B4_PIN')} | B5 | {ppin('BOARD_LCD_B5_PIN')} |",
        f"| B6 | {ppin('BOARD_LCD_B6_PIN')} | B7 | {ppin('BOARD_LCD_B7_PIN')} |",
        f"| 背光 | {ppin('BOARD_LCD_BL_PIN')} | — | — |",
        f"",
        f"---",
        f"",
    ]

    # ── 3. SPI Flash ──────────────────────────────────────────────
    lines += [
        f"## 3. 外部 SPI Flash",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| SPI 实例 | SPI{d.get('BOARD_FLASH_SPI_ID', {}).get('value', '?')} |",
        f"| 最高频率 | {d.get('BOARD_FLASH_SPI_MAX_HZ', {}).get('value', '?')} Hz |",
        f"",
        f"| 信号 | 引脚 |",
        f"|------|------|",
        f"| SCK  | {ppin('BOARD_FLASH_SCK_PIN')}  |",
        f"| MISO | {ppin('BOARD_FLASH_MISO_PIN')} |",
        f"| MOSI | {ppin('BOARD_FLASH_MOSI_PIN')} |",
        f"| CS   | {ppin('BOARD_FLASH_CS_PIN')}   |",
        f"",
        f"---",
        f"",
    ]

    # ── 4. RGB LED ─────────────────────────────────────────────────
    lines += [
        f"## 4. RGB 三色 LED（PWM）",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| 定时器 | TIM{d.get('BOARD_LED_TIM', {}).get('value', '?')} |",
        f"| PWM 频率 | {d.get('BOARD_LED_PWM_FREQ_HZ', {}).get('value', '?')} Hz |",
        f"| 极性 | {'共阳（高电平亮）' if d.get('BOARD_LED_ACTIVE_HIGH', {}).get('value') == '0' else '共阴（低电平亮）'} |",
        f"",
        f"| 颜色 | 引脚 | 通道 |",
        f"|------|------|------|",
        f"| 红（R）| {ppin('BOARD_LED_R_PIN')} | CH{d.get('BOARD_LED_R_CHANNEL', {}).get('value', '?')} |",
        f"| 绿（G）| {ppin('BOARD_LED_G_PIN')} | CH{d.get('BOARD_LED_G_CHANNEL', {}).get('value', '?')} |",
        f"| 蓝（B）| {ppin('BOARD_LED_B_PIN')} | CH{d.get('BOARD_LED_B_CHANNEL', {}).get('value', '?')} |",
        f"",
        f"---",
        f"",
    ]

    # ── 5. USB ─────────────────────────────────────────────────────
    lines += [
        f"## 5. USB",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| 实例 | USB_OTG_FS |",
        f"| 模式 | Device（CDC VCP）|",
        f"",
        f"| 信号 | 引脚 |",
        f"|------|------|",
        f"| DM   | {ppin('BOARD_USB_DM_PIN')} |",
        f"| DP   | {ppin('BOARD_USB_DP_PIN')} |",
        f"| VBUS | {ppin('BOARD_USB_VBUS_PIN')} |",
        f"",
        f"---",
        f"",
    ]

    # ── 6. 光照传感器 ────────────────────────────────────────────────
    lines += [
        f"## 6. 光照度传感器（I2C）",
        f"",
        f"| 参数 | 值 |",
        f"|------|----|",
        f"| I2C 实例 | I2C{d.get('BOARD_LIGHT_I2C_ID', {}).get('value', '?')} |",
        f"| 速率 | 400kHz Fast Mode |",
        f"| 设备地址 | {d.get('BOARD_LIGHT_I2C_ADDR', {}).get('value', '?')} |",
        f"",
        f"| 信号 | 引脚 |",
        f"|------|------|",
        f"| SCL | {ppin('BOARD_LIGHT_SCL_PIN')} |",
        f"| SDA | {ppin('BOARD_LIGHT_SDA_PIN')} |",
        f"",
    ]

    return '\n'.join(lines)


def main():
    if len(sys.argv) < 2:
        print(f"用法: {sys.argv[0]} <board_config.h 路径>")
        sys.exit(1)

    h_file  = sys.argv[1]
    md_file = os.path.join(os.path.dirname(h_file), 'board_config.md')

    md_content = generate_markdown(h_file)
    with open(md_file, 'w', encoding='utf-8') as f:
        f.write(md_content)

    print(f"已生成: {md_file}")


if __name__ == '__main__':
    main()
