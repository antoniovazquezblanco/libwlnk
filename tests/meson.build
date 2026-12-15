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
    include_directories: libwlnk_inc,
    link_with: libwlnk_nl80211,
    dependencies: cmocka_dep,
  ),
)

test('version',
  executable('test-version',
    'test-version.c',
    libwlnk_version_h,
    dependencies: [libwlnk_dep, cmocka_dep],
  ),
)
