#include "TestClasses.h"


#include <StdExt/Memory/Alignment.h>
#include <StdExt/Memory/BitMask.h>
#include <StdExt/Memory/Casting.h>
#include <StdExt/Memory/Endianess.h>
#include <StdExt/Memory/SharedData.h>

#include <StdExt/Test/Test.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <typeinfo>

using namespace std;
using namespace StdExt;
using namespace StdExt::Test;

/**
 * Passes if swap_endianness() and the native byte order conversions accept T.
 */
template<typename T>
concept CanSwapEndianness = requires (T value)
{
	swap_endianness(value);
	to_little_endian(value);
	to_big_endian(value);
	from_little_endian(value);
	from_big_endian(value);
};

class alignas(32) HighAlign
{
	char mData[32];
};

namespace
{
	struct CastBase
	{
		virtual ~CastBase() = default;
		int value = 0;
	};

	struct CastLeft : public CastBase {};
	struct CastRight : public CastBase {};

	/**
	 * Has two CastBase subobjects, so CastBase is an ambiguous base class.
	 */
	struct CastDiamond : public CastLeft, public CastRight {};

	struct CastDeepLeft : public CastDiamond {};
	struct CastDeepRight : public CastDiamond {};
	struct CastDeep : public CastDeepLeft, public CastDeepRight {};

	struct CastVirtual : public virtual CastBase {};

	struct CastPrivate : private CastBase {};

	struct CastPlainBase { int a = 1; };
	struct CastPlainOther { int b = 2; };
	struct CastPlain : public CastPlainOther, public CastPlainBase {};

	struct CastPlainLeft : public CastPlainBase {};
	struct CastPlainRight : public CastPlainBase {};
	struct CastPlainDiamond : public CastPlainLeft, public CastPlainRight {};
	struct CastPlainPrivate : private CastPlainBase {};

	template<typename out_t, typename in_t, typename... via_t>
	concept CanCastPointer = requires (in_t ptr) { cast_pointer<out_t, via_t...>(ptr); };
}

static void testCastPointer()
{
	static_assert(  CanCastPointer<CastBase*, CastLeft*> );
	static_assert(  CanCastPointer<CastLeft*, CastBase*> );
	static_assert( !CanCastPointer<CastBase*, CastDiamond*> );
	static_assert(  CanCastPointer<CastBase*, CastDiamond*, CastLeft> );
	static_assert( !CanCastPointer<CastBase*, CastDeep*, CastLeft> );
	static_assert(  CanCastPointer<CastBase*, CastDeep*, CastDeepRight, CastLeft> );
	static_assert( !CanCastPointer<CastBase*, CastPrivate*> );
	static_assert( !CanCastPointer<CastBase*, CastDiamond*, CastLeft*> );
	static_assert( !CanCastPointer<CastBase*, const CastDiamond*, CastLeft> );
	static_assert(  CanCastPointer<const CastBase*, const CastDiamond*, CastLeft> );
	static_assert( !CanCastPointer<int*, float*> );
	static_assert( !CanCastPointer<int, int*> );

	// Without polymorphism, casts from ambiguous or private bases cannot be resolved at runtime.
	static_assert( !CanCastPointer<CastPlainDiamond*, CastPlainBase*> );
	static_assert(  CanCastPointer<CastPlainDiamond*, CastPlainBase*, CastPlainLeft> );
	static_assert( !CanCastPointer<CastPlainPrivate*, CastPlainBase*> );
	static_assert(  CanCastPointer<CastDiamond*, CastBase*> );

	static_assert(  CanCastPointer<void*, CastDiamond*> );
	static_assert(  CanCastPointer<CastDiamond*, void*> );
	static_assert( !CanCastPointer<CastLeft*, const CastBase*> );
	static_assert(  CanCastPointer<const CastLeft*, CastBase*> );

	CastDiamond diamond;
	CastBase* left  = static_cast<CastLeft*>(&diamond);
	CastBase* right = static_cast<CastRight*>(&diamond);

	testForResult<CastBase*>(
		"cast_pointer() to an ambiguous base through the first path.",
		left, cast_pointer<CastBase*, CastLeft>(&diamond)
	);

	testForResult<CastBase*>(
		"cast_pointer() to an ambiguous base through the second path.",
		right, cast_pointer<CastBase*, CastRight>(&diamond)
	);

	testForResult<CastDiamond*>(
		"cast_pointer() from an ambiguous base through a path.",
		&diamond, cast_pointer<CastDiamond*, CastRight>(right)
	);

	const CastDiamond* const_diamond = &diamond;

	testForResult<const CastBase*>(
		"cast_pointer() through a path from a const pointer.",
		right, cast_pointer<const CastBase*, CastRight>(const_diamond)
	);

	CastDeep deep;

	testForResult<CastBase*>(
		"cast_pointer() through a path of more than one class.",
		static_cast<CastRight*>(static_cast<CastDeepRight*>(&deep)),
		cast_pointer<CastBase*, CastDeepRight, CastRight>(&deep)
	);

	testForResult<CastRight*>(
		"cast_pointer() to a derived class without a path.",
		&diamond, cast_pointer<CastRight*>(right)
	);

	testForResult<CastRight*>(
		"cast_pointer() to a sibling class.",
		&diamond, cast_pointer<CastRight*>(static_cast<CastLeft*>(&diamond))
	);

	CastVirtual virtual_item;

	testForResult<CastVirtual*>(
		"cast_pointer() from a virtual base class.",
		&virtual_item, cast_pointer<CastVirtual*>(static_cast<CastBase*>(&virtual_item))
	);

	CastPlain plain;

	testForResult<CastPlain*>(
		"cast_pointer() from a non-polymorphic base at a nonzero offset.",
		&plain, cast_pointer<CastPlain*>(static_cast<CastPlainBase*>(&plain))
	);

	testForResult<CastBase*>(
		"cast_pointer() of a null pointer through a path.",
		nullptr, cast_pointer<CastBase*, CastRight>(static_cast<CastDiamond*>(nullptr))
	);

	testForResult<CastDiamond*>(
		"cast_pointer() of a null pointer to a derived class.",
		nullptr, cast_pointer<CastDiamond*, CastRight>(static_cast<CastBase*>(nullptr))
	);

	CastLeft left_only;

	testForException<std::bad_cast>(
		"cast_pointer() to a sibling class that is not present throws.",
		[&]() { cast_pointer<CastRight*>(&left_only); }
	);

	if constexpr ( Config::Debug )
	{
		testForException<std::bad_cast>(
			"cast_pointer() to the wrong derived class throws in debug.",
			[&]() { cast_pointer<CastRight*>(static_cast<CastBase*>(&left_only)); }
		);

		testForException<std::bad_cast>(
			"cast_pointer() to a derived class through the wrong path throws in debug.",
			[&]() { cast_pointer<CastDiamond*, CastRight>(left); }
		);
	}
}

