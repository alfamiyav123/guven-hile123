#include <pch/pch.hpp>

#include <cstdio>

#include <utilities/logging/logging.hpp>
#include <utilities/addresses/addresses.hpp>
#include <utilities/security/security.hpp>
#include <utilities/memory/memory.hpp>
#include <utilities/threadpool/threadpool.hpp>
#include <utilities/steam/steam.hpp>

#include <core/hooks/hooks.hpp>
#include <core/systems/systems.hpp>
#include <core/settings.hpp>
#include <core/features/features.hpp>
#include <core/rendering/rendering.hpp>

#include <utilities/diag.hpp>

namespace {

	constexpr auto instance_mutex_name = L"Local\\ytpavlov_cs2_single_instance_v1";
	HANDLE g_instance_mutex{};

	std::atomic<LPTOP_LEVEL_EXCEPTION_FILTER> g_previous_exception_filter{};
	PVOID g_vectored_exception_handler{};

	LONG WINAPI diag_unhandled_exception_filter( EXCEPTION_POINTERS* info );

#if defined( DEV ) || defined( YTPAVLOV_CRASH_DUMPS )
	hooking::jmp g_minidump_hook{};
	hooking::jmp g_terminate_process_hook{};

	BOOL WINAPI diag_minidump_write_detour(
		HANDLE process,
		DWORD process_id,
		HANDLE file,
		unsigned long dump_type,
		diag::minidump_exception_information* exception,
		void* user_stream,
		void* callback )
	{
		const auto original =
			g_minidump_hook.original<diag::minidump_write_fn>( );
		if ( !diag::g_writing_minidump.load( std::memory_order_relaxed ) &&
			exception &&
			!exception->client_pointers &&
			exception->exception_pointers )
		{
			diag::record_crash(
				exception->exception_pointers,
				"game fatal handler (Source 2 caught the exception)" );
		}

		return original
			? original(
				process,
				process_id,
				file,
				dump_type,
				exception,
				user_stream,
				callback )
			: FALSE;
	}

	bool install_game_crash_capture( )
	{
		if ( !diag::g_minidump_write )
		{
			return false;
		}

		if ( !hooking::manager::create( {
				{
					&g_minidump_hook,
					reinterpret_cast<void*>( diag_minidump_write_detour ),
					"dbghelp!MiniDumpWriteDump",
					reinterpret_cast<std::uintptr_t>( diag::g_minidump_write )
				}
			} ) )
		{
			diag::write(
				diag::level::warning,
				"failed to hook the Source 2 minidump path; "
				"only self/unhandled crashes will be captured" );
			return false;
		}

		diag::write(
			diag::level::info,
			"Source 2 fatal minidump path hooked" );
		return true;
	}

	BOOL WINAPI diag_terminate_process_detour(
		HANDLE process,
		UINT exit_code )
	{
		const auto original =
			g_terminate_process_hook.original<decltype( &TerminateProcess )>( );

		if ( GetProcessId( process ) == GetCurrentProcessId( ) )
		{
			char stage[ 96 ]{};
			_snprintf_s(
				stage,
				sizeof( stage ),
				_TRUNCATE,
				"TerminateProcess requested for CS2; exit_code=0x%08X",
				exit_code );
			diag::capture_snapshot( stage );
		}

		return original ? original( process, exit_code ) : FALSE;
	}

	bool install_termination_capture( )
	{
		const auto kernel32 = GetModuleHandleW( L"kernel32.dll" );
		const auto terminate_process = kernel32
			? GetProcAddress( kernel32, "TerminateProcess" )
			: nullptr;
		if ( !terminate_process ||
			!hooking::manager::create( {
				{
					&g_terminate_process_hook,
					reinterpret_cast<void*>( diag_terminate_process_detour ),
					"kernel32!TerminateProcess",
					reinterpret_cast<std::uintptr_t>( terminate_process )
				}
			} ) )
		{
			diag::write(
				diag::level::warning,
				"failed to hook forced process termination" );
			return false;
		}

		diag::write(
			diag::level::info,
			"forced process termination capture hooked" );
		return true;
	}
#endif

