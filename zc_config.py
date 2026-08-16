import os
import sys
import re

from SCons.Script import *

# 字典，用于存储 zc_config.h 宏定义
ConfigOptions = {}

BUILD_SCRIPT_ROOT = 'build_script'
ZCC_ROOT = os.getcwd()

# 编译生成目标文件
TARGET_NAME = ''        # 编译目标文件名称（可执行）
LIBRARY_NAME = ''       # 编译库文件名称（如 xxx.a/yyy.so）
LIBRARY_TYPE = ''       # 编译库文件类型，如静态库（static）或动态库（shared）

# 芯片架构，如 arm、riscv 等
ARCH = ''

# 处理器架构，如 cortex-m4、rv32imac 等 
CPU  = ''

# 交叉编译工具链
CROSS_TOOL = 'gcc'

EXEC_PATH = ''     # 交叉编译工具可执行文件路径  
PLATFORM = ''      # 集成开发环境，如 iar、keil、makefile
PREFIX = ''        # 交叉编译工具前缀
CC = ''
AS = ''
AR = ''
RANLIB = ''
CXX = ''
LINK = ''
TARGET_EXT = ''
SIZE = ''
OBJDUMP = ''
OBJCPY = ''
DEVICE = ''

# 编译标志位
CFLAGS = ''
CXXFLAGS = ''
AFLAGS = ''
LFLAGS = ''

CPATH = ''
LPATH = ''

LINK_SCRIPT = ''

POST_ACTION = ''

BUILD = 'debug'

CPU_ARCHS = {
    'ARCH_CORTEX_M0': ['cortex-m0', 'arm'],
    'ARCH_CORTEX_M3': ['cortex-m3', 'arm'],
    'ARCH_CORTEX_M4': ['cortex-m4', 'arm'],
    'ARCH_CORTEX_M7': ['cortex-m7', 'arm'],
    'ARCH_CORTEX_M23': ['cortex-m23', 'arm'],
    'ARCH_CORTEX_M33': ['cortex-m33', 'arm'],
    'ARCH_CORTEX_A7': ['cortex-a7', 'arm'],
    'ARCH_CORTEX_A9': ['cortex-a9', 'arm'],
    'ARCH_CORTEX_A53': ['cortex-a53', 'arm64'],
    'ARCH_CORTEX_A72': ['cortex-a72', 'arm64'],
    'ARCH_RISCV32': ['rv32imac', 'riscv32'],
    'ARCH_RISCV64': ['rv64imac', 'riscv64'],
    'ARCH_PIC32MX': ['pic32mx', 'pic'],
    'ARCH_PIC32MK': ['pic32mk', 'pic']
}

