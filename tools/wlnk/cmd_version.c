/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "cmd_version.h"

#include <stdlib.h>

#include "cmd.h"

/** @brief wlnk version: prints the version of libwlnk in use. */
static int _cmd_version(int argc, char **argv, arg_dstr_t res, void *ctx)
{
    arg_lit_t *help = arg_lit0("h", "help", "print this help and exit");
    arg_end_t *end = arg_end(10);
    void *argtable[] = {help, end};
    int status;

    (void)ctx;

    status = cmd_parse(argc, argv, argtable, end, help, res, "version",
                       "Print the version of libwlnk in use.");
    if (status < 0) {
        arg_dstr_catf(res, "%s\n", wlnk_version());
        status = EXIT_SUCCESS;
    }
    arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    return status;
}

void cmd_version_register(void)
{
    arg_cmd_register("version", _cmd_version,
                     "print the version of libwlnk in use", NULL);
}
