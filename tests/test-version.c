/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <cmocka.h>

#include "version.h"
#include "wlnk.h"

static void test_version_matches_build(void **state)
{
    (void)state;

    assert_non_null(wlnk_version());
    assert_string_equal(wlnk_version(), WLNK_VERSION);
}

static void test_version_starts_with_x_y_z(void **state)
{
    unsigned int major, minor, patch;

    (void)state;

    assert_int_equal(sscanf(wlnk_version(), "%u.%u.%u", &major, &minor,
                            &patch),
                     3);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_version_matches_build),
        cmocka_unit_test(test_version_starts_with_x_y_z),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
