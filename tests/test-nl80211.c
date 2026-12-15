/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include <errno.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>

#include "nl80211.h"

static void test_list_rejects_null(void **state)
{
    struct wlnk_nl80211_wiphy *list = NULL;
    size_t n = 0;

    (void)state;

    assert_int_equal(wlnk_nl80211_wiphy_list(NULL, &n), -EINVAL);
    assert_int_equal(wlnk_nl80211_wiphy_list(&list, NULL), -EINVAL);
    assert_null(list);
}

static void test_list_is_well_formed(void **state)
{
    struct wlnk_nl80211_wiphy *list;
    size_t n;
    int ret;

    (void)state;

    ret = wlnk_nl80211_wiphy_list(&list, &n);
    if (ret == -ENOENT) {
        /* No cfg80211 in this kernel: nothing to check */
        assert_null(list);
        assert_int_equal(n, 0);
        skip();
    }
    assert_int_equal(ret, 0);

    if (n == 0)
        assert_null(list);
    for (size_t i = 0; i < n; i++) {
        assert_non_null(list[i].name);
        assert_true(list[i].name[0] != '\0');
        if (i > 0)
            assert_true(list[i - 1].index < list[i].index);
    }

    wlnk_nl80211_wiphy_list_free(&list, n);
    assert_null(list);
}

static void test_free_accepts_null(void **state)
{
    struct wlnk_nl80211_wiphy *list = NULL;

    (void)state;

    wlnk_nl80211_wiphy_list_free(NULL, 0);
    wlnk_nl80211_wiphy_list_free(&list, 0);
    assert_null(list);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_list_rejects_null),
        cmocka_unit_test(test_list_is_well_formed),
        cmocka_unit_test(test_free_accepts_null),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