# 兜底映射表：芯片家族选择符号（menuconfig SOC_* / config SOC_*）-> (CPU, ARCH)
#
# 背景：_get_cpu_arch() 原本设计为依赖 ARCH_CORTEX_M4 等符号识别 CPU 架构，
# 但仓库内目前没有任何芯片家族 Kconfig 对这些符号做 select（历史遗留问题，
# 不是本表引入的）。结果是 CPU/ARCH 始终为空字符串，-mcpu 等参数从未真正
# 传给编译器。修复方式选择了“只改 zc_config.py，不动 Kconfig 文件”这条路径：
# 本表按各芯片家族 Kconfig 中标注的核心（部分文件里以 "(Cortex-M4)" 等注释
# 形式写明）逐一核对后维护，作为 _get_cpu_arch() 在原机制未命中时的兜底查表。
# 若后续任何芯片 Kconfig 补上了 select ARCH_CORTEX_*，原机制仍优先生效。
#
# 未覆盖的家族（保持原有“CPU/ARCH 为空”的行为，不在此表中新增猜测值）：
#   - ST STM8 系列（8 位内核，不是 ARM，走向完全不同的工具链，不适用本表）
#   - 目前仓库中确认没有现成驱动/CMSIS 落地的占位厂商目录
SOC_FAMILY_CPU_ARCH = {
    # ST STM32（ARM Cortex-M）
    'SOC_STM32F1XX':  ['cortex-m3', 'arm'],
    'SOC_STM32F2XX':  ['cortex-m3', 'arm'],
    'SOC_STM32F3XX':  ['cortex-m4', 'arm'],
    'SOC_STM32F4XX':  ['cortex-m4', 'arm'],
    'SOC_STM32F7XX':  ['cortex-m7', 'arm'],
    'SOC_STM32HXXX':  ['cortex-m7', 'arm'],
    # GigaDevice GD32
    'SOC_GD32C10X':   ['cortex-m4', 'arm'],
    'SOC_GD32E10X':   ['cortex-m4', 'arm'],
    'SOC_GD32E23X':   ['cortex-m23', 'arm'],
    'SOC_GD32E50X':   ['cortex-m4', 'arm'],
    'SOC_GD32F10X':   ['cortex-m3', 'arm'],
    'SOC_GD32F1X0':   ['cortex-m3', 'arm'],
    'SOC_GD32F20X':   ['cortex-m3', 'arm'],
    'SOC_GD32F30X':   ['cortex-m4', 'arm'],
    'SOC_GD32F3XX':   ['cortex-m4', 'arm'],
    'SOC_GD32F403':   ['cortex-m4', 'arm'],
    'SOC_GD32F4XX':   ['cortex-m4', 'arm'],
    'SOC_GD32L23X':   ['cortex-m23', 'arm'],
    'SOC_GD32VF10X':  ['rv32imac', 'riscv32'],   # RISC-V，见下方 RISC-V 说明
    'SOC_GD32W51X':   ['cortex-m33', 'arm'],
    # NXP
    'SOC_LPC55XX':    ['cortex-m33', 'arm'],
    'SOC_LPC546XX':   ['cortex-m4', 'arm'],
    'SOC_LPC800':     ['cortex-m0plus', 'arm'],
    'SOC_LPC5411X':   ['cortex-m4', 'arm'],
    'SOC_LPC540XX':   ['cortex-m4', 'arm'],
    'SOC_LPC51UXX':   ['cortex-m0plus', 'arm'],
    'SOC_KINETIS_K':  ['cortex-m4', 'arm'],
    'SOC_KINETIS_E':  ['cortex-m0plus', 'arm'],
    'SOC_IMXRT10XX':  ['cortex-m7', 'arm'],
    'SOC_IMXRT11XX':  ['cortex-m7', 'arm'],
    'SOC_MCXA':       ['cortex-m33', 'arm'],
    # Nordic
    'SOC_NRF52XX':    ['cortex-m4', 'arm'],
    # Microchip
    # Infineon
    'SOC_PSoC4':      ['cortex-m0plus', 'arm'],
    # Renesas
    # Nuvoton
    'SOC_M460':       ['cortex-m4', 'arm'],
    # TI
    'SOC_TM4C12X':    ['cortex-m4', 'arm'],
    # Espressif（Xtensa LX6/LX7，非 ARM）
    'SOC_ESP32':      ['esp32', 'xtensa'],
    'SOC_ESP32S2':    ['esp32s2', 'xtensa'],
    'SOC_ESP32S3':    ['esp32s3', 'xtensa'],
}

def to_single_quotes(value):
    if not isinstance(value, str):
        return value
    
    if value == '' or value == "":
        return ''

    return value.replace('"','')


# 获取配置选项的值
def _get_ops_depend(depend):
    building = True
    if type(depend) == type('str'):
        if not depend in ConfigOptions or ConfigOptions[depend] == 0:
            building = False
        elif ConfigOptions[depend] != '':
            # # 去掉字符串的双引号，否则无法与其他字符串拼接
            return to_single_quotes(ConfigOptions[depend])

        return building

    # for list type depend
    for item in depend:
        if item != '':
            if not item in ConfigOptions or ConfigOptions[item] == 0:
                building = False

    return building

# 获取 CPU 架构和芯片架构
def _get_cpu_arch():
    global ARCH
    global CPU

    for key in CPU_ARCHS:
        if _get_ops_depend(key):
            CPU = CPU_ARCHS[key][0]
            ARCH = CPU_ARCHS[key][1]
            return

    # 兜底：原有 ARCH_CORTEX_* 等符号未命中任何值（仓库内没有芯片家族对这些
    # 符号做 select），改用芯片家族选择符号（SOC_STM32F4XX 等）反查 CPU/ARCH
    for key in SOC_FAMILY_CPU_ARCH:
        if _get_ops_depend(key):
            CPU = SOC_FAMILY_CPU_ARCH[key][0]
            ARCH = SOC_FAMILY_CPU_ARCH[key][1]
            return


