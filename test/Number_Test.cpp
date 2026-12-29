#include <StdExt/Number.h>

#include <StdExt/Test/Test.h>
#include <StdExt/Utility.h>
#include <StdExt/Type.h>

#include <cmath>
#include <limits>
#include <string>

using namespace StdExt;
using namespace StdExt::Test;

// ---- Number::convert static_assert tests (non-throwing paths) ---------------

// Same type
static_assert(Number::convert<int32_t>(int32_t{42}) == 42);
static_assert(Number::convert<double>(double{1.5}) == 1.5);

// Integer -> Float (all integer values fit)
static_assert(Number::convert<float>(int32_t{5}) == 5.0f);
static_assert(Number::convert<double>(uint64_t{100}) == 100.0);
static_assert(Number::convert<double>(int8_t{-3}) == -3.0);

// Float -> Float: smaller -> larger (no bounds check)
static_assert(Number::convert<double>(float{1.5f}) == static_cast<double>(1.5f));

// Float -> Float: larger -> smaller, in range
static_assert(Number::convert<float>(double{1.5}) == static_cast<float>(1.5));

// Signed -> Signed: smaller -> larger (no bounds check)
static_assert(Number::convert<int64_t>(int8_t{-5}) == -5);
static_assert(Number::convert<int32_t>(int16_t{1000}) == 1000);

// Signed -> Signed: larger -> smaller, in range
static_assert(Number::convert<int8_t>(int32_t{100}) == 100);
static_assert(Number::convert<int16_t>(int64_t{-1000}) == -1000);

// Float -> Integral: in range (truncates toward zero)
static_assert(Number::convert<int32_t>(double{3.7}) == 3);
static_assert(Number::convert<int32_t>(double{-3.7}) == -3);
static_assert(Number::convert<uint8_t>(float{200.9f}) == 200);

// Unsigned -> Unsigned: smaller/equal -> larger (no bounds check)
static_assert(Number::convert<uint64_t>(uint32_t{5}) == 5);
static_assert(Number::convert<uint32_t>(uint8_t{255}) == 255);

// Unsigned -> Unsigned: larger -> smaller, in range
static_assert(Number::convert<uint8_t>(uint32_t{200}) == 200);

// Signed -> Unsigned: non-negative, sizeof(value) <= sizeof(result)
static_assert(Number::convert<uint64_t>(int32_t{5}) == 5);
static_assert(Number::convert<uint32_t>(int8_t{127}) == 127);

// Signed -> Unsigned: non-negative, sizeof(value) > sizeof(result), in range
static_assert(Number::convert<uint8_t>(int32_t{200}) == 200);

// Unsigned -> Signed: sizeof(value) < sizeof(result)
static_assert(Number::convert<int64_t>(uint32_t{5}) == 5);

// Unsigned -> Signed: sizeof(value) >= sizeof(result), in range
static_assert(Number::convert<int8_t>(uint32_t{100}) == 100);
static_assert(Number::convert<int32_t>(uint64_t{1000000}) == 1000000);

// Integer -> Integer: exact limits of the result type
static_assert(Number::convert<int8_t>(int32_t{-128}) == -128);
static_assert(Number::convert<uint8_t>(int32_t{255}) == 255);
static_assert(Number::convert<int64_t>(uint64_t{9223372036854775807u}) == 9223372036854775807);
static_assert(Number::convert<uint64_t>(int64_t{9223372036854775807}) == 9223372036854775807u);

// ---- Number::clampConvert static_assert tests (non-throwing paths) ----------

// Same type
static_assert(Number::clampConvert<int32_t>(int32_t{42}) == 42);
static_assert(Number::clampConvert<double>(double{1.5}) == 1.5);

// Integer -> Float
static_assert(Number::clampConvert<float>(int32_t{5}) == 5.0f);
static_assert(Number::clampConvert<double>(uint64_t{100}) == 100.0);
static_assert(Number::clampConvert<double>(int8_t{-3}) == -3.0);

// Float -> Float: smaller -> larger (no bounds check)
static_assert(Number::clampConvert<double>(float{1.5f}) == static_cast<double>(1.5f));

