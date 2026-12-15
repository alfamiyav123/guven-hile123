#pragma once

// Build-time tier. 0 = free, 1..6 = paid levels.
//
// The rule this file exists to enforce: a feature that is not in a tier must
// not be COMPILED into that tier's binary. Not disabled, not hidden behind a
// flag -- absent. A runtime `if ( tier >= 4 )` leaves the aimbot sitting in
// the free dll waiting for someone to flip a byte; `#if` leaves nothing to
// flip.
//
// Undefined means full version, so the existing Development and Ship
// configurations keep behaving exactly as they did before tiers existed.

// Katil 5 kaynak paketi: ragebot kaynagi bu pakette yok, tavan 5.
#if !defined( YTPAVLOV_TIER )
#	define YTPAVLOV_TIER 5
#endif

#if YTPAVLOV_TIER < 0 || YTPAVLOV_TIER > 5
#	error "Bu kaynak paketi 0..5 uretir; ragebot tier 6 dahil degil."
#endif

// Discord booster build: free plus a little, still below katil 1.
//
// A separate flag rather than a tier of its own. Inserting it as tier 1 would
// renumber katil 1..6 into 2..7, and those numbers are already printed on the
// price list, the readme files and the account tab -- a rename that buys
// nothing and breaks everything that refers to them.
#if !defined( YTPAVLOV_BOOSTER )
#	define YTPAVLOV_BOOSTER 0
#endif

// Reads better than a bare comparison at the use site, and greps cleanly.
#define TIER_AT_LEAST( n ) ( YTPAVLOV_TIER >= ( n ) )
#define TIER_IS_FREE       ( YTPAVLOV_TIER == 0 )

// Two levels so the argument is expanded before it is stringified -- a single
// level would produce the literal "YTPAVLOV_TIER".
#define TIER_STRINGIFY_IMPL( x ) #x
#define STRINGIFY_TIER( x )      TIER_STRINGIFY_IMPL( x )

namespace tiers {

	inline constexpr auto current{ YTPAVLOV_TIER };

	// Feature gates, in one place. Everything else in the codebase asks these
	// rather than comparing YTPAVLOV_TIER itself, so the whole distribution
	// can be re-cut by editing this block alone.
	//
	// Levels as agreed with the user (2026-08-13):
	//   free  - skeleton esp only, one fixed knife
	//   1-3   - visuals grow: box/name/health, glow, then full esp
	//   4     - legitbot + skin changer ("reis")
	//   5     - chams, silent aim, world
	//   6     - everything, ragebot included

	inline constexpr auto booster           { YTPAVLOV_BOOSTER != 0 };

	inline constexpr auto esp_skeleton      { TIER_AT_LEAST( 0 ) };

	// Split finer than the rest so the booster build has somewhere to sit:
	// it gets to see WHO a player is and how hurt they are, while the box and
	// the ammo bar stay behind katil 1. That is a visible difference in game
	// without handing over the paid tier.
	inline constexpr auto esp_name          { TIER_AT_LEAST( 1 ) || booster };
	inline constexpr auto esp_health        { TIER_AT_LEAST( 1 ) || booster };
	inline constexpr auto esp_box           { TIER_AT_LEAST( 1 ) };
	inline constexpr auto esp_ammo          { TIER_AT_LEAST( 1 ) };

	// Kept for the places that want "anything above the free set".
	inline constexpr auto esp_basic         { TIER_AT_LEAST( 1 ) };
	inline constexpr auto esp_full          { TIER_AT_LEAST( 3 ) };  // weapon, flags, arrows
	inline constexpr auto glow              { TIER_AT_LEAST( 2 ) };
	inline constexpr auto item_esp          { TIER_AT_LEAST( 2 ) };
	inline constexpr auto projectile_esp    { TIER_AT_LEAST( 3 ) };

	inline constexpr auto movement_basic    { TIER_AT_LEAST( 0 ) };  // bhop + airstrafe
	inline constexpr auto movement_full     { TIER_AT_LEAST( 3 ) };

	inline constexpr auto legitbot          { TIER_AT_LEAST( 4 ) };
	inline constexpr auto skin_changer      { TIER_AT_LEAST( 4 ) };
	inline constexpr auto panels            { TIER_AT_LEAST( 4 ) };  // bomb, spectators, stats

	inline constexpr auto chams             { TIER_AT_LEAST( 5 ) };
	inline constexpr auto ragebot           { TIER_AT_LEAST( 6 ) };
	inline constexpr auto world             { TIER_AT_LEAST( 5 ) };
	inline constexpr auto config_sharing    { TIER_AT_LEAST( 5 ) };
	inline constexpr auto glove_agent       { TIER_AT_LEAST( 5 ) };

	inline constexpr auto themes            { TIER_AT_LEAST( 6 ) };
	inline constexpr auto misc_full         { TIER_AT_LEAST( 6 ) };

	// Obligations run the other way: the lower the tier, the more it has to
	// carry. Free must always display clantag (ads), Tier 1+ and Booster can toggle.
	// Only Tier 6 can remove watermark too.
	inline constexpr auto forced_clantag    { TIER_IS_FREE && !booster };
	inline constexpr auto can_toggle_clantag{ TIER_AT_LEAST( 1 ) || booster };
	inline constexpr auto forced_watermark  { !TIER_AT_LEAST( 6 ) };

	// Chat spammer disabled for free tier, available for booster and tier 1+
	inline constexpr auto chat_spammer_available { booster || TIER_AT_LEAST( 1 ) };

	// The free build's single knife: Karambit | Doppler, not selectable.
	inline constexpr auto fixed_knife_def   { 507 };   // weapon_karambit
	inline constexpr auto fixed_knife_paint { 415 };   // Doppler
	inline constexpr auto fixed_knife_seed  { 387 };

	// Shown on the account tab so a user can tell at a glance which build they
	// are running -- and so a screenshot of a bug says which one it came from.
	inline constexpr const char* badge_text =
#if   YTPAVLOV_BOOSTER != 0
		"BOOSTER";
#elif YTPAVLOV_TIER == 0
		"BEDAVA";
#elif YTPAVLOV_TIER == 6
		"TAM SURUM";
#else
		"KATIL " STRINGIFY_TIER( YTPAVLOV_TIER );
#endif

	// The Steam group every build asks the user to join. Membership is checked
	// against the group NAME rather than its numeric id, which nothing in this
	// project records.
	inline constexpr auto group_name{ "ytpavlov" };
	inline constexpr auto group_url { L"https://steamcommunity.com/groups/ytpavlov" };

	// Ayni adres, Steam overlay icin dar karakterli. Steam'in duz C API'si
	// const char* aliyor; iki ayri sabit yerine burada yan yana duruyorlar ki
	// biri degisip oteki kalmasin.
	inline constexpr auto group_url_utf8{ "https://steamcommunity.com/groups/ytpavlov" };

} // namespace tiers
