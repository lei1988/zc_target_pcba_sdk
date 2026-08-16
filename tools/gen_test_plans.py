#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 mod_comp 各子目录的测试计划.md
结构对齐 mod_comp/audio/测试计划.md，重点说明每个文件负责测试什么。
数据源：tools/gen_mod_comp.py 的 COMPONENTS / CLASSES 元数据（与代码一一对应）。
audio 目录已有手写详细版，跳过不覆盖。
"""
import os, sys
# 禁止生成 __pycache__/*.pyc 字节码缓存（必须在 import 项目模块之前设置）
sys.dont_write_bytecode = True
from datetime import date

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_mod_comp import COMPONENTS, CLASSES, MC, by_dir

TODAY = date.today().isoformat()

# (kind, ckind) -> (接入方式, 测试内容, 判定说明, 契约依赖)
_DESC = {
    ("A", "I2C"): ("I2C 总线", "初始化 I2C，读寄存器(2字节)作为测量值，采样 sample_count 次取均值",
                   "PASS(区间内)/NO_SIGNAL(过低)/OVERLOAD(过高)/COMM(总线失败)/NOT_INIT", "zc_i2c_api.h"),
    ("A", "ADC"): ("ADC 模拟采样", "初始化 ADC，sample_mv 采样，采样 sample_count 次取均值",
                   "PASS/NO_SIGNAL/OVERLOAD/COMM/NOT_INIT", "zc_adc_api.h"),
    ("A", "GPIO"): ("GPIO 电平", "初始化 GPIO 输入，读电平作为测量值，采样多次取均值",
                   "PASS/NO_SIGNAL/OVERLOAD/NOT_INIT", "zc_gpio_api.h"),
    ("A", "UART"): ("UART 串口", "初始化 UART，收 2 字节合成测量值，采样多次取均值",
                   "PASS/NO_SIGNAL/OVERLOAD/COMM/NOT_INIT", "zc_uart_api.h"),
    ("A", "SPI"): ("SPI 总线", "初始化 SPI，transfer 读 2 字节合成测量值，采样多次取均值",
                   "PASS/NO_SIGNAL/OVERLOAD/COMM/NOT_INIT", "zc_spi_api.h"),
    ("B", ""): ("PWM 驱动 + 可选 ADC 电流采样", "PWM 驱动输出 drive_ms，可选 ADC 回采驱动电流",
                "PASS/OPEN(开路)/SHORT(短路)/NOT_INIT", "zc_pwm_api.h/zc_gpio_api.h/zc_adc_api.h"),
    ("C", "gpio"): ("GPIO 数字IO", "GPIO 写 0/1 后读回，验证电平一致(回环)",
                    "PASS/MISMATCH(不一致)/NOT_INIT", "zc_gpio_api.h"),
    ("C", "adc"): ("ADC 模拟采集", "初始化 ADC 采样一次，返回原始值",
                   "PASS/COMM(采样失败)/NOT_INIT", "zc_adc_api.h"),
    ("C", "dac"): ("DAC 模拟输出", "初始化 DAC 输出中点电压",
                   "PASS/NOT_INIT", "zc_dac_api.h"),
    ("C", "pwm"): ("PWM 脉宽调制", "初始化 PWM，启动后停止，验证通道可用",
                   "PASS/COMM(初始化失败)/NOT_INIT", "zc_pwm_api.h"),
    ("C", "i2c"): ("I2C 两线总线", "初始化 I2C 后探测器件地址",
                   "PASS/COMM(无响应)/NOT_INIT", "zc_i2c_api.h"),
    ("C", "spi"): ("SPI 四线总线", "初始化 SPI 回环收发 0xA5/0x5A 校验一致性",
                   "PASS/MISMATCH(不一致)/NOT_INIT", "zc_spi_api.h"),
    ("C", "uart"): ("UART 串口", "初始化 UART 自发自收 4 字节回环校验",
                    "PASS/COMM(无响应)/MISMATCH(不一致)/NOT_INIT", "zc_uart_api.h"),
    ("C", "i2s"): ("I2S 音频总线", "初始化 I2S 主机发送测试数据",
                   "PASS/NOT_INIT", "zc_i2s_api.h"),
    ("C", "can"): ("CAN 总线", "初始化 CAN 回环模式，自发自收一帧校验",
                   "PASS/MISMATCH(不一致)/NOT_INIT", "zc_can_api.h"),
    ("C", "usb"): ("USB", "初始化 USB CDC 后检测连接状态",
                   "PASS/COMM(未连接)/NOT_INIT", "zc_usb_api.h"),
    ("C", "sdio"): ("SDIO/SD 总线", "初始化 SDIO 读取卡信息，返回容量",
                    "PASS/COMM(读卡失败)/NOT_INIT", "zc_sdio_api.h"),
    ("C", "lcd"): ("LCD 显示控制器", "初始化 LCD 填充测试色块",
                   "PASS/NOT_INIT", "zc_lcd_api.h"),
    ("C", "module"): ("UART 通信模块", "初始化 UART 发 AT 探测，等待模块响应",
                      "PASS/COMM(无响应)/NOT_INIT", "zc_uart_api.h"),
    ("C", "store"): ("存储(写读校验)", "初始化总线，写 0xA5 后读回校验(或读器件ID)",
                     "PASS/COMM/MISMATCH(读写不一致)/NOT_INIT", "zc_i2c_api.h 或 zc_spi_api.h"),
    ("C", "none"): ("(缺契约，待补充)", "缺少 soc_perip 契约接口，selftest 暂返回 FAIL_COMM",
                    "COMM(暂未实现)", "—"),
    ("C", "eth"): ("(缺契约，待补充)", "缺少 zc_eth_api.h 契约，selftest 暂返回 FAIL_COMM",
                   "COMM(暂未实现)", "—"),
}

def describe(c):
    d, mod, cn, kind, iface, prio, status, ckind = c
    if kind == "A":
        key = ("A", iface)
    elif kind == "B":
        key = ("B", "")
    else:
        key = ("C", "store" if ckind == "store" else ckind)
    return _DESC.get(key, ("—", "—", "—", "—"))

def gen_plan(d):
    comps = by_dir(d)
    cn = [x[1] for x in CLASSES if x[0] == d][0]
    total = len(comps)
    lines = [f"# mod_comp/{d} {cn}类外设测试计划", "",
             f"> **文档版本**：v1.0　**日期**：{TODAY}　**状态**：实施计划（由 tools/gen_test_plans.py 生成）",
             f"> **上位文档**：`doc/mod_comp模块设计规划.md`、`doc/热销消费电子外设清单.xlsx`、`tools/gen_mod_comp.py`", "",
             "## 0. 结论速览", "",
             f"本目录共 **{total} 个测试组件**，负责 **{cn}类** 外设自检。每个组件一个 `zc_*_comp.c/.h`，对外提供统一的测试工作流，`user/board` 一次调用即可得到「良/不良 + 哪一步 + 良品数据」。", ""]
    if total == 0:
        lines += ["## 1. 目录职责", "", "本目录为预留空目录（杂项），暂无组件。", "",
                  "## 2. 组件清单", "", "（无）", ""]
        return "\n".join(lines)

    lines += ["## 1. 目录职责", "",
              f"本目录负责 **{cn}类** 外设的测试逻辑。每个组件是纯软件逻辑，只通过 `zc_*_api.h` 契约访问硬件，不依赖具体芯片；引脚/参数/阈值由 `board_config.h` 注入，组件内不写死阈值。", "",
              "## 2. 组件清单（每个文件负责测试什么）", "",
              "| 文件 | 外设 | 接入方式 | 模板 | 测试内容 | 判定 | 契约依赖 |",
              "|---|---|---|---|---|---|---|"]
    for c in comps:
        d_, mod, ccn, kind, iface, prio, status, ckind = c
        jiekou, content, judge, dep = describe(c)
        tpl = {"A": "A 传感器", "B": "B 执行器", "C": "C 接口"}[kind]
        mark = "✅已实现" if status == "done" else ("🆕" + prio if status == "new" else "📄")
        lines.append(f"| `{mod}.c/.h` | {ccn} | {jiekou} | {tpl} | {content} | {judge} | {dep} |")
    lines += ["",
              "## 3. 测试总体策略", "",
              "- **A 类传感器**：`init` + `read` + `self_test`，采样多次取均值后与 `min_value/max_value` 比较判定。",
              "- **B 类执行器**：`init` + `enable/disable` + `self_test`，PWM 驱动 + 可选 ADC 回采电流判开路/短路，末尾安全关断。",
              "- **C 类接口**：`<dev>_selftest(cfg, rep)` 唯一入口，按接口类型做回环/扫描/读写/连接检测。",
              "- **统一返回**：`report.code`=良/不良+类型，`report.step`=哪一步，`report.value/drive_ma`=良品数据。",
              "- **配置驱动**：所有引脚/阈值来自 `board_config.h`，组件内零硬编码。", "",
              "## 4. 依据来源", "",
              "- 外设清单：《热销消费电子外设清单.xlsx》「外设类型清单」「热销产品外设明细」。",
              "- 契约接口：`soc_chip/soc_perip/include/zc_*_api.h`。",
              "- 代码模板：`tools/gen_mod_comp.py`（A/B/C 三类模板，与各 `zc_*_comp.c` 一一对应）。", "",
              "## 5. 交付检查清单（每个组件）", "",
              "1. `zc_<name>_comp.h`：配置结构 + 结果码 + 步骤枚举 + 报告结构 + 接口声明；",
              "2. `zc_<name>_comp.c`：纯软件逻辑，经契约访问硬件，无芯片头文件、无硬编码阈值；",
              "3. Kconfig 项 `ZC_<NAME>_COMP_EN` + SConscript 收录；",
              "4. `board_config.h` 宏段 + `board_app.c` 接线；",
              "5. `self_test` 返回 0/-1 只表流程成败，通过与否看 `report.code`。", ""]
    return "\n".join(lines)

def main():
    for d, cn, cm in CLASSES:
        if d == "audio":
            continue  # 已有手写详细版
        path = os.path.join(MC, d, "测试计划.md")
        with open(path, "w", encoding="utf-8") as f:
            f.write(gen_plan(d))
        print("生成:", path)

if __name__ == "__main__":
    main()

