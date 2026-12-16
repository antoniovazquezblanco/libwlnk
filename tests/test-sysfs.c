/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include <errno.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <cmocka.h>

#include "nl80211.h"
#include "sysfs.h"

static void test_read_rejects_null(void **state)
{
    struct wlnk_sysfs_phy phy;

    (void)state;

    assert_int_equal(wlnk_sysfs_phy_read("phy0", 0, NULL), -EINVAL);
    memset(&phy, 0xff, sizeof(phy));
    assert_int_equal(wlnk_sysfs_phy_read(NULL, 0, &phy), -EINVAL);
    assert_null(phy.perm_addr);
    assert_null(phy.bus_path);
    assert_null(phy.driver);
}

static void test_read_unsafe_names(void **state)
{
    static const char *const names[] = {"", ".", "..", "../ieee80211/phy0"};
    struct wlnk_sysfs_phy phy;

    (void)state;

    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        int ret = wlnk_sysfs_phy_read(names[i], 0, &phy);

        if (ret == -ENOENT)
            skip();
        assert_int_equal(ret, -ENODEV);
        assert_null(phy.perm_addr);
    }
}

/** @brief Checks the shape of facts read from a real wiphy. */
static void _check_facts(const struct wlnk_sysfs_phy *phy)
{
    char mac[WLNK_SYSFS_MAC_LEN];

    if (phy->perm_addr) {
        assert_int_equal(wlnk_sysfs_parse_mac(phy->perm_addr, mac), 0);
        assert_string_equal(mac, phy->perm_addr);
    }
    if (phy->bus_path) {
        assert_true(phy->bus_path[0] != '\0' && phy->bus_path[0] != '/');
        assert_true(strncmp(phy->bus_path, "virtual/", 8) != 0);
    }
    if (phy->driver) {
        assert_true(phy->driver[0] != '\0');
        assert_null(strchr(phy->driver, '/'));
    }
    /* mac80211_hwsim radios are virtual devices */
    if (phy->driver && strcmp(phy->driver, "mac80211_hwsim") == 0)
        assert_null(phy->bus_path);
}

static void test_read_matches_nl80211(void **state)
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
        struct wlnk_sysfs_phy phy;

        ret = wlnk_sysfs_phy_read(list[i].name, list[i].index, &phy);
        if (ret == -ENOENT)
            break; /* no sysfs */
        assert_int_equal(ret, 0);
        _check_facts(&phy);
        wlnk_sysfs_phy_clear(&phy);
        assert_null(phy.perm_addr);
        assert_null(phy.bus_path);
        assert_null(phy.driver);

        /* The same name with another index is another wiphy */
        assert_int_equal(
            wlnk_sysfs_phy_read(list[i].name, list[i].index + 1, &phy),
            -ENODEV);
        assert_null(phy.perm_addr);
    }

    wlnk_nl80211_wiphy_list_free(&list, n);
}

static void test_read_missing(void **state)
{
    struct wlnk_sysfs_phy phy;
    int ret;

    (void)state;

    ret = wlnk_sysfs_phy_read("wlnk-none0", 0, &phy);
    if (ret == -ENOENT)
        skip();
    assert_int_equal(ret, -ENODEV);
    assert_null(phy.perm_addr);
    assert_null(phy.bus_path);
    assert_null(phy.driver);
}

static void test_clear_accepts_null(void **state)
{
    (void)state;

    wlnk_sysfs_phy_clear(NULL);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_read_rejects_null),
        cmocka_unit_test(test_read_unsafe_names),
        cmocka_unit_test(test_read_matches_nl80211),
        cmocka_unit_test(test_read_missing),
        cmocka_unit_test(test_clear_accepts_null),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
