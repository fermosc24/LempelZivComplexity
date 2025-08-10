#define PY_SSIZE_T_CLEAN
#include <Python.h>

/* Declarations provided by the C sources: */
PyObject* _lz76_export(PyObject* self, PyObject* args, PyObject* kwargs);
PyObject* _zl77_export(PyObject* self, PyObject* args, PyObject* kwargs);

/* Simple 'ping' for sanity checks */
static PyObject* ping(PyObject* self, PyObject* args) {
    return PyUnicode_FromString("lempelzivcomplexity._core alive");
}

static PyMethodDef Methods[] = {
    {"ping",  (PyCFunction)ping, METH_NOARGS, "Sanity check"},
    {"lz76",  (PyCFunction)_lz76_export, METH_VARARGS | METH_KEYWORDS, "LZ76 factorization"},
    {"zl77",  (PyCFunction)_zl77_export, METH_VARARGS | METH_KEYWORDS, "ZL77 factorization (SAM)"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef moduledef = {
    PyModuleDef_HEAD_INIT,
    .m_name = "lempelzivcomplexity._core",
    .m_doc = "C core for LempelZivComplexity",
    .m_size = -1,
    .m_methods = Methods,
};

PyMODINIT_FUNC PyInit__core(void) {
    return PyModule_Create(&moduledef);
}

