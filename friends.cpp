#include <pch/pch.hpp>
#include <utilities/memory/memory.hpp>
#include <protection/game_addresses.hpp>
#include "../steam.hpp"

namespace steam {

	namespace detail {

		inline std::atomic<std::uintptr_t> friends_interface{};

	} // namespace detail

	bool friends::initialize( )
	{
		const auto factory = MODULE_EXPORT( "steam_api64.dll:SteamAPI_SteamFriends_v018" );
		const auto interface_ptr = factory ? memory::call<std::uintptr_t>( factory ) : 0;
		detail::friends_interface.store( interface_ptr, std::memory_order_release );
		return interface_ptr != 0;
	}

	bool friends::is_available( ) noexcept
	{
		return detail::friends_interface.load( std::memory_order_acquire ) != 0;
	}

	int friends::get_medium_friend_avatar( std::uint64_t steam_id )
	{
		const auto interface_ptr = detail::friends_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamFriends_GetMediumFriendAvatar" );
		if ( !interface_ptr || !function || !steam_id )
		{
			return -1;
		}

		return memory::call<int>( function, interface_ptr, steam_id );
	}

	int friends::get_clan_count( )
	{
		const auto interface_ptr = detail::friends_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamFriends_GetClanCount" );
		if ( !interface_ptr || !function )
		{
			return 0;
		}

		return memory::call<int>( function, interface_ptr );
	}

	std::uint64_t friends::get_clan_by_index( int index )
	{
		const auto interface_ptr = detail::friends_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamFriends_GetClanByIndex" );
		if ( !interface_ptr || !function || index < 0 )
		{
			return 0;
		}

		return memory::call<std::uint64_t>( function, interface_ptr, index );
	}

	bool friends::activate_overlay_to_web_page( const char* url )
	{
		const auto interface_ptr = detail::friends_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage" );
		if ( !interface_ptr || !function || !url || !url[ 0 ] )
		{
			return false;
		}

		// Ikinci parametre EActivateGameOverlayToWebPageMode: 0 = Default,
		// yani overlay'in normal tarayici sekmesi. 1 (Modal) pencereyi kilitli
		// bir diyaloga sokuyor ve kullanici gruba katildiktan sonra oyuna
		// donmek icin fazladan bir adim atmak zorunda kaliyor.
		memory::call<void>( function, interface_ptr, url, 0 );
		return true;
	}

	const char* friends::get_clan_name( std::uint64_t clan_id )
	{
		const auto interface_ptr = detail::friends_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamFriends_GetClanName" );
		if ( !interface_ptr || !function || !clan_id )
		{
			return nullptr;
		}

		return memory::call<const char*>( function, interface_ptr, clan_id );
	}

	bool friends::is_in_group( std::string_view name_fragment )
	{
		if ( name_fragment.empty( ) )
		{
			return false;
		}

		const auto count = get_clan_count( );

		// A user in hundreds of groups would otherwise turn this into a long
		// walk on whatever thread asked. Steam's own limit is well under this.
		constexpr auto k_scan_cap{ 256 };

		for ( auto i = 0; i < count && i < k_scan_cap; ++i )
		{
			const auto clan = get_clan_by_index( i );
			if ( !clan )
			{
				continue;
			}

			const auto name = get_clan_name( clan );
			if ( !name )
			{
				continue;
			}

			std::string lower{ name };
			std::string needle{ name_fragment };

			for ( auto& c : lower )
			{
				c = static_cast< char >( std::tolower( static_cast< unsigned char >( c ) ) );
			}

			for ( auto& c : needle )
			{
				c = static_cast< char >( std::tolower( static_cast< unsigned char >( c ) ) );
			}

			if ( lower.find( needle ) != std::string::npos )
			{
				return true;
			}
		}

		return false;
	}

} // namespace steam
