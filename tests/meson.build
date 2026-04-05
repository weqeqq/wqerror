wqerror_tests = executable(
  'wqerror_tests',
  files(
    'sources/error_rendering_tests.cc',
    'sources/print_tests.cc',
    'sources/typed_error_tests.cc',
  ),
  include_directories: include_directories('headers'),
  dependencies: [wqerror_dep, gtest_dep, gtest_main_dep],
)

test(
  'wqerror',
  wqerror_tests,
  protocol: 'gtest',
  suite: 'unit',
)
