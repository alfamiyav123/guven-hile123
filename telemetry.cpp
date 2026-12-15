#include <pch/pch.hpp>
#include <utilities/logging/logging.hpp>

#include "../telemetry.hpp"

namespace systems::telemetry {

	namespace {

		HANDLE g_mapping{};
		snapshot* g_block{};

	} // namespace

	bool start( )
	{
		if ( g_block )
		{
			return true;
		}

		// Local\ keeps the block inside this logon session: the companion
		// process runs as the same user, and a Global\ name would need
		// privileges the game does not have.
		g_mapping = CreateFileMappingW(
			INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
			0, static_cast<DWORD>( sizeof( snapshot ) ), k_shared_name );

		if ( !g_mapping )
		{
			logging::console::print( xs( "[radar] paylasimli bellek olusturulamadi ({})" ), GetLastError( ) );
			return false;
		}

		g_block = static_cast<snapshot*>(
			MapViewOfFile( g_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof( snapshot ) ) );

		if ( !g_block )
		{
			logging::console::print( xs( "[radar] bellek haritalanamadi ({})" ), GetLastError( ) );
			CloseHandle( g_mapping );
			g_mapping = nullptr;
			return false;
		}

		std::memset( g_block, 0, sizeof( snapshot ) );
		g_block->version = k_version;

		logging::console::print( xs( "[radar] telemetri acildi ({} bayt)" ), sizeof( snapshot ) );
		return true;
	}

	void stop( )
	{
		if ( g_block )
		{
			// Zero the count so a still-running reader shows an empty match
			// rather than the last frame before injection ended.
			g_block->player_count = 0;
			g_block->sequence += 2;

			UnmapViewOfFile( g_block );
			g_block = nullptr;
		}

		if ( g_mapping )
		{
			CloseHandle( g_mapping );
			g_mapping = nullptr;
		}
	}

	bool running( )
	{
		return g_block != nullptr;
	}

	void publish( const snapshot& snap )
	{
		if ( !g_block )
		{
			return;
		}

		// Odd sequence = write in progress. The reader checks it either side of
		// its copy and retries on a mismatch, so a torn frame is skipped rather
		// than shown. Release/acquire ordering keeps the payload writes from
		// being reordered past the counter.
		const auto seq = g_block->sequence + 1;

		reinterpret_cast<std::atomic<std::uint32_t>*>( &g_block->sequence )
			->store( seq, std::memory_order_release );

		std::memcpy(
			reinterpret_cast<std::byte*>( g_block ) + sizeof( std::uint32_t ) * 2,
			reinterpret_cast<const std::byte*>( &snap ) + sizeof( std::uint32_t ) * 2,
			sizeof( snapshot ) - sizeof( std::uint32_t ) * 2 );

		reinterpret_cast<std::atomic<std::uint32_t>*>( &g_block->sequence )
			->store( seq + 1, std::memory_order_release );
	}

} // namespace systems::telemetry