	LONG CALLBACK diag_vectored_exception_filter( EXCEPTION_POINTERS* info )
	{
		if ( !info || !info->ExceptionRecord ||
			!diag::is_serious_exception( info->ExceptionRecord->ExceptionCode ) )
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}

		if ( diag::probe_active( ) )
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}

		// The host or Steam may replace the single process-wide last-chance
		// filter after injection. Re-arm it at first chance and preserve the
		// displaced handler so the host still receives the crash after us.
		const auto displaced_filter =
			SetUnhandledExceptionFilter( diag_unhandled_exception_filter );
		if ( displaced_filter != diag_unhandled_exception_filter )
		{
			g_previous_exception_filter.store(
				displaced_filter,
				std::memory_order_release );
		}

		if ( diag::is_module_address( info->ExceptionRecord->ExceptionAddress ) )
		{
			const auto exception_scope_depth =
				diag::g_exception_scope_depth.load( std::memory_order_relaxed );
			const auto exception_phase =
				diag::g_exception_phase.load( std::memory_order_relaxed );
			diag::record_crash(
				info,
				exception_scope_depth
					? exception_phase
					: "first-chance fault in YTPAVLOV DLL" );
			return EXCEPTION_CONTINUE_SEARCH;
		}

		if ( diag::g_exception_scope_depth.load( std::memory_order_relaxed ) == 0 )
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}

		const auto code = info->ExceptionRecord->ExceptionCode;
		const auto instruction =
			reinterpret_cast<std::uintptr_t>( info->ExceptionRecord->ExceptionAddress );
		const auto accessed =
			info->ExceptionRecord->NumberParameters > 1
				? info->ExceptionRecord->ExceptionInformation[ 1 ]
				: 0;

		HMODULE fault_module{};
		char module_path[ MAX_PATH ]{ "unknown" };
		std::uintptr_t module_base{};
		if ( instruction &&
			GetModuleHandleExA(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
					GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCSTR>( instruction ), &fault_module ) )
		{
			module_base = reinterpret_cast<std::uintptr_t>( fault_module );
			GetModuleFileNameA( fault_module, module_path, MAX_PATH );
		}

		const auto* module_name = strrchr( module_path, '\\' );
		module_name = module_name ? module_name + 1 : module_path;

		char buf[ 384 ]{};
		_snprintf_s(
			buf, sizeof( buf ), _TRUNCATE,
			"FEATURE EXCEPTION [%s] 0x%08lX at %s+0x%llX (0x%p), accessed 0x%p",
			diag::g_exception_phase.load( std::memory_order_relaxed ),
			code,
			module_name,
			module_base
				? static_cast<unsigned long long>( instruction - module_base )
				: 0ull,
			info->ExceptionRecord->ExceptionAddress,
			reinterpret_cast<void*>( accessed ) );
		diag::step( buf );

		return EXCEPTION_CONTINUE_SEARCH;
	}

	LONG WINAPI diag_unhandled_exception_filter( EXCEPTION_POINTERS* info )
	{
		if ( !info || !info->ExceptionRecord )
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}

		const auto instruction =
			reinterpret_cast<std::uintptr_t>( info->ExceptionRecord->ExceptionAddress );
		const auto accessed =
			info->ExceptionRecord->NumberParameters > 1
				? info->ExceptionRecord->ExceptionInformation[ 1 ]
				: 0;

		HMODULE fault_module{};
		char module_path[ MAX_PATH ]{ "unknown" };
		std::uintptr_t module_base{};
		if ( instruction &&
			GetModuleHandleExA(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
					GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCSTR>( instruction ), &fault_module ) )
		{
			module_base = reinterpret_cast<std::uintptr_t>( fault_module );
			GetModuleFileNameA( fault_module, module_path, MAX_PATH );
		}

		const auto* module_name = strrchr( module_path, '\\' );
		module_name = module_name ? module_name + 1 : module_path;

		char buf[ 384 ]{};
		_snprintf_s(
			buf, sizeof( buf ), _TRUNCATE,
			"UNHANDLED EXCEPTION 0x%08lX at %s+0x%llX (0x%p), accessed 0x%p",
			info->ExceptionRecord->ExceptionCode,
			module_name,
			module_base
				? static_cast<unsigned long long>( instruction - module_base )
				: 0ull,
			info->ExceptionRecord->ExceptionAddress,
			reinterpret_cast<void*>( accessed ) );
		diag::write( diag::level::fatal, buf );
		diag::record_crash( info, "unhandled exception" );

		const auto previous_filter =
			g_previous_exception_filter.load( std::memory_order_acquire );
		if ( previous_filter &&
			previous_filter != diag_unhandled_exception_filter )
		{
			return previous_filter( info );
		}

		return EXCEPTION_CONTINUE_SEARCH;
	}

