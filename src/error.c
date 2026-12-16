/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "wlnk.h"

#include "export.h"

WLNK_EXPORT const char *wlnk_strerror(wlnk_err_t err)
{
    switch (err) {
    case WLNK_OK:
        return "Success";
    case WLNK_E_INVAL:
        return "Invalid argument";
    case WLNK_E_NOMEM:
        return "Out of memory";
    case WLNK_E_NOTSUP:
        return "Wi-Fi is not supported by the kernel";
    case WLNK_E_SYSTEM:
        return "System error";
    case WLNK_E_NOTFOUND:
        return "Not found";
    }
    return "Unknown error";
}
