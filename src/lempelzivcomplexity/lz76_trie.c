#include <Python.h>
#include <numpy/arrayobject.h>   // still included so other files keep working
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include "trie.h"

/* ===== debug helpers ===== */
static int DBG = 0;
#define DPRINT(...) do { if (DBG) { fprintf(stderr, __VA_ARGS__); fflush(stderr); } } while(0)

/* 1-D C-contiguous 4-byte-item buffer */
static int get_i4_1d_buffer(PyObject* obj, Py_buffer* view, int32_t** data, Py_ssize_t* n) {
    if (PyObject_GetBuffer(obj, view, PyBUF_ND | PyBUF_STRIDES) != 0) return 0;
    if (view->ndim != 1 || !PyBuffer_IsContiguous(view, 'C') || view->itemsize != 4) {
        PyBuffer_Release(view);
        return 0;
    }
    *data = (int32_t*)view->buf;
    *n = view->shape[0];
    return 1;
}

/* naive: does a[i:j] occur in a[:i]? */
static int sub_in_prefix(const int32_t* a, Py_ssize_t i0, Py_ssize_t i1) {
    Py_ssize_t len = i1 - i0;
    if (len <= 0 || i0 < len) return 0;
    size_t bytes = (size_t)len * sizeof(int32_t);
    const char* pat = (const char*)(a + i0);
    for (Py_ssize_t s = 0; s <= i0 - len; ++s) {
        const char* win = (const char*)(a + s);
        if (memcmp(win, pat, bytes) == 0) return 1;
    }
    return 0;
}

