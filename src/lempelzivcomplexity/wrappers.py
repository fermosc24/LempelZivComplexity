import os
import numpy as np
from . import _core

# defaults (Option 1): SAM enabled by default
_USE_SAM_DEFAULT = True
_VERIFY_DEFAULT = False

def enable_sam(flag: bool = True):
    """Set default behavior for zl77() when 'sam' kwarg is None."""
    global _USE_SAM_DEFAULT
    _USE_SAM_DEFAULT = bool(flag)

def enable_verify(flag: bool = True):
    """Default for cross-checking SAM with naive (slow)."""
    global _VERIFY_DEFAULT
    _VERIFY_DEFAULT = bool(flag)

def _as_int32_1d(x):
    a = np.asarray(x, dtype=np.int32, order="C")
    if a.ndim != 1:
        a = np.ravel(a, order="C").astype(np.int32, copy=False)
    return a

def lz76(seq, base=2):
    a = _as_int32_1d(seq)
    N_list, L_list = _core.lz76(a, base)
    return np.asarray(N_list, np.int32), np.asarray(L_list, np.float64)

def zl77(seq, base=2, sam=None, verify=None):
    a = _as_int32_1d(seq)
    if sam is None: sam = _USE_SAM_DEFAULT
    if verify is None: verify = _VERIFY_DEFAULT
    env = os.environ
    old_sam = env.get("LZFAST_USE_SAM")
    old_ver = env.get("LZFAST_SAM_VERIFY")
    try:
        if sam:    env["LZFAST_USE_SAM"] = "1"
        else:      env.pop("LZFAST_USE_SAM", None)
        if verify: env["LZFAST_SAM_VERIFY"] = "1"
        else:      env.pop("LZFAST_SAM_VERIFY", None)
        N_list, L_list = _core.zl77(a, base)
    finally:
        if old_sam is None: env.pop("LZFAST_USE_SAM", None)
        else:               env["LZFAST_USE_SAM"] = old_sam
        if old_ver is None: env.pop("LZFAST_SAM_VERIFY", None)
        else:               env["LZFAST_SAM_VERIFY"] = old_ver
    return np.asarray(N_list, np.int32), np.asarray(L_list, np.float64)

