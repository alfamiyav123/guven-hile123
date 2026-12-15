#include <pch/pch.hpp>
#include <utilities/memory/memory.hpp>
#include <protection/game_addresses.hpp>
#include "../steam.hpp"

namespace steam {

	namespace detail {

		inline std::atomic<std::uintptr_t> user_interface{};

	} // namespace detail

	bool user::initialize( )
	{
		const auto factory = MODULE_EXPORT( "steam_api64.dll:SteamAPI_SteamUser_v023" );
		const auto interface_ptr = factory ? memory::call<std::uintptr_t>( factory ) : 0;
		detail::user_interface.store( interface_ptr, std::memory_order_release );
		return interface_ptr != 0;
	}

	bool user::is_available( ) noexcept
	{
		return detail::user_interface.load( std::memory_order_acquire ) != 0;
	}

	std::uint64_t user::get_steam_id( )
	{
		const auto interface_ptr = detail::user_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamUser_GetSteamID" );
		if ( !interface_ptr || !function )
		{
			return 0;
		}

		return memory::call<std::uint64_t>( function, interface_ptr );
	}

} // namespace steam
