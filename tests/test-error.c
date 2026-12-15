/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>

#include "wlnk.h"

static void test_strerror_ok(void **state)
{
    (void)state;

    assert_non_null(wlnk_strerror(WLNK_OK));
    assert_string_equal(wlnk_strerror(WLNK_OK), "Success");
}

static void test_strerror_unknown(void **state)
{
    (void)state;

    assert_non_null(wlnk_strerror((wlnk_err_t)-1000));
    assert_non_null(wlnk_strerror((wlnk_err_t)1000));
    assert_string_not_equal(wlnk_strerror((wlnk_err_t)-1000),
                            wlnk_strerror(WLNK_OK));
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_strerror_ok),
        cmocka_unit_test(test_strerror_unknown),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
