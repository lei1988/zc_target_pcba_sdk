#!/bin/bash
# HAL 子仓库初始化脚本
# 用法：
#   ./hal_setup.sh               — 初始化所有 submodule（首次使用）
#   ./hal_setup.sh f4            — 只初始化 STM32F4 系列
#   ./hal_setup.sh f1            — 只初始化 STM32F1 系列
#   ./hal_setup.sh f7            — 只初始化 STM32F7 系列
#   ./hal_setup.sh h7            — 只初始化 STM32H7 系列
#   ./hal_setup.sh core          — 只初始化 CMSIS Core
#
# 如需将 URL 指向你自己的本地镜像仓库，先执行：
#   git config submodule.<path>.url <your-local-url>
# 例如：
#   git config submodule.soc_chip/arm/st/stm32f4xx/hal.url \
#       git@your-server:mirrors/stm32f4xx-hal-driver.git

set -e
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

DEPTH="--depth=1"

init_submodule() {
    local path="$1"
    echo ">>> 初始化 $path ..."
    git submodule update --init $DEPTH "$path"
    echo "    完成"
}

case "${1:-all}" in
    core)
        init_submodule "soc_chip/arm/cmsis_core"
        ;;
    f1)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f1xx/hal"
        init_submodule "soc_chip/arm/st/stm32f1xx/cmsis"
        ;;
    f2)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f2xx/hal"
        init_submodule "soc_chip/arm/st/stm32f2xx/cmsis"
        ;;
    f3)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f3xx/hal"
        init_submodule "soc_chip/arm/st/stm32f3xx/cmsis"
        ;;
    f4)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f4xx/hal"
        init_submodule "soc_chip/arm/st/stm32f4xx/cmsis"
        ;;
    f7)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f7xx/hal"
        init_submodule "soc_chip/arm/st/stm32f7xx/cmsis"
        ;;
    h7)
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32hxxx/hal"
        init_submodule "soc_chip/arm/st/stm32hxxx/cmsis"
        ;;
    all)
        echo "=== 初始化所有 ST HAL 子仓库 ==="
        init_submodule "soc_chip/arm/cmsis_core"
        init_submodule "soc_chip/arm/st/stm32f1xx/hal"
        init_submodule "soc_chip/arm/st/stm32f1xx/cmsis"
        init_submodule "soc_chip/arm/st/stm32f2xx/hal"
        init_submodule "soc_chip/arm/st/stm32f2xx/cmsis"
        init_submodule "soc_chip/arm/st/stm32f3xx/hal"
        init_submodule "soc_chip/arm/st/stm32f3xx/cmsis"
        init_submodule "soc_chip/arm/st/stm32f4xx/hal"
        init_submodule "soc_chip/arm/st/stm32f4xx/cmsis"
        init_submodule "soc_chip/arm/st/stm32f7xx/hal"
        init_submodule "soc_chip/arm/st/stm32f7xx/cmsis"
        init_submodule "soc_chip/arm/st/stm32hxxx/hal"
        init_submodule "soc_chip/arm/st/stm32hxxx/cmsis"
        echo "=== 全部完成 ==="
        ;;
    *)
        echo "未知参数: $1"
        echo "用法: $0 [all|core|f1|f2|f3|f4|f7|h7]"
        exit 1
        ;;
esac
