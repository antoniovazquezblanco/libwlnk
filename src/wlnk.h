/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_H
#define WLNK_H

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
    WLNK_OK = 0,        /**< Success. */
    WLNK_E_INVAL = -1,  /**< An argument is invalid. */
    WLNK_E_NOMEM = -2,  /**< Out of memory. */
    WLNK_E_NOTSUP = -3, /**< The kernel has no nl80211 (no cfg80211). */
    WLNK_E_SYSTEM = -4, /**< The kernel or the system reported a failure. */
} wlnk_err_t;

/**
 * @brief Describes a status code.
 *
 * @param err A status code returned by a libwlnk operation.
 * @return A static English string, such as "Success". Never NULL, also for
 *         unknown codes. Do not free it.
 */
const char *wlnk_strerror(wlnk_err_t err);

#ifdef __cplusplus
}
#endif

#endif /* WLNK_H */
