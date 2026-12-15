#pragma once

#include <core/tier.hpp>
#include <utilities/steam/steam.hpp>

// Steam group gate.
//
// Membership was previously shown on the account tab and otherwise ignored --
// a user who was not in the group could still use everything. This makes it a
// real condition: no menu, no features, until they join.
//
// What this is NOT: protection. Anyone willing to patch a byte gets past it,
// and that is fine. The point is that joining is easier than patching, so
// almost everyone joins. A gate only has to be more annoying to remove than
// to satisfy.
//
// The check is deliberately forgiving in one direction: if Steam cannot be
// reached at all -- interface missing, api not initialised -- the gate stays
// OPEN. Locking someone out because our own steam binding failed would turn
// a growth tool into a support queue.

namespace group_gate {

	namespace detail {

		inline std::atomic_bool g_member{ false };
		inline std::atomic_bool g_checked{ false };
		inline std::atomic_bool g_steam_dead{ false };
		inline float g_next_check{ 0.0f };
		inline float g_elapsed{ 0.0f };

	} // namespace detail

	// Called once a frame. Steam is asked every few seconds rather than every
	// frame: the call walks the user's entire group list, and the answer only
	// changes when they act on the prompt -- which takes them through the
	// overlay and back, several seconds at best.
	inline void update( float dt )
	{
		detail::g_elapsed += dt;

		if ( detail::g_checked.load( std::memory_order_relaxed )
			&& detail::g_elapsed < detail::g_next_check )
		{
			return;
		}

		detail::g_next_check = detail::g_elapsed + 5.0f;

		if ( !steam::friends::is_available( ) )
		{
			// Steam not bound yet. Say so rather than reporting "not a member",
			// which would lock out every user during the first seconds after
			// injection.
			detail::g_steam_dead.store( true, std::memory_order_relaxed );
			return;
		}

		detail::g_steam_dead.store( false, std::memory_order_relaxed );
		detail::g_member.store(
			steam::friends::is_in_group( tiers::group_name ), std::memory_order_relaxed );
		detail::g_checked.store( true, std::memory_order_relaxed );
	}

	[[nodiscard]] inline bool is_member( )
	{
		return detail::g_member.load( std::memory_order_relaxed );
	}

	// True while everything should stay shut. Open when the user is a member,
	// and also open when Steam could not be asked at all.
	[[nodiscard]] inline bool locked( )
	{
		if ( detail::g_steam_dead.load( std::memory_order_relaxed ) )
		{
			return false;
		}

		if ( !detail::g_checked.load( std::memory_order_relaxed ) )
		{
			return false;
		}

		return !detail::g_member.load( std::memory_order_relaxed );
	}

	// Opens the group page in the browser. shell32 is resolved at run time
	// rather than imported, matching what the community tab already does --
	// a static ShellExecuteW import is a needless entry in the import table.
	inline void open_group_page( )
	{
		// Ikinci savunma hatti. Asil hata cagiran taraftaydi (kapi penceresi
		// girdiyi tuketmiyordu, bkz. menu.core.cpp draw_group_notice), ama bu
		// fonksiyonun tek bir yanlis cagriyla yuzlerce sekme acabilmesi basli
		// basina bir kusur. Iki saniyeden sik acilmiyor.
		static std::atomic<std::uint64_t> s_last_open{};

		const auto now = GetTickCount64( );
		const auto prev = s_last_open.load( std::memory_order_relaxed );

		if ( prev != 0 && now - prev < 2000 )
		{
			return;
		}
		s_last_open.store( now, std::memory_order_relaxed );

		// Once Steam overlay (Shift+Tab). Kullanicinin oturumu orada acik
		// oldugu icin "katil" dugmesi dogrudan calisiyor. Dis tarayicida
		// genelde oturum yok: sayfa aciliyor ama once giris yapmak gerekiyor,
		// ve kullanici bunu "katilamiyorum" olarak yasiyor.
		if ( steam::friends::activate_overlay_to_web_page( tiers::group_url_utf8 ) )
		{
			return;
		}

		// Overlay yoksa tarayici. Oyun -no-browser ile acilmis olabilir ya da
		// steam_api hic yuklenmemis olabilir; o zaman hicbir sey acilmamasindansa
		// dis tarayici iyidir.
		auto module = GetModuleHandleW( L"shell32.dll" );
		const auto owns_module = module == nullptr;

		if ( !module )
		{
			module = LoadLibraryW( L"shell32.dll" );
		}

		if ( !module )
		{
			return;
		}

		using shell_execute_t = HINSTANCE( __stdcall* )(
			HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT );

		if ( const auto fn = reinterpret_cast< shell_execute_t >(
			GetProcAddress( module, "ShellExecuteW" ) ) )
		{
			fn( nullptr, L"open", tiers::group_url, nullptr, nullptr, SW_SHOWNORMAL );
		}

		if ( owns_module )
		{
			FreeLibrary( module );
		}
	}

} // namespace group_gate
