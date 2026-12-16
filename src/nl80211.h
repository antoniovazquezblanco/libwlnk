/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_NL80211_H
#define WLNK_NL80211_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Facts about one wiphy, as reported by nl80211.
 */
struct wlnk_nl80211_wiphy {
    uint32_t index; /**< Wiphy index, the number in "phy0". */
    char *name;     /**< Wiphy name, such as "phy0". Never NULL. */
};

/**
 * @brief Lists the wiphys the kernel knows about.
 *
 * Reads every wiphy in one nl80211 dump. If a wiphy is added or removed
 * during the read, the dump is retried a few times.
 *
 * @param out Set to an array of @p n wiphys in increasing index order, or to
 *            NULL when there are none or on failure. Free it with
 *            wlnk_nl80211_wiphy_list_free().
 * @param n Set to the number of wiphys, or to 0 on failure.
 * @return 0 on success, or a negative errno:
 *         - -EINVAL if @p out or @p n is NULL;
 *         - -ENOMEM if an allocation failed;
 *         - -ENOENT if the kernel has no nl80211 (no cfg80211);
 *         - -EPROTO if a reply from the kernel can't be used;
 *         - -EAGAIN if every attempt was interrupted by a wiphy change;
 *         - the kernel's own errno if it reported one, otherwise -EIO.
 */
int wlnk_nl80211_wiphy_list(struct wlnk_nl80211_wiphy **out, size_t *n);

/**
 * @brief Frees a list from wlnk_nl80211_wiphy_list() and sets it to NULL.
 *
 * @param list Address of the list. Passing NULL, or the address of a NULL
 *             list, does nothing.
 * @param n Number of wiphys in the list.
 */
void wlnk_nl80211_wiphy_list_free(struct wlnk_nl80211_wiphy **list, size_t n);

/**
 * @brief Gets one wiphy by its index.
 *
 * @param index Wiphy index, the number in "phy0".
 * @param out Set to the wiphy, or to NULL on failure. Free it with
 *            wlnk_nl80211_wiphy_free().
 * @return 0 on success, or a negative errno:
 *         - -EINVAL if @p out is NULL;
 *         - -ENOMEM if an allocation failed;
 *         - -ENOENT if the kernel has no nl80211 (no cfg80211);
 *         - -ENODEV if no wiphy has this index;
 *         - -EPROTO if the reply from the kernel can't be used;
 *         - the kernel's own errno if it reported one, otherwise -EIO.
 */
int wlnk_nl80211_wiphy_get(uint32_t index, struct wlnk_nl80211_wiphy **out);

/**
 * @brief Gets the wiphy of a network interface.
 *
 * @param ifname Interface name, such as "wlan0".
 * @param out Set to the wiphy, or to NULL on failure. Free it with
 *            wlnk_nl80211_wiphy_free().
 * @return 0 on success, or a negative errno:
 *         - -EINVAL if @p ifname or @p out is NULL;
 *         - -ENOMEM if an allocation failed;
 *         - -ENOENT if the kernel has no nl80211 (no cfg80211);
 *         - -ENODEV if there is no interface with this name, or it is not a
 *           Wi-Fi interface (the kernel says -EINVAL for that);
 *         - -EPROTO if the reply from the kernel can't be used;
 *         - the kernel's own errno if it reported one, otherwise -EIO.
 */
int wlnk_nl80211_wiphy_get_by_ifname(const char *ifname,
                                     struct wlnk_nl80211_wiphy **out);

/**
 * @brief Frees a wiphy from wlnk_nl80211_wiphy_get() and sets it to NULL.
 *
 * @param wiphy Address of the wiphy. Passing NULL, or the address of a NULL
 *              wiphy, does nothing.
 */
void wlnk_nl80211_wiphy_free(struct wlnk_nl80211_wiphy **wiphy);

#endif /* WLNK_NL80211_H */
