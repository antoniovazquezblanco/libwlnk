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

static void test_list_is_well_formed(void **state)
{
    wlnk_phy_t **phys;
    size_t n = 99;
    size_t count = 0;
    wlnk_err_t err;

    (void)state;

    err = wlnk_phy_list(&phys, &n);
    if (err == WLNK_E_NOTSUP) {
        /* No cfg80211 in this kernel: nothing to check */
        assert_null(phys);
        assert_int_equal(n, 0);
        skip();
    }
    assert_int_equal(err, WLNK_OK);
    assert_non_null(phys);

    for (wlnk_phy_t **p = phys; *p; p++, count++) {
        assert_true(wlnk_phy_name(*p)[0] != '\0');
        if (p > phys)
            assert_true(wlnk_phy_index(p[-1]) < wlnk_phy_index(*p));
    }
    assert_int_equal(count, n);

    wlnk_phy_list_free(&phys);
    assert_null(phys);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_list_is_well_formed),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
