#!/usr/bin/env python3
"""生成 compile_commands.json（给 clangd / VS Code 跳转用，不参与真正的编译）。

为什么需要它：
- VS Code 的 clangd 扩展靠编译数据库知道每个文件用哪些头文件路径；
- 本仓库不上板也要能在主机上打开 `Middleware/`、`Algo/`、`App/` 跳转；
- 文件列表和编译参数跟 `tools/host_check.sh`、`tools/mw_check.sh` 保持一致，
  生成物 `compile_commands.json` 不进仓库（里面有本机编译器绝对路径）。

用法：
    python tools/gen_compile_commands.py
然后把 VS Code 重开一下（或 Reload Window），clangd 会自动读仓库根目录的 compile_commands.json。
装了新模块（新增 .cpp / .c）后重新跑一次本脚本即可。
"""
import glob
import json
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT_POSIX = ROOT.replace("\\", "/")


def find_compiler(env_name, default):
    name = os.environ.get(env_name) or default
    path = shutil.which(name)
    if not path:
        print(f"找不到编译器 `{name}`：请先把它加进 PATH，或用环境变量 {env_name} 指定完整路径",
              file=sys.stderr)
        sys.exit(1)
    return path.replace("\\", "/")


def rel_paths(pattern):
    paths = glob.glob(os.path.join(ROOT, pattern))
    return sorted(os.path.relpath(p, ROOT).replace("\\", "/") for p in paths
                  if os.path.isfile(p))


def main():
    cc = find_compiler("CC", "gcc")
    cxx = find_compiler("CXX", "g++")

    cflags = [
        "-std=c11", "-Wall", "-Wextra", "-Wshadow", "-Wconversion",
        "-Wsign-conversion", "-Wstrict-prototypes",
        "-IAlgo/Inc", "-IBsp/Inc", "-IApp/Inc", "-ITests",
    ]
    cxxflags = [
        "-std=c++11", "-Wall", "-Wextra", "-Wshadow", "-Wconversion",
        "-Wsign-conversion",
        "-IMiddleware", "-ITests/hal_mock",
    ]

    c_files = rel_paths("Algo/Src/*.c")
    c_files += [p for p in ("App/Src/app_task.c", "Tests/bsp_stub.c", "Tests/test_app.c")
                if os.path.isfile(os.path.join(ROOT, p))]
    cxx_files = rel_paths("Middleware/*/*/*.cpp")
    cxx_files += [p for p in ("Tests/hal_mock/hal_mock.cpp", "Tests/test_middleware.cpp")
                  if os.path.isfile(os.path.join(ROOT, p))]

    entries = []
    for f in sorted(set(c_files)):
        entries.append({
            "directory": ROOT_POSIX,
            "file": f,
            "arguments": [cc] + cflags + ["-c", f],
        })
    for f in sorted(set(cxx_files)):
        entries.append({
            "directory": ROOT_POSIX,
            "file": f,
            "arguments": [cxx] + cxxflags + ["-c", f],
        })

    out = os.path.join(ROOT, "compile_commands.json")
    with open(out, "w", encoding="utf-8", newline="\n") as fp:
        json.dump(entries, fp, ensure_ascii=False, indent=2)
        fp.write("\n")

    print(f"已生成 {out}")
    print(f"  C 文件 {sum(1 for e in entries if e['file'].endswith('.c'))} 个，"
          f"C++ 文件 {sum(1 for e in entries if e['file'].endswith('.cpp'))} 个")
    print(f"  编译器：{cc} / {cxx}")
    print("  VS Code 里如果没生效：命令面板 → Developer: Reload Window")


if __name__ == "__main__":
    main()
