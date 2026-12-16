/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_FAKE_SYSFS_H
#define WLNK_FAKE_SYSFS_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief The sysfs facts the fake layer reports for one wiphy.
 */
struct fake_sysfs_phy {
    const char *name;      /**< Wiphy name it answers to. */
    uint32_t index;        /**< Wiphy index it answers to. */
    int ret;               /**< 0, or a negative errno to fail with. */
    const char *perm_addr; /**< Permanent MAC, or NULL. */
    const char *bus_path;  /**< Bus path, or NULL. */
    const char *driver;    /**< Driver name, or NULL. */
};

/**
 * @brief Sets what the next wlnk_sysfs_phy_read() calls return.
 *
 * - @p ret < 0: every read fails with it.
 * - @p phys NULL: every read succeeds with all facts NULL. This is the
 *   state before any call.
 * - Otherwise a read answers from the entry with the same name and index,
 *   or fails with -ENODEV if there is none, as if the wiphy changed.
 *
 * @param ret 0, or a negative errno for every read.
 * @param phys The entries; may be NULL.
 * @param n Number of entries.
 */
void fake_sysfs_set(int ret, const struct fake_sysfs_phy *phys, size_t n);

/**
 * @brief Returns how many times wlnk_sysfs_phy_read() was called since the
 *        last fake_sysfs_set().
 */
unsigned int fake_sysfs_calls(void);

#endif /* WLNK_FAKE_SYSFS_H */
