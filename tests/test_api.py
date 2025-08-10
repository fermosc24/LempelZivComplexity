import numpy as np
import lempelzivcomplexity as lzc

def test_types_and_shapes():
    x = [1,2,1,2,3,1,2,4]
    N,L = lzc.zl77(x, 2)
    assert N.dtype == np.int32
    assert L.dtype == np.float64
    assert N.ndim == L.ndim == 1
    assert len(N) == len(L)

