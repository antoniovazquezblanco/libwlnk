/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_FAKE_NL80211_H
#define WLNK_FAKE_NL80211_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief A wiphy the fake nl80211 layer reports.
 */
struct fake_wiphy {
    uint32_t index;     /**< Wiphy index. */
    const char *name;   /**< Wiphy name; copied when listed. */
    const char *ifname; /**< An interface on this wiphy, or NULL. */
};

/**
 * @brief Sets what the next wlnk_nl80211_wiphy_list(),
 *        wlnk_nl80211_wiphy_get() and wlnk_nl80211_wiphy_get_by_ifname()
 *        calls return.
 *
 * A get returns the wiphy with the asked index or interface, or -ENODEV if
 * there is none.
 *
 * @param ret 0 to succeed, or a negative errno to fail with.
 * @param wiphys The wiphys to report on success; may be NULL if @p n is 0.
 * @param n Number of wiphys.
 */
void fake_nl80211_set(int ret, const struct fake_wiphy *wiphys, size_t n);

/**
 * @brief Returns how many times the fake nl80211 functions were called since
 *        the last fake_nl80211_set().
 */
unsigned int fake_nl80211_calls(void);

#endif /* WLNK_FAKE_NL80211_H */
