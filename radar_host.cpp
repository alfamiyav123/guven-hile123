// radar-host: bridges the injected DLL's shared-memory snapshot to a server.
//
// Deliberately a separate process. The DLL writes a fixed block and nothing
// else; every part that can block -- DNS, TCP connect, TLS, a server that
// stopped answering -- lives here, where a stall costs nothing. Putting a
// socket on CS2's render thread is how a connect timeout becomes a frozen game.
//
// Outbound HTTP POST rather than a listening socket: nothing is opened on this
// machine, so no port forwarding is needed and no address of yours reaches
// viewers. They only ever talk to the server named in radar-host.ini.

#include <windows.h>
#include <winhttp.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

#pragma comment( lib, "winhttp.lib" )

// ---- must match core/systems/telemetry.hpp ----
namespace telemetry {

	constexpr auto k_max_players{ 64 };
	constexpr auto k_name_len{ 32 };
	constexpr auto k_map_len{ 40 };
	constexpr unsigned k_version{ 2 };
	constexpr wchar_t k_shared_name[ ]{ L"Local\\ytpavlov_radar_v1" };

#pragma pack( push, 1 )
	struct player
	{
		unsigned long long steam_id;
		char name[ k_name_len ];
		float x, y, z;
		float yaw;
		float pitch;
		short health;
		short armor;
		short money;
		unsigned short ping;
		unsigned short weapon_id;
		unsigned short ammo;
		unsigned short ammo_max;
		unsigned short reserve;
		unsigned short flags;
		unsigned char team;
		unsigned char reserved[ 17 ];
	};

	struct snapshot
	{
		unsigned version;
		unsigned sequence;
		unsigned long long timestamp_ms;
		char map[ k_map_len ];
		unsigned char player_count;
		unsigned char bomb_state;
		float bomb_x, bomb_y, bomb_z;
		float bomb_timer;
		player players[ k_max_players ];
	};
#pragma pack( pop )

	static_assert( sizeof( player ) == 96, "row size must match the DLL" );

} // namespace telemetry

namespace {

	struct config
	{
		std::wstring host{ L"127.0.0.1" };
		int port{ 8080 };
		bool https{ false };
		std::string token{ "degistir" };
		int interval_ms{ 100 };
	};

	config g_cfg;
	std::atomic_bool g_running{ true };

	BOOL WINAPI on_console_signal( DWORD )
	{
		g_running = false;
		return TRUE;
	}

	// Plain key=value so it can be fixed in Notepad on the machine that runs it.
	void load_config( )
	{
		FILE* f{};
		if ( fopen_s( &f, "radar-host.ini", "r" ) != 0 || !f )
		{
			// First run writes a template rather than failing: the common case
			// is someone who copied the exe somewhere and ran it.
			if ( fopen_s( &f, "radar-host.ini", "w" ) == 0 && f )
			{
				std::fputs(
					"; radar-host ayarlari\n"
					"; host: VDS adresin (IP ya da alan adi). Bu makinede port ACILMAZ.\n"
					"host=127.0.0.1\n"
					"port=8080\n"
					"https=0\n"
					"; token: sunucudaki ile ayni olmali\n"
					"token=degistir\n"
					"interval_ms=100\n", f );
				std::fclose( f );
				std::puts( "radar-host.ini olusturuldu, duzenleyip tekrar calistir." );
			}
			return;
		}

		char line[ 256 ];
		while ( std::fgets( line, sizeof( line ), f ) )
		{
			if ( line[ 0 ] == ';' || line[ 0 ] == '#' )
			{
				continue;
			}

			char key[ 64 ]{}, value[ 160 ]{};
			if ( sscanf_s( line, "%63[^=]=%159[^\n]", key, (unsigned)sizeof( key ), value, (unsigned)sizeof( value ) ) != 2 )
			{
				continue;
			}

			const std::string k{ key };
			if ( k == "host" )
			{
				const std::string v{ value };
				g_cfg.host.assign( v.begin( ), v.end( ) );
			}
			else if ( k == "port" ) g_cfg.port = std::atoi( value );
			else if ( k == "https" ) g_cfg.https = std::atoi( value ) != 0;
			else if ( k == "token" ) g_cfg.token = value;
			else if ( k == "interval_ms" ) g_cfg.interval_ms = std::atoi( value );
		}

		std::fclose( f );
	}

	void json_escape( std::string& out, const char* s, std::size_t max )
	{
		for ( std::size_t i = 0; i < max && s[ i ]; ++i )
		{
			const auto c = s[ i ];
			if ( c == '"' || c == '\\' ) { out += '\\'; out += c; }
			else if ( static_cast<unsigned char>( c ) >= 0x20 ) { out += c; }
		}
	}

