set_project("weqeqq.error")
set_version("0.1.0")

add_rules("plugin.compile_commands.autoupdate", "mode.debug", "mode.release")

set_languages("c++23")
set_runtimes("c++_shared")

target("weqeqq.error")
  set_kind("static")
  add_files("sources/**.cppm", { public = true })
