#ifndef _STD_EXT_MEMORY_ENDIANESS_H_
#define _STD_EXT_MEMORY_ENDIANESS_H_

#include "../Concepts.h"
#include "../Platform.h"

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#ifdef STD_EXT_WIN32
#	include <cstdlib>
#endif

namespace StdExt
{
	/**
	 * @brief
	 *  Passes for types whose value is a single number or code unit with a byte order, which
	 *  are the arithmetic, character, enum, and bool types.
	 *
	 * @details
	 *  An enum is swapped as its underlying integer, so the swapped value is generally not
	 *  one of its named values.  A bool is a single byte, so swapping leaves it unchanged; it
	 *  is accepted so that generic code does not need to treat it separately.  Other types,
	 *  such as classes and pointers, are excluded, since reversing their bytes does not give
	 *  a meaningful value of the same type.
	 */
	template<typename T>
	concept EndianSwappable =
		Arithmetic<T> || Character<T> || Enumeration<T> || std::same_as<T, bool>;

	namespace Detail
	{
		/**
		 * @brief
		 *  Reverses the bytes of value.  This works in constant expressions, but is not
		 *  guaranteed to compile to a single instruction.
		 */
		template<EndianSwappable T>
		constexpr T reverse_bytes(T value) noexcept
		{
			auto bytes = std::bit_cast<std::array<std::byte, sizeof(T)>>(value);
			std::ranges::reverse(bytes);

			return std::bit_cast<T>(bytes);
		}

		/*
		 * Byte swaps using the compiler intrinsics.  The GCC and Clang intrinsics can be used in
		 * constant expressions, but the MSVC intrinsics cannot, so reverse_bytes() is used for
		 * those instead.
		 */

		constexpr uint16_t byteswap(uint16_t value) noexcept
		{
			#ifdef STD_EXT_WIN32
				if ( std::is_constant_evaluated() )
					return reverse_bytes(value);

				return _byteswap_ushort(value);
			#else
				return __builtin_bswap16(value);
			#endif
		}

		constexpr uint32_t byteswap(uint32_t value) noexcept
		{
			#ifdef STD_EXT_WIN32
				if ( std::is_constant_evaluated() )
					return reverse_bytes(value);

				return _byteswap_ulong(value);
			#else
				return __builtin_bswap32(value);
			#endif
		}

		constexpr uint64_t byteswap(uint64_t value) noexcept
		{
			#ifdef STD_EXT_WIN32
				if ( std::is_constant_evaluated() )
					return reverse_bytes(value);

				return _byteswap_uint64(value);
			#else
				return __builtin_bswap64(value);
			#endif
		}
	}

	/**
	 * @brief
	 *  Reverses the order of the bytes of value.
	 *
	 * @details
	 *  Only arithmetic, character, enum, and bool types are accepted.  See EndianSwappable.
	 *
	 *  The bytes are swapped as an unsigned integer of the same size using the compiler's
	 *  byte swap intrinsics, and the value is converted to and from that integer with
	 *  std::bit_cast.  It can be used in constant expressions.
	 */
	template<EndianSwappable T>
	constexpr T swap_endianness(T value) noexcept
	{
		if constexpr ( sizeof(T) == 1 )
			return value;
		else if constexpr ( sizeof(T) == 2 )
			return std::bit_cast<T>( Detail::byteswap(std::bit_cast<uint16_t>(value)) );
		else if constexpr ( sizeof(T) == 4 )
			return std::bit_cast<T>( Detail::byteswap(std::bit_cast<uint32_t>(value)) );
		else if constexpr ( sizeof(T) == 8 )
			return std::bit_cast<T>( Detail::byteswap(std::bit_cast<uint64_t>(value)) );
		else
			return Detail::reverse_bytes(value);
	}

	namespace Detail
	{
		template<std::endian Order, EndianSwappable T>
		constexpr T convert_endian(T value) noexcept
		{
			if constexpr ( std::endian::native != Order )
				return StdExt::swap_endianness(value);
			else
				return value;
		}
	}

	/**
	 * @brief
	 *  Converts from the native byte order to big endian.
	 */
	template<EndianSwappable T>
	static constexpr T to_big_endian(T value) noexcept
	{
		return Detail::convert_endian<std::endian::big>(value);
	}

	/**
	 * @brief
	 *  Converts from the native byte order to little endian.
	 */
	template<EndianSwappable T>
	static constexpr T to_little_endian(T value) noexcept
	{
		return Detail::convert_endian<std::endian::little>(value);
	}

	/**
	 * @brief
	 *  Converts from big endian to the native byte order.
	 */
	template<EndianSwappable T>
	static constexpr T from_big_endian(T value) noexcept
	{
		return Detail::convert_endian<std::endian::big>(value);
	}

	/**
	 * @brief
	 *  Converts from little endian to the native byte order.
	 */
	template<EndianSwappable T>
	static constexpr T from_little_endian(T value) noexcept
	{
		return Detail::convert_endian<std::endian::little>(value);
	}
}

#endif // !_STD_EXT_MEMORY_ENDIANESS_H_