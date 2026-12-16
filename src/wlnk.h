/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_H
#define WLNK_H

#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
/**
 * @brief Makes the compiler warn when the result of a function is ignored.
 *
 * Applied to every operation that returns a ::wlnk_err_t.
 */
#define WLNK_MUST_CHECK __attribute__((warn_unused_result))
/**
 * @brief Makes the compiler warn when NULL is passed to a pointer argument.
 *
 * Applied to getters, which can't fail and don't check their argument.
 */
#define WLNK_NONNULL    __attribute__((nonnull))
#else
#define WLNK_MUST_CHECK
#define WLNK_NONNULL
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Returns the version of the libwlnk library in use.
 *
 * This is the version of the library loaded at run time, which can differ
 * from the one the program was built against.
 *
 * @return A static string such as "1.4.2". Never NULL; do not free it.
 */
const char *wlnk_version(void);

/**
 * @brief Status codes returned by libwlnk operations.
 *
 * An operation returns ::WLNK_OK on success or a negative code on failure,
 * never a positive value. New codes may be added in any minor release, so
 * treat any code you don't know as a failure.
 */
typedef enum wlnk_err {
    WLNK_OK = 0,          /**< Success. */
    WLNK_E_INVAL = -1,    /**< An argument is invalid. */
    WLNK_E_NOMEM = -2,    /**< Out of memory. */
    WLNK_E_NOTSUP = -3,   /**< The kernel has no nl80211 (no cfg80211). */
    WLNK_E_SYSTEM = -4,   /**< The kernel or the system reported a failure. */
    WLNK_E_NOTFOUND = -5, /**< No such phy or interface. */
} wlnk_err_t;

/**
 * @brief Describes a status code.
 *
 * @param err A status code returned by a libwlnk operation.
 * @return A static English string, such as "Success". Never NULL, also for
 *         unknown codes. Do not free it.
 */
const char *wlnk_strerror(wlnk_err_t err);

/**
 * @brief A Wi-Fi device as the kernel sees it (a wiphy), such as "phy0".
 *
 * Opaque: read it through the wlnk_phy_*() getters. A phy is a snapshot taken
 * when it was listed; it doesn't change afterwards.
 */
typedef struct wlnk_phy wlnk_phy_t;

/**
 * @brief Lists the phys the kernel knows about.
 *
 * Needs no privileges. The phys in the list belong to the list: don't free
 * them one by one.
 *
 * @param out Set to a NULL-terminated array of phys in increasing index
 *            order, or to NULL on failure. Free it with wlnk_phy_list_free().
 * @param n If not NULL, set to the number of phys, or to 0 on failure.
 * @return ::WLNK_OK, also when there are no phys; ::WLNK_E_INVAL if @p out is
 *         NULL; ::WLNK_E_NOMEM; ::WLNK_E_NOTSUP if the kernel has no nl80211;
 *         or ::WLNK_E_SYSTEM.
 */
WLNK_MUST_CHECK wlnk_err_t wlnk_phy_list(wlnk_phy_t ***out, size_t *n);

/**
 * @brief Frees a list from wlnk_phy_list() and every phy in it.
 *
 * @param phys Address of the list; set to NULL. Passing NULL, or the address
 *             of a NULL list, does nothing.
 */
void wlnk_phy_list_free(wlnk_phy_t ***phys);

/**
 * @brief Looks a phy up by its index.
 *
 * Needs no privileges. Asks the kernel about this phy only.
 *
 * @param index The phy index, the number in "phy0".
 * @param out Set to the phy, or to NULL on failure. Free it with
 *            wlnk_phy_free().
 * @return ::WLNK_OK; ::WLNK_E_INVAL if @p out is NULL; ::WLNK_E_NOTFOUND if
 *         no phy has this index; ::WLNK_E_NOMEM; ::WLNK_E_NOTSUP if the
 *         kernel has no nl80211; or ::WLNK_E_SYSTEM.
 */
WLNK_MUST_CHECK wlnk_err_t wlnk_phy_by_index(uint32_t index, wlnk_phy_t **out);

/**
 * @brief Looks up the phy of a network interface.
 *
 * Needs no privileges. Asks the kernel about this interface only.
 *
 * @param ifname The interface name, such as "wlan0".
 * @param out Set to the phy, or to NULL on failure. Free it with
 *            wlnk_phy_free().
 * @return ::WLNK_OK; ::WLNK_E_INVAL if @p ifname or @p out is NULL;
 *         ::WLNK_E_NOTFOUND if there is no interface with this name or it is
 *         not a Wi-Fi interface; ::WLNK_E_NOMEM; ::WLNK_E_NOTSUP if the
 *         kernel has no nl80211; or ::WLNK_E_SYSTEM.
 */
WLNK_MUST_CHECK wlnk_err_t wlnk_phy_by_ifname(const char *ifname,
                                              wlnk_phy_t **out);

/**
 * @brief Looks a phy up by its name.
 *
 * Needs no privileges. nl80211 can't look a phy up by name, so this lists
 * every phy and picks the one with this name.
 *
 * @param name The phy name, such as "phy0".
 * @param out Set to the phy, or to NULL on failure. Free it with
 *            wlnk_phy_free().
 * @return ::WLNK_OK; ::WLNK_E_INVAL if @p name or @p out is NULL;
 *         ::WLNK_E_NOTFOUND if no phy has this name; ::WLNK_E_NOMEM;
 *         ::WLNK_E_NOTSUP if the kernel has no nl80211; or ::WLNK_E_SYSTEM.
 */
WLNK_MUST_CHECK wlnk_err_t wlnk_phy_by_name(const char *name, wlnk_phy_t **out);

/**
 * @brief Frees a phy.
 *
 * Meant for phys from the lookups. A phy in a list belongs to the list; if
 * it is freed anyway through its slot, as in wlnk_phy_free(&phys[i]), the
 * slot becomes NULL and wlnk_phy_list_free() skips it.
 *
 * @param phy Address of the phy; set to NULL. Passing NULL, or the address
 *            of a NULL phy, does nothing.
 */
void wlnk_phy_free(wlnk_phy_t **phy);

/**
 * @brief Returns the index of a phy, the number in "phy0".
 *
 * @param phy A phy. Must not be NULL.
 * @return The wiphy index.
 */
WLNK_NONNULL uint32_t wlnk_phy_index(const wlnk_phy_t *phy);

/**
 * @brief Returns the name of a phy, such as "phy0".
 *
 * @param phy A phy. Must not be NULL.
 * @return The name, owned by the phy. Never NULL.
 */
WLNK_NONNULL const char *wlnk_phy_name(const wlnk_phy_t *phy);

#ifdef __cplusplus
}
#endif

#endif /* WLNK_H */
