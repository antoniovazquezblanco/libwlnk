/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "wlnk.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "export.h"
#include "nl80211.h"
#include "sysfs.h"

struct wlnk_phy {
    uint32_t index;  /**< Wiphy index. */
    char *name;      /**< Wiphy name. */
    char *perm_addr; /**< Permanent MAC, or NULL. */
    char *bus_path;  /**< Bus path, or NULL. */
    char *driver;    /**< Driver name, or NULL. */
};

/**
 * @brief A phy list with its count, ahead of the array handed to callers.
 *
 * Callers see only @c phys. The count lets wlnk_phy_list_free() skip slots
 * that are already NULL instead of stopping at the first one.
 */
struct phy_list {
    size_t n;           /**< Number of slots before the final NULL. */
    wlnk_phy_t *phys[]; /**< The phys, then NULL. */
};

/** @brief Turns a negative errno from an internal layer into a status. */
static wlnk_err_t _err_from_errno(int ret)
{
    switch (ret) {
    case 0:
        return WLNK_OK;
    case -ENOMEM:
        return WLNK_E_NOMEM;
    case -ENOENT:
        return WLNK_E_NOTSUP;
    default:
        return WLNK_E_SYSTEM;
    }
}

static struct phy_list *_list_from_phys(wlnk_phy_t **phys)
{
    return (struct phy_list *)((char *)phys - offsetof(struct phy_list, phys));
}

static void _phy_destroy(wlnk_phy_t *phy)
{
    if (!phy)
        return;
    free(phy->name);
    free(phy->perm_addr);
    free(phy->bus_path);
    free(phy->driver);
    free(phy);
}

/**
 * @brief Makes a phy from a wiphy and its sysfs facts.
 *
 * Takes over the wiphy's name on success. The facts are optional: if sysfs
 * is missing or can't be read, they are NULL.
 *
 * @param wiphy The wiphy, as reported by nl80211.
 * @param out Set to the phy on success.
 * @return 0; -ENODEV if the wiphy changed since nl80211 reported it; or
 *         -ENOMEM.
 */
static int _phy_from_wiphy(struct wlnk_nl80211_wiphy *wiphy, wlnk_phy_t **out)
{
    struct wlnk_sysfs_phy facts;
    wlnk_phy_t *phy;
    int ret;

    ret = wlnk_sysfs_phy_read(wiphy->name, wiphy->index, &facts);
    /* Any other failure leaves the facts NULL: the phy is still good */
    if (ret == -ENODEV || ret == -ENOMEM)
        return ret;

    phy = malloc(sizeof(*phy));
    if (!phy) {
        wlnk_sysfs_phy_clear(&facts);
        return -ENOMEM;
    }
    phy->index = wiphy->index;
    phy->name = wiphy->name;
    wiphy->name = NULL;
    phy->perm_addr = facts.perm_addr;
    phy->bus_path = facts.bus_path;
    phy->driver = facts.driver;
    *out = phy;
    return 0;
}

/**
 * @brief Finishes a lookup: turns the result of a wiphy get into a phy.
 *
 * @param ret What the get returned; -ENODEV means no such phy.
 * @param wiphy The wiphy it returned on success; freed here.
 * @param out Set to the phy on success; left NULL otherwise.
 */
static wlnk_err_t _phy_from_get(int ret, struct wlnk_nl80211_wiphy *wiphy,
                                wlnk_phy_t **out)
{
    if (ret == 0) {
        ret = _phy_from_wiphy(wiphy, out);
        wlnk_nl80211_wiphy_free(&wiphy);
    }
    /* -ENODEV: no such phy, or it changed while it was read */
    if (ret == -ENODEV)
        return WLNK_E_NOTFOUND;
    return _err_from_errno(ret);
}

