#pragma once

// Every place where SkillRing writes into game code, for each game version.
//
// SE 1.5.97 offsets were derived by aligning the SE and AE 1.6.1130 code
// (tools/addr/sesites.py) and cross-checked against the SE build of the
// Custom Skills Framework 3.1 (tools/addr/verify_dll.py). AE 1.6 and 1.7
// offsets come from the Custom Skills Framework source.
//
// Before any hook is written, every site of the running game version is
// checked against its byte pattern. If one site does not match, SkillRing
// writes no hook at all and logs which site failed: the game then runs as if
// SkillRing were not installed, instead of crashing.

namespace Sites
{
	inline constexpr std::size_t kNone = static_cast<std::size_t>(-1);

	struct Site
	{
		const char* name;
		REL::RelocationID id;
		std::size_t se;    // kNone = not used on SE
		std::size_t ae;    // kNone = not used on AE
		std::size_t ae17;  // kNone = same as ae
		const char* patternSE;
		const char* patternAE;
	};

	[[nodiscard]] bool IsAE17();

	// true if the site is used on the running game version
	[[nodiscard]] bool Used(const Site& a_site);

	// address of the site on the running game version (0 if not used)
	[[nodiscard]] std::uintptr_t Address(const Site& a_site);

	// value for the running game version
	template <class T>
	[[nodiscard]] T Pick(T a_se, T a_ae)
	{
		return REL::Module::IsAE() ? a_ae : a_se;
	}

	// checks all sites, logs every mismatch; false if any site does not match
	[[nodiscard]] bool VerifyAll();

	[[nodiscard]] bool MatchPattern(std::uintptr_t a_address, std::string_view a_pattern);

	using namespace std::literals;

