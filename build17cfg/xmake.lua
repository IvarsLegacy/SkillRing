-- Skyrim 1.7 build of SkillRing: the same sources against alandtse's CommonLibSSE-NG (knows 1.7.x and the
-- format-5 Address Library). Used by build17.ps1, which copies this file into the ignored build17 folder.
set_xmakever('3.0.1')
includes(os.getenv('COMMONLIB_PATH'))

set_project('SkillRing')
set_version('1.0.2')
set_license('GPL-3.0')
set_languages('c++23')
set_toolset('msvc', 'ninja')
add_rules('mode.release')
add_requires('jsoncpp', 'simpleini', 'nlohmann_json')

target('SkillRing')
    add_deps('commonlibsse-ng')
    add_packages('jsoncpp', 'simpleini', 'nlohmann_json')
    set_symbols('debug')
    add_rules('commonlibsse-ng.plugin', {
        name        = 'CustomSkills',  -- SKSE name: CSF-based mods (e.g. Constellations) only accept the interface from sender "CustomSkills"
        author      = 'LencevioX',
        description = 'Custom skill trees in the vanilla skill menu (replaces Custom Skills Framework, reads its files).'
    })
    local root = os.getenv('SR_ROOT')
    add_files(root .. '/src/**.cpp')
    add_includedirs(root .. '/src', root .. '/include')
    set_pcxxheader(root .. '/src/PCH/PCH.h')
    add_defines('SR_BUILD17')
