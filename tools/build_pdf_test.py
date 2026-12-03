# -*- coding: utf-8 -*-
# 编译并运行多页 PDF 核心层测试（复用 build_py 的 MSVC 环境与 webp obj）
import glob
import os
import subprocess
import sys

sys.path.insert(0, r"E:\TRAE Project\SimplePic")
import importlib.util
spec = importlib.util.spec_from_file_location("build_py", r"E:\TRAE Project\SimplePic\build_py.py")
bp = importlib.util.module_from_spec(spec)
import types

# build_py 是脚本，直接执行会构建整个程序；这里只取它的 env/CL/BASE。
# 简化：复制其环境构造。
ROOT = r"E:\TRAE Project\SimplePic"
MSVC = r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
SDK = r"C:\Program Files (x86)\Windows Kits\10"
SDKV = "10.0.26100.0"
CL = MSVC + r"\bin\Hostx64\x64\cl.exe"

env = os.environ.copy()
env["INCLUDE"] = ";".join([
    MSVC + r"\include",
    SDK + r"\Include\%s\shared" % SDKV,
    SDK + r"\Include\%s\ucrt" % SDKV,
    SDK + r"\Include\%s\um" % SDKV,
    SDK + r"\Include\%s\cppwinrt" % SDKV,
    SDK + r"\Include\%s\winrt" % SDKV,
])
env["LIB"] = ";".join([
    MSVC + r"\lib\x64",
    SDK + r"\Lib\%s\um\x64" % SDKV,
    SDK + r"\Lib\%s\ucrt\x64" % SDKV,
])
env["PATH"] = MSVC + r"\bin\Hostx64\x64;" + env["PATH"]

BASE = [
    "/nologo", "/std:c++17", "/EHsc", "/W3", "/O2", "/MT", "/utf-8",
    "/DUNICODE", "/D_UNICODE", "/DNOMINMAX", "/DWIN32_LEAN_AND_MEAN",
    "/D_CRT_SECURE_NO_WARNINGS",
    "/I" + ROOT + r"\third_party\stb",
    "/I" + ROOT + r"\third_party\webp\src",
    "/I" + ROOT + r"\src",
]

WEBP_OBJS = sorted(glob.glob(os.path.join(ROOT, "build", "webp", "*.obj")))
if not WEBP_OBJS:
    print("webp objs missing - 先跑一次 build_py.py")
    sys.exit(2)

LIBS = ["user32.lib", "gdi32.lib", "shell32.lib", "ole32.lib", "shlwapi.lib",
        "windowscodecs.lib", "WindowsApp.lib"]

def run(tag, cmd):
    p = subprocess.run(cmd, capture_output=True, text=True, errors="replace", env=env, cwd=ROOT)
    out = (p.stdout or "").strip()
    err = (p.stderr or "").strip()
    if out: print("[%s]\n%s" % (tag, out[-2500:]))
    if err: print("[%s err]\n%s" % (tag, err[-2500:]))
    return p.returncode

rc = run("compile test", [CL] + BASE + ["/c", r"tests\test_pdf_core.cpp",
          "/Fobuild\\test_pdf_core.obj"])
if rc == 0:
    rc = run("link test", [CL, "/nologo", r"build\test_pdf_core.obj",
             "build/codec.obj", "build/jpeg_meta.obj", "build/ops.obj"] + WEBP_OBJS +
             ["/Febuild\\test_pdf_core.exe", "/link", "/SUBSYSTEM:CONSOLE"] + LIBS)
if rc == 0:
    exe = os.path.join(ROOT, "build", "test_pdf_core.exe")
    p = subprocess.run([exe], capture_output=True, text=True, errors="replace", cwd=ROOT, timeout=300)
    print(p.stdout)
    sys.exit(p.returncode)
sys.exit(rc)
