# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco

libnl_dep = dependency('libnl-3.0')
libnl_genl_dep = dependency('libnl-genl-3.0')

libwlnk_inc = include_directories('.')

libwlnk_nl80211_deps = [libnl_dep, libnl_genl_dep]
libwlnk_nl80211 = static_library('wlnk-nl80211',
  'nl80211.c',
  include_directories: libwlnk_inc,
  dependencies: libwlnk_nl80211_deps,
  gnu_symbol_visibility: 'hidden',
)
libwlnk_nl80211_dep = declare_dependency(
  link_with: libwlnk_nl80211,
  include_directories: libwlnk_inc,
  dependencies: libwlnk_nl80211_deps,
)

libwlnk_sysfs = static_library('wlnk-sysfs',
  'sysfs.c',
  include_directories: libwlnk_inc,
  gnu_symbol_visibility: 'hidden',
)
libwlnk_sysfs_dep = declare_dependency(
  link_with: libwlnk_sysfs,
  include_directories: libwlnk_inc,
)

libwlnk_soversion = meson.project_version().split('.')[0]
libwlnk_version_h = vcs_tag(
  command: [meson.project_source_root() / 'meson_version.sh'],
  input: 'version.h.in',
  output: 'version.h',
  fallback: meson.project_version(),
)

libwlnk_phy_src = files('phy.c')

libwlnk = library('wlnk',
  'error.c',
  libwlnk_phy_src,
  'version.c',
  libwlnk_version_h,
  include_directories: libwlnk_inc,
  dependencies: [libwlnk_nl80211_dep, libwlnk_sysfs_dep],
  gnu_symbol_visibility: 'hidden',
  soversion: libwlnk_soversion,
  install: true,
)

libwlnk_dep = declare_dependency(
  link_with: libwlnk,
  include_directories: libwlnk_inc,
)
meson.override_dependency('libwlnk', libwlnk_dep)

install_headers('wlnk.h')

import('pkgconfig').generate(libwlnk,
  name: 'libwlnk',
  description: 'Safe, restorable monitor mode for Linux Wi-Fi',
)
