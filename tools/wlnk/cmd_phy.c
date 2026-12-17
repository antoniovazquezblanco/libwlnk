/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "cmd_phy.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sparkcli.h>

#include "cmd.h"

/** @brief A subcommand of "wlnk phy". */
struct phy_cmd {
    const char *name;        /**< Its name, such as "show". */
    const char *description; /**< What it does, for the help. */
    /** Runs it; @p argv starts with its name. Returns the exit status. */
    int (*run)(int argc, char **argv, arg_dstr_t res);
};

/** @brief Adds a fact to the output, or "-" when it isn't available. */
static void _add_fact(arg_dstr_t res, const char *key, const char *value)
{
    arg_dstr_catf(res, "%s: %s\n", key, value ? value : "-");
}

/**
 * @brief Parses a phy index: decimal digits only, up to UINT32_MAX.
 *
 * @return 0, or -1 if @p text isn't a valid index.
 */
static int _parse_index(const char *text, uint32_t *out)
{
    unsigned long value;
    char *end;

    if (!isdigit((unsigned char)text[0]))
        return -1;
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || value > UINT32_MAX)
        return -1;
    *out = (uint32_t)value;
    return 0;
}

/** @brief wlnk phy show: looks one phy up and prints its facts. */
static int _phy_show(int argc, char **argv, arg_dstr_t res)
{
    arg_lit_t *help = arg_lit0("h", "help", "print this help and exit");
    arg_str_t *name = arg_str0(NULL, "name", "<phy>", "the phy named <phy>");
    arg_str_t *ifname =
        arg_str0(NULL, "ifname", "<if>", "the phy of interface <if>");
    arg_str_t *index = arg_str0(NULL, "index", "<n>", "the phy with index <n>");
    arg_end_t *end = arg_end(10);
    void *argtable[] = {help, name, ifname, index, end};
    wlnk_phy_t *phy = NULL;
    char what[64];
    wlnk_err_t err;
    uint32_t n;
    int status;

    status = cmd_parse(argc, argv, argtable, end, help, res, "phy show",
                       "Show one phy. Give exactly one of --name, --ifname "
                       "or --index.");
    if (status >= 0)
        goto out;

    status = WLNK_EXIT_USAGE;
    if (name->count + ifname->count + index->count != 1) {
        arg_dstr_cat(res, "wlnk: phy show: give exactly one of --name, "
                          "--ifname or --index\n"
                          "Try 'wlnk phy show --help'.\n");
        goto out;
    }

    if (name->count > 0) {
        snprintf(what, sizeof(what), "phy named %s", name->sval[0]);
        err = wlnk_phy_by_name(name->sval[0], &phy);
    } else if (ifname->count > 0) {
        snprintf(what, sizeof(what), "phy of %s", ifname->sval[0]);
        err = wlnk_phy_by_ifname(ifname->sval[0], &phy);
    } else {
        if (_parse_index(index->sval[0], &n) < 0) {
            arg_dstr_catf(res, "wlnk: phy show: invalid index '%s'\n",
                          index->sval[0]);
            goto out;
        }
        snprintf(what, sizeof(what), "phy with index %s", index->sval[0]);
        err = wlnk_phy_by_index(n, &phy);
    }
    if (err != WLNK_OK) {
        status = cmd_fail(res, what, err);
        goto out;
    }

    arg_dstr_catf(res, "index: %u\n", (unsigned int)wlnk_phy_index(phy));
    _add_fact(res, "name", wlnk_phy_name(phy));
    _add_fact(res, "perm_addr", wlnk_phy_perm_addr(phy));
    _add_fact(res, "bus_path", wlnk_phy_bus_path(phy));
    _add_fact(res, "driver", wlnk_phy_driver(phy));
    wlnk_phy_free(&phy);
    status = EXIT_SUCCESS;

out:
    arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    return status;
}

/** @brief Columns of "wlnk phy list". */
enum { COL_INDEX, COL_NAME, COL_DRIVER, COL_PERM_ADDR, COL_BUS_PATH, COLS };

/**
 * @brief Adds one phy to the table.
 *
 * sparkcli copies the cells but takes them as char *, so they are copied
 * into writable strings first.
 *
 * @return 0, or -1 if out of memory.
 */