// Float -> Float: larger -> smaller, in range
static_assert(Number::clampConvert<float>(double{1.5}) == static_cast<float>(1.5));

// Float -> Float: larger -> smaller, clamped high
static_assert(Number::clampConvert<float>(double{1e300}) == std::numeric_limits<float>::max());

// Float -> Float: larger -> smaller, clamped low
static_assert(Number::clampConvert<float>(double{-1e300}) == std::numeric_limits<float>::lowest());

// Signed -> Signed: smaller -> larger (no bounds check)
static_assert(Number::clampConvert<int64_t>(int8_t{-5}) == -5);
static_assert(Number::clampConvert<int32_t>(int16_t{1000}) == 1000);

// Signed -> Signed: larger -> smaller, in range
static_assert(Number::clampConvert<int8_t>(int32_t{100}) == 100);

// Signed -> Signed: larger -> smaller, clamped high
static_assert(Number::clampConvert<int8_t>(int32_t{200}) == 127);

// Signed -> Signed: larger -> smaller, clamped low
static_assert(Number::clampConvert<int8_t>(int32_t{-200}) == -128);

// Float -> Integral: in range (truncates toward zero)
static_assert(Number::clampConvert<int32_t>(double{3.7}) == 3);
static_assert(Number::clampConvert<int32_t>(double{-3.7}) == -3);
static_assert(Number::clampConvert<uint8_t>(float{200.9f}) == 200);

// Float -> Integral: clamped high
static_assert(Number::clampConvert<int8_t>(double{1e10}) == 127);

// Float -> Integral: clamped low
static_assert(Number::clampConvert<int8_t>(double{-1e10}) == -128);

// Unsigned -> Unsigned: smaller/equal -> larger
static_assert(Number::clampConvert<uint64_t>(uint32_t{5}) == 5);
static_assert(Number::clampConvert<uint32_t>(uint8_t{255}) == 255);

// Unsigned -> Unsigned: larger -> smaller, in range
static_assert(Number::clampConvert<uint8_t>(uint32_t{200}) == 200);

// Unsigned -> Unsigned: larger -> smaller, clamped
static_assert(Number::clampConvert<uint8_t>(uint32_t{300}) == 255);

// Signed -> Unsigned: positive, sizeof(value) <= sizeof(result)
static_assert(Number::clampConvert<uint64_t>(int32_t{5}) == 5);
static_assert(Number::clampConvert<uint32_t>(int8_t{127}) == 127);

// Signed -> Unsigned: positive, sizeof(value) > sizeof(result), in range
static_assert(Number::clampConvert<uint8_t>(int32_t{200}) == 200);

// Signed -> Unsigned: positive, sizeof(value) > sizeof(result), clamped high
static_assert(Number::clampConvert<uint8_t>(int32_t{300}) == 255);

// Signed -> Unsigned: negative, clamped to 0
static_assert(Number::clampConvert<uint8_t>(int32_t{-5}) == 0);
static_assert(Number::clampConvert<uint32_t>(int64_t{-1}) == 0);

// Unsigned -> Signed: sizeof(value) < sizeof(result)
static_assert(Number::clampConvert<int64_t>(uint32_t{5}) == 5);

// Unsigned -> Signed: sizeof(value) >= sizeof(result), in range
static_assert(Number::clampConvert<int8_t>(uint32_t{100}) == 100);
static_assert(Number::clampConvert<int32_t>(uint64_t{1000000}) == 1000000);

// Unsigned -> Signed: sizeof(value) >= sizeof(result), clamped high
static_assert(Number::clampConvert<int8_t>(uint32_t{200}) == 127);

// Integer -> Integer: 64-bit extremes
static_assert(Number::clampConvert<int64_t>(std::numeric_limits<uint64_t>::max()) == std::numeric_limits<int64_t>::max());
static_assert(Number::clampConvert<uint64_t>(std::numeric_limits<int64_t>::lowest()) == 0);
static_assert(Number::clampConvert<int32_t>(std::numeric_limits<int64_t>::lowest()) == std::numeric_limits<int32_t>::lowest());
static_assert(Number::clampConvert<uint32_t>(std::numeric_limits<int64_t>::max()) == std::numeric_limits<uint32_t>::max());

