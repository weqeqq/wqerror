set_project("weqeqq.error")
set_version("0.2.0")

add_rules("plugin.compile_commands.autoupdate", "mode.debug", "mode.release")
set_policy("build.c++.modules.std", false)

set_languages("c++23")

add_repositories("weqeqq.repo https://github.com/weqeqq/xmake-repo.git")
add_requires("weqeqq.terminal ~0.2.4")

option("tests")
    set_default(false)
    set_showmenu(true)
    set_description("Build tests")
option_end()

if has_config("tests") then
    add_requires("weqeqq.test ~0.3.6")
end

-- stylua: ignore start


target("weqeqq.error")
    set_kind("static")
    add_files("sources/**.cppm", { public = true })
    add_files("sources/**.cpp")
    add_packages("weqeqq.terminal")
    if is_plat("macosx", "iphoneos") then
        add_syslinks("c++experimental")
    elseif not is_plat("windows") then
        add_syslinks("stdc++exp")
    end

if has_config("tests") then
target("tests")
    set_kind("binary")
    set_default(false)
    add_deps("weqeqq.error")
    add_files("tests/sources/*.cppm")
    set_policy("build.c++.modules", true)
    add_packages("weqeqq.test", { components = { "core", "main" } })
    add_tests("default")
end

target("demo")
    set_kind("binary")
    set_default(false)
    add_deps("weqeqq.error")
    add_files("demo/sources/*.cpp")
    set_policy("build.c++.modules", true)
