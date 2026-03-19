import os
import sys
import zc_config

# 加载编译配置文件
zc_config.loader_config()

ZCC_ROOT = zc_config.ZCC_ROOT

# 增加编译脚本目录到 sys.path
sys.path = sys.path + [os.path.join('./', 'build_script')]

# 导入 build_script.building 模块
try:
    from building import *
except:
    print('Error: cannot import building module from build_script')
    exit(-1)

TARGET = zc_config.TARGET_NAME + '.' + zc_config.TARGET_EXT

DefaultEnvironment(tools = [])

env = Environment(tools = ['mingw'],
                  AS = zc_config.AS, ASFLAGS = zc_config.AFLAGS,
                  CC = zc_config.CC, CFLAGS = zc_config.CFLAGS,
                  CXX = zc_config.CXX, CXXFLAGS = zc_config.CXXFLAGS,
                  AR = zc_config.AR, ARFLAGS = '-rc',
                  LINK = zc_config.LINK, LINKFLAGS = zc_config.LFLAGS)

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