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
#include "fake-sysfs.h"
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

/** @brief Puts the fake sysfs back to its default: every fact NULL. */
static int _reset_sysfs(void **state)
{
    (void)state;

    fake_sysfs_set(0, NULL, 0);
    return 0;
}

static const struct fake_wiphy two_wiphys[] = {
    {0, "phy0", "wlan0"},
    {1, "phy1", "wlan1"},
};

static void test_facts_in_list(void **state)
{
    static const struct fake_sysfs_phy facts[] = {
        {"phy0", 0, 0, "00:02:72:81:1e:4b", "pci0000:00/0000:00:06.0", "zd"},
        {"phy1", 1, 0, "02:00:00:00:00:00", NULL, "mac80211_hwsim"},
    };
    wlnk_phy_t **phys;
    size_t n;

    (void)state;

    fake_nl80211_set(0, two_wiphys, 2);
    fake_sysfs_set(0, facts, 2);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 2);
    assert_int_equal(fake_sysfs_calls(), 2);

    assert_string_equal(wlnk_phy_perm_addr(phys[0]), "00:02:72:81:1e:4b");
    assert_string_equal(wlnk_phy_bus_path(phys[0]), "pci0000:00/0000:00:06.0");
    assert_string_equal(wlnk_phy_driver(phys[0]), "zd");
    assert_string_equal(wlnk_phy_perm_addr(phys[1]), "02:00:00:00:00:00");
    assert_null(wlnk_phy_bus_path(phys[1]));
    assert_string_equal(wlnk_phy_driver(phys[1]), "mac80211_hwsim");

    wlnk_phy_list_free(&phys);
}

static void test_facts_in_lookups(void **state)
{
    static const struct fake_sysfs_phy facts[] = {
        {"phy1", 1, 0, "02:00:00:00:00:00", NULL, "mac80211_hwsim"},
    };
    wlnk_phy_t *phy;

    (void)state;

    fake_nl80211_set(0, two_wiphys, 2);
    fake_sysfs_set(0, facts, 1);

    assert_int_equal(wlnk_phy_by_index(1, &phy), WLNK_OK);
    assert_string_equal(wlnk_phy_driver(phy), "mac80211_hwsim");
    wlnk_phy_free(&phy);
    assert_int_equal(wlnk_phy_by_ifname("wlan1", &phy), WLNK_OK);
    assert_string_equal(wlnk_phy_driver(phy), "mac80211_hwsim");
    wlnk_phy_free(&phy);
    assert_int_equal(wlnk_phy_by_name("phy1", &phy), WLNK_OK);
    assert_string_equal(wlnk_phy_driver(phy), "mac80211_hwsim");
    wlnk_phy_free(&phy);
}

static void test_facts_without_sysfs(void **state)
{
    wlnk_phy_t **phys;
    wlnk_phy_t *phy;
    size_t n;

    (void)state;

    /* No /sys/class/ieee80211: the phys are kept, without facts */
    fake_nl80211_set(0, two_wiphys, 2);
    fake_sysfs_set(-ENOENT, NULL, 0);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 2);
    for (size_t i = 0; i < n; i++) {
        assert_null(wlnk_phy_perm_addr(phys[i]));
        assert_null(wlnk_phy_bus_path(phys[i]));
        assert_null(wlnk_phy_driver(phys[i]));
    }
    wlnk_phy_list_free(&phys);

    assert_int_equal(wlnk_phy_by_index(0, &phy), WLNK_OK);
    assert_null(wlnk_phy_driver(phy));
    wlnk_phy_free(&phy);
}

static void test_changed_phy_left_out_of_list(void **state)
{
    static const struct fake_wiphy wiphys[] = {
        {0, "phy0", NULL},
        {1, "phy1", NULL},
        {2, "phy2", NULL},
    };
    /* phy1 is missing: it changed between nl80211 and sysfs */
    static const struct fake_sysfs_phy facts[] = {
        {"phy0", 0, 0, NULL, NULL, "a"},
        {"phy2", 2, 0, NULL, NULL, "c"},
    };
    wlnk_phy_t **phys;
    size_t n;

    (void)state;

    fake_nl80211_set(0, wiphys, 3);
    fake_sysfs_set(0, facts, 2);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 2);
    assert_int_equal(wlnk_phy_index(phys[0]), 0);
    assert_string_equal(wlnk_phy_driver(phys[0]), "a");
    assert_int_equal(wlnk_phy_index(phys[1]), 2);
    assert_string_equal(wlnk_phy_driver(phys[1]), "c");
    assert_null(phys[2]);
    wlnk_phy_list_free(&phys);

    /* Every phy changed: an empty list */
    fake_sysfs_set(0, facts, 0);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 0);
    assert_null(phys[0]);
    wlnk_phy_list_free(&phys);
}

