/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#ifndef WLNK_EXPORT_H
#define WLNK_EXPORT_H

/**
 * @brief Exports a function from the shared library.
 *
 * Apply it to the definition of every public function.
 */
#define WLNK_EXPORT __attribute__((visibility("default")))

#endif /* WLNK_EXPORT_H */
