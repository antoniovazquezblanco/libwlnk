/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_TOOL_CMD_H
#define WLNK_TOOL_CMD_H

#include <argtable3.h>

#include "wlnk.h"

/** @brief Exit status: a libwlnk call failed. */
#define WLNK_EXIT_LIBRARY 1
/** @brief Exit status: the command line is wrong. */
#define WLNK_EXIT_USAGE   2

/**
 * @brief Reports a failed libwlnk call.
 *
 * @param res Where the message goes.
 * @param what What failed, such as "phy wlan9".
 * @param err The status the call returned.
 * @return WLNK_EXIT_LIBRARY.
 */
int cmd_fail(arg_dstr_t res, const char *what, wlnk_err_t err);

/**
 * @brief Parses the arguments of a subcommand and answers --help.
 *
 * @param argc Its argument count.
 * @param argv Its arguments, its name first.
 * @param argtable Its options, ended by @p end.
 * @param end The end of @p argtable.
 * @param help Its --help option.
 * @param res Where messages go.
 * @param name Its name.
 * @param summary What it does.
 * @return -1 to carry on, or the exit status.
 */
int cmd_parse(int argc, char **argv, void **argtable, arg_end_t *end,
              arg_lit_t *help, arg_dstr_t res, const char *name,
              const char *summary);

#endif /* WLNK_TOOL_CMD_H */
