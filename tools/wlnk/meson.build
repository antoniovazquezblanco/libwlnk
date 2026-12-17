# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco

argtable3_dep = dependency('argtable3',
  required: get_option('tools'),
  allow_fallback: true,
  default_options: ['default_library=static', 'werror=false'],
  include_type: 'system',
)
sparkcli_dep = dependency('sparkcli',
  required: get_option('tools'),
  allow_fallback: true,
  default_options: ['default_library=static', 'werror=false'],
  include_type: 'system',
)
if not argtable3_dep.found() or not sparkcli_dep.found()
  subdir_done()
endif

wlnk_tool = executable('wlnk',
  'main.c',
  'cmd.c',
  'cmd_phy.c',
  'cmd_version.c',
  dependencies: [libwlnk_dep, argtable3_dep, sparkcli_dep],
  install: true,
)
