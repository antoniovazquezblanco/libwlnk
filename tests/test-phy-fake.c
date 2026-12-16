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

#include "fake-nl80211.h"
#include "wlnk.h"

static void test_list_rejects_null_out(void **state)
{
    size_t n = 99;

    (void)state;

    fake_nl80211_set(0, NULL, 0);
    assert_int_equal(wlnk_phy_list(NULL, &n), WLNK_E_INVAL);
    assert_int_equal(fake_nl80211_calls(), 0);
}

static void test_list_empty(void **state)
{
    wlnk_phy_t **phys;
    size_t n = 99;

    (void)state;

    fake_nl80211_set(0, NULL, 0);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 0);
    assert_non_null(phys);
    assert_null(phys[0]);

    wlnk_phy_list_free(&phys);
    assert_null(phys);
}

static void test_list_two_phys(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
        {3, "phy3", NULL},
    };
    wlnk_phy_t **phys;
    size_t n = 99;

    (void)state;

    fake_nl80211_set(0, wiphys, 2);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 2);
    assert_non_null(phys);

    assert_non_null(phys[0]);
    assert_int_equal(wlnk_phy_index(phys[0]), 0);
    assert_string_equal(wlnk_phy_name(phys[0]), "phy0");
    assert_non_null(phys[1]);
    assert_int_equal(wlnk_phy_index(phys[1]), 3);
    assert_string_equal(wlnk_phy_name(phys[1]), "phy3");
    assert_null(phys[2]);

    wlnk_phy_list_free(&phys);
    assert_null(phys);
}

static void test_list_count_is_optional(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
    };
    wlnk_phy_t **phys;

    (void)state;

    fake_nl80211_set(0, wiphys, 1);
    assert_int_equal(wlnk_phy_list(&phys, NULL), WLNK_OK);
    assert_non_null(phys[0]);
    assert_null(phys[1]);

    wlnk_phy_list_free(&phys);
}

static void test_list_maps_errors(void **state)
{
    static const struct {
        int ret;
        wlnk_err_t err;
    } cases[] = {
        {-ENOMEM, WLNK_E_NOMEM},  {-ENOENT, WLNK_E_NOTSUP},
        {-EINVAL, WLNK_E_SYSTEM}, {-EPROTO, WLNK_E_SYSTEM},
        {-EAGAIN, WLNK_E_SYSTEM}, {-EPERM, WLNK_E_SYSTEM},
        {-EIO, WLNK_E_SYSTEM},
    };
    static wlnk_phy_t *not_null[1];

    (void)state;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wlnk_phy_t **phys = not_null;
        size_t n = 99;

        fake_nl80211_set(cases[i].ret, NULL, 0);
        assert_int_equal(wlnk_phy_list(&phys, &n), cases[i].err);
        assert_null(phys);
        assert_int_equal(n, 0);
    }
}

static void test_list_free_accepts_null(void **state)
{
    wlnk_phy_t **phys = NULL;

    (void)state;

    wlnk_phy_list_free(NULL);
    wlnk_phy_list_free(&phys);
    assert_null(phys);
}

static void test_free_accepts_null(void **state)
{
    wlnk_phy_t *phy = NULL;

    (void)state;

    wlnk_phy_free(NULL);
    wlnk_phy_free(&phy);
    assert_null(phy);
}

static void test_free_one_phy_then_list(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
        {1, "phy1", NULL},
        {2, "phy2", NULL},
    };
    wlnk_phy_t **phys;

    (void)state;

    fake_nl80211_set(0, wiphys, 3);
    assert_int_equal(wlnk_phy_list(&phys, NULL), WLNK_OK);

    wlnk_phy_free(&phys[1]);
    assert_null(phys[1]);
    assert_string_equal(wlnk_phy_name(phys[2]), "phy2");

    /* Skips the NULL slot and still frees phy2; ASan reports any leak */
    wlnk_phy_list_free(&phys);
    assert_null(phys);
}

static void test_by_index_rejects_null_out(void **state)
{
    (void)state;

    fake_nl80211_set(0, NULL, 0);
    assert_int_equal(wlnk_phy_by_index(0, NULL), WLNK_E_INVAL);
    assert_int_equal(fake_nl80211_calls(), 0);
}

static void test_by_index_found(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
        {3, "phy3", NULL},
    };
    wlnk_phy_t *phy;

    (void)state;

    fake_nl80211_set(0, wiphys, 2);
    assert_int_equal(wlnk_phy_by_index(3, &phy), WLNK_OK);
    assert_non_null(phy);
    assert_int_equal(wlnk_phy_index(phy), 3);
    assert_string_equal(wlnk_phy_name(phy), "phy3");

    wlnk_phy_free(&phy);
    assert_null(phy);
}

static void test_by_index_not_found(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
    };
    static wlnk_phy_t *not_null;
    wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

    (void)state;

    fake_nl80211_set(0, wiphys, 1);
    assert_int_equal(wlnk_phy_by_index(1, &phy), WLNK_E_NOTFOUND);
    assert_null(phy);
}

static void test_by_index_maps_errors(void **state)
{
    static const struct {
        int ret;
        wlnk_err_t err;
    } cases[] = {
        {-ENOMEM, WLNK_E_NOMEM},    {-ENOENT, WLNK_E_NOTSUP},
        {-ENODEV, WLNK_E_NOTFOUND}, {-EINVAL, WLNK_E_SYSTEM},
        {-EPROTO, WLNK_E_SYSTEM},   {-EPERM, WLNK_E_SYSTEM},
        {-EIO, WLNK_E_SYSTEM},
    };
    static wlnk_phy_t *not_null;

    (void)state;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

        fake_nl80211_set(cases[i].ret, NULL, 0);
        assert_int_equal(wlnk_phy_by_index(0, &phy), cases[i].err);
        assert_null(phy);
    }
}

