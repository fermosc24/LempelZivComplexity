from setuptools import setup, Extension, find_packages
import numpy as np

ext = Extension(
    "lempelzivcomplexity._core",
    sources=[
        "src/lempelzivcomplexity/_bindings.c",
        "src/lempelzivcomplexity/lz76_trie.c",
        "src/lempelzivcomplexity/zl77_sam.c",
        "src/lempelzivcomplexity/trie.c",
        "src/lempelzivcomplexity/sam.c",
    ],
    include_dirs=[np.get_include(), "src/lempelzivcomplexity"],
    extra_compile_args=["-O3"],
)

setup(
    name="LempelZivComplexity",
    version="0.1.0",
    description="Fast LZ76 and ZL77 (SAM) factorization for int32 sequences",
    author="Fermín Moscoso del Prado Martín",
    author_email="fermosc@gmail.com",
    packages=find_packages("src"),
    package_dir={"": "src"},
    ext_modules=[ext],
)

