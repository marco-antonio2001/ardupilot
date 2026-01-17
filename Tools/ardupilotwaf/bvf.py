# encoding: utf-8

"""
Waf tool for BVF (PolarFire) build
"""

from waflib import Build, ConfigSet, Configure, Context, Task, Utils
from waflib import Errors, Logs
from waflib.TaskGen import before, after_method, before_method, feature
from waflib.Configure import conf
from collections import OrderedDict

import os
import sys

import hal_common


@feature('bvf_ap_library', 'bvf_ap_program')
@before_method('process_source')
def bvf_dynamic_env(self):
    hal_common.common_dynamic_env(self)


def load_env_vars(env):
    hal_common.load_env_vars(env)

def configure(cfg):
    # Set up SDK and board environment
    env = cfg.env
    env.AP_HAL_BVF = cfg.srcnode.make_node('libraries/AP_HAL_BVF').abspath()
    env.AP_PROGRAM_FEATURES += ['bvf_ap_program']

    env.SDK_BASE = os.environ.get('SDK_BASE', cfg.srcnode.abspath() + "/sdk")
    env.BVF_BOARD = os.environ.get('BVF_BOARD', 'bvf-board')
    env.BUILDROOT = cfg.bldnode.abspath()
    env.SRCROOT = cfg.srcnode.abspath()
    env.INCLUDES += [
        cfg.srcnode.find_dir('libraries/AP_HAL_BVF/boards').abspath(),
        cfg.srcnode.find_dir('libraries/AP_HAL_BVF/freertos/include').abspath(),
        cfg.srcnode.find_dir('libraries/AP_HAL_BVF/freertos/portable/GCC/RISCV').abspath(),
        cfg.srcnode.find_dir('libraries/AP_HAL_BVF/fatfs').abspath(),
        cfg.srcnode.find_dir('../platforms/mss/platform').abspath(),
        cfg.srcnode.find_dir('../platforms/mss/platform/platform_config_reference').abspath(),
        cfg.srcnode.find_dir('../boards/icicle-kit-es').abspath(),

    ]
    cfg.env.prepend_value('INCLUDES', [
        cfg.srcnode.find_dir('../riscv-none-elf-gcc/riscv-none-elf/include/c++/13.2.0').abspath(),
        cfg.srcnode.find_dir('../riscv-none-elf-gcc/riscv-none-elf/include').abspath(),
        cfg.srcnode.find_dir('../riscv-none-elf-gcc/riscv-none-elf/include/c++/13.2.0/riscv-none-elf').abspath(),
        cfg.srcnode.find_dir('../riscv-none-elf-gcc/lib/gcc/riscv-none-elf/13.2.0/include').abspath(),
    ])

    # CXXFLAGS based on your CMakeCache.txt
    env.CXXFLAGS += [
        '-mcmodel=medany',
        '-msmall-data-limit=8',
        '-mstrict-align',
        '-mno-save-restore',
        '-fmessage-length=0',
        '-fsigned-char',
        '-ffunction-sections',
        '-fdata-sections',
        '-std=c++11',
        '-fabi-version=13',
        '-fno-exceptions',
        '-fno-rtti',
        '-mexplicit-relocs',
        '-Wl,-allow-multiple-definition',
        '-g',
        '-O0',
        '-Wno-error=sign-compare',
        '-Wno-ignored-qualifiers',
        '-march=rv64imafdc_zicsr_zifencei',
        '-mabi=lp64d',
    ]
    for flag in ['-Werror=undef', '-Werror=shadow']:
        if flag in env.CXXFLAGS:
            env.CXXFLAGS.remove(flag)
    #load_env_vars(cfg.env) take a lok at this again


def pre_build(self):
    # Optionally call your SDK build.py here using subprocess
    pass


def build(bld):
    # Optionally invoke your SDK build.py or CMake here
    pass


@feature('bvf_ap_program')
@after_method('process_source')
def bvf_firmware(self):
    # Optionally run post-build steps, e.g., flashing
    pass
