#include <StdExt/Test/Test.h>

#include <StdExt/String.h>
#include <StdExt/Compare.h>

#include <StdExt/Concepts.h>

#include <sstream>

using namespace std;
using namespace StdExt;

using namespace StdExt::Test;

template<Character char_t>
static const char* charName()
{
	if constexpr ( std::same_as<char, char_t> )
		return "char";

	if constexpr ( std::same_as<char8_t, char_t> )
		return "char8_t";
	
	if constexpr ( std::same_as<char16_t, char_t> )
		return "char16_t";
	
	if constexpr ( std::same_as<char32_t, char_t> )
		return "char32_t";
	
	if constexpr ( std::same_as<wchar_t, char_t> )
		return "wchar_t";

	return "unknown";
};

template<Character from_t, Character to_t, Character in_t>
static auto testConversion(const StringBase<in_t>& input)
{
	auto cvt_in = convertString<from_t>(input);

	stringstream msg;
	msg << "Successfully converts string from " << charName<from_t>() <<
		" to " << charName<to_t>() << " and back.";

	auto cvt_result = 
		convertString<from_t>(
			convertString<to_t>(cvt_in)
		);

	Test::testForResult< StringBase<from_t> >(
		msg.str(), cvt_in, cvt_result
	);
}

/**
 * Checks conversions against exact wide values in each direction.  Round trips
 * alone can not detect corruption that is undone by the reverse conversion.
 */
template<Character other_t>
static void testWideConversion(
	const string& title, const StringBase<wchar_t>& wide, const StringBase<other_t>& other)
{
	Test::testByCheck(
		title + ": wchar_t to " + charName<other_t>() + " gives exact value.",
		[&]() { return convertString<other_t>(wide) == other; }
	);

	Test::testByCheck(
		title + ": " + charName<other_t>() + " to wchar_t gives exact value.",
		[&]() { return convertString<wchar_t>(other) == wide; }
	);
}

static void testWideConversions()
{
	using WString = StringBase<wchar_t>;

	auto testAll = [](const string& title, const wchar_t* wide,
		const char8_t* utf8, const char16_t* utf16, const char32_t* utf32)
	{
		testWideConversion<char8_t>(title, WString(wide), StringBase<char8_t>(utf8));
		testWideConversion<char16_t>(title, WString(wide), StringBase<char16_t>(utf16));
		testWideConversion<char32_t>(title, WString(wide), StringBase<char32_t>(utf32));
	};

	testAll("Empty", L"", u8"", u"", U"");
	testAll("ASCII", L"abc", u8"abc", u"abc", U"abc");
	testAll("Latin", L"\u00e9", u8"\u00e9", u"\u00e9", U"\u00e9");
	testAll("Euro", L"\u20ac", u8"\u20ac", u"\u20ac", U"\u20ac");
	testAll("Outside BMP", L"a\U0001F600b", u8"a\U0001F600b", u"a\U0001F600b", U"a\U0001F600b");

	// Longer than the internal conversion buffer, with surrogate pairs
	// falling on both odd and even offsets.
	wstring long_wide(L"x");
	u8string long_utf8(u8"x");
	u16string long_utf16(u"x");
	u32string long_utf32(U"x");

	for (int i = 0; i < 200; ++i)
	{
		long_wide  += L"\U0001F600\u20ac";
		long_utf8  += u8"\U0001F600\u20ac";
		long_utf16 += u"\U0001F600\u20ac";
		long_utf32 += U"\U0001F600\u20ac";
	}

	testAll("Long", long_wide.c_str(), long_utf8.c_str(), long_utf16.c_str(), long_utf32.c_str());

	#ifdef _WIN32
	testWideConversion<char>("ASCII", WString(L"abc"), StringBase<char>("abc"));
	// The Windows runtime always uses UTF-8 for char in <cuchar> functions.
	testWideConversion<char>("Euro", WString(L"\u20ac"), StringBase<char>("\xE2\x82\xAC"));

	const wchar_t lone_surrogate[] = { L'a', static_cast<wchar_t>(0xD83D), 0 };

	Test::testForException<std::runtime_error>(
		"Wide string ending in half of a surrogate pair throws.",
		[&]() { convertString<char8_t>(WString(lone_surrogate)); }
	);
	#endif
}

