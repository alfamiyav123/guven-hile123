#pragma once

#include "resource.h"

namespace resources::media {

	[[nodiscard]] inline HMODULE module_handle( ) noexcept
	{
		HMODULE module{};
		const auto address = reinterpret_cast<LPCWSTR>( &module_handle );
		if ( GetModuleHandleExW(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			address,
			&module ) )
		{
			return module;
		}

		// Manually mapped modules are not registered in the Windows loader list.
		// The allocation base still points at this image and keeps embedded UI assets available.
		MEMORY_BASIC_INFORMATION memory{};
		if ( VirtualQuery( reinterpret_cast<LPCVOID>( &module_handle ), &memory, sizeof( memory ) ) != sizeof( memory ) ||
			!memory.AllocationBase )
		{
			return nullptr;
		}

		const auto* dos = static_cast<const IMAGE_DOS_HEADER*>( memory.AllocationBase );
		if ( dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x100000 )
		{
			return nullptr;
		}

		const auto* bytes = static_cast<const std::byte*>( memory.AllocationBase );
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>( bytes + dos->e_lfanew );
		if ( nt->Signature != IMAGE_NT_SIGNATURE )
		{
			return nullptr;
		}

		return static_cast<HMODULE>( memory.AllocationBase );
	}

	[[nodiscard]] inline std::span<const std::byte> load( int id ) noexcept
	{
		const auto module = module_handle( );
		if ( !module )
		{
			return {};
		}

		const auto resource = FindResourceW( module, MAKEINTRESOURCEW( id ), RT_RCDATA );
		if ( !resource )
		{
			return {};
		}

		const auto size = SizeofResource( module, resource );
		const auto loaded = LoadResource( module, resource );
		const auto* data = loaded ? static_cast<const std::byte*>( LockResource( loaded ) ) : nullptr;
		if ( !data || !size )
		{
			return {};
		}

		return { data, size };
	}

} // namespace resources::media
