/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include <net/if.h>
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

static void test_by_index_matches_list(void **state)
{
    wlnk_phy_t **phys;
    wlnk_err_t err;

    (void)state;

    err = wlnk_phy_list(&phys, NULL);
    if (err == WLNK_E_NOTSUP)
        skip();
    assert_int_equal(err, WLNK_OK);

    for (wlnk_phy_t **p = phys; *p; p++) {
        wlnk_phy_t *phy;

        assert_int_equal(wlnk_phy_by_index(wlnk_phy_index(*p), &phy), WLNK_OK);
        assert_int_equal(wlnk_phy_index(phy), wlnk_phy_index(*p));
        assert_string_equal(wlnk_phy_name(phy), wlnk_phy_name(*p));
        wlnk_phy_free(&phy);
    }

    wlnk_phy_list_free(&phys);
}

static void test_by_index_not_found(void **state)
{
    wlnk_phy_t **phys;
    wlnk_phy_t *phy;
    uint32_t missing = 0;
    size_t n;
    wlnk_err_t err;

    (void)state;

    err = wlnk_phy_list(&phys, &n);
    if (err == WLNK_E_NOTSUP)
        skip();
    assert_int_equal(err, WLNK_OK);
    /* The list is sorted, so one past the last index is unused */
    if (n > 0)
        missing = wlnk_phy_index(phys[n - 1]) + 1;
    wlnk_phy_list_free(&phys);

    assert_int_equal(wlnk_phy_by_index(missing, &phy), WLNK_E_NOTFOUND);
    assert_null(phy);
}

static void test_by_ifname_not_found(void **state)
{
    static const char *const names[] = {
        "wlnk-none0", /* no such interface */
        "lo",         /* not a Wi-Fi interface */
    };

    (void)state;

    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        wlnk_phy_t *phy;
        wlnk_err_t err = wlnk_phy_by_ifname(names[i], &phy);

        if (err == WLNK_E_NOTSUP)
            skip();
        assert_int_equal(err, WLNK_E_NOTFOUND);
        assert_null(phy);
    }
}

static void test_by_name_matches_list(void **state)
{
    wlnk_phy_t **phys;
    wlnk_err_t err;

    (void)state;

    err = wlnk_phy_list(&phys, NULL);
    if (err == WLNK_E_NOTSUP)
        skip();
    assert_int_equal(err, WLNK_OK);

    for (wlnk_phy_t **p = phys; *p; p++) {
        wlnk_phy_t *phy;

        assert_int_equal(wlnk_phy_by_name(wlnk_phy_name(*p), &phy), WLNK_OK);
        assert_int_equal(wlnk_phy_index(phy), wlnk_phy_index(*p));
        assert_string_equal(wlnk_phy_name(phy), wlnk_phy_name(*p));
        wlnk_phy_free(&phy);
    }

    wlnk_phy_list_free(&phys);
}

static void test_by_name_not_found(void **state)
{
    wlnk_phy_t *phy;
    wlnk_err_t err;

    (void)state;

    /* Not a valid wiphy name, so no phy can have it */
    err = wlnk_phy_by_name("", &phy);
    if (err == WLNK_E_NOTSUP)
        skip();
    assert_int_equal(err, WLNK_E_NOTFOUND);
    assert_null(phy);
}

/** @brief Returns the phy in @p phys with this index, or NULL. */
static const wlnk_phy_t *_find_phy(wlnk_phy_t **phys, uint32_t index)
{
    for (wlnk_phy_t **p = phys; *p; p++)
        if (wlnk_phy_index(*p) == index)
            return *p;
    return NULL;
}

static void test_by_ifname_matches_list(void **state)
{
    struct if_nameindex *ifs;
    wlnk_phy_t **phys;
    wlnk_err_t err;

    (void)state;

    err = wlnk_phy_list(&phys, NULL);
    if (err == WLNK_E_NOTSUP)
        skip();
    assert_int_equal(err, WLNK_OK);
    ifs = if_nameindex();
    assert_non_null(ifs);

    /* Every interface is either not Wi-Fi or on a phy from the list */
    for (struct if_nameindex *i = ifs; i->if_index != 0; i++) {
        const wlnk_phy_t *listed;
        wlnk_phy_t *phy;

        err = wlnk_phy_by_ifname(i->if_name, &phy);
        if (err == WLNK_E_NOTFOUND) {
            assert_null(phy);
            continue;
        }
        assert_int_equal(err, WLNK_OK);
        listed = _find_phy(phys, wlnk_phy_index(phy));
        assert_non_null(listed);
        assert_string_equal(wlnk_phy_name(phy), wlnk_phy_name(listed));
        wlnk_phy_free(&phy);
    }

    if_freenameindex(ifs);
    wlnk_phy_list_free(&phys);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_list_is_well_formed),
        cmocka_unit_test(test_by_index_matches_list),
        cmocka_unit_test(test_by_index_not_found),
        cmocka_unit_test(test_by_ifname_not_found),
        cmocka_unit_test(test_by_ifname_matches_list),
        cmocka_unit_test(test_by_name_matches_list),
        cmocka_unit_test(test_by_name_not_found),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