#if defined( DEV )
	#define INIT_FAIL( msg ) \
		do { \
			diag::write( diag::level::error, msg ); \
			return 0; \
		} while ( 0 )

	#define INIT_WARN( msg ) diag::write( diag::level::warning, msg )
#else
	#define INIT_FAIL( msg ) \
		do { \
			diag::write( diag::level::error, msg ); \
			MessageBoxA( nullptr, xs( msg ), xs( "..." ), MB_ICONERROR ); \
			return 0; \
		} while ( 0 )

	#define INIT_WARN( msg ) INIT_FAIL( msg )
#endif

	DWORD WINAPI init_thread_impl( LPVOID param )
	{
		const auto module_handle = static_cast<HMODULE>( param );

		diag::step( "stage: thread start" );
		diag::initialize_crash_dumps( );

		if constexpr ( diag::custom_crash_interception_enabled )
		{
			g_previous_exception_filter.store(
				SetUnhandledExceptionFilter( diag_unhandled_exception_filter ),
				std::memory_order_release );
			g_vectored_exception_handler =
				AddVectoredExceptionHandler( 1, diag_vectored_exception_filter );
			if ( !g_vectored_exception_handler )
			{
				diag::writef(
					diag::level::error,
					"failed to install vectored exception handler; win32_error=%lu",
					GetLastError( ) );
			}
			else
			{
				diag::write( diag::level::info, "crash handlers installed" );
			}
		}
		else
		{
			diag::write(
				diag::level::info,
				"custom crash interception disabled; using Windows Error Reporting" );
		}

		diag::step( "stage: coinit" );
		const auto coinit_result =
			CoInitializeEx( nullptr, COINIT_MULTITHREADED );
		if ( FAILED( coinit_result ) )
		{
			diag::writef(
				diag::level::warning,
				"CoInitializeEx failed; hresult=0x%08lX",
				coinit_result );
		}

		diag::step( "stage: config" );
		config::initialize( );
		settings::finalize_binds( );

		// Line-ups live in their own file rather than the config: they are
		// per-map data people swap with each other, and tying them to a config
		// profile would mean losing the whole set every time one is switched.
		features::misc::g_lineups.load( );

		// Reads addon VPK directories only -- no file contents, so this is a
		// few milliseconds even with several packs mounted.
		features::changer::g_custom_models.scan( );

		diag::step( "stage: regions" );
		security::regions::add_module( module_handle );

		diag::step( "stage: logging" );
		{
			if ( !logging::console::initialize( ) )
			{
#if defined( DEV )
				INIT_WARN( "failed to initialize console logging." );
#else
				INIT_FAIL( "failed to initialize console logging." );
#endif
			}

			if ( !logging::popup::initialize( ) )
			{
#if defined( DEV )
				INIT_WARN( "failed to initialize popup logging." );
#else
				INIT_FAIL( "failed to initialize popup logging." );
#endif
			}
		}

		diag::step( "stage: integrity" );
		{
			if ( !security::integrity::initialize( ) )
			{
				INIT_FAIL( "failed to initialize integrity checks." );
			}

#if defined( DEV ) || defined( YTPAVLOV_CRASH_DUMPS )
			if constexpr ( diag::custom_crash_interception_enabled )
			{
				install_game_crash_capture( );
				install_termination_capture( );
			}
#endif

			if ( !threadpool::initialize( ) )
			{
				INIT_FAIL( "failed to initialize thread pool." );
			}

#if !defined( LOCAL_ONLY_BUILD )
			// Steam only powers cosmetics: spectator avatars and profile data.
			// A failure here must never stop the cheat from loading, so these are
			// reported and stepped over rather than aborting init like the core
			// systems above do. Worst case the avatars simply stay blank.
			{
				auto steam_failures = 0u;

				const auto try_init = [ &steam_failures ]( bool ok, const char* what )
					{
						if ( !ok )
						{
							++steam_failures;
							diag::writef( diag::level::warning, "steam: %s unavailable", what );
						}

						return ok;
					};

				const auto http_ready = try_init( steam::http::initialize( ), "http" );
				const auto friends_ready = try_init( steam::friends::initialize( ), "friends" );
				(void) try_init( steam::user::initialize( ), "user" );
				(void) try_init( steam::utils::initialize( ), "utils" );

				diag::writef(
					diag::level::info,
					"steam profiles: %s (%u subsystem(s) unavailable)",
					( http_ready && friends_ready ) ? "enabled" : "degraded",
					steam_failures );
			}
#else
			diag::write( diag::level::info, "local-only build: Steam HTTP and profile APIs disabled" );
#endif
		}

		diag::step( "stage: wait for modules" );
		{
			// Manual map injections can be very fast, wait for client.dll to load
			while (!memory::get_module_base("client.dll") || !memory::get_module_base("server.dll"))
			{
				Sleep(1000); // Wait 1 second
			}
		}

		diag::step( "stage: addresses" );
		{
			if ( !addresses::modules::initialize( ) )
			{
				INIT_FAIL( "failed to initialize module addresses." );
			}

			if ( !addresses::globals::initialize( ) )
			{
				INIT_FAIL( "failed to initialize global addresses." );
			}

			if ( !addresses::functions::initialize( ) )
			{
				INIT_FAIL( "failed to initialize function addresses." );
			}
		}

		diag::step( "stage: systems" );
		{
#if !defined( SAFE_MENU_BOOT )
			if ( !systems::materials::initialize( ) )
			{
				INIT_FAIL( "failed to initialize materials system." );
			}

			if ( !systems::events::initialize( ) )
			{
				INIT_FAIL( "failed to initialize event system." );
			}

			if ( !systems::g_icons.initialize( ) )
			{
				diag::write(
					diag::level::warning,
					"equipment icons unavailable; continuing without VPK icons" );
			}

#else
			diag::write( diag::level::info, "safe menu boot: feature systems disabled" );
#endif
		}

		diag::step( "stage: econ" );
		{
#if !defined( SAFE_MENU_BOOT )
			if ( !features::changer::g_econ_item_system.initialize( ) )
			{
				INIT_FAIL( "failed to initialize econ item system." );
			}
#else
			diag::write( diag::level::info, "safe menu boot: econ system disabled" );
#endif
		}

		diag::step( "stage: hooks" );
		{
#if !defined( SAFE_MENU_BOOT )
			if ( !hooks::utility::initialize( ) )
			{
				INIT_FAIL( "failed to initialize utility hooks." );
			}
#else
			diag::write( diag::level::info, "safe menu boot: utility hooks disabled" );
#endif

			if ( !hooks::cheat::initialize( ) )
			{
				INIT_FAIL( "failed to initialize cheat hooks." );
			}
		}

		diag::step( "stage: cvars" );
		{
#if !defined( SAFE_MENU_BOOT )
			if ( !addresses::globals::cvar || !addresses::globals::cvar->unlock_all( ) )
			{
				INIT_FAIL( "failed to unlock hidden cvars." );
			}
#else
			diag::write( diag::level::info, "safe menu boot: cvar unlock disabled" );
#endif
		}

		diag::step( "stage: skyboxes" );
#if !defined( SAFE_MENU_BOOT )
		diag::write( diag::level::info, "skybox discovery deferred until first use" );
#else
		diag::write( diag::level::info, "safe menu boot: skybox discovery disabled" );
#endif

		diag::step( "stage: done" );
		return 1;
	}

	DWORD diag_exception_filter( EXCEPTION_POINTERS* info )
	{
		char buf[ 128 ]{};
		_snprintf_s( buf, sizeof( buf ), _TRUNCATE, "EXCEPTION 0x%08lX at 0x%p", info->ExceptionRecord->ExceptionCode, info->ExceptionRecord->ExceptionAddress );
		diag::write( diag::level::fatal, buf );
		diag::record_crash( info, "initialization thread" );
		return EXCEPTION_EXECUTE_HANDLER;
	}

	DWORD WINAPI init_thread( LPVOID param )
	{
		__try
		{
			return init_thread_impl( param );
		}
		__except ( diag_exception_filter( GetExceptionInformation( ) ) )
		{
			return 0;
		}
	}

} // namespace

