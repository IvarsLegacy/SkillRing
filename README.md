# SkillRing

SKSE plugin for Skyrim Special Edition. It shows the custom skill trees of
Custom Skills Framework mods in the normal skill menu. Page 1 holds the 18 Skyrim trees.
Further pages hold the custom trees. Q and R switch the page.

SkillRing replaces the Custom Skills Framework and reads its files
(`SKSE\Plugins\CustomSkills\*.json` and `NetScriptFramework\Plugins\CustomSkill.*.config.txt`),
so existing custom skill mods work without changes.
If a mod rebuilds the skill menu with its own `SKILLS.json` (for example Constellations), that menu is page 1
and the other custom trees follow on the next pages. SkillRing registers with SKSE as `CustomSkills`, so mods
with their own DLL that ask the Custom Skills Framework for its interface find it. Log: `SkillRing.log`.

- One DLL for Skyrim SE 1.5.97 and AE 1.6.x (Address Library), a separate build for Skyrim 1.7.
- Settings: `SKSE\Plugins\SkillRing.ini` (keys, page groups, excluded trees), shipped from `data/`.

## Building

- SE/AE: `build.ps1 both` (xmake, CommonLibSSE-NG with `skyrim_se` and `skyrim_ae`).
  `xmake.lua` expects CommonLibSSE-NG at `../../ETHOS/lib/commonlibsse-ng`; change the `includes` line if
  yours is elsewhere.
- Skyrim 1.7: `build17.ps1` (alandtse's CommonLibSSE-NG, path in `COMMONLIB17_PATH`).

## License

SkillRing is licensed under the GNU General Public License v3.0 (see `LICENSE`).

Large parts are derived from the
[Custom Skills Framework](https://github.com/Exit-9B/CustomSkills) by Parapets (MIT License, commit 8be7055f,
v3.2.0). Its license text is kept in `LICENSE-CustomSkillsFramework-MIT.txt` and applies to those parts.
See `NOTICE.txt`.
