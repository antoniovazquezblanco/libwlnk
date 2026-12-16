/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_SYSFS_H
#define WLNK_SYSFS_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Facts about one wiphy, as read from sysfs.
 *
 * Each field is NULL when the value isn't available.
 */
struct wlnk_sysfs_phy {
    /** Permanent MAC, such as "00:02:72:81:1e:4b". NULL if missing or all
     *  zero. */
    char *perm_addr;
    /** Device path under /sys/devices, such as
     *  "pci0000:00/0000:00:06.0/usb1/1-2/1-2:1.0". NULL for virtual
     *  devices, such as mac80211_hwsim. */
    char *bus_path;
    /** Driver name, such as "zd1211rw". NULL if no driver is bound. */
    char *driver;
};

/**
 * @brief Reads the sysfs facts of a wiphy.
 *
 * Reads /sys/class/ieee80211/<name>/ and checks that its index matches
 * @p index, so the facts never belong to another wiphy that took the name.
 *
 * @param name Wiphy name, as reported by nl80211.
 * @param index Wiphy index, as reported by nl80211.
 * @param out Filled with the facts, or with NULLs on failure. Free them
 *            with wlnk_sysfs_phy_clear().
 * @return 0 on success, or a negative errno:
 *         - -EINVAL if @p name or @p out is NULL;
 *         - -ENOMEM if an allocation failed;
 *         - -ENOENT if there is no /sys/class/ieee80211 (sysfs not
 *           mounted, or no cfg80211);
 *         - -ENODEV if the wiphy changed: no directory with this name, or
 *           its index differs;
 *         - another errno if the index can't be read.
 */
int wlnk_sysfs_phy_read(const char *name, uint32_t index,
                        struct wlnk_sysfs_phy *out);

/**
 * @brief Frees the facts and sets every field to NULL.
 *
 * @param phy The facts. Passing NULL does nothing.
 */
void wlnk_sysfs_phy_clear(struct wlnk_sysfs_phy *phy);

/*
 * Parsing helpers. They do no I/O, so tests call them directly with
 * crafted input.
 */

/** @brief Length of a MAC in text, "xx:xx:xx:xx:xx:xx", with the NUL. */
#define WLNK_SYSFS_MAC_LEN 18

/**
 * @brief Checks that a wiphy name can be used as a sysfs directory name.
 *
 * @return 1 if @p name is non-empty, isn't "." or "..", and has no '/'.
 *         0 otherwise.
 */
int wlnk_sysfs_name_ok(const char *name);

/**
 * @brief Parses the content of a sysfs index file, such as "3\n".
 *
 * @param text Decimal digits, optionally followed by one newline.
 * @param out Set to the index on success.
 * @return 0, or -EINVAL if @p text isn't a valid uint32_t.
 */
int wlnk_sysfs_parse_index(const char *text, uint32_t *out);

/**
 * @brief Parses the content of a sysfs macaddress file.
 *
 * @param text Such as "00:02:72:81:1E:4B\n": six pairs of hex digits
 *             separated by ':', optionally followed by one newline.
 * @param out Set to the MAC in lowercase, such as "00:02:72:81:1e:4b".
 * @return 0; -EINVAL if @p text isn't a MAC; -ENODATA if it is all zero.
 */
int wlnk_sysfs_parse_mac(const char *text, char out[WLNK_SYSFS_MAC_LEN]);

/**
 * @brief Finds the bus path in the resolved path of a wiphy's device.
 *
 * @param device Absolute path, such as
 *               "/sys/devices/pci0000:00/0000:00:06.0/usb1/1-2/1-2:1.0".
 * @return A pointer into @p device just past "/sys/devices/", or NULL if
 *         it isn't under /sys/devices or is under /sys/devices/virtual.
 */
const char *wlnk_sysfs_bus_path(const char *device);

/**
 * @brief Finds the driver name in the target of a driver link.
 *
 * @param target Such as "../../../../bus/usb/drivers/zd1211rw".
 * @return A pointer into @p target to its last part, or NULL if that part
 *         is empty.
 */
const char *wlnk_sysfs_driver_name(const char *target);

#endif /* WLNK_SYSFS_H */
