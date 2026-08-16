import os
import sys
# 禁止生成 __pycache__/*.pyc 字节码缓存（必须在 import 项目模块之前设置）
sys.dont_write_bytecode = True
import zc_config

# 加载编译配置文件
zc_config.loader_config()

ZCC_ROOT = zc_config.ZCC_ROOT

# 将 build_script 目录加入到 sys.path 中，以便导入其中的模块
sys.path = sys.path + [os.path.join('./', 'build_script')]

try:
    # 将 building.py 模块中的函数导入到当前命名空间中，方便后续调用
    from building import *
except:
    print('Error: cannot import building module from build_script')
    exit(-1)

# 设置编译目标名称和扩展名
TARGET = zc_config.TARGET_NAME + '.' + zc_config.TARGET_EXT

# Environment 是 SCons 中的一个类，表示构建环境。通过设置工具链和编译选项来配置构建环境，返回 env 对象是字典类型；
DefaultEnvironment(tools = [])
env = Environment(tools = ['mingw'],
                  AS = zc_config.AS, ASFLAGS = zc_config.AFLAGS,
                  CC = zc_config.CC, CFLAGS = zc_config.CFLAGS,
                  AR = zc_config.AR, ARFLAGS = '-rc',
                  CXX = zc_config.CXX, CXXFLAGS = zc_config.CXXFLAGS,
                  LINK = zc_config.LINK, LINKFLAGS = zc_config.LFLAGS)

# 此前从未把 RANLIB 传给 Environment()，SCons 因此从系统 PATH 上取本机原生
# ranlib（在 macOS 上是只认 Mach-O 格式的 BSD 版本）去处理交叉编译产出的
# ELF/COFF 目标文件归档，导致打出来的静态库实际上是空的（"ranlib: warning:
# archive member '/' not a mach-o file"）。这里显式指定交叉工具链自己的
# ranlib；armcc/armclang/iccarm 分支的归档器自带符号索引维护，RANLIB 为空
# 字符串时按 SCons 惯例不生成 RANLIBCOM，不影响这些分支。
if zc_config.RANLIB:
    env.Replace(RANLIB = zc_config.RANLIB)
else:
    env.Replace(RANLIBCOM = '')

# 设置环境变量 PATH，加入交叉编译工具链路径
env.PrependENVPath('PATH', zc_config.EXEC_PATH)

if zc_config.PLATFORM in ['iccarm']:
    env.Replace(CCCOM = ['$CC $CFLAGS $CPPFLAGS $_CPPDEFFLAGS $_CPPINCFLAGS -o $TARGET $SOURCES'])
    env.Replace(ARFLAGS = [''])
    env.Replace(LINKCOM = env["LINKCOM"] + ' --map ' + zc_config.TARGET_NAME + '.map')


Export('ZCC_ROOT')
Export('zc_config')

objs = PrepareBuilding(env, ZCC_ROOT, has_libcpu=False)

DoBuilding(TARGET, objs)