WLNK_EXPORT wlnk_err_t wlnk_phy_list(wlnk_phy_t ***out, size_t *n)
{
    struct wlnk_nl80211_wiphy *wiphys;
    struct phy_list *list;
    wlnk_phy_t **phys;
    size_t count;
    size_t kept = 0;
    int ret;

    if (!out)
        return WLNK_E_INVAL;
    *out = NULL;
    if (n)
        *n = 0;

    ret = wlnk_nl80211_wiphy_list(&wiphys, &count);
    if (ret < 0)
        return _err_from_errno(ret);

    if (count > (SIZE_MAX - sizeof(*list)) / sizeof(list->phys[0]) - 1) {
        wlnk_nl80211_wiphy_list_free(&wiphys, count);
        return WLNK_E_NOMEM;
    }
    /* calloc: every slot starts NULL, including the final one */
    list = calloc(1, sizeof(*list) + (count + 1) * sizeof(list->phys[0]));
    if (!list) {
        wlnk_nl80211_wiphy_list_free(&wiphys, count);
        return WLNK_E_NOMEM;
    }
    list->n = count;
    phys = list->phys;

    /* A phy that changed since the dump is left out */
    for (size_t i = 0; i < count; i++) {
        ret = _phy_from_wiphy(&wiphys[i], &list->phys[kept]);
        if (ret == -ENODEV)
            continue;
        if (ret < 0) {
            wlnk_nl80211_wiphy_list_free(&wiphys, count);
            wlnk_phy_list_free(&phys);
            return _err_from_errno(ret);
        }
        kept++;
    }
    wlnk_nl80211_wiphy_list_free(&wiphys, count);

    *out = phys;
    if (n)
        *n = kept;
    return WLNK_OK;
}

WLNK_EXPORT void wlnk_phy_list_free(wlnk_phy_t ***phys)
{
    struct phy_list *list;

    if (!phys || !*phys)
        return;
    list = _list_from_phys(*phys);
    for (size_t i = 0; i < list->n; i++)
        _phy_destroy(list->phys[i]);
    free(list);
    *phys = NULL;
}

WLNK_EXPORT wlnk_err_t wlnk_phy_by_index(uint32_t index, wlnk_phy_t **out)
{
    struct wlnk_nl80211_wiphy *wiphy;
    int ret;

    if (!out)
        return WLNK_E_INVAL;
    *out = NULL;

    ret = wlnk_nl80211_wiphy_get(index, &wiphy);
    return _phy_from_get(ret, wiphy, out);
}

WLNK_EXPORT wlnk_err_t wlnk_phy_by_ifname(const char *ifname, wlnk_phy_t **out)
{
    struct wlnk_nl80211_wiphy *wiphy;
    int ret;

    if (!out)
        return WLNK_E_INVAL;
    *out = NULL;
    if (!ifname)
        return WLNK_E_INVAL;

    ret = wlnk_nl80211_wiphy_get_by_ifname(ifname, &wiphy);
    return _phy_from_get(ret, wiphy, out);
}

WLNK_EXPORT wlnk_err_t wlnk_phy_by_name(const char *name, wlnk_phy_t **out)
{
    struct wlnk_nl80211_wiphy *wiphys;
    wlnk_err_t err = WLNK_E_NOTFOUND;
    size_t count;
    int ret;

    if (!out)
        return WLNK_E_INVAL;
    *out = NULL;
    if (!name)
        return WLNK_E_INVAL;

    /* nl80211 has no lookup by name: list every wiphy and pick one */
    ret = wlnk_nl80211_wiphy_list(&wiphys, &count);
    if (ret < 0)
        return _err_from_errno(ret);
    for (size_t i = 0; i < count; i++) {
        if (strcmp(wiphys[i].name, name) != 0)
            continue;
        ret = _phy_from_wiphy(&wiphys[i], out);
        if (ret != -ENODEV)
            err = _err_from_errno(ret);
        break;
    }
    wlnk_nl80211_wiphy_list_free(&wiphys, count);
    return err;
}

WLNK_EXPORT void wlnk_phy_free(wlnk_phy_t **phy)
{
    if (!phy)
        return;
    _phy_destroy(*phy);
    *phy = NULL;
}

WLNK_EXPORT uint32_t wlnk_phy_index(const wlnk_phy_t *phy)
{
    return phy->index;
}

WLNK_EXPORT const char *wlnk_phy_name(const wlnk_phy_t *phy)
{
    return phy->name;
}

WLNK_EXPORT const char *wlnk_phy_perm_addr(const wlnk_phy_t *phy)
{
    return phy->perm_addr;
}

WLNK_EXPORT const char *wlnk_phy_bus_path(const wlnk_phy_t *phy)
{
    return phy->bus_path;
}

WLNK_EXPORT const char *wlnk_phy_driver(const wlnk_phy_t *phy)
{
    return phy->driver;
}