extern "C" int __stdcall entry( HMODULE module_handle, DWORD reason, LPVOID reserved )
{
	if ( reason == DLL_PROCESS_ATTACH )
	{
		SetLastError( ERROR_SUCCESS );
		const auto instance_mutex = CreateMutexW( nullptr, FALSE, instance_mutex_name );
		const auto mutex_error = GetLastError( );
		if ( !instance_mutex || mutex_error == ERROR_ALREADY_EXISTS )
		{
			if ( instance_mutex )
			{
				CloseHandle( instance_mutex );
			}
			return 0;
		}
		g_instance_mutex = instance_mutex;

		_CRT_INIT( module_handle, reason, reserved );
		DisableThreadLibraryCalls( module_handle );

		diag::set_module( module_handle );
		diag::step( "stage: dll attach" );
		diag::step( "build: development diagnostics" );

		diag::step( "stage: crt done, spawning thread" );

		const auto thread = CreateThread( nullptr, 0, init_thread, module_handle, 0, nullptr );
		if ( !thread )
		{
			diag::writef(
				diag::level::error,
				"failed to create initialization thread; win32_error=%lu",
				GetLastError( ) );
			CloseHandle( g_instance_mutex );
			g_instance_mutex = nullptr;
			return 0;
		}

		CloseHandle( thread );
		return 1;
	}
	else if ( reason == DLL_PROCESS_DETACH )
	{
#if defined( DEV ) || defined( YTPAVLOV_CRASH_DUMPS )
		if constexpr ( diag::custom_crash_interception_enabled )
		{
			if ( g_vectored_exception_handler )
			{
				RemoveVectoredExceptionHandler( g_vectored_exception_handler );
				g_vectored_exception_handler = nullptr;
			}

			const auto previous_filter =
				g_previous_exception_filter.exchange(
					nullptr,
					std::memory_order_acq_rel );
			const auto current_filter =
				SetUnhandledExceptionFilter( previous_filter );
			if ( current_filter != diag_unhandled_exception_filter )
			{
				SetUnhandledExceptionFilter( current_filter );
			}

			g_terminate_process_hook.reset( );
			g_minidump_hook.reset( );
		}

		#if !defined( SAFE_MENU_BOOT )
			features::esp::player::g_chams.bt( ).shutdown( );
			features::esp::player::g_chams.os( ).shutdown( );
			features::world::g_weather.release( );
			systems::events::shutdown( );
			hooks::utility::shutdown( );
		#endif

		rendering::g_menu.shutdown( );
		hooks::cheat::shutdown( );
		CoUninitialize( );
#endif

		diag::shutdown( );

		if ( g_instance_mutex )
		{
			CloseHandle( g_instance_mutex );
			g_instance_mutex = nullptr;
		}

#if defined( DEV )
		_CRT_INIT( module_handle, reason, reserved );
#endif
	}

	return 1;
}
