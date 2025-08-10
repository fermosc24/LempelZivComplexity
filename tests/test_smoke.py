import numpy as np
import lempelzivcomplexity as lzc

def test_smoke():
    x = np.array([1,2,1,2,3,1,2,4], np.int32)
    N76, L76 = lzc.lz76(x, 2)
    N77, L77 = lzc.zl77(x, 2)
    assert len(N76) == len(L76) > 0
    assert len(N77) == len(L77) > 0
    assert N76[-1] == x.size
    assert N77[-1] == x.size

