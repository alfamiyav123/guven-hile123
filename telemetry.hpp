#pragma once

#include <cstdint>
#include <atomic>

// Live match snapshot, published for the web radar.
//
// Written by the game thread, read by a separate companion process. The
// injected DLL deliberately does NO networking: opening a socket here would put
// connect timeouts and TLS handshakes on the render thread, which is the same
// class of stall that put MCI calls there and cost a session to find. The DLL
// writes a fixed-size block into shared memory; radar-host.exe does the talking.
//
// Fixed size on purpose -- no pointers, no strings with heap storage, nothing
// that means anything different in another process's address space.

namespace systems::telemetry {

	inline constexpr auto k_max_players{ 64 };
	inline constexpr auto k_name_len{ 32 };
	inline constexpr auto k_map_len{ 40 };

	// Bumped whenever the layout changes, so a stale radar-host refuses the
	// block instead of reading fields that have moved.
	//
	// 2: row grew from 64 to 96 bytes -- money, armor, ping, ammo, pitch and a
	//    widened flag word, to reach parity with what the in-game ESP shows.
	inline constexpr std::uint32_t k_version{ 2 };

	// The backslash MUST be escaped. Written as "Local\y..." the compiler drops
	// the backslash (C4129) and the DLL publishes under a name radar-host never
	// looks for -- the block exists, the reader waits forever, and nothing in
	// either log says why. Cost a session to find; do not "simplify" this.
	//
	// Deliberately NOT renamed per version: keeping one name means a mismatched
	// pair still meets and reports "surum uyusmuyor". Renaming would send them
	// past each other in silence, which is the failure mode that hurt before.
	inline constexpr wchar_t k_shared_name[ ]{ L"Local\\ytpavlov_radar_v1" };

#pragma pack( push, 1 )

	struct player
	{
		std::uint64_t steam_id;      // @0
		char name[ k_name_len ];     // @8

		float x, y, z;               // @40
		float yaw;                   // @52
		float pitch;                 // @56  -- 3B gorunum icin

		std::int16_t health;         // @60
		std::int16_t armor;          // @62
		std::int16_t money;          // @64  -- en fazla 16000, int16 yeter
		std::uint16_t ping;          // @66
		std::uint16_t weapon_id;     // @68  -- item tanim indeksi
		std::uint16_t ammo;          // @70  -- sarjordeki
		std::uint16_t ammo_max;      // @72
		std::uint16_t reserve;       // @74  -- yedek cephane

		// bit0 alive   bit1 local    bit2 has_bomb  bit3 defusing
		// bit4 helmet  bit5 defuser  bit6 scoped    bit7 flashed
		std::uint16_t flags;         // @76

		std::uint8_t team;           // @78

		// Rounds the row to 96 bytes. A fixed stride keeps the reader's
		// indexing trivial and leaves room for a field without moving anything
		// that follows.
		std::uint8_t reserved[ 17 ]; // @79
	};

	struct snapshot
	{
		std::uint32_t version;

		// Bumped before and after each write. A reader that sees an odd value,
		// or a different value either side of its read, got a torn frame and
		// simply waits for the next one -- cheaper and simpler than a lock
		// shared across process boundaries, and a dropped frame at 10 Hz costs
		// nothing.
		std::uint32_t sequence;

		std::uint64_t timestamp_ms;
		char map[ k_map_len ];

		std::uint8_t player_count;
		std::uint8_t bomb_state;   // 0 none, 1 carried, 2 planted, 3 defused, 4 exploded
		float bomb_x, bomb_y, bomb_z;
		float bomb_timer;

		player players[ k_max_players ];
	};

#pragma pack( pop )

	static_assert( sizeof( player ) == 96, "player row must stay fixed size" );

	// Publishes into the shared block. No-op until start() succeeds, so the
	// feature costs one branch when the radar is off.
	bool start( );
	void stop( );
	[[nodiscard]] bool running( );

	// Called from the render path with an already-built snapshot.
	void publish( const snapshot& snap );

} // namespace systems::telemetry