static void test_changed_phy_not_found(void **state)
{
    static const struct fake_sysfs_phy facts[] = {
        {"phy0", 0, -ENODEV, NULL, NULL, NULL},
    };
    static wlnk_phy_t *not_null;
    wlnk_phy_t *phy;

    (void)state;

    fake_nl80211_set(0, two_wiphys, 1);
    fake_sysfs_set(0, facts, 1);

    phy = (wlnk_phy_t *)&not_null;
    assert_int_equal(wlnk_phy_by_index(0, &phy), WLNK_E_NOTFOUND);
    assert_null(phy);
    phy = (wlnk_phy_t *)&not_null;
    assert_int_equal(wlnk_phy_by_ifname("wlan0", &phy), WLNK_E_NOTFOUND);
    assert_null(phy);
    phy = (wlnk_phy_t *)&not_null;
    assert_int_equal(wlnk_phy_by_name("phy0", &phy), WLNK_E_NOTFOUND);
    assert_null(phy);
}

static void test_sysfs_out_of_memory(void **state)
{
    static wlnk_phy_t *not_null;
    wlnk_phy_t **phys = &not_null;
    wlnk_phy_t *phy = (wlnk_phy_t *)&not_null;
    size_t n = 99;

    (void)state;

    fake_nl80211_set(0, two_wiphys, 2);
    fake_sysfs_set(-ENOMEM, NULL, 0);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_E_NOMEM);
    assert_null(phys);
    assert_int_equal(n, 0);
    assert_int_equal(wlnk_phy_by_index(0, &phy), WLNK_E_NOMEM);
    assert_null(phy);
    phy = (wlnk_phy_t *)&not_null;
    assert_int_equal(wlnk_phy_by_name("phy0", &phy), WLNK_E_NOMEM);
    assert_null(phy);
}

static void test_sysfs_errors_leave_facts_null(void **state)
{
    /* Unreadable sysfs: the phys are kept, without facts */
    static const int errs[] = {-EACCES, -EPERM, -EIO};

    (void)state;

    fake_nl80211_set(0, two_wiphys, 2);
    for (size_t i = 0; i < sizeof(errs) / sizeof(errs[0]); i++) {
        wlnk_phy_t **phys;
        wlnk_phy_t *phy;
        size_t n;

        fake_sysfs_set(errs[i], NULL, 0);
        assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
        assert_int_equal(n, 2);
        for (size_t j = 0; j < n; j++) {
            assert_null(wlnk_phy_perm_addr(phys[j]));
            assert_null(wlnk_phy_bus_path(phys[j]));
            assert_null(wlnk_phy_driver(phys[j]));
        }
        wlnk_phy_list_free(&phys);

        assert_int_equal(wlnk_phy_by_index(0, &phy), WLNK_OK);
        assert_null(wlnk_phy_driver(phy));
        wlnk_phy_free(&phy);
        assert_int_equal(wlnk_phy_by_name("phy0", &phy), WLNK_OK);
        assert_null(wlnk_phy_driver(phy));
        wlnk_phy_free(&phy);
    }
}

static void test_sysfs_error_on_one_phy(void **state)
{
    /* Only phy1 fails: it is kept without facts, phy0 keeps its own */
    static const struct fake_sysfs_phy facts[] = {
        {"phy0", 0, 0, "00:02:72:81:1e:4b", "pci0000:00", "zd"},
        {"phy1", 1, -EIO, NULL, NULL, NULL},
    };
    wlnk_phy_t **phys;
    size_t n;

    (void)state;

    fake_nl80211_set(0, two_wiphys, 2);
    fake_sysfs_set(0, facts, 2);
    assert_int_equal(wlnk_phy_list(&phys, &n), WLNK_OK);
    assert_int_equal(n, 2);
    assert_string_equal(wlnk_phy_driver(phys[0]), "zd");
    assert_null(wlnk_phy_perm_addr(phys[1]));
    assert_null(wlnk_phy_bus_path(phys[1]));
    assert_null(wlnk_phy_driver(phys[1]));
    wlnk_phy_list_free(&phys);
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
        cmocka_unit_test_teardown(test_facts_in_list, _reset_sysfs),
        cmocka_unit_test_teardown(test_facts_in_lookups, _reset_sysfs),
        cmocka_unit_test_teardown(test_facts_without_sysfs, _reset_sysfs),
        cmocka_unit_test_teardown(test_changed_phy_left_out_of_list,
                                  _reset_sysfs),
        cmocka_unit_test_teardown(test_changed_phy_not_found, _reset_sysfs),
        cmocka_unit_test_teardown(test_sysfs_out_of_memory, _reset_sysfs),
        cmocka_unit_test_teardown(test_sysfs_errors_leave_facts_null,
                                  _reset_sysfs),
        cmocka_unit_test_teardown(test_sysfs_error_on_one_phy, _reset_sysfs),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
