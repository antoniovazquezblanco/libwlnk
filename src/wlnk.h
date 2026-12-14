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

#ifdef __cplusplus
}
#endif

#endif /* WLNK_H */
