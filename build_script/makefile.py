
# File      : makefile.py
# 生成 Makefile 文件

import os
import sys

from utils import *
from utils import _make_path_relative
import zc_config

makefile = '''phony := all
all:

include config.mk

ifneq ($(MAKE_LIB),1)
TARGET := rtthread.elf
include src.mk
endif

$(if $(strip $(ZCC_ROOT)),,$(error ZCC_ROOT not defined))

include $(ZCC_ROOT)/tools/rtthread.mk
'''

def TargetMakefile(env):
    project = ProjectInfo(env)

    BSP_ROOT = os.path.abspath(env['BSP_ROOT'])
    ZCC_ROOT = os.path.abspath(env['ZCC_ROOT'])

    match_bsp = False
    if BSP_ROOT.startswith(ZCC_ROOT):
        match_bsp = True

    make = open('config.mk', 'w')

    make.write('BSP_ROOT ?= %s\n' % BSP_ROOT.replace('\\', '/'))
    make.write('ZCC_ROOT ?= %s\n' % ZCC_ROOT.replace('\\', '/'))
    make.write('\n')

    cross = os.path.abspath(zc_config.EXEC_PATH)
    cross = os.path.join(cross, zc_config.PREFIX)
    make.write('CROSS_COMPILE ?=%s' % cross.replace('\\', '\\\\'))
    make.write('\n')
    make.write('\n')

    make.write('CFLAGS :=%s' % (zc_config.CFLAGS))
    make.write('\n')
    make.write('AFLAGS :=%s' % (zc_config.AFLAGS))
    make.write('\n')
    make.write('LFLAGS :=%s' % (zc_config.LFLAGS))
    make.write('\n')
    if 'CXXFLAGS' in dir(zc_config):
        make.write('CXXFLAGS :=%s' % (zc_config.CXXFLAGS))
        make.write('\n')
    if ('LIBS' in env):
        make.write('EXTERN_LIB := ')
        for tlib in env['LIBS']:
            make.write('-l%s ' % (tlib))
        if ('LIBPATH' in env):
            for tlibpath in env['LIBPATH']:
                make.write('-L%s ' % (tlibpath))
        make.write('\n')

    make.write('\n')

    Files   = project['FILES']
    Headers = project['HEADERS']
    CPPDEFINES = project['CPPDEFINES']

    paths = [os.path.normpath(i) for i in project['CPPPATH']]
    CPPPATH = []
    for path in paths:
        fn = os.path.normpath(path)
        if match_bsp:
            if fn.startswith(BSP_ROOT):
                fn = '$(BSP_ROOT)' + fn.replace(BSP_ROOT, '')
            elif fn.startswith(ZCC_ROOT):
                fn = '$(ZCC_ROOT)' + fn.replace(ZCC_ROOT, '')
        else:
            if fn.startswith(ZCC_ROOT):
                fn = '$(ZCC_ROOT)' + fn.replace(ZCC_ROOT, '')
            elif fn.startswith(BSP_ROOT):
                fn = '$(BSP_ROOT)' + fn.replace(BSP_ROOT, '')

        CPPPATH.append(fn)

    path = ''
    paths = CPPPATH
    for item in paths:
        path += '\t-I%s \\\n' % item

    make.write('CPPPATHS :=')
    if path[0] == '\t': path = path[1:]
    length = len(path)
    if path[length - 2] == '\\': path = path[:length - 2]
    make.write(path)
    make.write('\n')
    make.write('\n')

    defines = ''
    for item in project['CPPDEFINES']:
        defines += ' -D%s' % item
    make.write('DEFINES :=')
    make.write(defines)
    make.write('\n')

    files = Files
    Files = []
    for file in files:
        fn = os.path.normpath(file)
        if match_bsp:
            if fn.startswith(BSP_ROOT):
                fn = '$(BSP_ROOT)' + fn.replace(BSP_ROOT, '')
            elif fn.startswith(ZCC_ROOT):
                fn = '$(ZCC_ROOT)' + fn.replace(ZCC_ROOT, '')
        else:
            if fn.startswith(ZCC_ROOT):
                fn = '$(ZCC_ROOT)' + fn.replace(ZCC_ROOT, '')
            elif fn.startswith(BSP_ROOT):
                fn = '$(BSP_ROOT)' + fn.replace(BSP_ROOT, '')

        Files.append(fn)
        # print(fn)

    src = open('src.mk', 'w')
    files = Files
    src.write('SRC_FILES :=\n')
    for item in files:
        src.write('SRC_FILES +=%s\n' % item.replace('\\', '/'))

    make = open('Makefile', 'w')
    make.write(makefile)
    make.close()

    return
