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

EXEC_PATH = ''    # 交叉编译工具可执行文件路径  
PLATFORM = ''      # 集成开发环境，如 iar、keil、makefile
PREFIX = ''       # 交叉编译工具前缀
CC = ''
AS = ''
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
    'ARCH_PIC32MK': ['pic32mk', 'pic'],
    'ARCH_MIPS32': ['mips32', 'mips'],
    'ARCH_MIPS64': ['mips64', 'mips']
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
            break


def loader_config():
    global ConfigOptions
    global CC,AS,AR,CXX,LINK,TARGET_EXT,SIZE,OBJDUMP,OBJCPY
    global DEVICE,AFLAGS,CFLAGS,LFLAGS,CPATH,LPATH,CXXFLAGS,POST_ACTION
    global LIBRARY_NAME,LIBRARY_TYPE,PREFIX,EXEC_PATH,PLATFORM,TARGET_NAME,LINK_SCRIPT,BUILD

    print('loading zc_config...')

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
        print('Getting TOOLCHAIN_GCC ...')
        EXEC_PATH = _get_ops_depend('TOOLCHAIN_GCC_PATH')
        PLATFORM = 'gcc'
        PREFIX = _get_ops_depend('TOOLCHAIN_GCC_TOOLS')
    else:
        print("")
        exit()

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
        CXX = PREFIX + 'g++'
        LINK = PREFIX + 'gcc'
        TARGET_EXT = 'elf'
        SIZE = PREFIX + 'size'
        OBJDUMP = PREFIX + 'objdump'
        OBJCPY = PREFIX + 'objcopy'
        
        # 如果是编译 linux 应用程序，那么 DEVICE 的配置选项是不能使用的，因为这些应用程序不依赖于硬件平台（后期修改）
        CFLAGS = DEVICE + ' -Dgcc'
        
        AFLAGS = ' -c' + DEVICE + ' -x assembler-with-cpp -Wa,-mimplicit-it=thumb '

        LFLAGS = ''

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
        CC = 'armcc'
        CXX = 'armcc'
        AS = 'armasm'
        AR = 'armar'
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
        CC = 'armclang'
        CXX = 'armclang'
        AS = 'armasm'
        AR = 'armar'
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
        CC = 'iccarm'
        CXX = 'iccarm'
        AS = 'iasmarm'
        AR = 'iarchive'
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
        POST_ACTION = 'ielftool --bin $TARGET z4_host_app-rtthread_stm32f429zgv6.bin'




