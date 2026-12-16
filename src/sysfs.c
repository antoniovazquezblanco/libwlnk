/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "sysfs.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/** @brief Where the kernel keeps every device in sysfs. */
#define SYS_DEVICES "/sys/devices/"

/** @brief Where sysfs lists the wiphys by name. */
#define SYS_IEEE80211 "/sys/class/ieee80211"

/** @brief Big enough for any sysfs file we read: an index or a MAC. */
#define SMALL_FILE 32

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

/**
 * @brief Reads a small sysfs file into @p buf as a string.
 *
 * Content that doesn't fit is cut, which later makes parsing fail.
 *
 * @return 0 or a negative errno.
 */
static int _read_small(int dir, const char *file, char *buf, size_t size)
{
    ssize_t n;
    int fd;

    fd = openat(dir, file, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return -errno;
    do
        n = read(fd, buf, size - 1);
    while (n < 0 && errno == EINTR);
    if (n < 0) {
        int err = -errno;

        close(fd);
        return err;
    }
    close(fd);
    buf[n] = '\0';
    return 0;
}

/**
 * @brief Reads the index in a wiphy directory and compares it.
 *
 * @return 0 if it is @p index; -ENODEV if it differs or the directory is
 *         gone; another negative errno if it can't be read.
 */
static int _check_index(int dir, uint32_t index)
{
    char buf[SMALL_FILE];
    uint32_t found;
    int ret;

    ret = _read_small(dir, "index", buf, sizeof(buf));
    if (ret == -ENOENT)
        return -ENODEV;
    if (ret < 0)
        return ret;
    if (wlnk_sysfs_parse_index(buf, &found) < 0)
        return -EIO;
    return found == index ? 0 : -ENODEV;
}

/** @brief Reads the permanent MAC; leaves it NULL when not available. */
static int _read_perm_addr(int dir, struct wlnk_sysfs_phy *out)
{
    char buf[SMALL_FILE];
    char mac[WLNK_SYSFS_MAC_LEN];

    if (_read_small(dir, "macaddress", buf, sizeof(buf)) < 0 ||
        wlnk_sysfs_parse_mac(buf, mac) < 0)
        return 0;
    out->perm_addr = strdup(mac);
    return out->perm_addr ? 0 : -ENOMEM;
}

/** @brief Reads the driver name; leaves it NULL when not available. */
static int _read_driver(int dir, struct wlnk_sysfs_phy *out)
{
    char target[PATH_MAX];
    const char *name;
    ssize_t n;

    n = readlinkat(dir, "device/driver", target, sizeof(target) - 1);
    if (n < 0)
        return 0;
    target[n] = '\0';
    name = wlnk_sysfs_driver_name(target);
    if (!name)
        return 0;
    out->driver = strdup(name);
    return out->driver ? 0 : -ENOMEM;
}

/**
 * @brief Reads the bus path; leaves it NULL when not available.
 *
 * The device path is resolved by name, so it is checked afterwards: the
 * wiphy must still sit under it with the same index.
 *
 * @return 0, -ENOMEM, or -ENODEV if the wiphy changed meanwhile.
 */
static int _read_bus_path(const char *name, uint32_t index,
                          struct wlnk_sysfs_phy *out)
{
    char path[PATH_MAX];
    char device[PATH_MAX];
    const char *bus;
    int dir;
    int ret;

    if (snprintf(path, sizeof(path), "%s/%s/device", SYS_IEEE80211, name) >=
            (int)sizeof(path) ||
        !realpath(path, device))
        return 0;
    bus = wlnk_sysfs_bus_path(device);
    if (!bus)
        return 0;

    if (snprintf(path, sizeof(path), "%s/ieee80211/%s", device, name) >=
        (int)sizeof(path))
        return 0;
    dir = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir < 0)
        return -ENODEV;
    ret = _check_index(dir, index);
    close(dir);
    if (ret < 0)
        return -ENODEV;

    out->bus_path = strdup(bus);
    return out->bus_path ? 0 : -ENOMEM;
}

int wlnk_sysfs_phy_read(const char *name, uint32_t index,
                        struct wlnk_sysfs_phy *out)
{
    int class_dir;
    int dir;
    int ret;

    if (!out)
        return -EINVAL;
    out->perm_addr = NULL;
    out->bus_path = NULL;
    out->driver = NULL;
    if (!name)
        return -EINVAL;

    class_dir = open(SYS_IEEE80211, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (class_dir < 0)
        return -errno;
    if (!wlnk_sysfs_name_ok(name)) {
        close(class_dir);
        return -ENODEV;
    }
    /* The MAC and driver are read through this directory, so they come
     * from the wiphy whose index is checked first. The bus path is
     * resolved by name and checked on its own */
    dir = openat(class_dir, name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    ret = dir < 0 ? -errno : 0;
    close(class_dir);
    if (ret == -ENOENT)
        return -ENODEV;
    if (ret < 0)
        return ret;

    ret = _check_index(dir, index);
    if (ret == 0)
        ret = _read_perm_addr(dir, out);
    if (ret == 0)
        ret = _read_driver(dir, out);
    close(dir);
    if (ret == 0)
        ret = _read_bus_path(name, index, out);

    if (ret < 0)
        wlnk_sysfs_phy_clear(out);
    return ret;
}

void wlnk_sysfs_phy_clear(struct wlnk_sysfs_phy *phy)
{
    if (!phy)
        return;
    free(phy->perm_addr);
    free(phy->bus_path);
    free(phy->driver);
    phy->perm_addr = NULL;
    phy->bus_path = NULL;
    phy->driver = NULL;
}
