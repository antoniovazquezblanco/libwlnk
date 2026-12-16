/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

/*
 * A stand-in for the sysfs read in src/sysfs.c with scripted answers, so
 * the code above it can be tested without a kernel.
 */

#include "fake-sysfs.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "sysfs.h"

static int fake_ret;
static const struct fake_sysfs_phy *fake_phys;
static size_t fake_n;
static unsigned int fake_calls;

void fake_sysfs_set(int ret, const struct fake_sysfs_phy *phys, size_t n)
{
    fake_ret = ret;
    fake_phys = phys;
    fake_n = n;
    fake_calls = 0;
}

unsigned int fake_sysfs_calls(void)
{
    return fake_calls;
}

/** @brief Copies @p src into @p dst, keeping NULL as NULL. */
static int _dup(char **dst, const char *src)
{
    if (!src)
        return 0;
    *dst = strdup(src);
    return *dst ? 0 : -ENOMEM;
}

int wlnk_sysfs_phy_read(const char *name, uint32_t index,
                        struct wlnk_sysfs_phy *out)
{
    const struct fake_sysfs_phy *phy = NULL;

    fake_calls++;
    if (!out)
        return -EINVAL;
    out->perm_addr = NULL;
    out->bus_path = NULL;
    out->driver = NULL;
    if (!name)
        return -EINVAL;
    if (fake_ret < 0)
        return fake_ret;
    if (!fake_phys)
        return 0;

    for (size_t i = 0; i < fake_n && !phy; i++)
        if (fake_phys[i].index == index && strcmp(fake_phys[i].name, name) == 0)
            phy = &fake_phys[i];
    if (!phy)
        return -ENODEV;
    if (phy->ret < 0)
        return phy->ret;

    if (_dup(&out->perm_addr, phy->perm_addr) < 0 ||
        _dup(&out->bus_path, phy->bus_path) < 0 ||
        _dup(&out->driver, phy->driver) < 0) {
        wlnk_sysfs_phy_clear(out);
        return -ENOMEM;
    }
    return 0;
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