static int _add_row(scli_tbl_t *tbl, const wlnk_phy_t *phy)
{
    const char *facts[COLS] = {
        NULL,
        wlnk_phy_name(phy),
        wlnk_phy_driver(phy),
        wlnk_phy_perm_addr(phy),
        wlnk_phy_bus_path(phy),
    };
    char index[16];
    char *row[COLS] = {index};
    int ret = 0;

    snprintf(index, sizeof(index), "%u", (unsigned int)wlnk_phy_index(phy));
    for (size_t i = COL_NAME; i < COLS; i++) {
        row[i] = strdup(facts[i] ? facts[i] : "-");
        if (!row[i])
            ret = -1;
    }
    if (ret == 0 && !scli_tbl_add_row(tbl, row))
        ret = -1;
    for (size_t i = COL_NAME; i < COLS; i++)
        free(row[i]);
    return ret;
}

/** @brief wlnk phy list: prints every phy as a table. */
static int _phy_list(int argc, char **argv, arg_dstr_t res)
{
    arg_lit_t *help = arg_lit0("h", "help", "print this help and exit");
    arg_end_t *end = arg_end(10);
    void *argtable[] = {help, end};
    char headers[COLS][16] = {"Index", "Name", "Driver", "Permanent MAC",
                              "Bus path"};
    char *header_row[COLS];
    scli_tbl_t *tbl = NULL;
    wlnk_phy_t **phys = NULL;
    wlnk_err_t err;
    int status;

    status = cmd_parse(argc, argv, argtable, end, help, res, "phy list",
                       "List the phys the kernel knows about.");
    if (status >= 0)
        goto out;

    err = wlnk_phy_list(&phys, NULL);
    if (err != WLNK_OK) {
        status = cmd_fail(res, "phy list", err);
        goto out;
    }

    for (size_t i = 0; i < COLS; i++)
        header_row[i] = headers[i];
    status = WLNK_EXIT_LIBRARY;
    tbl = scli_tbl_new(COLS, header_row);
    if (!tbl || !scli_tbl_align(tbl, COL_INDEX, SCLI_TBL_ALIGN_RIGHT))
        goto oom;
    for (wlnk_phy_t **p = phys; *p; p++)
        if (_add_row(tbl, *p) < 0)
            goto oom;
    /* sparkcli prints the table straight to stdout */
    scli_tbl_render(tbl);
    status = EXIT_SUCCESS;
    goto out;

oom:
    arg_dstr_cat(res, "wlnk: phy list: out of memory\n");
out:
    /* scli_tbl_free() doesn't accept a NULL table */
    if (tbl)
        scli_tbl_free(&tbl);
    wlnk_phy_list_free(&phys);
    arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    return status;
}

static const struct phy_cmd phy_cmds[] = {
    {"list", "list the phys", _phy_list},
    {"show", "show one phy", _phy_show},
};

/** @brief Adds the usage of "wlnk phy" and its subcommands to @p res. */
static void _phy_help(arg_dstr_t res)
{
    arg_dstr_cat(res, "Usage: wlnk phy [-h] <subcommand> [<args>]\n\n"
                      "Work with phys, the Wi-Fi devices the kernel knows.\n\n"
                      "  -h, --help           print this help and exit\n\n"
                      "Subcommands:\n");
    for (size_t i = 0; i < sizeof(phy_cmds) / sizeof(phy_cmds[0]); i++)
        arg_dstr_catf(res, "  %-20s %s\n", phy_cmds[i].name,
                      phy_cmds[i].description);
}

/** @brief wlnk phy: runs one of its subcommands. */
static int _cmd_phy(int argc, char **argv, arg_dstr_t res, void *ctx)
{
    (void)ctx;

    if (argc >= 2 &&
        (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        _phy_help(res);
        return EXIT_SUCCESS;
    }
    if (argc < 2) {
        _phy_help(res);
        return WLNK_EXIT_USAGE;
    }
    for (size_t i = 0; i < sizeof(phy_cmds) / sizeof(phy_cmds[0]); i++)
        if (strcmp(argv[1], phy_cmds[i].name) == 0)
            return phy_cmds[i].run(argc - 1, argv + 1, res);

    arg_dstr_catf(res,
                  "wlnk: phy: unknown subcommand '%s'; try 'wlnk phy "
                  "--help'.\n",
                  argv[1]);
    return WLNK_EXIT_USAGE;
}

void cmd_phy_register(void)
{
    arg_cmd_register("phy", _cmd_phy, "work with phys", NULL);
}
