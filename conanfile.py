# -*- coding: UTF-8 -*-
# Copyright (C) 2026 Quant1X <wangfengxy@sina.cn>
# SPDX-License-Identifier: MIT

# conan 的 ConanFile 把 options / requires 等声明成运行时属性，静态检查看不到；
# 以下指令只关闭这类噪音，不影响本文件自身。
# pyright: reportMissingImports=false, reportAttributeAccessIssue=false, reportAssignmentType=false, reportOptionalMemberAccess=false
import os
import subprocess

from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import copy


def _latest_git_tag(recipe_folder: str) -> str:
    """取 git 仓库最新 tag；非 git 场景返回空串。"""
    try:
        commit = subprocess.run(
            ["git", "rev-list", "--tags", "--max-count=1"],
            cwd=recipe_folder,
            capture_output=True,
            text=True,
            check=False,
        ).stdout.strip()
        if not commit:
            return ""
        return subprocess.run(
            ["git", "describe", "--tags", commit],
            cwd=recipe_folder,
            capture_output=True,
            text=True,
            check=False,
        ).stdout.strip()
    except OSError:
        return ""


class ConsoleRecipe(ConanFile):
    """console 的 Conan 2 配方（C++ 侧静态库）。

    包内容：
        include/console/*.h                 公共头（含生成的宽度表）
        lib/libconsole.a（MSVC 为 console.lib）
    使用方写法：
        find_package(quant1x-console CONFIG REQUIRED)
        target_link_libraries(app PRIVATE quant1x::console)
        #include <console/width.h>
    """

    name = "quant1x-console"
    license = "MIT"
    package_type = "static-library"

    settings = "os", "arch", "compiler", "build_type"

    exports_sources = (
        "CMakeLists.txt",
        "LICENSE",
        "console/ansi.h",
        "console/ansi.cpp",
        "console/color.h",
        "console/color.cpp",
        "console/emoji.h",
        "console/emoji.cpp",
        "console/key.h",
        "console/key.cpp",
        "console/stream.h",
        "console/stream.cpp",
        "console/term.h",
        "console/term.cpp",
        "console/width.h",
        "console/width.cpp",
        "console/utf8.h",
        "console/unicode_width_tables.h",
    )

    def set_version(self):
        tag = _latest_git_tag(str(self.recipe_folder))
        self.version = tag[1:] if tag.startswith("v") else (tag or "0.1.0")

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
        cmake.configure(
            variables={
                "CMAKE_CONFIGURATION_TYPES": str(self.settings.build_type),
                "CONSOLE_BUILD_TESTS": "OFF",
            }
        )
        cmake.build(target="console")

    def package(self):
        package_folder = self.package_folder
        assert package_folder is not None
        copy(
            self, "*.h", os.path.join(self.source_folder, "console"), os.path.join(package_folder, "include", "console")
        )
        copy(self, "LICENSE", self.source_folder, os.path.join(package_folder, "share", "licenses", "quant1x-console"))
        copy(self, "*.lib", self.build_folder, os.path.join(package_folder, "lib"), keep_path=False)
        copy(self, "*.a", self.build_folder, os.path.join(package_folder, "lib"), keep_path=False)

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "quant1x-console")
        self.cpp_info.set_property("cmake_target_name", "quant1x::console")
        self.cpp_info.includedirs = ["include"]
        self.cpp_info.libdirs = ["lib"]
        self.cpp_info.libs = ["console"]
        self.cpp_info.bindirs = []
        self.cpp_info.defines = [f'CONSOLE_VERSION="{self.version}"']
        if self.settings.compiler == "msvc":
            self.cpp_info.cxxflags = ["/utf-8"]
