// SPDX-License-Identifier: GPL-2.0-or-later
// Start only the installer shipped in the APK, with a private module search path.
#include <Python.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

static void check(PyStatus status)
{
    if (PyStatus_Exception(status))
        Py_ExitStatusException(status);
}

int main(int argc, char **argv)
{
    char root[PATH_MAX];
    if (!getcwd(root, sizeof(root))) return 1;
    PyConfig config;
    PyConfig_InitIsolatedConfig(&config);
    config.write_bytecode = 0;
    config.buffered_stdio = 0;
    config.site_import = 0;
    config.parse_argv = 0;
    check(PyConfig_SetBytesString(&config, &config.home, root));
    check(PyConfig_SetBytesArgv(&config, argc, argv));
    check(PyConfig_SetBytesString(&config, &config.run_filename, "tools/install.py"));
    check(Py_InitializeFromConfig(&config));
    PyConfig_Clear(&config);
    return Py_RunMain();
}