def loader_config():
    global ConfigOptions
    global CC,AS,AR,RANLIB,CXX,LINK,TARGET_EXT,SIZE,OBJDUMP,OBJCPY
    global DEVICE,AFLAGS,CFLAGS,LFLAGS,CPATH,LPATH,CXXFLAGS,POST_ACTION
    global LIBRARY_NAME,LIBRARY_TYPE,PREFIX,EXEC_PATH,PLATFORM,TARGET_NAME,LINK_SCRIPT,BUILD

    print('loading zc_config...')

    # 删除旧的 zc_config.h 文件，避免编译时使用了过期的配置选项
    if os.path.exists('zc_config.h'):
        os.remove('zc_config.h')

    if not os.path.exists('zc_config.h'):
        # 将 .config 文件装成 zc_config.h 文件
        print('Generates "zc_config.h" files ... ')
        import build_script.env_utility
        build_script.env_utility.mk_rtconfig('.config')
    
    # 将 zc_config.h 文件中的宏定义加载到 ConfigOptions 字典中
    PatchedPreProcessor = SCons.cpp.PreProcessor
    pre_processor = PatchedPreProcessor()
    f = open('zc_config.h', 'r')
    contents = f.read()
    f.close()
    pre_processor.process_contents(contents)
    ConfigOptions = pre_processor.cpp_namespace

    # 获取 CPU 架构和芯片架构
    _get_cpu_arch()

    # 配置交叉编译工具链：根据判断 集成开发环境 宏定义来选择不同的交叉编译工具链
    if _get_ops_depend('TOOLCHAIN_KEIL'):
        EXEC_PATH = _get_ops_depend('TOOLCHAIN_KEIL_PATH')
        PLATFORM = 'armcc'
    elif _get_ops_depend('TOOLCHAIN_IAR'):
        EXEC_PATH = _get_ops_depend('TOOLCHAIN_IAR_PATH')
        PLATFORM = 'iccarm'
    elif _get_ops_depend('TOOLCHAIN_GCC'):
        EXEC_PATH = _get_ops_depend('TOOLCHAIN_GCC_PATH')
        PLATFORM = 'gcc'
        PREFIX = _get_ops_depend('TOOLCHAIN_GCC_TOOLS')
    else:
        print('Error: no toolchain selected, please run "scons --menuconfig" to select one in "Develop tools select".')
        sys.exit(-1)

    # 获取编译可执行文件的名称
    if _get_ops_depend('TARGET_EXEC_FILE'):
        TARGET_NAME = _get_ops_depend('TARGET_EXEC_FILE_NAME')
        LINK_SCRIPT = _get_ops_depend('TARGET_LINK_SCRIPT_PATH')
    else:
        TARGET_NAME = 'my_target_pcba'
        LINK_SCRIPT = 'my_target_pcba.'

    # 获取编译库文件名称
    if _get_ops_depend('LIBRARY_FILE'):
        LIBRARY_NAME = _get_ops_depend('LIBRARY_NAME')
        LIBRARY_TYPE = _get_ops_depend('LIBRARY_TYPE')
    else:
        LIBRARY_NAME = 'my_target_pcba'
        LIBRARY_TYPE = 'static'

    print(f'PLATFORM : {PLATFORM}')

    if PLATFORM == 'gcc':
        # toolchains
        # PREFIX = 'arm-none-eabi-'
        CC = PREFIX + 'gcc'
        AS = PREFIX + 'gcc'
        AR = PREFIX + 'ar'
        # RANLIB：此前 SConstruct 的 Environment() 从未传入这个变量，SCons
        # 因此从系统 PATH 里找到本机原生 ranlib（在 macOS 上是只认 Mach-O
        # 格式的 BSD 版本）去处理交叉编译产出的 ELF 目标文件，产生的静态库
        # 归档文件里只有一个空的 SYMDEF 成员，13 个真实 .o 全部没有被打入
        # 库中——"ranlib: warning: archive member '/' not a mach-o file"
        # 就是这个问题的直接体现。这里补上交叉工具链自己的 ranlib。
        RANLIB = PREFIX + 'ranlib'
        CXX = PREFIX + 'g++'
        LINK = PREFIX + 'gcc'
        TARGET_EXT = 'elf'
        SIZE = PREFIX + 'size'
        OBJDUMP = PREFIX + 'objdump'
        OBJCPY = PREFIX + 'objcopy'

        # 根据 _get_cpu_arch() 推导出的 CPU/ARCH 拼装目标架构参数，此前 DEVICE
        # 在 gcc 分支下从未被赋值，导致 -mcpu 等参数从未真正传给编译器
        # （CMSIS 头文件因此报 "Unknown Arm architecture profile"）。
        # 如果是编译 linux 应用程序，那么 DEVICE 的配置选项是不能使用的，因为这些应用程序不依赖于硬件平台（后期修改）
        if ARCH in ('arm',):
            DEVICE = ' -mcpu=' + CPU + ' -mthumb '
        elif ARCH in ('riscv32', 'riscv64'):
            DEVICE = ' -march=' + CPU + ' -mabi=ilp32 ' if ARCH == 'riscv32' else ' -march=' + CPU + ' -mabi=lp64 '
        elif ARCH in ('xtensa',):
            # xtensa-esp32s3-elf-gcc 是单目标工具链，本身即针对该芯片，无需 -mcpu
            DEVICE = ''
        else:
            DEVICE = ''

        # -include zc_config.h：此前缺失这一项，导致 .config 里选中的
        # BSP_USING_GPIO/BSP_USING_PWM 等宏从未真正注入到任何编译单元 —— 每个
        # drv_*.c 里的 #ifdef BSP_USING_* 代码块因此被预处理器整体跳过，编译出
        # 来是空的 .o 文件，链接期报“未定义引用”。zc_config.h 由 loader_config()
        # 在本函数更早处生成，路径相对于项目根目录（构建时的 cwd）。
        CFLAGS = DEVICE + ' -Dgcc -include zc_config.h'

        # -Wa,-mimplicit-it=thumb 是 ARM/Thumb 汇编器专属参数，非 ARM 架构下不应附加
        AFLAGS = ' -c' + DEVICE + ' -x assembler-with-cpp '
        if ARCH == 'arm':
            AFLAGS += '-Wa,-mimplicit-it=thumb '

        # 链接脚本：此前 gcc 分支从未把 TARGET_LINK_SCRIPT_PATH 接到 -T 参数上，
        # 裸机目标缺少链接脚本会导致 _estack/_sdata 等启动文件里引用的符号
        # 找不到定义。LINK_SCRIPT 约定与 armcc/armclang/iccarm 分支一致：
        # 不带后缀名，由本分支自行拼接 '.ld'（TARGET_LINK_SCRIPT_PATH 的
        # Kconfig 帮助文本本身就写明了"不用带后缀名"这条约定）。
        # LINK_SCRIPT 为空时（未选择自测可执行文件，如 --buildlib 场景）
        # 不追加 -T，交给 GCC 默认脚本处理。
        LFLAGS = DEVICE
        if ARCH == 'arm':
            LFLAGS += ' -nostartfiles '
        if LINK_SCRIPT and LINK_SCRIPT != 'my_target_pcba.':
            LFLAGS += ' -T"' + LINK_SCRIPT + '.ld" -Wl,-Map=' + TARGET_NAME + '.map,--cref '
        LFLAGS += ' -specs=nano.specs '

        CPATH = ''
        LPATH = ''

        if BUILD == 'debug':
            CFLAGS += ' -O0 -gdwarf-2 -g'
            AFLAGS += ' -gdwarf-2'
        else:
            CFLAGS += ' -O2'

        CXXFLAGS = CFLAGS 

        POST_ACTION = OBJCPY + ' -O binary $TARGET ' + TARGET_NAME + '.bin\n' + SIZE + ' $TARGET \n'

    elif PLATFORM == 'armcc':
        # toolchains
        # armar 自己维护归档符号索引，不需要单独的 ranlib 步骤，RANLIB 留空
        CC = 'armcc'
        CXX = 'armcc'
        AS = 'armasm'
        AR = 'armar'
        RANLIB = ''
        LINK = 'armlink'
        TARGET_EXT = 'axf'

        DEVICE = ' --cpu ' + CPU + '.fp '
        CFLAGS = '-c ' + DEVICE + ' --apcs=interwork --c99'
        AFLAGS = DEVICE + ' --apcs=interwork '
        LFLAGS = DEVICE + ' --scatter "' + LINK_SCRIPT + 'sct" --info sizes --info totals --info unused --info veneers --list ' + TARGET_NAME + '.map --strict'
        CFLAGS += f' -I {EXEC_PATH}/ARM/ARMCC/include'
        LFLAGS += ' --libpath=' + EXEC_PATH + '/ARM/ARMCC/lib'

        CFLAGS += ' -D__MICROLIB '
        AFLAGS += ' --pd "__MICROLIB SETA 1" '
        LFLAGS += ' --library_type=microlib '
        EXEC_PATH += '/ARM/ARMCC/bin/'

        if BUILD == 'debug':
            CFLAGS += ' -g -O0'
            AFLAGS += ' -g'
        else:
            CFLAGS += ' -O2'

        CXXFLAGS = CFLAGS 
        CFLAGS += ' -std=c99'

        POST_ACTION = 'fromelf --bin $TARGET --output '+ TARGET_NAME + '.bin \nfromelf -z $TARGET'

    elif PLATFORM == 'armclang':
        # toolchains
        # armar 自己维护归档符号索引，不需要单独的 ranlib 步骤，RANLIB 留空
        CC = 'armclang'
        CXX = 'armclang'
        AS = 'armasm'
        AR = 'armar'
        RANLIB = ''
        LINK = 'armlink'
        TARGET_EXT = 'axf'

        DEVICE = ' --cpu Cortex-M4.fp '
        CFLAGS = ' --target=arm-arm-none-eabi -mcpu=' + CPU + ' '
        CFLAGS += ' -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 '
        CFLAGS += ' -mfloat-abi=hard -c -fno-rtti -funsigned-char -fshort-enums -fshort-wchar '
        CFLAGS += ' -gdwarf-3 -ffunction-sections '
        AFLAGS = DEVICE + ' --apcs=interwork '
        LFLAGS = DEVICE + ' --info sizes --info totals --info unused --info veneers '
        LFLAGS += ' --list rt-thread.map '
        LFLAGS += r' --strict --scatter "' + LINK_SCRIPT + 'sct" '
        CFLAGS += ' -I' + EXEC_PATH + '/ARM/ARMCLANG/include'
        LFLAGS += ' --libpath=' + EXEC_PATH + '/ARM/ARMCLANG/lib'

        EXEC_PATH += '/ARM/ARMCLANG/bin/'

        if BUILD == 'debug':
            CFLAGS += ' -g -O1' # armclang recommend
            AFLAGS += ' -g'
        else:
            CFLAGS += ' -O2'
            
        CXXFLAGS = CFLAGS
        CFLAGS += ' -std=c99'

        POST_ACTION = 'fromelf --bin $TARGET --output ' + TARGET_NAME + '.bin \nfromelf -z $TARGET'

    elif PLATFORM == 'iccarm':
        # toolchains
        # iarchive 自己维护归档符号索引，不需要单独的 ranlib 步骤，RANLIB 留空
        CC = 'iccarm'
        CXX = 'iccarm'
        AS = 'iasmarm'
        AR = 'iarchive'
        RANLIB = ''
        LINK = 'ilinkarm'
        TARGET_EXT = 'out'

        DEVICE = '-Dewarm'

        CFLAGS = DEVICE
        CFLAGS += ' --diag_suppress Pa050'
        CFLAGS += ' --no_cse'
        CFLAGS += ' --no_unroll'
        CFLAGS += ' --no_inline'
        CFLAGS += ' --no_code_motion'
        CFLAGS += ' --no_tbaa'
        CFLAGS += ' --no_clustering'
        CFLAGS += ' --no_scheduling'
        CFLAGS += ' --endian=little'
        CFLAGS += ' --cpu=' + CPU
        CFLAGS += ' -e'
        CFLAGS += ' --fpu=VFPv4_sp'
        CFLAGS += ' --dlib_config "' + EXEC_PATH + '/arm/INC/c/DLib_Config_Normal.h"'
        CFLAGS += ' --silent'

        AFLAGS = DEVICE
        AFLAGS += ' -s+'
        AFLAGS += ' -w+'
        AFLAGS += ' -r'
        AFLAGS += ' --cpu=' + CPU
        AFLAGS += ' --fpu VFPv4_sp'
        AFLAGS += ' -S'

        if BUILD == 'debug':
            CFLAGS += ' --debug'
            CFLAGS += ' -On'
        else:
            CFLAGS += ' -Oh'

        LFLAGS = ' --config "' + LINK_SCRIPT + '.icf"'
        LFLAGS += ' --entry __iar_program_start'

        CXXFLAGS = CFLAGS
        
        EXEC_PATH = EXEC_PATH + '/arm/bin/'
        POST_ACTION = 'ielftool --bin $TARGET ' + TARGET_NAME + '.bin'




