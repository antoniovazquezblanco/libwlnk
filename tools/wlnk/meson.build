# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco

# The libraries of the tool come from wraps. allow_fallback lets 'auto'
# use them too; a Meson too old to build one skips the tool.
argtable3_dep = dependency('argtable3',
  required: get_option('tools'),
  allow_fallback: true,
  default_options: ['default_library=static', 'werror=false'],
  include_type: 'system',
)
if not argtable3_dep.found()
  subdir_done()
endif

wlnk_tool = executable('wlnk',
  'main.c',
  'cmd.c',
  'cmd_phy.c',
  'cmd_version.c',
  dependencies: [libwlnk_dep, argtable3_dep],
  install: true,
)
