/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "sysfs.h"

#include <ctype.h>
#include <errno.h>
#include <string.h>

/** @brief Where the kernel keeps every device in sysfs. */
#define SYS_DEVICES "/sys/devices/"

/** @brief Checks that @p p is at its end, after an optional newline. */
static int _at_end(const char *p)
{
    if (*p == '\n')
        p++;
    return *p == '\0';
}

int wlnk_sysfs_name_ok(const char *name)
{
    return name && name[0] != '\0' && strcmp(name, ".") != 0 &&
           strcmp(name, "..") != 0 && !strchr(name, '/');
}

int wlnk_sysfs_parse_index(const char *text, uint32_t *out)
{
    uint32_t value = 0;
    const char *p = text;

    if (!text || !out || !isdigit((unsigned char)*p))
        return -EINVAL;
    for (; isdigit((unsigned char)*p); p++) {
        uint32_t digit = (uint32_t)(*p - '0');

        if (value > (UINT32_MAX - digit) / 10)
            return -EINVAL;
        value = value * 10 + digit;
    }
    if (!_at_end(p))
        return -EINVAL;

    *out = value;
    return 0;
}

int wlnk_sysfs_parse_mac(const char *text, char out[WLNK_SYSFS_MAC_LEN])
{
    char mac[WLNK_SYSFS_MAC_LEN];
    int zero = 1;

    if (!text || !out)
        return -EINVAL;
    for (size_t i = 0; i < WLNK_SYSFS_MAC_LEN - 1; i++) {
        unsigned char c = (unsigned char)text[i];

        /* "xx:xx:xx:xx:xx:xx": a ':' after every pair of hex digits */
        if (i % 3 == 2) {
            if (c != ':')
                return -EINVAL;
        } else {
            if (!isxdigit(c))
                return -EINVAL;
            if (c != '0')
                zero = 0;
            c = (unsigned char)tolower(c);
        }
        mac[i] = (char)c;
    }
    mac[WLNK_SYSFS_MAC_LEN - 1] = '\0';
    if (!_at_end(text + WLNK_SYSFS_MAC_LEN - 1))
        return -EINVAL;
    if (zero)
        return -ENODATA;

    memcpy(out, mac, sizeof(mac));
    return 0;
}

const char *wlnk_sysfs_bus_path(const char *device)
{
    const char *rest;

    if (!device || strncmp(device, SYS_DEVICES, strlen(SYS_DEVICES)) != 0)
        return NULL;
    rest = device + strlen(SYS_DEVICES);
    if (rest[0] == '\0' || strcmp(rest, "virtual") == 0 ||
        strncmp(rest, "virtual/", strlen("virtual/")) == 0)
        return NULL;
    return rest;
}

const char *wlnk_sysfs_driver_name(const char *target)
{
    const char *slash;
    const char *name;

    if (!target)
        return NULL;
    slash = strrchr(target, '/');
    name = slash ? slash + 1 : target;
    return name[0] != '\0' ? name : NULL;
}
