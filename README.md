# LempelZivComplexity

Fast **LZ76** and **ZL77** factorizations for integer sequences (NumPy `int32`), backed by a C core:
- **LZ76** via a compact **trie** (edge‑pool) implementation.
- **ZL77** via a **Suffix Automaton** (SAM), enabled by default (toggle in Python).

Author: **Fermín Moscoso del Prado Martín** · <fermosc@gmail.com>  
Repository: https://github.com/femosc24/LempelZivComplexity

---

## Table of Contents
- [What is this?](#what-is-this)
- [Prerequisites](#prerequisites)
- [Install Options](#install-options)
  - [A) Install from GitHub (recommended)](#a-install-from-github-recommended)
  - [B) Download ZIP and install](#b-download-zip-and-install)
  - [C) Local editable (development) install](#c-local-editable-development-install)
- [Quickstart](#quickstart)
- [Public API](#public-api)
- [Docs](#docs)
- [Directory Structure](#directory-structure)
- [Development & Tests](#development--tests)
- [Timing Example](#timing-example)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## What is this?
`LempelZivComplexity` provides fast implementations of the classical Lempel‑Ziv
factorizations on integer sequences:

- **LZ76** using a **trie** (prefix tree) with an edge‑pool adjacency layout.
- **ZL77** using a **Suffix Automaton (SAM)** for very fast longest‑match queries.
- Safe C core: inputs are copied into private buffers; outputs are Python lists converted
  to NumPy arrays in the Python wrapper.
- Same complexity estimate per phrase as the original Cython:  
  \[ L = \frac{(C_n + 1)\log C_n}{N} \] in the user‑specified log base.

---

## Prerequisites

- **Python**: 3.10, 3.11, or 3.12
- **NumPy**: ≥ 1.24 (will be installed automatically if missing)
- **C compiler**:
  - **macOS**: Xcode Command Line Tools (`xcode-select --install`), or Homebrew clang/gcc
  - **Linux**: gcc/clang (e.g., `sudo apt install build-essential`)
  - **Windows**: MSVC Build Tools (via Visual Studio / Build Tools) and a matching Python

> If build tools are missing, `pip` will fail while building the C extension. Install the tools, then retry.

---

## Install Options

### A) Install from GitHub (recommended)

Once the repository is public at `fermosc24/LempelZivComplexity`, do:

```bash
python -m pip install -U pip wheel setuptools
python -m pip install "git+https://github.com/fermosc24/LempelZivComplexity.git"
```

If you want verbose build logs and to avoid build isolation (useful for debugging):

```bash
python -m pip install --no-build-isolation -v "git+https://github.com/fermosc24/LempelZivComplexity.git"
```

### B) Download ZIP and install

```bash
# macOS/Linux
curl -L -o LempelZivComplexity.zip https://github.com/fermosc24/LempelZivComplexity/archive/refs/heads/main.zip
unzip LempelZivComplexity.zip
cd LempelZivComplexity-main
python -m pip install -U pip wheel setuptools
python -m pip install --no-build-isolation -v .
```

Windows (PowerShell):

```powershell
Invoke-WebRequest https://github.com/fermosc24/LempelZivComplexity/archive/refs/heads/main.zip -OutFile LempelZivComplexity.zip
Expand-Archive LempelZivComplexity.zip -DestinationPath .
Set-Location LempelZivComplexity-main
py -m pip install -U pip wheel setuptools
py -m pip install --no-build-isolation -v .
```

### C) Local editable (development) install

```bash
git clone https://github.com/fermosc24/LempelZivComplexity.git
cd LempelZivComplexity

# optional: create a fresh venv
python -m venv .venv
# macOS/Linux:
source .venv/bin/activate
# Windows:
# .\.venv\Scripts\Activate.ps1

python -m pip install -U pip wheel setuptools numpy
python -m pip install -e . --no-build-isolation -v

# run tests
pytest -q
```

---

## Quickstart

```python
import numpy as np
import lempelzivcomplexity as lzc

# 1) Prepare a sequence (coerced to 1‑D np.int32)
x = np.array([1, 2, 1, 2, 3, 1, 2, 4], dtype=np.int32)

# 2) LZ76 (trie)
N76, L76 = lzc.lz76(x, base=2)

# 3) ZL77 (SAM by default; pass sam=False to force naive)
N77, L77 = lzc.zl77(x, base=2, verify=False)

print("LZ76:", N76, L76)
print("ZL77:", N77, L77)
```

Toggle defaults at runtime:

```python
import lempelzivcomplexity as lzc
lzc.enable_sam(True)        # default for zl77 when sam=None
lzc.enable_verify(False)    # default verification toggle
```

Per‑call overrides:

```python
N, L = lzc.zl77(x, base=2, sam=False)   # force naive
N, L = lzc.zl77(x, base=2, sam=True)    # force SAM
N, L = lzc.zl77(x, base=2, verify=True) # cross‑check each phrase (slower)
```

---

## Public API

```python
lz76(seq, base=2) -> (N: np.ndarray[int32], L: np.ndarray[float64])
zl77(seq, base=2, sam=None, verify=None) -> (N, L)
```
- `seq`: array‑like; coerced to 1‑D `np.int32`.
- `base`: logarithm base for complexity values `L`.
- `sam`: `True`/`False` to force SAM/naive; `None` uses the module default (SAM on).
- `verify`: `True` to cross‑check each phrase against a naive search (debug aid).

---

## Docs

- **User Guide**: [`docs/usage.md`](docs/usage.md) — examples, timing, options
- **Concepts**: [`docs/overview.md`](docs/overview.md) — tries, LZ76 with tries, SAM, ZL77 with SAM (pros/cons)

---

## Directory Structure

```
LempelZivComplexity/
├── .github/workflows/ci.yml      # simple CI to build and run tests
├── docs/
│   ├── overview.md               # concepts (tries, SAM, algorithms)
│   └── usage.md                  # user guide & examples
├── src/lempelzivcomplexity/
│   ├── __init__.py               # exports lz76, zl77, enable_sam, enable_verify
│   ├── _bindings.c               # CPython extension module definition
│   ├── wrappers.py               # NumPy‑facing API (SAM default here)
│   ├── lz76_trie.c               # LZ76 (trie) core — your working file
│   ├── zl77_sam.c                # ZL77 (SAM) core — your working file
│   ├── trie.c / trie.h           # edge‑pool trie
│   └── sam.c / sam.h             # suffix automaton
├── tests/
│   ├── test_smoke.py
│   └── test_api.py
├── LICENSE
├── README.md
├── pyproject.toml
└── setup.py
```

---

## Development & Tests

```bash
# create a clean venv (recommended)
python -m venv .venv
# macOS/Linux:
source .venv/bin/activate
# Windows:
# .\.venv\Scripts\Activate.ps1

python -m pip install -U pip wheel setuptools numpy
python -m pip install -e . --no-build-isolation -v

pytest -q
```

Enable C‑side debug prints while developing:

```bash
LZFAST_DEBUG=1 python - <<'PY'
import numpy as np, lempelzivcomplexity as lzc
x = np.array([1,2,1,2,3,1,2,4], np.int32)
lzc.zl77(x, 2)
print("done")
PY
```

---

## Timing Example

```python
import time, numpy as np, lempelzivcomplexity as lzc

lzc.enable_sam(True)  # ensure SAM is on
x = np.random.randint(0, 16, size=100_000, dtype=np.int32)

# warm‑up
lzc.zl77(x, base=2, verify=False)

t0 = time.perf_counter()
N, L = lzc.zl77(x, base=2, verify=False)
dt = time.perf_counter() - t0

print(f"zl77(SAM): {dt*1000:.2f} ms | phrases={len(N)} | throughput={x.size/dt/1e6:.2f} Mints/s")
```

---

## Troubleshooting

- **Build fails (compiler errors)**: install platform build tools, ensure NumPy is installed/up‑to‑date, then retry with `--no-build-isolation -v` for detailed logs.
- **ImportError / module not found**: confirm install succeeded in the active environment; try `python -c "import lempelzivcomplexity, sys; print(lempelzivcomplexity, sys.executable)"`.
- **Segfaults**: set `LZFAST_DEBUG=1` and try a tiny input; if it persists, open an issue with OS, Python/NumPy versions, and a minimal reproducer.
- **Windows path issues**: ensure you’re using the *same* Python that owns your site‑packages when installing vs. importing (use `py -m pip` + `py -c ...`).

---

## License

MIT — see [`LICENSE`](LICENSE).