static PyObject* lz76_impl(PyObject* seq_obj, int base) {
    DBG = (getenv("LZFAST_DEBUG") != NULL);
    const int force_naive = (getenv("LZFAST_LZ76_NAIVE") != NULL);
    DPRINT("[LZ76] entry base=%d naive=%d\n", base, force_naive);

    if (base <= 0 || base == 1) {
        PyErr_SetString(PyExc_ValueError, "`base` must be > 0 and != 1.");
        return NULL;
    }

    /* acquire buffer then copy into our own array */
    Py_buffer view;
    int32_t* a_view = NULL;
    Py_ssize_t n = 0;

    if (!get_i4_1d_buffer(seq_obj, &view, &a_view, &n)) {
        PyErr_SetString(PyExc_TypeError, "seq must expose a 1-D C-contiguous int32 buffer");
        return NULL;
    }
    DPRINT("[LZ76] n=%lld, a_view=%p\n", (long long)n, (void*)a_view);

    if (n == 0) {
        PyBuffer_Release(&view);
        /* return empty Python lists */
        PyObject* N = PyList_New(0);
        PyObject* L = PyList_New(0);
        DPRINT("[LZ76] empty -> return\n");
        return Py_BuildValue("NN", N, L);
    }

    int32_t* a = (int32_t*)malloc((size_t)n * sizeof(int32_t));
    if (!a) { PyBuffer_Release(&view); PyErr_NoMemory(); return NULL; }
    memcpy(a, a_view, (size_t)n * sizeof(int32_t));
    PyBuffer_Release(&view);

    int32_t* Nbuf = (int32_t*)malloc((size_t)n * sizeof(int32_t));
    int*     Cbuf = (int*)    malloc((size_t)n * sizeof(int));
    if (!Nbuf || !Cbuf) {
        free(a); free(Nbuf); free(Cbuf);
        PyErr_NoMemory();
        DPRINT("[LZ76] OOM N/C\n");
        return NULL;
    }

    Py_ssize_t i = 0;
    int cn = 0;
    Py_ssize_t phrases = 0;

    if (force_naive) {
        DPRINT("[LZ76] naive path\n");
        while (i < n) {
            Py_ssize_t j;
            for (j = i + 1; j <= n; ++j) {
                if (!sub_in_prefix(a, i, j)) break;
            }
            if (j > n) j = n;
            if (j <= i) j = i + 1;

            cn += 1;
            Nbuf[phrases] = (int32_t)j;
            Cbuf[phrases] = cn;
            phrases++;

            i = j;
        }
    } else {
        trie_t dict;
        if (!trie_init(&dict, (int)(n + 4))) {
            free(a); free(Nbuf); free(Cbuf);
            PyErr_NoMemory();
            DPRINT("[LZ76] trie_init failed\n");
            return NULL;
        }
        DPRINT("[LZ76] trie_init ok\n");

        while (i < n) {
            int v = 0;
            Py_ssize_t t = 0;

            DPRINT("[LZ76] match i=%lld\n", (long long)i);
            while (i + t < n) {
                int sym = (int)a[i + t];
                int to = trie_child(&dict, v, sym);
                if (to == -1) break;
                v = to; t++;
            }

            Py_ssize_t j = i + t + ((i + t < n) ? 1 : 0);
            if (j <= i) j = i + 1;
            if (j > n)  j = n;

            cn += 1;
            Nbuf[phrases] = (int32_t)j;
            Cbuf[phrases] = cn;
            phrases++;

            v = 0;
            DPRINT("[LZ76] insert i=%lld..%lld\n", (long long)i, (long long)j);
            for (Py_ssize_t k = i; k < j; ++k) {
                int sym = (int)a[k];
                int to = trie_child(&dict, v, sym);
                if (to == -1) {
                    int nn = trie_new_node(&dict);
                    if (nn < 0) {
                        trie_free(&dict);
                        free(a); free(Nbuf); free(Cbuf);
                        PyErr_NoMemory();
                        DPRINT("[LZ76] trie_new_node failed\n");
                        return NULL;
                    }
                    if (!trie_add_child(&dict, v, sym, nn)) {
                        trie_free(&dict);
                        free(a); free(Nbuf); free(Cbuf);
                        PyErr_NoMemory();
                        DPRINT("[LZ76] trie_add_child failed\n");
                        return NULL;
                    }
                    v = nn;
                } else {
                    v = to;
                }
            }
            i = j;

            if ((phrases & 0x3FF) == 0) {
                DPRINT("[LZ76] phrases=%lld i=%lld\n", (long long)phrases, (long long)i);
            }
        }

        DPRINT("[LZ76] freeing trie\n");
        trie_free(&dict);
        DPRINT("[LZ76] trie freed\n");
    }

    /* ----- output as Python lists (no NumPy alloc) ----- */
    DPRINT("[LZ76] BUILD Python lists (phrases=%lld)\n", (long long)phrases);
    PyObject* N = PyList_New(phrases);
    PyObject* L = PyList_New(phrases);
    if (!N || !L) {
        Py_XDECREF(N); Py_XDECREF(L);
        free(a); free(Nbuf); free(Cbuf);
        PyErr_NoMemory();
        return NULL;
    }

    const double logb = log((double)base);
    for (Py_ssize_t k = 0; k < phrases; ++k) {
        const int Ck = Cbuf[k];
        const int32_t Nk = Nbuf[k];
        double val = (Nk > 0 && Ck > 0) ? (((double)(Ck + 1)) * log((double)Ck) / (double)Nk) : 0.0;
        PyObject* n_obj = PyLong_FromLong((long)Nk);
        PyObject* l_obj = PyFloat_FromDouble(val / logb);
        if (!n_obj || !l_obj) {
            Py_XDECREF(n_obj); Py_XDECREF(l_obj);
            Py_DECREF(N); Py_DECREF(L);
            free(a); free(Nbuf); free(Cbuf);
            PyErr_NoMemory();
            return NULL;
        }
        PyList_SET_ITEM(N, (Py_ssize_t)k, n_obj);
        PyList_SET_ITEM(L, (Py_ssize_t)k, l_obj);
    }

    DPRINT("[LZ76] FREE tmp buffers\n");
    free(a); free(Nbuf); free(Cbuf);

    DPRINT("[LZ76] RETURN tuple\n");
    return Py_BuildValue("NN", N, L);
}

static PyObject* lz76_trie(PyObject* self, PyObject* args, PyObject* kwargs) {
    static char* kwlist[] = {"seq", "base", NULL};
    PyObject* seq_obj = NULL;
    int base = 2;
    if (!PyArg_ParseTupleAndKeywords(args, kwargs, "O|i:lz76", kwlist, &seq_obj, &base))
        return NULL;
    return lz76_impl(seq_obj, base);
}

PyObject* _lz76_export(PyObject* self, PyObject* args, PyObject* kwargs) {
    return lz76_trie(self, args, kwargs);
}

