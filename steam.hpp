#pragma once

namespace steam {

	class http
	{
	public:
		static bool initialize( );

		static std::uint32_t create_get( const char* url );
		static std::uint32_t create_post( const char* url, const char* content_type, const void* body, std::uint32_t body_size );

		static bool set_header( std::uint32_t req, const char* name, const char* value );
		static bool set_timeout( std::uint32_t req, std::uint32_t seconds );

		static bool send( std::uint32_t req, std::uintptr_t* out_call );
		static bool send_and_wait( std::uint32_t req, std::uint32_t timeout_ms );
		static bool send_and_forget( std::uint32_t req );

		static bool get_response_body( std::uint32_t req, std::vector<std::uint8_t>& out_data );
		static void release( std::uint32_t req );
	};

	class friends
	{
	public:
		static bool initialize( );
		[[nodiscard]] static bool is_available( ) noexcept;
		static int get_medium_friend_avatar( std::uint64_t steam_id );

		// Group membership, checked locally through the same plain-C exports
		// the avatar call already uses. This is the one part of the community
		// ask that can actually be verified -- curator follows have no client
		// API at all, so those stay a request rather than a check.
		[[nodiscard]] static int get_clan_count( );
		[[nodiscard]] static std::uint64_t get_clan_by_index( int index );
		[[nodiscard]] static const char* get_clan_name( std::uint64_t clan_id );

		// Case-insensitive substring match against every group the user is in.
		// Matching on name rather than id because the group's numeric id is not
		// written down anywhere in this project, and a rename is easier to fix
		// than a wrong constant nobody can verify.
		[[nodiscard]] static bool is_in_group( std::string_view name_fragment );

		// Sayfayi Steam overlay'inde (Shift+Tab) acar. Dis tarayicidan farki:
		// overlay kullanicinin zaten giris yapmis oturumunu kullaniyor, yani
		// gruba dogrudan katilabiliyor. Dis tarayicida cogu zaman oturum yok ve
		// once giris yapmak gerekiyor.
		//
		// Overlay kapaliysa (steam_api yok, -no-browser ile acilmis, oyun
		// overlay'i desteklemiyor) false doner; cagiran taraf tarayiciya duser.
		[[nodiscard]] static bool activate_overlay_to_web_page( const char* url );
	};

	class user
	{
	public:
		static bool initialize( );
		[[nodiscard]] static bool is_available( ) noexcept;
		static std::uint64_t get_steam_id( );
	};

	class utils
	{
	public:
		static bool initialize( );
		[[nodiscard]] static bool is_available( ) noexcept;
		static bool get_image_size( int image, std::uint32_t* width, std::uint32_t* height );
		static bool get_image_rgba( int image, std::uint8_t* dest, int dest_size );
	};

} // namespace steam
