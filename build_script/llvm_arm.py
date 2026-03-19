#
# File      : llvm_arm.py
# 生成 llvm arm 相关信息

import os
import re
import platform

def GetLLVM_ARMRoot(zc_config):
    exec_path = zc_config.EXEC_PATH
    lib_path = 'lib/clang-runtimes/arm-none-eabi'
    root_path = os.path.join(exec_path, '..', lib_path)

    return root_path

def CheckHeader(zc_config, filename):
    root = GetLLVM_ARMRoot(zc_config)
    if os.path.isdir(root):
        for config in os.listdir(root):
            fn = os.path.join(root, config, 'include', filename)
            if os.path.isfile(fn):
                return True

    return False

def GetPicoLibcVersion(zc_config):
    version = None
    root = GetLLVM_ARMRoot(zc_config)
    if CheckHeader(zc_config, 'picolibc.h'): # get version from picolibc.h file
        for config in os.listdir(root):
            fn = os.path.join(root, config, 'include', 'picolibc.h')
            f = open(fn, 'r')
            if f:
                for line in f:
                    if line.find('__PICOLIBC_VERSION__') != -1 and line.find('"') != -1:
                        version = re.search(r'\"([^"]+)\"', line).groups()[0]
                f.close()
                return version
    return version