	// clang-format off
	// name                                       id (SE, AE)                    SE        AE      AE 1.7   pattern SE / pattern AE
	inline const Site BeastInitSkills1        { "BeastSkillInfo.InitSkills1",   REL::RelocationID(51652, 52525), 0x90,   0x90,   kNone, "80 3D ?? ?? ?? ?? 00", "80 3D ?? ?? ?? ?? 00" };
	inline const Site BeastInitSkills2        { "BeastSkillInfo.InitSkills2",   REL::RelocationID(51652, 52525), 0x6A2,  0x6A9,  kNone, "80 3D ?? ?? ?? ?? 00", "80 3D ?? ?? ?? ?? 00" };
	inline const Site BeastHandleMovement     { "BeastSkillInfo.HandleMovement", REL::RelocationID(51659, 52532), 0x5B1, 0x5A6,  0x5C8, "80 3D", "80 3D" };
	inline const Site ConstLoadSkydome        { "Constellation.InitModel",      REL::RelocationID(51658, 52531), 0x159,  0x168,  kNone, "48 89 8C DF 98 00 00 00", "48 89 8C DF 98 00 00 00" };
	inline const Site ConstGetPoint           { "Constellation.GetPoint",       REL::RelocationID(51668, 52541), 0x0,    0x0,    kNone, "40 53 48 83 EC 50 48 C7 44 24 20 FE FF FF FF 48 8B D9 44 8B CA 4C 8D 05", "40 53 48 83 EC 50 48 C7 44 24 20 FE FF FF FF 48 8B D9 44 8B CA 4C 8D 05" };
	inline const Site ConstEnter1             { "Constellation.RotateSkills",   REL::RelocationID(51661, 52534), 0x3A4,  0x3C6,  kNone, "8B 05 ?? ?? ?? ?? 89 84 CF A4 00 00 00 89 AC CF A0 00 00 00", "8B 05" };
	inline const Site ConstEnter2             { "Constellation.InterpolateCamera", REL::RelocationID(51644, 52517), 0x149, 0x14B, kNone, "48 63 8B C0 01 00 00", "48 63 8B C0 01 00 00" };
	inline const Site ConstExit1              { "Constellation.HandleMovement1", REL::RelocationID(51659, 52532), 0x141, 0x141,  kNone, "48 63 9F C0 01 00 00", "48 63 9F C0 01 00 00" };
	inline const Site ConstExit2              { "Constellation.HandleMovement2", REL::RelocationID(51659, 52532), 0x2A7, 0x2A1,  0x2C3, "48 63 B7 C0 01 00 00", "4C 63 B7 C0 01 00 00" };
	inline const Site ConstKinect             { "Constellation.SelectSkill",    REL::RelocationID(51666, 52539), 0xAB,   0xB9,   kNone, "48 63 9F C0 01 00 00", "48 63 9F C0 01 00 00" };
	inline const Site ConstUpdate             { "Constellation.ProcessMessage", REL::RelocationID(51638, 52510), 0x1020, 0x10B0, kNone, "8B DF", "8B DF" };
	inline const Site LegendaryReset          { "Legendary.ResetRun",           REL::RelocationID(51714, 52591), 0x273,  0x20D,  kNone, "E8", "E8" };
	inline const Site LegendaryRefund         { "Legendary.RefundPerks",        REL::RelocationID(51716, 52564), 0xA2,   0xED,   kNone, "40 00 B0 ?? ?? 00 00", "44 00 B8 ?? ?? 00 00" };
	inline const Site LegendaryAvailable      { "Legendary.IsLegendaryDifficultyAvailable", REL::RelocationID(15642, 15868), 0x0, 0x0, kNone, "83 3D ?? ?? ?? ?? 05 0F 9D C0 C3", "83 3D ?? ?? ?? ?? 05 0F 9D C0 C3" };
	inline const Site MenuCreate              { "MenuSetup.CreateMenu",         REL::RelocationID(51738, 52612), 0x5D,   0x5D,   kNone, "E8", "E8" };
	inline const Site MenuCtor                { "MenuSetup.Ctor",               REL::RelocationID(51636, 52508), 0x343,  0x413,  0x483, "E8", "E8" };
	inline const Site MenuCamera              { "MenuSetup.CreateStatsCamera",  REL::RelocationID(51657, 52530), 0x268,  0x27E,  kNone, "80 3D ?? ?? ?? ?? 00 BA 02 00 00 00 75 05 BA 01 00 00 00", "80 3D ?? ?? ?? ?? 00 BA 02 00 00 00 75 05 BA 01 00 00 00" };
	inline const Site MenuActorValueInfo      { "MenuSetup.GetActorValueInfo",  REL::RelocationID(26569, 27202), 0x18,   0x18,   kNone, "33 C0 C3 CC CC CC", "33 C0 C3 CC CC CC" };
	inline const Site MenuStars1              { "MenuSetup.ProcessMessage1",    REL::RelocationID(51638, 52510), 0xA81,  0x9A3,  kNone, "83 BE D0 01 00 00 18", "83 BE D0 01 00 00 18" };
	inline const Site MenuStars2              { "MenuSetup.ProcessMessage2",    REL::RelocationID(51638, 52510), 0xDD1,  0xCF8,  kNone, "83 BE D0 01 00 00 18", "83 BE D0 01 00 00 18" };
	inline const Site MenuClose               { "MenuSetup.DtorImpl",           REL::RelocationID(51637, 52509), 0x39,   0x39,   kNone, "80 3D ?? ?? ?? ?? 00 75 0C 8B 81 C0 01 00 00 89 05", "80 3D ?? ?? ?? ?? 00 75 0C 8B 81 C0 01 00 00 89 05" };
	inline const Site NavSelectedTree         { "Navigation.UpdateCurrentSkill", REL::RelocationID(51670, 52543), 0x5E,  0x5E,   kNone, "8B 87 10 03 00 00", "8B 87 10 03 00 00" };
	inline const Site NavSelectedTreeRetn     { "Navigation.UpdateCurrentSkillRetn", REL::RelocationID(51670, 52543), 0x158, 0x158, kNone, "3B 9F C0 01 00 00", "3B 9F C0 01 00 00" };
	inline const Site NavLockRotation         { "Navigation.RotateSkills1",     REL::RelocationID(51661, 52534), 0x46,   0x46,   kNone, "80 3D ?? ?? ?? ?? 00", "80 3D ?? ?? ?? ?? 00" };
	inline const Site NavRotationSpeed        { "Navigation.RotateSkills2",     REL::RelocationID(51661, 52534), 0x32E,  0x35A,  kNone, "F3 0F 59 D7 41 0F 2F D0", "F3 0F 59 F2 41 0F 2F F0" };
	inline const Site ScaleformLoadMovie      { "Scaleform.LoadMovie",          REL::RelocationID(80302, 82325), 0x1D9,  0x1DD,  kNone, "FF 90 D8 00 00 00", "FF" };
	inline const Site SkillBooksRead          { "SkillBooks.Read",              REL::RelocationID(17439, 17842), kNone,  0x103,  kNone, "", "41 BD FF FF FF FF" };
	inline const Site SkillInfoStats          { "SkillInfo.InitSkills",         REL::RelocationID(51652, 52525), 0x97,   0x97,   kNone, "0F 85 ?? ?? 00 00", "0F 85 A7 03 00 00" };
	inline const Site SkillInfoStatsRetn      { "SkillInfo.InitSkillsRetn",     REL::RelocationID(51652, 52525), 0x6E3,  0x6EB,  kNone, "", "" };
	inline const Site SkillInfoDescription    { "SkillInfo.UpdateDescriptionCard", REL::RelocationID(51654, 52527), 0x148F, 0x154D, kNone, "E8", "E8" };
	inline const Site ProgressPerkCount       { "SkillProgress.GetPerkCount",   REL::RelocationID(51664, 52537), 0x10F,  0xE1,   kNone, "0F B6 80", "0F B6 80" };
	inline const Site ProgressSelectPerk      { "SkillProgress.SelectPerk",     REL::RelocationID(51648, 52521), 0x1DA,  0x1CD,  kNone, "E8", "E8" };
	inline const Site ProgressHideLevel       { "SkillProgress.UpdateDescriptionCard", REL::RelocationID(51654, 52527), 0xFAD, 0x108F, kNone, "80 3D ?? ?? ?? ?? 00", "80 3D ?? ?? ?? ?? 00" };
	inline const Site ProgressSkillInfo       { "SkillProgress.GetSkillInfo",   REL::RelocationID(40552, 41559), 0x0,    0x0,    kNone, "", "" };
	inline const Site ProgressRequirements    { "SkillProgress.BuildDescriptionString", REL::RelocationID(23356, 23826), 0x0, 0x0, kNone, "", "" };
	inline const Site SkillUseBottomBar       { "SkillUse.UpdateSelectedItemDisplay", REL::RelocationID(50566, 51458), 0x1AF, 0x37D, kNone, "83 F8 11 77 07 E8 ?? ?? ?? ?? EB 06 E8", "80 F9 11 77 0D" };
	inline const Site SkillUseCraft           { "SkillUse.FinishCraftItem",     REL::RelocationID(50476, 51369), 0x78,   0x83,   kNone, "83 F8 11 77 1A", "83 F8 11 77 1E" };
	inline const Site TrainingSetupMenu       { "Training.SetupMenu",           REL::RelocationID(51792, 52666), 0x61,   0x63,   kNone, "E8", "E8" };
	inline const Site TrainingSkillName       { "Training.GetActorValueName",   REL::RelocationID(26561, 27192), 0x79,   0x83,   kNone, "33 C0 48 83 C4 20", "33 C0 48 83 C4 20" };
	inline const Site TrainingMaxLevel        { "Training.GetTrainingSkillLevel", REL::RelocationID(23959, 24450), 0x0,  0x0,    kNone, "0F B6 41 55 C3 CC CC CC CC CC CC CC CC CC CC CC", "0F B6 41 55 C3 CC CC CC CC CC CC CC CC CC CC CC" };
	inline const Site TrainingTrain           { "Training.Train",               REL::RelocationID(51793, 52667), 0xCE,   0xD8,   kNone, "E8", "E8" };
	inline const Site UpdateOnIdle            { "Update.OnIdle",                REL::RelocationID(35565, 36564), 0x1E,   0x3E,   kNone, "E8", "E8" };
	inline const Site UpdateBeastMode         { "Update.OpenStatsMenu",         REL::RelocationID(51643, 52516), 0x63,   0x63,   kNone, "88 1D", "88 1D" };
	inline const Site UpdateExitMode          { "Update.DtorImpl",              REL::RelocationID(51637, 52509), 0x24A,  0x236,  kNone, "44 88 2D", "44 88 2D" };
	// clang-format on

	inline const Site* const ALL[] = {
		&BeastInitSkills1, &BeastInitSkills2, &BeastHandleMovement,
		&ConstLoadSkydome, &ConstGetPoint, &ConstEnter1, &ConstEnter2, &ConstExit1, &ConstExit2, &ConstKinect, &ConstUpdate,
		&LegendaryReset, &LegendaryRefund, &LegendaryAvailable,
		&MenuCreate, &MenuCtor, &MenuCamera, &MenuActorValueInfo, &MenuStars1, &MenuStars2, &MenuClose,
		&NavSelectedTree, &NavSelectedTreeRetn, &NavLockRotation, &NavRotationSpeed,
		&ScaleformLoadMovie, &SkillBooksRead,
		&SkillInfoStats, &SkillInfoStatsRetn, &SkillInfoDescription,
		&ProgressPerkCount, &ProgressSelectPerk, &ProgressHideLevel, &ProgressSkillInfo, &ProgressRequirements,
		&SkillUseBottomBar, &SkillUseCraft,
		&TrainingSetupMenu, &TrainingSkillName, &TrainingMaxLevel, &TrainingTrain,
		&UpdateOnIdle, &UpdateBeastMode, &UpdateExitMode,
	};
}
