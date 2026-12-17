# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco

cmocka_dep = dependency('cmocka',
  required: get_option('tests'),
  default_options: ['default_library=static', 'werror=false'],
)
if not cmocka_dep.found()
  subdir_done()
endif

test('error',
  executable('test-error',
    'test-error.c',
    dependencies: [libwlnk_dep, cmocka_dep],
  ),
)

test('nl80211',
  executable('test-nl80211',
    'test-nl80211.c',
    dependencies: [libwlnk_nl80211_dep, cmocka_dep],
  ),
)

test('phy',
  executable('test-phy',
    'test-phy.c',
    dependencies: [libwlnk_dep, cmocka_dep],
  ),
)

test('phy-fake',
  executable('test-phy-fake',
    'test-phy-fake.c',
    'fake-nl80211.c',
    'fake-sysfs.c',
    libwlnk_phy_src,
    include_directories: libwlnk_inc,
    dependencies: cmocka_dep,
  ),
)

test('sysfs',
  executable('test-sysfs',
    'test-sysfs.c',
    dependencies: [libwlnk_sysfs_dep, libwlnk_nl80211_dep, cmocka_dep],
  ),
)

test('sysfs-parse',
  executable('test-sysfs-parse',
    'test-sysfs-parse.c',
    dependencies: [libwlnk_sysfs_dep, cmocka_dep],
  ),
)

test('version',
  executable('test-version',
    'test-version.c',
    libwlnk_version_h,
    dependencies: [libwlnk_dep, cmocka_dep],
  ),
)

# The wlnk tool, when it is built
if is_variable('wlnk_tool')
  test('wlnk', find_program('test-wlnk.sh'), args: [wlnk_tool])
endif