static void test_by_ifname_rejects_null(void **state)
{
    static wlnk_phy_t *not_null;
    wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

    (void)state;

    fake_nl80211_set(0, NULL, 0);
    assert_int_equal(wlnk_phy_by_ifname("wlan0", NULL), WLNK_E_INVAL);
    assert_int_equal(wlnk_phy_by_ifname(NULL, &phy), WLNK_E_INVAL);
    assert_null(phy);
    assert_int_equal(fake_nl80211_calls(), 0);
}

static void test_by_ifname_found(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", "wlan0"},
        {3, "phy3", "wlan1"},
    };
    wlnk_phy_t *phy;

    (void)state;

    fake_nl80211_set(0, wiphys, 2);
    assert_int_equal(wlnk_phy_by_ifname("wlan1", &phy), WLNK_OK);
    assert_non_null(phy);
    assert_int_equal(wlnk_phy_index(phy), 3);
    assert_string_equal(wlnk_phy_name(phy), "phy3");

    wlnk_phy_free(&phy);
    assert_null(phy);
}

static void test_by_ifname_maps_errors(void **state)
{
    static const struct {
        int ret;
        wlnk_err_t err;
    } cases[] = {
        {-ENOMEM, WLNK_E_NOMEM},    {-ENOENT, WLNK_E_NOTSUP},
        {-ENODEV, WLNK_E_NOTFOUND}, {-EINVAL, WLNK_E_SYSTEM},
        {-EPROTO, WLNK_E_SYSTEM},   {-EPERM, WLNK_E_SYSTEM},
        {-EIO, WLNK_E_SYSTEM},
    };
    static wlnk_phy_t *not_null;

    (void)state;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

        fake_nl80211_set(cases[i].ret, NULL, 0);
        assert_int_equal(wlnk_phy_by_ifname("wlan0", &phy), cases[i].err);
        assert_null(phy);
    }
}

static void test_by_name_rejects_null(void **state)
{
    static wlnk_phy_t *not_null;
    wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

    (void)state;

    fake_nl80211_set(0, NULL, 0);
    assert_int_equal(wlnk_phy_by_name("phy0", NULL), WLNK_E_INVAL);
    assert_int_equal(wlnk_phy_by_name(NULL, &phy), WLNK_E_INVAL);
    assert_null(phy);
    assert_int_equal(fake_nl80211_calls(), 0);
}

static void test_by_name_found(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
        {3, "renamed", NULL},
    };
    wlnk_phy_t *phy;

    (void)state;

    fake_nl80211_set(0, wiphys, 2);
    assert_int_equal(wlnk_phy_by_name("renamed", &phy), WLNK_OK);
    assert_non_null(phy);
    assert_int_equal(wlnk_phy_index(phy), 3);
    assert_string_equal(wlnk_phy_name(phy), "renamed");

    wlnk_phy_free(&phy);
    assert_null(phy);
}

static void test_by_name_not_found(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
    };
    static const char *const names[] = {"phy1", "phy", "phy00", ""};
    static wlnk_phy_t *not_null;

    (void)state;

    fake_nl80211_set(0, wiphys, 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

        assert_int_equal(wlnk_phy_by_name(names[i], &phy), WLNK_E_NOTFOUND);
        assert_null(phy);
    }

    /* With no phys at all */
    fake_nl80211_set(0, NULL, 0);
    {
        wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

        assert_int_equal(wlnk_phy_by_name("phy0", &phy), WLNK_E_NOTFOUND);
        assert_null(phy);
    }
}

static void test_by_name_maps_errors(void **state)
{
    static const struct {
        int ret;
        wlnk_err_t err;
    } cases[] = {
        {-ENOMEM, WLNK_E_NOMEM},  {-ENOENT, WLNK_E_NOTSUP},
        {-EINVAL, WLNK_E_SYSTEM}, {-EPROTO, WLNK_E_SYSTEM},
        {-EAGAIN, WLNK_E_SYSTEM}, {-EPERM, WLNK_E_SYSTEM},
        {-EIO, WLNK_E_SYSTEM},
    };
    static wlnk_phy_t *not_null;

    (void)state;

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;

        fake_nl80211_set(cases[i].ret, NULL, 0);
        assert_int_equal(wlnk_phy_by_name("phy0", &phy), cases[i].err);
        assert_null(phy);
    }
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_list_rejects_null_out),
        cmocka_unit_test(test_list_empty),
        cmocka_unit_test(test_list_two_phys),
        cmocka_unit_test(test_list_count_is_optional),
        cmocka_unit_test(test_list_maps_errors),
        cmocka_unit_test(test_list_free_accepts_null),
        cmocka_unit_test(test_free_accepts_null),
        cmocka_unit_test(test_free_one_phy_then_list),
        cmocka_unit_test(test_by_index_rejects_null_out),
        cmocka_unit_test(test_by_index_found),
        cmocka_unit_test(test_by_index_not_found),
        cmocka_unit_test(test_by_index_maps_errors),
        cmocka_unit_test(test_by_ifname_rejects_null),
        cmocka_unit_test(test_by_ifname_found),
        cmocka_unit_test(test_by_ifname_maps_errors),
        cmocka_unit_test(test_by_name_rejects_null),
        cmocka_unit_test(test_by_name_found),
        cmocka_unit_test(test_by_name_not_found),
        cmocka_unit_test(test_by_name_maps_errors),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
