/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

/*
 * A stand-in for src/nl80211.c with scripted answers, so the code above it
 * can be tested without a kernel.
 */

#include "fake-nl80211.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "nl80211.h"

static int fake_ret;
static const struct fake_wiphy *fake_wiphys;
static size_t fake_n;
static unsigned int fake_calls;

void fake_nl80211_set(int ret, const struct fake_wiphy *wiphys, size_t n)
{
    fake_ret = ret;
    fake_wiphys = wiphys;
    fake_n = n;
    fake_calls = 0;
}

unsigned int fake_nl80211_calls(void)
{
    return fake_calls;
}

int wlnk_nl80211_wiphy_list(struct wlnk_nl80211_wiphy **out, size_t *n)
{
    struct wlnk_nl80211_wiphy *list;

    fake_calls++;
    if (!out || !n)
        return -EINVAL;
    *out = NULL;
    *n = 0;
    if (fake_ret < 0)
        return fake_ret;
    if (fake_n == 0)
        return 0;

    list = calloc(fake_n, sizeof(*list));
    if (!list)
        return -ENOMEM;
    for (size_t i = 0; i < fake_n; i++) {
        list[i].index = fake_wiphys[i].index;
        list[i].name = strdup(fake_wiphys[i].name);
        if (!list[i].name) {
            wlnk_nl80211_wiphy_list_free(&list, i);
            return -ENOMEM;
        }
    }
    *out = list;
    *n = fake_n;
    return 0;
}

void wlnk_nl80211_wiphy_list_free(struct wlnk_nl80211_wiphy **list, size_t n)
{
    if (!list || !*list)
        return;
    for (size_t i = 0; i < n; i++)
        free((*list)[i].name);
    free(*list);
    *list = NULL;
}

/** @brief Returns a copy of scripted wiphy @p i in @p out. */
static int _copy(size_t i, struct wlnk_nl80211_wiphy **out)
{
    struct wlnk_nl80211_wiphy *wiphy = calloc(1, sizeof(*wiphy));

    if (!wiphy)
        return -ENOMEM;
    wiphy->index = fake_wiphys[i].index;
    wiphy->name = strdup(fake_wiphys[i].name);
    if (!wiphy->name) {
        free(wiphy);
        return -ENOMEM;
    }
    *out = wiphy;
    return 0;
}

int wlnk_nl80211_wiphy_get(uint32_t index, struct wlnk_nl80211_wiphy **out)
{
    fake_calls++;
    if (!out)
        return -EINVAL;
    *out = NULL;
    if (fake_ret < 0)
        return fake_ret;

    for (size_t i = 0; i < fake_n; i++)
        if (fake_wiphys[i].index == index)
            return _copy(i, out);
    return -ENODEV;
}

int wlnk_nl80211_wiphy_get_by_ifname(const char *ifname,
                                     struct wlnk_nl80211_wiphy **out)
{
    fake_calls++;
    if (!ifname || !out)
        return -EINVAL;
    *out = NULL;
    if (fake_ret < 0)
        return fake_ret;

    for (size_t i = 0; i < fake_n; i++)
        if (fake_wiphys[i].ifname && strcmp(fake_wiphys[i].ifname, ifname) == 0)
            return _copy(i, out);
    return -ENODEV;
}

void wlnk_nl80211_wiphy_free(struct wlnk_nl80211_wiphy **wiphy)
{
    wlnk_nl80211_wiphy_list_free(wiphy, 1);
}
