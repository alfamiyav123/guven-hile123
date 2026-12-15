#include <pch/pch.hpp>
#include <utilities/memory/memory.hpp>
#include <protection/game_addresses.hpp>
#include "../steam.hpp"

namespace steam {

	namespace detail {

		inline std::atomic<std::uintptr_t> utils_interface{};

	} // namespace detail

	bool utils::initialize( )
	{
		const auto factory = MODULE_EXPORT( "steam_api64.dll:SteamAPI_SteamUtils_v010" );
		const auto interface_ptr = factory ? memory::call<std::uintptr_t>( factory ) : 0;
		detail::utils_interface.store( interface_ptr, std::memory_order_release );
		return interface_ptr != 0;
	}

	bool utils::is_available( ) noexcept
	{
		return detail::utils_interface.load( std::memory_order_acquire ) != 0;
	}

	bool utils::get_image_size( int image, std::uint32_t* width, std::uint32_t* height )
	{
		const auto interface_ptr = detail::utils_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamUtils_GetImageSize" );
		if ( !interface_ptr || !function || image <= 0 || !width || !height )
		{
			return false;
		}

		return memory::call<bool>( function, interface_ptr, image, width, height );
	}

	bool utils::get_image_rgba( int image, std::uint8_t* dest, int dest_size )
	{
		const auto interface_ptr = detail::utils_interface.load( std::memory_order_acquire );
		const auto function = MODULE_EXPORT( "steam_api64.dll:SteamAPI_ISteamUtils_GetImageRGBA" );
		if ( !interface_ptr || !function || image <= 0 || !dest || dest_size <= 0 )
		{
			return false;
		}

		return memory::call<bool>( function, interface_ptr, image, dest, dest_size );
	}

} // namespace steam
