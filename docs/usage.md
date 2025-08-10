# User Guide

This guide shows how to install, use, and time **LempelZivComplexity**.

---

## Installation

From source:

```bash
python -m pip install --no-build-isolation -v .
```

Editable (development) install:

```bash
python -m pip install -e . --no-build-isolation -v
```

Requirements: Python ≥ 3.10, NumPy ≥ 1.24.

---

## API

```python
lz76(seq, base=2) -> (N: np.ndarray[int32], L: np.ndarray[float64])
zl77(seq, base=2, sam=None, verify=None) -> (N, L)
```

- `seq`: array-like 1-D sequence of symbols; coerced to `np.int32`.
- `base`: logarithm base for complexity values `L` (default: 2).
- `sam`: force use of SAM (`True`) or naive (`False`); `None` uses the module default (SAM on).
- `verify`: if `True`, cross-checks each SAM phrase against a naive check (slower; use for testing).

The Python wrapper converts outputs to NumPy arrays; the C layer returns Python lists for safety.

---

## Basic Usage

```python
import numpy as np
import lempelzivcomplexity as lzc

x = np.array([1, 2, 1, 2, 3, 1, 2, 4], dtype=np.int32)

# LZ76 (trie)
N76, L76 = lzc.lz76(x, base=2)

# ZL77 (SAM by default)
N77, L77 = lzc.zl77(x, base=2)

print("LZ76:", N76, L76)
print("ZL77:", N77, L77)
```

**Outputs**
- `N`: phrase end indices (1-based).
- `L`: per-phrase complexity: \( L = \frac{(C_n + 1) \log C_n}{N} \) in the given base.

---

## Controlling SAM and Verification

Set defaults for the process:

```python
import lempelzivcomplexity as lzc

lzc.enable_sam(True)      # SAM default when sam=None
lzc.enable_verify(False)  # default verification
```

Override per call:

```python
N, L = lzc.zl77(x, base=2, sam=False)         # force naive
N, L = lzc.zl77(x, base=2, sam=True)          # force SAM
N, L = lzc.zl77(x, base=2, verify=True)       # enable cross-checks (slower)
```

Also available via environment variables (mostly for debugging):

```bash
# C-side debug breadcrumbs
LZFAST_DEBUG=1 python -c "import numpy as np, lempelzivcomplexity as lzc; lzc.zl77(np.arange(10, dtype=np.int32), 2)"
# Cross-check SAM vs naive inside C (same effect as verify=True)
LZFAST_SAM_VERIFY=1 python -c "..."
```

---

## Input Expectations & Pitfalls

- **Type/shape**: any array-like is coerced to a 1-D `np.int32`. Non-1D inputs are flattened.
- **Copy semantics**: inputs are copied into a private C buffer (predictable, safe).
- **Log base**: avoid `base ∈ {0,1}`; the code rejects these values.
- **Very large inputs**: the algorithms are linear-time, memory is also linear. For multi-million
  items, ensure enough RAM and consider chunking if you only need partial statistics.

---

## Timing Examples

### One-off timing (with warm-up)

```python
import time
import numpy as np
import lempelzivcomplexity as lzc

lzc.enable_sam(True)
x = np.random.randint(0, 16, size=100_000, dtype=np.int32)

# warm-up
lzc.zl77(x, base=2, verify=False)

t0 = time.perf_counter()
N, L = lzc.zl77(x, base=2, verify=False)
dt = time.perf_counter() - t0

print(f"zl77(SAM): {dt*1000:.2f} ms | phrases={len(N)} | throughput={x.size/dt/1e6:.2f} Mints/s")
```

### Best-of-N

```python
import timeit, numpy as np, lempelzivcomplexity as lzc

x = np.random.randint(0, 16, size=100_000, dtype=np.int32)
lzc.enable_sam(True)

best = min(timeit.repeat(lambda: lzc.zl77(x, 2, verify=False), repeat=5, number=1))
print(f"zl77(SAM) best-of-5: {best*1000:.2f} ms")
```

---

## Directory Structure

```
LempelZivComplexity/
├── .github/workflows/ci.yml      # CI to build & run tests
├── docs/
│   ├── overview.md               # this conceptual document
│   └── usage.md                  # this user guide
├── src/lempelzivcomplexity/
│   ├── __init__.py               # exports lz76, zl77, enable_sam, enable_verify
│   ├── _bindings.c               # CPython module
│   ├── wrappers.py               # NumPy-facing API
│   ├── lz76_trie.c               # LZ76 core (trie)
│   ├── zl77_sam.c                # ZL77 core (SAM)
│   ├── trie.c / trie.h           # edge-pool trie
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

## Troubleshooting

- **Build fails**: ensure `numpy` is installed *before* building (`pip install -U numpy setuptools wheel`), then `pip install --no-build-isolation -v .`.
- **Import errors**: check that the extension name matches the package (`lempelzivcomplexity._core`) and that you installed into the active environment.
- **Segfaults**: run with `LZFAST_DEBUG=1` and try a short input. If problems persist, file an issue with your platform, Python/NumPy versions, and a minimal repro.
