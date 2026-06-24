set_project("weqeqq.error")
set_version("0.1.1")

add_rules("plugin.compile_commands.autoupdate", "mode.debug", "mode.release")
set_policy("build.c++.modules.std", false)

set_languages("c++23")

target("weqeqq.error")
set_kind("static")
add_files("sources/**.cppm", { public = true })