template<FloatingPoint T>
static void testExactText()
{
	using limits = std::numeric_limits<T>;

	const T values[] = {
		T(0.1), T(-3.3), T(1.0) / T(3.0), T(-0.000532865524), T(1e-20), T(1e20), T(-1e20),
		T(123456789), T(0), limits::max(), limits::lowest(), limits::min(), limits::denorm_min()
	};

	for (T value : values)
	{
		const String text = Number(value).toString();

		// Compared through a bool so that the approximate comparison is not used.
		testForResult<bool>(
			"Floating point value is exactly restored from its text.",
			true, Number::parse(text).value<T>() == value
		);
	}
}

void testNumber()
{
	testExactText<float32_t>();
	testExactText<float64_t>();

	testForResult<bool>(
		"Exponent of a whole number is parsed.",
		true, Number::parse(u8"1e3").value<int32_t>() == 1000
	);

	testForException<std::invalid_argument>(
		"Parsing text that is not a number throws.",
		[]() { Number::parse(u8"abc"); }
	);

	testForException<std::out_of_range>(
		"Parsing a number that is too large for a double throws.",
		[]() { Number::parse(u8"1e999"); }
	);

	testForException<std::out_of_range>(
		"Parsing a number that is too large for a double, written without an exponent, throws.",
		[]() { Number::parse(String(std::u8string(400, u8'9'))); }
	);

	testForException<std::invalid_argument>(
		"Parsing empty text throws.",
		[]() { Number::parse(u8""); }
	);

	testForException<std::invalid_argument>(
		"Parsing a sign followed by another sign throws.",
		[]() { Number::parse(u8"+-5"); }
	);

	testForResult<bool>(
		"Parsing a number that is too small for a double gives zero.",
		true, Number::parse(u8"1e-400").value<float64_t>() == 0.0
	);

	testForResult<bool>(
		"Parsing a number that is too small for a double, written without an exponent, gives zero.",
		true, Number::parse(String(u8"0." + std::u8string(400, u8'0') + u8"1")).value<float64_t>() == 0.0
	);

	testForResult<bool>(
		"Parsing a negative number that is too small for a double gives negative zero.",
		true, std::signbit(Number::parse(u8"-1e-400").value<float64_t>())
	);

	testForResult<uint32_t>(
		"Leading whitespace and a plus sign are skipped when parsing.",
		42, Number::parse(u8" \t+42").value<uint32_t>()
	);

	testForResult<int32_t>(
		"Parsing stops at the first character that is not part of the number.",
		12, Number::parse(u8"12abc").value<int32_t>()
	);

	testForResult(
		"A whole number with a decimal point is stored as an integer.",
		Type<uint64_t>::index(), Number::parse(u8"7.0").storedAsIndex()
	);

	testForResult(
		"A negative whole number with a decimal point is stored as an integer.",
		Type<int64_t>::index(), Number::parse(u8"-7.0").storedAsIndex()
	);

	testForResult<bool>(
		"Floating point values are written in their shortest form.",
		true, Number(0.1).toString() == u8"0.1" && Number(1e20).toString() == u8"1e+20"
	);

	testForResult<bool>(
		"Integers are written without a decimal point or exponent.",
		true,
		Number(int64_t{-9223372036854775807 - 1}).toString() == u8"-9223372036854775808" &&
		Number(uint64_t{18446744073709551615u}).toString() == u8"18446744073709551615"
	);

	Number parsed_num = Number::parse(u8"-3.3");

	testForException<std::range_error>(
		"Converting to a type that can't hold the value throws a range exception. (float -> unsigned int)",
		[&]()
		{
			parsed_num.value<uint32_t>();
		}
	);

	testForResult<bool>(
		"String is correctly parsed into a numberic value. (floating point)",
		true, approxEqual(-3.3f, parsed_num.value<float>())
	);

	testForResult(
		"Interger converion works and rounds as normal conversion does. (-3.3)",
		(int)-3.3, Number(-3.3).value<int>()
	);

	testForResult(
		"Interger converion works and rounds as normal conversion does. (-3.7)",
		(int)-3.7, Number(-3.7).value<int>()
	);

	testForResult(
		"Interger converion works and rounds as normal conversion does. (3.3)",
		(int)3.3, Number(3.3).value<int>()
	);

	testForResult(
		"Interger converion works and rounds as normal conversion does. (3.7)",
		(int)3.7, Number(3.7).value<int>()
	);

	testForResult(
		"Floating point is internally stored as a float64_t.",
		Type<float64_t>::index(), Number(3.7f).storedAsIndex()
	);

	testForResult(
		"Positive integer passed as int is internally stored as a int64_t.",
		Type<int64_t>::index(), Number(3).storedAsIndex()
	);

	testForResult(
		"Positive integer passed as unsigned int is internally stored as a uint64_t.",
		Type<uint64_t>::index(), Number((unsigned int)3).storedAsIndex()
	);

	testForResult(
		"Negative integer is internally stored as a int64_t.",
		Type<int64_t>::index(), Number(-3).storedAsIndex()
	);

	testForResult(
		"Integer below lowest int64_t is stored as a float64_t.",
		Type<float64_t>::index(), Number::parse(u8"-10223372036854775808").storedAsIndex()
	);

	testForResult(
		"Integer above highest uint64_t is stored as a float64_t.",
		Type<float64_t>::index(), Number::parse(u8"19446744073709551615").storedAsIndex()
	);

	// ---- Number::convert() exceptional paths ------------------------------------

	testForException<std::range_error>(
		"Number::convert throws range_error on float->float overflow (double -> float, too large).",
		[]()
		{
			Number::convert<float>(double{1e300});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on float->float underflow (double -> float, too negative).",
		[]()
		{
			Number::convert<float>(double{-1e300});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on float->integer overflow (double -> int8_t).",
		[]()
		{
			Number::convert<int8_t>(double{1e10});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on float->integer underflow (double -> int8_t).",
		[]()
		{
			Number::convert<int8_t>(double{-1e10});
		}
	);

	testForException<invalid_operation>(
		"Number::convert throws invalid_operation converting NaN to an integer type.",
		[]()
		{
			Number::convert<int32_t>(std::numeric_limits<double>::quiet_NaN());
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on signed->signed overflow (int32_t -> int8_t).",
		[]()
		{
			Number::convert<int8_t>(int32_t{200});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on signed->signed underflow (int32_t -> int8_t).",
		[]()
		{
			Number::convert<int8_t>(int32_t{-200});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on unsigned->unsigned overflow (uint32_t -> uint8_t).",
		[]()
		{
			Number::convert<uint8_t>(uint32_t{300});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error converting a negative signed value to unsigned.",
		[]()
		{
			Number::convert<uint8_t>(int32_t{-5});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on signed->unsigned overflow (int32_t -> uint8_t).",
		[]()
		{
			Number::convert<uint8_t>(int32_t{300});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on unsigned->signed overflow (uint32_t -> int8_t).",
		[]()
		{
			Number::convert<int8_t>(uint32_t{200});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on unsigned->signed overflow of the same size (uint64_t -> int64_t).",
		[]()
		{
			Number::convert<int64_t>(uint64_t{9223372036854775808u});
		}
	);

	testForException<std::range_error>(
		"Number::convert throws range_error on signed->unsigned underflow of the same size (int64_t -> uint64_t).",
		[]()
		{
			Number::convert<uint64_t>(int64_t{-1});
		}
	);

	// ---- Number::clampConvert() exceptional paths --------------------------------

	testForException<invalid_operation>(
		"Number::clampConvert throws invalid_operation converting NaN double to an integer type.",
		[]()
		{
			Number::clampConvert<int32_t>(std::numeric_limits<double>::quiet_NaN());
		}
	);

	testForException<invalid_operation>(
		"Number::clampConvert throws invalid_operation converting NaN float to an unsigned integer type.",
		[]()
		{
			Number::clampConvert<uint8_t>(std::numeric_limits<float>::quiet_NaN());
		}
	);
}