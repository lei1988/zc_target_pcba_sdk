#
# File      : package.py
# 

# this script is used to build group with package.json instead of SConscript
import os
from building import *

def ExtendPackageVar(package, var):
    v = []
    if var not in package:
        return v

    for item in package[var]:
        v = v + [item]

    return v

def BuildPackage(package):
    import json
    f = open(package)
    package_json = f.read()

    # get package.json path
    cwd = os.path.dirname(package)

    package = json.loads(package_json)

    # check package name
    if 'name' not in package:
        return []

    # get depends
    depend = ExtendPackageVar(package, 'depends')

    src = []
    if 'source_files' in package:
        for src_file in package['source_files']:
            src_file = os.path.join(cwd, src_file)
            src += Glob(src_file)

    CPPPATH = []
    if 'CPPPATH' in package:
        for path in package['CPPPATH']:
            if path.startswith('/') and os.path.isdir(path):
                CPPPATH = CPPPATH + [path]
            else:
                CPPPATH = CPPPATH + [os.path.join(cwd, path)]

    CPPDEFINES = ExtendPackageVar(package, 'CPPDEFINES')

    objs = DefineGroup(package['name'], src, depend = depend, CPPPATH = CPPPATH, CPPDEFINES = CPPDEFINES)

    return objs
