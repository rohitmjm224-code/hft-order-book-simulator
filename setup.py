from setuptools import setup
from pybind11.setup_helpers import Pybind11Extension, build_ext
from pathlib import Path

engine_sources = sorted(
    str(path) for path in Path("engine/src").glob("*.cpp")
)

extension = Pybind11Extension(
    "trading_engine",
    sources=["backend/bindings.cpp", *engine_sources],
    include_dirs=["engine/include"],
    cxx_std=20,
    extra_compile_args=[
        "-Wall",
        "-Wextra",
        "-Wpedantic",
    ],
)

setup(
    name="hft-trading-engine",
    version="0.1.0",
    ext_modules=[extension],
    cmdclass={"build_ext": build_ext},
)
