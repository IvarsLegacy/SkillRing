set_xmakever('3.0.1')
includes('../../ETHOS/lib/commonlibsse-ng')

set_project('SkillRing')
set_version('1.0.2')
set_license('GPL-3.0')

set_languages('c++23')
set_warnings('allextra')
set_toolset('msvc', 'ninja')

add_rules('mode.debug', 'mode.releasedbg', 'mode.release')
add_requires('jsoncpp', 'simpleini', 'nlohmann_json')

target('SkillRing')
    add_deps('commonlibsse-ng')
    add_packages('jsoncpp', 'simpleini', 'nlohmann_json')
    set_symbols('debug')
    local runtime = 'se_ae'
    if has_config('skyrim_ae') and not has_config('skyrim_se') then
        runtime = 'ae'
    elseif has_config('skyrim_se') and not has_config('skyrim_ae') then
        runtime = 'se'
    end
    add_rules('commonlibsse-ng.plugin', {
        name        = 'CustomSkills',  -- SKSE name: CSF-based mods (e.g. Constellations) only accept the interface from sender "CustomSkills"
        author      = 'LencevioX',
        description = 'Custom skill trees in the vanilla skill menu (replaces Custom Skills Framework, reads its files).',
        runtime     = runtime
    })
    add_files('src/**.cpp')
    add_headerfiles('src/**.h', 'include/**.h')
    add_includedirs('src', 'include')
    set_pcxxheader('src/PCH/PCH.h')
