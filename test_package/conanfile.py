# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

# pyright: reportMissingImports=false, reportAttributeAccessIssue=false, reportAssignmentType=false
import os

from conan import ConanFile
from conan.tools.build import can_run
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout


class ConsoleTestPackage(ConanFile):
    """`conan create` 的包验收用例：只 requires 刚打出的包，按使用方姿态消费。"""

    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeDeps", "VirtualRunEnv"
    test_type = "explicit"

    def requirements(self):
        self.requires(self.tested_reference_str)

    def configure(self):
        if self.settings.compiler == "msvc":
            self.settings.compiler.cppstd = "20"
        else:
            self.settings.compiler.cppstd = "gnu20"

    def layout(self):
        cmake_layout(self)

    def generate(self):
        CMakeToolchain(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def test(self):
        if can_run(self):
            cmd = os.path.join(self.cpp.build.bindirs[0], "console_test_package")
            self.run(cmd, env="conanrun")