void testString()
{
	testWideConversions();

	String CharString = String::literal(u8"ABCDEFGHIJKLMNOPQRSTUVWXYZ");

	constexpr const char8_t* LongString = u8"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	constexpr const char8_t* MediumString = u8"CDEFGHIJKLMNOPQRSTUVWX";
	constexpr const char8_t* SmallString = u8"GHIJKLMNOPQRST";

	constexpr const char8_t* NonAscii = u8"你好";

	U8String strLongString(LongString);
	U8String strMediumString(MediumString);
	U8String strSmallString(SmallString);

	U8String litLongString = U8String::literal(LongString);
	U8String litMediumString = U8String::literal(MediumString);
	U8String litSmallString = U8String::literal(SmallString);
	U8String litNonAscii = U8String::literal(NonAscii);

	U8String strEmpty;
	U8String strZeroLength(u8"");

	U8String complex_conversion =
		litLongString + litNonAscii +
		litMediumString + litNonAscii +
		litSmallString;

	// Test conversion between unicode sets first.  No new code should be using
	// platform specific encodings anymore, and such platform or locale specific
	// multibyte encodings vary too much between systems to expect any kind of
	// consistent behavior.
	testConversion<char8_t, char16_t>(complex_conversion);
	testConversion<char8_t, char32_t>(complex_conversion);

	testConversion<char16_t, char8_t>(complex_conversion);
	testConversion<char16_t, char32_t>(complex_conversion);

	testConversion<char32_t, char8_t>(complex_conversion);
	testConversion<char32_t, char16_t>(complex_conversion);

	try
	{
		testConversion<char, char8_t>(CharString);
		testConversion<char, char16_t>(CharString);
		testConversion<char, char32_t>(CharString);
		testConversion<wchar_t, char8_t>(complex_conversion);
		testConversion<wchar_t, char16_t>(complex_conversion);
		testConversion<wchar_t, char32_t>(complex_conversion);

		testConversion<char8_t, wchar_t>(complex_conversion);
		testConversion<char16_t, wchar_t>(complex_conversion);
		testConversion<char32_t, wchar_t>(complex_conversion);

		testConversion<char, wchar_t>(CharString);

		testConversion<char8_t, char>(complex_conversion);
		testConversion<char16_t, char>(complex_conversion);
		testConversion<char32_t, char>(complex_conversion);
		testConversion<wchar_t, char>(complex_conversion);
	}
	catch(const std::exception&)
	{
		cout << "Note: wide/UTF conversion to narrow character strings"
			" is limited on this platform." << std::endl;
	}

	Test::testForResult<bool>(
		"strLongString initially null-terminated.",
		true, strLongString.isNullTerminated()
	);

	Test::testForResult<bool>(
		"strSmallString initially null-terminated.",
		true, strSmallString.isNullTerminated()
	);

	Test::testForResult<bool>(
		"strLongString is not local",
		false, strLongString.isLocal()
	);

	Test::testForResult<bool>(
		"strLongString is stored on the heap.",
		true, strLongString.isOnHeap()
	);

	Test::testForResult<bool>(
		"strSmallString is local",
		true, strSmallString.isLocal()
	);

	Test::testForResult<bool>(
		"strSmallString is not stored on the heap.",
		false, strSmallString.isOnHeap()
	);

	Test::testForResult<bool>(
		"litLongString is not stored on the heap.",
		false, litLongString.isOnHeap()
	);

	Test::testForResult<bool>(
		"litSmallString is not stored on the heap.",
		false, litSmallString.isOnHeap()
	);

	Test::testForResult<bool>(
		"litLongString is not local.",
		false, litLongString.isLocal()
	);

	Test::testForResult<bool>(
		"litSmallString is not local.",
		false, litSmallString.isLocal()
	);

	U8String subStr = strLongString.substr(3, 3);

	Test::testForResult<bool>(
		"subStr() returns correct result with valid parameters.",
		true, subStr == std::u8string_view(u8"DEF")
	);

	Test::testForResult<bool>(
		"subStr() returns a string stored internally since the length is small.",
		true, subStr.isLocal()
	);

	subStr = strLongString.substr(3, 18);

	Test::testForResult<bool>(
		"subStr() returns correct result with valid parameters.",
		true, subStr == std::u8string_view(u8"DEFGHIJKLMNOPQRSTU")
	);

	Test::testForResult<bool>(
		"subStr references same memory as original for long string.",
		true, memory_overlaps(
			subStr.data(), subStr.size(),
			strLongString.data(), strLongString.size())
	);

	Test::testForResult<bool>(
		"subStr is not null terminated since it references part of another string.",
		false, subStr.isNullTerminated()
	);

	U8String nullTerminated = subStr.getNullTerminated();

	Test::testForResult<bool>(
		"getNullTerminated() returns a null terminated string.",
		true, nullTerminated.isNullTerminated()
	);

	Test::testForResult<bool>(
		"nullTerminated references different memory as original "
		"since it needs to create a new string.",
		false, memory_overlaps(
			nullTerminated.data(), nullTerminated.size(),
			strLongString.data(), strLongString.size())
	);

	subStr = strLongString.substr(3, 23);

	Test::testForResult<bool>(
		"subStr null terminated since it goes to the end of the original string.",
		true, subStr.isNullTerminated()
	);

	nullTerminated = subStr.getNullTerminated();

	Test::testForResult<bool>(
		"nullTerminated references same memory as original "
		"since original was also null-terminated.",
		true, nullTerminated.data() == subStr.data()
	);

	{
		const String text(u8"Hello");
		const String same(u8"Hello");
		const std::u8string_view view(u8"Hello");

		Test::testForResult<bool>(
			"String compares equal to a string literal on either side.",
			true, text == u8"Hello" && u8"Hello" == text
		);

		Test::testForResult<bool>(
			"String compares not equal to a different string literal on either side.",
			true, text != u8"World" && u8"World" != text && !(text != u8"Hello")
		);

		Test::testForResult<bool>(
			"String does not compare equal to a string literal that it is a prefix of.",
			false, text == u8"Hello World"
		);

		Test::testForResult<bool>(
			"String is ordered against string literals on either side.",
			true, text < u8"World" && u8"Apple" < text && text >= u8"Hello" && (text <=> u8"Hello") == 0
		);

		Test::testForResult<bool>(
			"String compares with string views and other strings on either side.",
			true, text == view && view == text && text == same && !(text != view) && !(text != same)
		);
	}
}