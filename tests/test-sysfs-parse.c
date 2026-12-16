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

#include "sysfs.h"

static void test_name_ok(void **state)
{
    (void)state;

    assert_true(wlnk_sysfs_name_ok("phy0"));
    assert_true(wlnk_sysfs_name_ok("renamed"));
    assert_true(wlnk_sysfs_name_ok("..."));
    assert_true(wlnk_sysfs_name_ok(".hidden"));

    assert_false(wlnk_sysfs_name_ok(NULL));
    assert_false(wlnk_sysfs_name_ok(""));
    assert_false(wlnk_sysfs_name_ok("."));
    assert_false(wlnk_sysfs_name_ok(".."));
    assert_false(wlnk_sysfs_name_ok("a/b"));
    assert_false(wlnk_sysfs_name_ok("/"));
    assert_false(wlnk_sysfs_name_ok("../phy0"));
}

static void test_parse_index(void **state)
{
    static const struct {
        const char *text;
        uint32_t index;
    } good[] = {
        {"0", 0},   {"3\n", 3}, {"42", 42}, {"4294967295\n", UINT32_MAX},
        {"007", 7},
    };
    static const char *const bad[] = {
        "",   "\n",   "-1",  "+1",  " 1",         "1 ",          "1\n\n",
        "1a", "0x10", "abc", "1.0", "4294967296", "99999999999",
    };
    uint32_t index;

    (void)state;

    for (size_t i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        index = 99;
        assert_int_equal(wlnk_sysfs_parse_index(good[i].text, &index), 0);
        assert_int_equal(index, good[i].index);
    }
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        index = 99;
        assert_int_equal(wlnk_sysfs_parse_index(bad[i], &index), -EINVAL);
        assert_int_equal(index, 99);
    }
    assert_int_equal(wlnk_sysfs_parse_index(NULL, &index), -EINVAL);
    assert_int_equal(wlnk_sysfs_parse_index("1", NULL), -EINVAL);
}

static void test_parse_mac(void **state)
{
    static const struct {
        const char *text;
        const char *mac;
    } good[] = {
        {"00:02:72:81:1e:4b", "00:02:72:81:1e:4b"},
        {"00:02:72:81:1E:4B\n", "00:02:72:81:1e:4b"},
        {"02:00:00:00:00:00\n", "02:00:00:00:00:00"},
        {"00:00:00:00:00:01", "00:00:00:00:00:01"},
        {"FF:FF:FF:FF:FF:FF", "ff:ff:ff:ff:ff:ff"},
    };
    static const char *const bad[] = {
        "",
        "\n",
        "00:02:72:81:1e",
        "00:02:72:81:1e:4",
        "00:02:72:81:1e:4b:",
        "00:02:72:81:1e:4b:00",
        "00-02-72-81-1e-4b",
        "0002.7281.1e4b",
        "00:02:72:81:1e:4g",
        "0:02:72:81:1e:4bb",
        " 00:02:72:81:1e:4b",
        "00:02:72:81:1e:4b ",
        "00:02:72:81:1e:4b\n\n",
    };
    char mac[WLNK_SYSFS_MAC_LEN];

    (void)state;

    for (size_t i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        assert_int_equal(wlnk_sysfs_parse_mac(good[i].text, mac), 0);
        assert_string_equal(mac, good[i].mac);
    }
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        memset(mac, 'x', sizeof(mac));
        assert_int_equal(wlnk_sysfs_parse_mac(bad[i], mac), -EINVAL);
        assert_int_equal(mac[0], 'x');
    }
    assert_int_equal(wlnk_sysfs_parse_mac("00:00:00:00:00:00", mac), -ENODATA);
    assert_int_equal(wlnk_sysfs_parse_mac("00:00:00:00:00:00\n", mac),
                     -ENODATA);
    assert_int_equal(wlnk_sysfs_parse_mac(NULL, mac), -EINVAL);
    assert_int_equal(wlnk_sysfs_parse_mac("00:02:72:81:1e:4b", NULL), -EINVAL);
}

static void test_bus_path(void **state)
{
    static const char usb[] =
        "/sys/devices/pci0000:00/0000:00:06.0/usb1/1-2/1-2:1.0";

    (void)state;

    assert_string_equal(wlnk_sysfs_bus_path(usb),
                        "pci0000:00/0000:00:06.0/usb1/1-2/1-2:1.0");
    assert_ptr_equal(wlnk_sysfs_bus_path(usb), usb + strlen("/sys/devices/"));
    assert_string_equal(wlnk_sysfs_bus_path("/sys/devices/platform/soc/wifi"),
                        "platform/soc/wifi");
    assert_string_equal(wlnk_sysfs_bus_path("/sys/devices/virtualx/y"),
                        "virtualx/y");

    assert_null(wlnk_sysfs_bus_path(NULL));
    assert_null(wlnk_sysfs_bus_path(""));
    assert_null(wlnk_sysfs_bus_path("/sys/devices/"));
    assert_null(wlnk_sysfs_bus_path("/sys/devices"));
    assert_null(wlnk_sysfs_bus_path("/sys/devices/virtual"));
    assert_null(
        wlnk_sysfs_bus_path("/sys/devices/virtual/mac80211_hwsim/hwsim0"));
    assert_null(wlnk_sysfs_bus_path("/sys/bus/usb/devices/1-2:1.0"));
    assert_null(wlnk_sysfs_bus_path("sys/devices/pci0000:00"));
}

static void test_driver_name(void **state)
{
    (void)state;

    assert_string_equal(
        wlnk_sysfs_driver_name("../../../../bus/usb/drivers/zd1211rw"),
        "zd1211rw");
    assert_string_equal(
        wlnk_sysfs_driver_name("/sys/bus/platform/drivers/mac80211_hwsim"),
        "mac80211_hwsim");
    assert_string_equal(wlnk_sysfs_driver_name("iwlwifi"), "iwlwifi");

    assert_null(wlnk_sysfs_driver_name(NULL));
    assert_null(wlnk_sysfs_driver_name(""));
    assert_null(wlnk_sysfs_driver_name("../drivers/"));
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_name_ok),     cmocka_unit_test(test_parse_index),
        cmocka_unit_test(test_parse_mac),   cmocka_unit_test(test_bus_path),
        cmocka_unit_test(test_driver_name),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
