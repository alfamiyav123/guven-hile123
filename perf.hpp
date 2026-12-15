#pragma once

#include "logging.hpp"

// Frame-time probes.
//
// Stutter reports are the one thing that cannot be chased by reading code: the
// cost is spread across a hook that runs thousands of times a second, and the
// expensive path is rarely the one that looks expensive. Every performance bug
// found in this project so far -- 720 engine calls per shot in
// find_spread_correction, a one-slot spread cache re-entering the engine 256
// times per tick, an MCI command per frame on the render thread -- was found by
// measuring, and each of the earlier guesses at them was wrong.
//
// Usage: PERF_SCOPE( "name" ) at the top of a function. Cost is two
// QueryPerformanceCounter calls and one atomic add, so probes can stay in
// permanently; the dump only runs when the setting is on.

namespace perf {

	inline constexpr auto k_max_slots{ 16 };

	struct slot
	{
		const char* name{};
		std::atomic<std::uint64_t> ticks{};
		std::atomic<std::uint32_t> calls{};
	};

	namespace detail {

		inline std::array<slot, k_max_slots> g_slots{};
		inline std::atomic<int> g_slot_count{};
		inline std::atomic<bool> g_enabled{};

		[[nodiscard]] inline std::int64_t frequency( ) noexcept
		{
			static const auto freq = [ ]( )
				{
					LARGE_INTEGER f{};
					QueryPerformanceFrequency( &f );
					return f.QuadPart ? f.QuadPart : 1;
				}( );

			return freq;
		}

		[[nodiscard]] inline std::int64_t now( ) noexcept
		{
			LARGE_INTEGER c{};
			QueryPerformanceCounter( &c );
			return c.QuadPart;
		}

		// Slots are claimed once per call site and cached in a local static, so
		// the name lookup does not repeat.
		[[nodiscard]] inline int claim( const char* name ) noexcept
		{
			const auto index = g_slot_count.fetch_add( 1, std::memory_order_relaxed );
			if ( index >= k_max_slots )
			{
				return -1;
			}

			g_slots[ index ].name = name;
			return index;
		}

	} // namespace detail

	inline void set_enabled( bool on ) noexcept
	{
		detail::g_enabled.store( on, std::memory_order_release );
	}

	[[nodiscard]] inline bool enabled( ) noexcept
	{
		return detail::g_enabled.load( std::memory_order_acquire );
	}

	class scope
	{
	public:
		explicit scope( int index ) noexcept
			: m_index{ index }
			, m_start{ index >= 0 ? detail::now( ) : 0 }
		{
		}

		~scope( ) noexcept
		{
			if ( this->m_index < 0 )
			{
				return;
			}

			auto& s = detail::g_slots[ this->m_index ];
			s.ticks.fetch_add(
				static_cast<std::uint64_t>( detail::now( ) - this->m_start ),
				std::memory_order_relaxed );
			s.calls.fetch_add( 1, std::memory_order_relaxed );
		}

		scope( const scope& ) = delete;
		scope& operator=( const scope& ) = delete;

	private:
		int m_index{};
		std::int64_t m_start{};
	};

	// Prints accumulated time per probe and resets. Called on an interval so the
	// numbers read as "milliseconds per second of play", which is directly
	// comparable to a frame budget: 16.6 ms is one frame at 60 fps.
	inline void dump( float seconds_elapsed )
	{
		if ( !enabled( ) || seconds_elapsed <= 0.0f )
		{
			return;
		}

		const auto count = std::min( detail::g_slot_count.load( std::memory_order_relaxed ), k_max_slots );
		const auto freq = static_cast<double>( detail::frequency( ) );

		for ( auto i = 0; i < count; ++i )
		{
			auto& s = detail::g_slots[ i ];

			const auto ticks = s.ticks.exchange( 0, std::memory_order_relaxed );
			const auto calls = s.calls.exchange( 0, std::memory_order_relaxed );

			if ( !calls || !s.name )
			{
				continue;
			}

			const auto total_ms = ( static_cast<double>( ticks ) / freq ) * 1000.0;
			const auto per_second = total_ms / seconds_elapsed;

			logging::console::print(
				xs( "[perf] {:<22} {:>7.2f} ms/s  {:>6} calls  {:>7.4f} ms each\n" ),
				s.name,
				per_second,
				calls,
				calls ? total_ms / static_cast<double>( calls ) : 0.0 );
		}
	}

} // namespace perf

#define PERF_CONCAT_INNER( a, b ) a##b
#define PERF_CONCAT( a, b ) PERF_CONCAT_INNER( a, b )

#define PERF_SCOPE( name )                                                     \
	static const int PERF_CONCAT( perf_slot_, __LINE__ ) = ::perf::detail::claim( name ); \
	::perf::scope PERF_CONCAT( perf_scope_, __LINE__ ){                         \
		::perf::enabled( ) ? PERF_CONCAT( perf_slot_, __LINE__ ) : -1 }