void testMemory()
{
	testCastPointer();

	constexpr uint32_t test_uint_bits = 0x695A279C;

	static_assert(prefixMask<uint32_t>(8) == 0xFF000000);
	static_assert(prefixMask<uint32_t>(9) == 0xFF800000);
	static_assert(prefixMask<uint32_t>(32) == 0xFFFFFFFF);
	static_assert(prefixMask<uint32_t>(0) == 0);

	static_assert(postfixMask<uint32_t>(32) == 0xFFFFFFFF);
	static_assert(postfixMask<uint32_t>(0) == 0);
	static_assert(postfixMask<uint32_t>(8) == 0xFF);
	static_assert(postfixMask<uint32_t>(9) == 0x1FF);
	
	static_assert(prefixMask<uint16_t>(8) == 0xFF00);
	static_assert(prefixMask<uint16_t>(9) == 0xFF80);

	static_assert(postfixMask<uint16_t>(0) == 0);
	static_assert(postfixMask<uint16_t>(8) == 0xFF);
	static_assert(postfixMask<uint16_t>(9) == 0x1FF);

	static_assert(bitMask<uint32_t>(23, 8) == 0x00FFFF00);
	static_assert(bitMask<uint32_t>(31, 8) == 0xFFFFFF00);

	static_assert(maskBits<uint32_t>(test_uint_bits, 23, 8) == 0x5A2700);
	static_assert(maskBits<23, 8>(test_uint_bits) == 0x5A2700);

	static_assert(maskBits<uint32_t>(test_uint_bits, 27, 5) == 0x95A2780);
	static_assert(maskBits<19, 16>(test_uint_bits) == 0xA0000);

	static_assert(maskValue<uint32_t>(test_uint_bits, 27, 5) == 0x4AD13C);
	static_assert(maskValue<23, 8>(test_uint_bits) == 0x5A27);

	static_assert(setMaskValue<uint32_t>(test_uint_bits, 0xABCD, 23, 8) == 0x69ABCD9C);
	static_assert(setMaskValue<23, 8>(test_uint_bits, uint32_t(0xABCD)) == 0x69ABCD9C);

	static_assert(setMaskValue<uint32_t>(test_uint_bits, 0x123456, 31, 8) == 0x1234569C);
	static_assert(setMaskValue<31, 8>(test_uint_bits, uint32_t(0x123456)) == 0x1234569C);

#	pragma region StdExt::AlignedStorage
	{
		using storage_t = AlignedStorage<HighAlign, 3>;

		static_assert(alignof(storage_t) == alignof(HighAlign));
		static_assert(sizeof(storage_t) == 3 * sizeof(HighAlign));

		storage_t storage;
		const storage_t& const_storage = storage;

		testForResult<size_t>(
			"StdExt::AlignedStorage: size() is the number of elements.",
			3, storage.size()
		);

		testForResult<size_t>(
			"StdExt::AlignedStorage: data() spans all elements.",
			3, storage.data().size()
		);

		testForResult<bool>(
			"StdExt::AlignedStorage: data() starts at the beginning of the storage.",
			true, static_cast<void*>(storage.data().data()) == static_cast<void*>(&storage)
		);

		testForResult<bool>(
			"StdExt::AlignedStorage: const data() covers the same memory as non-const data().",
			true,
			const_storage.data().data() == storage.data().data() &&
			const_storage.data().size() == storage.data().size()
		);

		testByCheck(
			"StdExt::AlignedStorage: operator[] points to consecutive, aligned elements.",
			[&]()
			{
				for (size_t i = 0; i < storage.size(); ++i)
				{
					if ( storage[i] != storage.data().data() + i || const_storage[i] != storage[i] )
						return false;

					if ( reinterpret_cast<uintptr_t>(storage[i]) % alignof(HighAlign) != 0 )
						return false;
				}

				return true;
			}
		);
	}

	{
		AlignedStorage<std::string, 2> storage;

		std::construct_at(storage[0], "First string, long enough to need an allocation.");
		std::construct_at(storage[1], "Second string, long enough to need an allocation.");

		testByCheck(
			"StdExt::AlignedStorage: Objects can be constructed and accessed in the storage.",
			[&]()
			{
				return
					storage.data()[0] == "First string, long enough to need an allocation." &&
					storage.data()[1] == "Second string, long enough to need an allocation.";
			}
		);

		std::destroy_n(storage[0], storage.size());
	}

	{
		using storage_t = AlignedStorage<uint32_t, 4>;

		const auto all_zero = [](const storage_t& storage)
		{
			return std::ranges::all_of(
				std::as_bytes(storage.data()),
				[](std::byte value) { return value == std::byte{0}; }
			);
		};

		// Without a debug build, the initial memory is indeterminate and can't be tested.
		if constexpr ( Config::Debug )
		{
			alignas(storage_t) std::array<std::byte, sizeof(storage_t)> buffer;
			buffer.fill(std::byte{0xFF});

			const storage_t* storage = ::new(buffer.data()) storage_t;

			testForResult<bool>(
				"StdExt::AlignedStorage: Memory is zeroed upon construction in debug builds.",
				true, all_zero(*storage)
			);
		}

		storage_t storage;
		std::ranges::fill(storage.data(), 0xFFFFFFFF);

		testForResult<bool>(
			"StdExt::AlignedStorage: Written values are not zero before zeroMemory().",
			false, all_zero(storage)
		);

		storage.zeroMemory();

		testForResult<bool>(
			"StdExt::AlignedStorage: zeroMemory() sets all bytes to zero.",
			true, all_zero(storage)
		);
	}
#	pragma endregion

#	pragma region StdExt::SharedData
	{
		const SharedData<int> const_shared_data(4);

		testForResult<int>(
			"StdExt::SharedData properly default constructs metadata.",
			0, *const_shared_data.metadata()
		);

		SharedData<int> shared_data(16);
		
		testForResult<size_t>(
			"StdExt::SharedData reports correct size.",
			16, shared_data.size()
		);
		
		testForResult<bool>(
			"StdExt::SharedData reports pointer to data after construction.",
			true, nullptr != shared_data.data()
		);

		shared_data.makeNull();
		
		testForResult<bool>(
			"StdExt::SharedData reports nullptr after makeNull() call.",
			true, nullptr == shared_data.data()
		);
	}
#	pragma endregion
	
#	pragma region StdExt::TaggedPtr
	{
		std::string str("Test string");
		uint16_t tag_val = 16;

		testForResult<std::string*>(
			"StdExt::TaggedPtr.ptr() defaults to nullptr",
			nullptr, TaggedPtr<uint8_t, std::string*>().ptr()
		);

		testForResult<uint16_t>(
			"StdExt::TaggedPtr.tag() defaults to 0",
			0, TaggedPtr<uint8_t, std::string*>().tag()
		);

#		pragma region StdExt::TaggedPtr.setPtr()
		{
			TaggedPtr<uint8_t, std::string*> tagged_ptr;
			tagged_ptr.setPtr(&str);

			testForResult<std::string*>(
				"StdExt::TaggedPtr.setPtr() correctly sets ptr()",
				&str, tagged_ptr.ptr()
			);
		}
#		pragma endregion

#		pragma region StdExt::TaggedPtr.setTag()
		{
			TaggedPtr<uint8_t, std::string*> tagged_ptr;
			tagged_ptr.setTag(tag_val);

			testForResult<uint16_t>(
				"StdExt::TaggedPtr.setTag() correctly sets tag()",
				tag_val, tagged_ptr.tag()
			);
		}
#		pragma endregion

#		pragma region StdExt::TaggedPtr.pack()
		{
			TaggedPtr<uint8_t, std::string*> tagged_ptr;
			tagged_ptr.pack(tag_val, &str);

			testForResult<uint16_t>(
				"StdExt::TaggedPtr.pack() correctly sets tag()",
				tag_val, tagged_ptr.tag()
			);

			testForResult<std::string*>(
				"StdExt::TaggedPtr.pack() correctly sets ptr()",
				&str, tagged_ptr.ptr()
			);
		}
#		pragma endregion

#		pragma region StdExt::TaggedPtr pointer dereferencing
		{
			TaggedPtr<uint8_t, std::string*> tagged_ptr;
			tagged_ptr.pack(tag_val, &str);

			testForResult<size_t>("StdExt::TaggedPtr[] correctly derferences pointer.",
				str.size(), tagged_ptr->size()
			);
		}
#		pragma endregion
	}
#	pragma endregion

#	pragma region Alignment Tests
	{
		alignas(64) char mem_Buffer[95];
		HighAlign* ha_ptr = access_as<HighAlign*>(&mem_Buffer[3]);
		size_t space = 92;
		bool ret{};

		testByCheck(
			"StdExt::align_for() success parameters.",
			[&]()
			{
				ret = align_for<HighAlign>(ha_ptr, space);
			},
			[&]() -> bool
			{
				return (
					ret &&
					ha_ptr == access_as<HighAlign*>(&mem_Buffer[32]) &&
					space == 63
				);
			}
		);

		ha_ptr = access_as<HighAlign*>(&mem_Buffer[64]);
		space = 31;

		testByCheck(
			"StdExt::align_for() failure parameters.",
			[&]()
			{
				ret = align_for<HighAlign>(ha_ptr, space);
			},
			[&]() -> bool
			{
				return (
					!ret &&
					ha_ptr == access_as<HighAlign*>(&mem_Buffer[64]) &&
					space == 31
				);
			}
		);

		testForResult<bool>(
			"StdExt::can_place_aligned() success parameters.",
			true, can_place_aligned(64, 32, 80, 16)
		);

		testForResult<bool>(
			"StdExt::can_place_aligned() failure parameters. (Destination is too small.)",
			false, can_place_aligned(64, 32, 48, 16)
		);

		testForResult<bool>(
			"StdExt::can_place_aligned() failure parameters. (No guarentee of enough space after alignemnt.)",
			false, can_place_aligned(64, 32, 80, 8)
		);

		testForResult<bool>(
			"StdExt::can_place_aligned<T>() success parameters.",
			true, can_place_aligned<HighAlign>(48, 16)
		);

		testForResult<bool>(
			"StdExt::can_place_aligned<T>() failure parameters. (Destination is too small.)",
			false, can_place_aligned<HighAlign>(16, 8)
		);

		testForResult<bool>(
			"StdExt::can_place_aligned<T>() failure parameters. (No guarentee of enough space after alignemnt.)",
			false, can_place_aligned<HighAlign>(40, 16)
		);
	}
#	pragma endregion

#	pragma region Memory Overlaps
	{
		char mem_buffer[128];

		testForResult<bool>(
			"StdExt::memory_overlaps() success parameters. (Left starts after right.)",
			true, memory_overlaps(&mem_buffer[16], 32, &mem_buffer[0], 32)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps() success parameters. (Right starts after left.)",
			true, memory_overlaps(&mem_buffer[0], 32, &mem_buffer[16], 32)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps() success parameters. (Left encompases right.)",
			true, memory_overlaps(&mem_buffer[0], 64, &mem_buffer[16], 32)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps() success parameters. (Right encompases left.)",
			true, memory_overlaps(&mem_buffer[16], 32, &mem_buffer[0], 64)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps() non-overlap parameters.",
			false, memory_overlaps(&mem_buffer[16], 32, &mem_buffer[64], 64)
		);

		std::string str_array[32];

		testForResult<bool>(
			"StdExt::memory_overlaps<T>() success parameters. (Left starts after right.)",
			true,
			memory_overlaps(
				&str_array[4], 4,
				&str_array[0], 6
			)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps<T>() success parameters. (Right starts after left.)",
			true,
			memory_overlaps(
				&str_array[2], 4,
				&str_array[4], 4
			)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps<T>() success parameters. (Left encompases right.)",
			true, 
			memory_overlaps(
				&str_array[2], 8,
				&str_array[4], 4
			)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps<T>() success parameters. (Right encompases left.)",
			true,
			memory_overlaps(
				&str_array[4], 4,
				&str_array[2], 8
			)
		);

		testForResult<bool>(
			"StdExt::memory_overlaps<T>() non-overlap parameters.",
			false,
			memory_overlaps(
				&str_array[4], 4,
				&str_array[12], 8
			)
		);
	}
#	pragma endregion

#	pragma region Endianness
	{
		// swap_endianness() can be used in constant expressions.
		static_assert( swap_endianness<uint16_t>(0x1234) == 0x3412 );
		static_assert( swap_endianness<uint32_t>(0x12345678u) == 0x78563412u );
		static_assert( swap_endianness<uint64_t>(0x0102030405060708ull) == 0x0807060504030201ull );
		static_assert( swap_endianness<int16_t>(int16_t{-2}) == int16_t{-257} );
		static_assert( swap_endianness(swap_endianness(-12787.287635894512879)) == -12787.287635894512879 );
		static_assert(
			std::bit_cast<uint32_t>(swap_endianness(1.0f)) == swap_endianness(std::bit_cast<uint32_t>(1.0f))
		);

		// Character code units have a byte order, so they are swapped like integers.
		static_assert( swap_endianness(u'\x1234') == u'\x3412' );
		static_assert( swap_endianness(U'\x00012345') == U'\x45230100' );
		static_assert( swap_endianness(u8'a') == u8'a' );
		static_assert( swap_endianness('a') == 'a' );
		static_assert(
			swap_endianness(L'\x1234') ==
			( sizeof(wchar_t) == 2 ? static_cast<wchar_t>(0x3412) : static_cast<wchar_t>(0x34120000) )
		);

		// Enums are swapped as their underlying integer.
		enum class TestEnum : uint32_t { Value = 0x11223344u };
		enum UnscopedEnum : uint16_t { UnscopedValue = 0x1234 };
		enum class ByteEnum : uint8_t { Value = 0x12 };

		static_assert( swap_endianness(TestEnum::Value) == TestEnum{0x44332211u} );
		static_assert( swap_endianness(UnscopedValue) == UnscopedEnum{0x3412} );
		static_assert( swap_endianness(ByteEnum::Value) == ByteEnum::Value );
		static_assert( from_big_endian(to_big_endian(TestEnum::Value)) == TestEnum::Value );

		// A bool is a single byte, so it is unchanged.
		static_assert( swap_endianness(true) == true && swap_endianness(false) == false );
		static_assert( to_big_endian(true) == true && from_little_endian(false) == false );

		// Only arithmetic, character, enum, and bool types are accepted.

		static_assert(  CanSwapEndianness<uint32_t> && CanSwapEndianness<float64_t> );
		static_assert(  CanSwapEndianness<char> && CanSwapEndianness<char8_t> );
		static_assert(  CanSwapEndianness<char16_t> && CanSwapEndianness<char32_t> && CanSwapEndianness<wchar_t> );
		static_assert(  CanSwapEndianness<TestEnum> && CanSwapEndianness<UnscopedEnum> );
		static_assert(  CanSwapEndianness<bool> );
		static_assert( !CanSwapEndianness<int*> );
		static_assert( !CanSwapEndianness<std::string> );

		static_assert(  EndianSwappable<int16_t> && EndianSwappable<char16_t> && EndianSwappable<TestEnum> );
		static_assert(  EndianSwappable<bool> );
		static_assert( !EndianSwappable<int*> && !EndianSwappable<std::string> );

		{
			// Values that are not known at compile time use the compiler intrinsics.
			volatile uint32_t runtime_u32 = 0x12345678u;
			volatile float64_t runtime_f64 = -12787.287635894512879;

			testForResult<uint32_t>(
				"swap_endianness() of a runtime value matches the constant expression result. (uint32_t)",
				0x78563412u, swap_endianness<uint32_t>(runtime_u32)
			);

			testForResult<uint64_t>(
				"swap_endianness() of a runtime value matches the constant expression result. (float64_t)",
				std::bit_cast<uint64_t>(swap_endianness(-12787.287635894512879)),
				std::bit_cast<uint64_t>(swap_endianness<float64_t>(runtime_f64))
			);
		}

		testForResult<uint8_t>(
			"Single byte types should not really have endianess. (uint8_t)",
			12, swap_endianness<uint8_t>(12)
		);

		testForResult<int8_t>(
			"Single byte types should not really have endianess. (int8_t)",
			-3, swap_endianness<int8_t>(-3)
		);

		testForResult<uint16_t>(
			"swap_endianness() works for two byte type (uint16_t)",
			0x3412, swap_endianness<uint16_t>(0x1234)
		);

		testForResult<int16_t>(
			"swap_endianness() works for two byte type (int16_t)",
			-5377, swap_endianness<int16_t>(-22)
		);

		testForResult<uint32_t>(
			"swap_endianness() works for four byte type (uint32_t)",
			0x78563412, swap_endianness<uint32_t>(0x12345678)
		);

		testForResult<int32_t>(
			"swap_endianness() works for four byte type (int32_t)",
			-249346713, swap_endianness<int32_t>(1732584433)
		);

		testForResult<bool>(
			"swap_endianness() works for four byte type (float32_t)",
			 true,
			 approxEqual(4735.84473f, swap_endianness<float32_t>(-127.287636f))
		);

		testForResult<uint64_t>(
			"swap_endianness() works for eight byte type (uint64_t)",
			0xE1CDAB89674523F1, swap_endianness<uint64_t>(0xF123456789ABCDE1)
		);

		testForResult<int64_t>(
			"swap_endianness() works for eight byte type (int64_t)",
			2435791580108760049, swap_endianness<int64_t>(-1070935975390360287)
		);

		testForResult<bool>(
			"swap_endianness() works for eight byte type (float64_t)",
			 true,
			 approxEqual(-12787.287635894512879, swap_endianness<float64_t>(5.524936185223521e-252))
		);

		if constexpr ( std::endian::native == std::endian::big )
		{
			testForResult<int8_t>(
				"to_little_endian() on big endian machine. (int8_t)",
				-3, to_little_endian<int8_t>(-3)
			);

			testForResult<uint8_t>(
				"to_little_endian() on big endian machine. (uint8_t)",
				12, to_little_endian<int8_t>(12)
			);

			testForResult<uint8_t>(
				"to_big_endian() on big endian machine. (uint8_t)",
				12, to_big_endian<uint8_t>(12)
			);

			testForResult<int8_t>(
				"to_big_endian() on big endian machine. (int8_t)",
				-3, to_big_endian<uint8_t>(-3)
			);

			testForResult<int16_t>(
				"to_little_endian() on big endian machine. (int16_t)",
				swap_endianness<int16_t>(-22), to_little_endian<int16_t>(-22)
			);

			testForResult<int16_t>(
				"to_big_endian() on big endian machine. (int16_t)",
				-22, to_big_endian<int16_t>(-22)
			);

			testForResult<uint16_t>(
				"to_little_endian() on big endian machine. (uint16_t)",
				swap_endianness<uint16_t>(0x1234), to_little_endian<uint16_t>(0x1234)
			);

			testForResult<uint16_t>(
				"to_big_endian() on big endian machine. (uint16_t)",
				0x1234, to_big_endian<uint16_t>(0x1234)
			);

			testForResult<int32_t>(
				"to_little_endian() on big endian machine. (int32_t)",
				swap_endianness<int32_t>(1732584433), to_little_endian<int32_t>(1732584433)
			);

			testForResult<int32_t>(
				"to_big_endian() on big endian machine. (int32_t)",
				1732584433, to_big_endian<int32_t>(1732584433)
			);

			testForResult<uint32_t>(
				"to_little_endian() on big endian machine. (uint32_t)",
				swap_endianness<uint32_t>(0x12345678), to_little_endian<uint32_t>(0x12345678)
			);

			testForResult<uint32_t>(
				"to_big_endian() on big endian machine. (uint32_t)",
				0x12345678, to_big_endian<uint32_t>(0x12345678)
			);

			testForResult<float32_t>(
				"to_little_endian() on big endian machine. (float32_t)",
				swap_endianness<float32_t>(-127.287636f), to_little_endian<float32_t>(-127.287636f)
			);

			testForResult<float32_t>(
				"to_big_endian() on big endian machine. (float32_t)",
				-127.287636f, to_big_endian<float32_t>(-127.287636f)
			);

			testForResult<int64_t>(
				"to_little_endian() on big endian machine. (int64_t)",
				swap_endianness<uint64_t>(-1070935975390360287), to_little_endian<int64_t>(-1070935975390360287)
			);

			testForResult<int64_t>(
				"to_big_endian() on big endian machine. (int64_t)",
				-1070935975390360287, to_big_endian<int64_t>(-1070935975390360287)
			);

			testForResult<uint64_t>(
				"to_little_endian() on big endian machine. (uint64_t)",
				swap_endianness<uint64_t>(0xF123456789ABCDE1), to_little_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<uint64_t>(
				"to_big_endian() on big endian machine. (uint64_t)",
				0xF123456789ABCDE1, to_big_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<float64_t>(
				"to_little_endian() on big endian machine. (float64_t)",
				swap_endianness<float64_t>(-12787.287635894512879), to_little_endian<float64_t>(-12787.287635894512879)
			);

			testForResult<float64_t>(
				"to_big_endian() on big endian machine. (float64_t)",
				-12787.287635894512879, to_big_endian<float64_t>(-12787.287635894512879)
			);

			/////////////////////////////////////////////////////////////

			testForResult<int8_t>(
				"from_little_endian() on big endian machine. (int8_t)",
				-3, from_little_endian<int8_t>(-3)
			);

			testForResult<int8_t>(
				"from_big_endian() on big endian machine. (int8_t)",
				-3, from_big_endian<int8_t>(-3)
			);

			testForResult<uint8_t>(
				"from_little_endian() on big endian machine. (uint8_t)",
				12, from_little_endian<uint8_t>(12)
			);

			testForResult<uint8_t>(
				"from_big_endian() on big endian machine. (uint8_t)",
				12, from_big_endian<uint8_t>(12)
			);

			testForResult<int16_t>(
				"from_little_endian() on big endian machine. (int16_t)",
				swap_endianness<int16_t>(-22), from_little_endian<int16_t>(-22)
			);

			testForResult<int16_t>(
				"from_big_endian() on big endian machine. (int16_t)",
				-22, from_big_endian<int16_t>(-22)
			);

			testForResult<uint16_t>(
				"from_little_endian() on big endian machine. (uint16_t)",
				swap_endianness<uint16_t>(0x1234), from_little_endian<uint16_t>(0x1234)
			);

			testForResult<uint16_t>(
				"from_big_endian() on big endian machine. (uint16_t)",
				0x1234, from_big_endian<uint16_t>(0x1234)
			);

			testForResult<int32_t>(
				"from_little_endian() on big endian machine. (int32_t)",
				swap_endianness<int32_t>(1732584433), from_little_endian<int32_t>(1732584433)
			);

			testForResult<int32_t>(
				"from_big_endian() on big endian machine. (int32_t)",
				1732584433, from_big_endian<int32_t>(1732584433)
			);

			testForResult<uint32_t>(
				"from_little_endian() on big endian machine. (uint32_t)",
				swap_endianness<uint32_t>(0x12345678), from_little_endian<uint32_t>(0x12345678)
			);

			testForResult<uint32_t>(
				"from_big_endian() on big endian machine. (uint32_t)",
				0x12345678, from_big_endian<uint32_t>(0x12345678)
			);

			testForResult<float32_t>(
				"from_little_endian() on big endian machine. (float32_t)",
				swap_endianness<float32_t>(-127.287636f), from_little_endian<float32_t>(-127.287636f)
			);

			testForResult<float32_t>(
				"from_big_endian() on big endian machine. (float32_t)",
				-127.287636f, from_big_endian<float32_t>(-127.287636f)
			);

			testForResult<int64_t>(
				"from_little_endian() on big endian machine. (int64_t)",
				swap_endianness<uint64_t>(-1070935975390360287), from_little_endian<int64_t>(-1070935975390360287)
			);

			testForResult<int64_t>(
				"from_big_endian() on big endian machine. (int64_t)",
				-1070935975390360287, from_big_endian<int64_t>(-1070935975390360287)
			);

			testForResult<uint64_t>(
				"from_little_endian() on big endian machine. (uint64_t)",
				swap_endianness<uint64_t>(0xF123456789ABCDE1), from_little_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<uint64_t>(
				"from_big_endian() on big endian machine. (uint64_t)",
				0xF123456789ABCDE1, from_big_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<float64_t>(
				"from_little_endian() on big endian machine. (float64_t)",
				swap_endianness<float64_t>(-12787.287635894512879), from_little_endian<float64_t>(-12787.287635894512879)
			);

			testForResult<float64_t>(
				"from_big_endian() on big endian machine. (float64_t)",
				-12787.287635894512879, from_big_endian<float64_t>(-12787.287635894512879)
			);
		}
		else if constexpr ( std::endian::native == std::endian::little )
		{
			testForResult<int8_t>(
				"to_little_endian() on little endian machine. (int8_t)",
				-3, to_little_endian<int8_t>(-3)
			);

			testForResult<int8_t>(
				"to_big_endian() on little endian machine. (int8_t)",
				-3, to_big_endian<int8_t>(-3)
			);

			testForResult<uint8_t>(
				"to_little_endian() on little endian machine. (uint8_t)",
				12, to_little_endian<uint8_t>(12)
			);

			testForResult<uint8_t>(
				"to_big_endian() on little endian machine. (uint8_t)",
				12, to_big_endian<uint8_t>(12)
			);

			testForResult<int16_t>(
				"to_little_endian() on little endian machine. (int16_t)",
				-22, to_little_endian<int16_t>(-22)
			);

			testForResult<int16_t>(
				"to_big_endian() on little endian machine. (int16_t)",
				swap_endianness<int16_t>(-22), to_big_endian<int16_t>(-22)
			);

			testForResult<uint16_t>(
				"to_little_endian() on little endian machine. (uint16_t)",
				0x1234, to_little_endian<uint16_t>(0x1234)
			);

			testForResult<uint16_t>(
				"to_big_endian() on little endian machine. (uint16_t)",
				swap_endianness<uint16_t>(0x1234), to_big_endian<uint16_t>(0x1234)
			);

			testForResult<int32_t>(
				"to_little_endian() on little endian machine. (int32_t)",
				1732584433, to_little_endian<int32_t>(1732584433)
			);

			testForResult<int32_t>(
				"to_big_endian() on little endian machine. (int32_t)",
				swap_endianness<int32_t>(1732584433), to_big_endian<int32_t>(1732584433)
			);

			testForResult<uint32_t>(
				"to_little_endian() on little endian machine. (uint32_t)",
				0x12345678, to_little_endian<uint32_t>(0x12345678)
			);

			testForResult<uint32_t>(
				"to_big_endian() on little endian machine. (uint32_t)",
				swap_endianness<uint32_t>(0x12345678), to_big_endian<uint32_t>(0x12345678)
			);

			testForResult<float32_t>(
				"to_little_endian() on little endian machine. (float32_t)",
				-127.287636f, to_little_endian<float32_t>(-127.287636f)
			);

			testForResult<float32_t>(
				"to_big_endian() on little endian machine. (float32_t)",
				swap_endianness<float32_t>(-127.287636f), to_big_endian<float32_t>(-127.287636f)
			);

			testForResult<int64_t>(
				"to_little_endian() on little endian machine. (int64_t)",
				-1070935975390360287, to_little_endian<int64_t>(-1070935975390360287)
			);

			testForResult<int64_t>(
				"to_big_endian() on little endian machine. (int64_t)",
				swap_endianness<uint64_t>(-1070935975390360287), to_big_endian<int64_t>(-1070935975390360287)
			);

			testForResult<uint64_t>(
				"to_little_endian() on little endian machine. (uint64_t)",
				0xF123456789ABCDE1, to_little_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<uint64_t>(
				"to_big_endian() on little endian machine. (uint64_t)",
				swap_endianness<uint64_t>(0xF123456789ABCDE1), to_big_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<float64_t>(
				"to_little_endian() on little endian machine. (float64_t)",
				-12787.287635894512879, to_little_endian<float64_t>(-12787.287635894512879)
			);

			testForResult<float64_t>(
				"to_big_endian() on little endian machine. (float64_t)",
				swap_endianness<float64_t>(-12787.287635894512879), to_big_endian<float64_t>(-12787.287635894512879)
			);

			/////////////////////////////////////////////////////////////

			testForResult<int8_t>(
				"from_little_endian() on little endian machine. (int8_t)",
				-3, from_little_endian<int8_t>(-3)
			);

			testForResult<int8_t>(
				"from_big_endian() on little endian machine. (int8_t)",
				-3, from_big_endian<int8_t>(-3)
			);

			testForResult<uint8_t>(
				"from_little_endian() on little endian machine. (uint8_t)",
				12, from_little_endian<uint8_t>(12)
			);

			testForResult<uint8_t>(
				"from_big_endian() on little endian machine. (uint8_t)",
				12, from_big_endian<uint8_t>(12)
			);

			testForResult<int16_t>(
				"from_little_endian() on little endian machine. (int16_t)",
				-22, from_little_endian<int16_t>(-22)
			);

			testForResult<int16_t>(
				"from_big_endian() on little endian machine. (int16_t)",
				swap_endianness<int16_t>(-22), from_big_endian<int16_t>(-22)
			);

			testForResult<uint16_t>(
				"from_little_endian() on little endian machine. (uint16_t)",
				0x1234, from_little_endian<uint16_t>(0x1234)
			);

			testForResult<uint16_t>(
				"from_big_endian() on little endian machine. (uint16_t)",
				swap_endianness<uint16_t>(0x1234), from_big_endian<uint16_t>(0x1234)
			);

			testForResult<int32_t>(
				"from_little_endian() on little endian machine. (int32_t)",
				1732584433, from_little_endian<int32_t>(1732584433)
			);

			testForResult<int32_t>(
				"from_big_endian() on little endian machine. (int32_t)",
				swap_endianness<int32_t>(1732584433), from_big_endian<int32_t>(1732584433)
			);

			testForResult<uint32_t>(
				"from_little_endian() on little endian machine. (uint32_t)",
				0x12345678, from_little_endian<uint32_t>(0x12345678)
			);

			testForResult<uint32_t>(
				"from_big_endian() on little endian machine. (uint32_t)",
				swap_endianness<uint32_t>(0x12345678), from_big_endian<uint32_t>(0x12345678)
			);

			testForResult<float32_t>(
				"from_little_endian() on little endian machine. (float32_t)",
				-127.287636f, from_little_endian<float32_t>(-127.287636f)
			);

			testForResult<float32_t>(
				"from_big_endian() on little endian machine. (float32_t)",
				swap_endianness<float32_t>(-127.287636f), from_big_endian<float32_t>(-127.287636f)
			);

			testForResult<int64_t>(
				"from_little_endian() on little endian machine. (int64_t)",
				-1070935975390360287, from_little_endian<int64_t>(-1070935975390360287)
			);

			testForResult<int64_t>(
				"from_big_endian() on little endian machine. (int64_t)",
				swap_endianness<uint64_t>(-1070935975390360287), from_big_endian<int64_t>(-1070935975390360287)
			);

			testForResult<uint64_t>(
				"from_little_endian() on little endian machine. (uint64_t)",
				0xF123456789ABCDE1, from_little_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<uint64_t>(
				"from_big_endian() on little endian machine. (uint64_t)",
				swap_endianness<uint64_t>(0xF123456789ABCDE1), from_big_endian<uint64_t>(0xF123456789ABCDE1)
			);

			testForResult<float64_t>(
				"from_little_endian() on little endian machine. (float64_t)",
				-12787.287635894512879, from_little_endian<float64_t>(-12787.287635894512879)
			);

			testForResult<float64_t>(
				"from_big_endian() on little endian machine. (float64_t)",
				swap_endianness<float64_t>(-12787.287635894512879), from_big_endian<float64_t>(-12787.287635894512879)
			);
		}
	}
#	pragma endregion
}
