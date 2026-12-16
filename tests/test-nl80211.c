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

static void test_get_rejects_null(void **state)
{
    (void)state;

    assert_int_equal(wlnk_nl80211_wiphy_get(0, NULL), -EINVAL);
}

static void test_get_matches_list(void **state)
{
    struct wlnk_nl80211_wiphy *list;
    size_t n;
    int ret;

    (void)state;

    ret = wlnk_nl80211_wiphy_list(&list, &n);
    if (ret == -ENOENT)
        skip();
    assert_int_equal(ret, 0);

    for (size_t i = 0; i < n; i++) {
        struct wlnk_nl80211_wiphy *wiphy;

        assert_int_equal(wlnk_nl80211_wiphy_get(list[i].index, &wiphy), 0);
        assert_non_null(wiphy);
        assert_int_equal(wiphy->index, list[i].index);
        assert_string_equal(wiphy->name, list[i].name);
        wlnk_nl80211_wiphy_free(&wiphy);
        assert_null(wiphy);
    }

    wlnk_nl80211_wiphy_list_free(&list, n);
}

static void test_get_missing_index(void **state)
{
    struct wlnk_nl80211_wiphy *list;
    struct wlnk_nl80211_wiphy *wiphy = (struct wlnk_nl80211_wiphy *)&wiphy;
    uint32_t missing = 0;
    size_t n;
    int ret;

    (void)state;

    ret = wlnk_nl80211_wiphy_list(&list, &n);
    if (ret == -ENOENT)
        skip();
    assert_int_equal(ret, 0);
    /* The list is sorted, so one past the last index is unused */
    if (n > 0)
        missing = list[n - 1].index + 1;
    wlnk_nl80211_wiphy_list_free(&list, n);

    assert_int_equal(wlnk_nl80211_wiphy_get(missing, &wiphy), -ENODEV);
    assert_null(wiphy);
}

static void test_wiphy_free_accepts_null(void **state)
{
    struct wlnk_nl80211_wiphy *wiphy = NULL;

    (void)state;

    wlnk_nl80211_wiphy_free(NULL);
    wlnk_nl80211_wiphy_free(&wiphy);
    assert_null(wiphy);
}

static void test_get_by_ifname_rejects_null(void **state)
{
    struct wlnk_nl80211_wiphy *wiphy;

    (void)state;

    assert_int_equal(wlnk_nl80211_wiphy_get_by_ifname(NULL, &wiphy), -EINVAL);
    assert_int_equal(wlnk_nl80211_wiphy_get_by_ifname("lo", NULL), -EINVAL);
}

static void test_get_by_ifname_missing(void **state)
{
    static struct wlnk_nl80211_wiphy not_null;
    struct wlnk_nl80211_wiphy *wiphy = &not_null;

    (void)state;

    assert_int_equal(wlnk_nl80211_wiphy_get_by_ifname("wlnk-none0", &wiphy),
                     -ENODEV);
    assert_null(wiphy);
}

static void test_get_by_ifname_not_wifi(void **state)
{
    static struct wlnk_nl80211_wiphy not_null;
    struct wlnk_nl80211_wiphy *wiphy = &not_null;
    int ret;

    (void)state;

    /* The loopback interface exists everywhere and is never Wi-Fi */
    ret = wlnk_nl80211_wiphy_get_by_ifname("lo", &wiphy);
    if (ret == -ENOENT)
        skip();
    assert_int_equal(ret, -ENODEV);
    assert_null(wiphy);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_list_rejects_null),
        cmocka_unit_test(test_list_is_well_formed),
        cmocka_unit_test(test_free_accepts_null),
        cmocka_unit_test(test_get_rejects_null),
        cmocka_unit_test(test_get_matches_list),
        cmocka_unit_test(test_get_missing_index),
        cmocka_unit_test(test_wiphy_free_accepts_null),
        cmocka_unit_test(test_get_by_ifname_rejects_null),
        cmocka_unit_test(test_get_by_ifname_missing),
        cmocka_unit_test(test_get_by_ifname_not_wifi),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