	std::string to_json( const telemetry::snapshot& s )
	{
		std::string out;
		out.reserve( 4096 );

		char head[ 256 ];
		std::snprintf( head, sizeof( head ),
			"{\"t\":\"%s\",\"ts\":%llu,\"map\":\"", g_cfg.token.c_str( ), s.timestamp_ms );
		out += head;
		json_escape( out, s.map, telemetry::k_map_len );
		out += "\",";

		// Bomba her zaman gonderiliyor, durumu 0 olsa bile: alanin yoklugu ile
		// "bomba yok" ayni sey degil, ve sayfanin ikisini ayirt etmesi gerekiyor.
		char bomb[ 192 ];
		std::snprintf( bomb, sizeof( bomb ),
			"\"bomb\":{\"s\":%u,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"t\":%.1f},\"players\":[",
			(unsigned)s.bomb_state, s.bomb_x, s.bomb_y, s.bomb_z, s.bomb_timer );
		out += bomb;

		auto first{ true };
		for ( unsigned i = 0; i < s.player_count && i < telemetry::k_max_players; ++i )
		{
			const auto& p = s.players[ i ];
			if ( !first ) out += ',';
			first = false;

			// Kisa anahtarlar kasitli: 10 Hz'de 64 oyuncuya kadar gonderiliyor,
			// ve alan adlari yukun buyuk kismini olusturuyor.
			char buf[ 384 ];
			std::snprintf( buf, sizeof( buf ),
				"{\"id\":\"%llu\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"a\":%.1f,\"pt\":%.1f,"
				"\"hp\":%d,\"ar\":%d,\"mn\":%d,\"pg\":%u,\"tm\":%u,\"f\":%u,"
				"\"w\":%u,\"am\":%u,\"amx\":%u,\"rs\":%u,\"n\":\"",
				p.steam_id, p.x, p.y, p.z, p.yaw, p.pitch,
				(int)p.health, (int)p.armor, (int)p.money, (unsigned)p.ping,
				(unsigned)p.team, (unsigned)p.flags,
				(unsigned)p.weapon_id, (unsigned)p.ammo, (unsigned)p.ammo_max, (unsigned)p.reserve );
			out += buf;
			json_escape( out, p.name, telemetry::k_name_len );
			out += "\"}";
		}

		out += "]}";
		return out;
	}

	bool post( const std::string& body )
	{
		auto* session = WinHttpOpen( L"ytpavlov-radar/1.0",
			WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0 );
		if ( !session ) return false;

		// Short timeouts: a server that stopped answering must not hold this
		// loop past the next snapshot. Dropping a frame is fine, queuing is not.
		WinHttpSetTimeouts( session, 2000, 2000, 3000, 3000 );

		auto* connect = WinHttpConnect( session, g_cfg.host.c_str( ),
			static_cast<INTERNET_PORT>( g_cfg.port ), 0 );
		if ( !connect ) { WinHttpCloseHandle( session ); return false; }

		auto* request = WinHttpOpenRequest( connect, L"POST", L"/feed",
			nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
			g_cfg.https ? WINHTTP_FLAG_SECURE : 0 );
		if ( !request ) { WinHttpCloseHandle( connect ); WinHttpCloseHandle( session ); return false; }

		static const wchar_t headers[ ]{ L"Content-Type: application/json\r\n" };

		auto ok = WinHttpSendRequest( request, headers, (DWORD)-1,
			const_cast<char*>( body.data( ) ), static_cast<DWORD>( body.size( ) ),
			static_cast<DWORD>( body.size( ) ), 0 ) != FALSE;

		if ( ok ) ok = WinHttpReceiveResponse( request, nullptr ) != FALSE;

		WinHttpCloseHandle( request );
		WinHttpCloseHandle( connect );
		WinHttpCloseHandle( session );
		return ok;
	}

} // namespace

int main( )
{
	SetConsoleOutputCP( CP_UTF8 );
	SetConsoleCtrlHandler( on_console_signal, TRUE );
	load_config( );

	std::wprintf( L"radar-host -> %s:%d%s\n",
		g_cfg.host.c_str( ), g_cfg.port, g_cfg.https ? L" (https)" : L"" );
	std::puts( "CS2 + DLL calisiyor olmali. Cikmak icin Ctrl+C.\n" );

	HANDLE mapping{};
	const telemetry::snapshot* block{};

	unsigned last_sequence{};
	auto fail_streak{ 0 };
	unsigned long long sent{};

	while ( g_running )
	{
		if ( !block )
		{
			mapping = OpenFileMappingW( FILE_MAP_READ, FALSE, telemetry::k_shared_name );
			if ( !mapping )
			{
				std::printf( "\rDLL bekleniyor...   " );
				Sleep( 1000 );
				continue;
			}

			block = static_cast<const telemetry::snapshot*>(
				MapViewOfFile( mapping, FILE_MAP_READ, 0, 0, sizeof( telemetry::snapshot ) ) );

			if ( !block )
			{
				CloseHandle( mapping );
				mapping = nullptr;
				Sleep( 1000 );
				continue;
			}

			std::puts( "\nDLL'e baglanildi.                    " );
		}

		// Sequence is bumped either side of the DLL's write. An odd value means
		// a write is in progress; a changed value across the copy means it
		// finished mid-read. Either way the frame is skipped -- at 10 Hz that
		// costs nothing, and it avoids a lock shared across processes.
		const auto seq_before = block->sequence;

		if ( ( seq_before & 1u ) || seq_before == last_sequence )
		{
			Sleep( 10 );
			continue;
		}

		telemetry::snapshot copy{};
		std::memcpy( &copy, block, sizeof( copy ) );

		if ( block->sequence != seq_before )
		{
			continue;
		}

		last_sequence = seq_before;

		if ( copy.version != telemetry::k_version )
		{
			std::printf( "\nSurum uyusmuyor: blok %u, beklenen %u. DLL ve host ayni surumden olmali.\n",
				copy.version, telemetry::k_version );
			Sleep( 3000 );
			continue;
		}

		if ( post( to_json( copy ) ) )
		{
			fail_streak = 0;
			++sent;
			std::printf( "\r%s | %u oyuncu | %llu gonderim      ",
				copy.map[ 0 ] ? copy.map : "harita yok", (unsigned)copy.player_count, sent );
		}
		else if ( ++fail_streak == 1 || fail_streak % 50 == 0 )
		{
			std::printf( "\rSunucuya ulasilamiyor (%d deneme)   ", fail_streak );
		}

		Sleep( g_cfg.interval_ms );
	}

	if ( block ) UnmapViewOfFile( block );
	if ( mapping ) CloseHandle( mapping );

	std::puts( "\nkapatildi." );
	return 0;
}
