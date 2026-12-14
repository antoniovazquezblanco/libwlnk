/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "wlnk.h"

#include "export.h"
#include "version.h"

WLNK_EXPORT const char *wlnk_version(void)
{
    return WLNK_VERSION;
}
