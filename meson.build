project(
  'wqerror',
  ['cpp'],
  meson_version: '>=1.3.0',
  version: '0.1.0',
  default_options: ['cpp_std=c++23,c++latest', 'warning_level=3'],
)

wqerror_dep = declare_dependency(
  include_directories: include_directories('headers'),
)

meson.override_dependency('wqerror', wqerror_dep)

if get_option('install').disable_auto_if(meson.is_subproject()).enabled()
  install_headers('headers/weqeqq/error.h', subdir: 'weqeqq')
  install_headers(
    'headers/weqeqq/error/color_mode.h',
    'headers/weqeqq/error/error.h',
    'headers/weqeqq/error/error_builder.h',
    'headers/weqeqq/error/field.h',
    'headers/weqeqq/error/print.h',
    'headers/weqeqq/error/typed_error.h',
    'headers/weqeqq/error/typed_error_builder.h',
    subdir: 'weqeqq/error',
  )
  install_headers(
    'headers/weqeqq/error/internal/render.h',
    'headers/weqeqq/error/internal/terminal.h',
    subdir: 'weqeqq/error/internal',
  )
  pkgconfig = import('pkgconfig')
  pkgconfig.generate(
    name: 'wqerror',
    filebase: 'wqerror',
    description: 'Structured error primitives and terminal rendering for C++23',
    version: meson.project_version(),
    subdirs: '.',
  )
endif

if get_option('tests').disable_auto_if(meson.is_subproject()).enabled()
  gtest_dep = dependency(
    'gtest',
    fallback: ['gtest', 'gtest_dep'],
    required: true,
  )
  gtest_main_dep = dependency(
    'gtest_main',
    fallback: ['gtest', 'gtest_main_dep'],
    required: true,
  )
  subdir('tests')
endif
