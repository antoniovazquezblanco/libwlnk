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
    }
    return "Unknown error";
}
