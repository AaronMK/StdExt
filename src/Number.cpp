#include <StdExt/Number.h>
#include <StdExt/Buffer.h>

#include <array>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

using namespace std;

namespace StdExt
{
	/**
	 * Writes val as text that std::from_chars() converts back to exactly val, using the
	 * shortest such text.
	 */
	template<Arithmetic T>
	static String toChars(T val)
	{
		// Large enough for any 64-bit integer, or a double in its shortest form.
		std::array<char, 32> buffer{};

		const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), val);

		if ( result.ec != std::errc{} )
			throw invalid_operation("Number could not be converted to text.");

		return convertString<char8_t>(std::string(buffer.data(), result.ptr));
	}

	/**
	 * Gets the decimal exponent of the first significant digit of text, which std::from_chars()
	 * has accepted as a decimal number with at least one non-zero digit.  For example, it is
	 * 2 for "123.4" and -3 for "0.0012".  It is used to tell whether a number that std::from_chars()
	 * reports as out of range is too large or too small, since the standard does not specify
	 * the value it gives for either.
	 */
	static int64_t leadingExponent(std::string_view text)
	{
		const auto is_digit = [](char c) { return c >= '0' && c <= '9'; };

		size_t  i = (!text.empty() && text[0] == '-') ? 1 : 0;
		int64_t lead = 0;
		bool    found = false;

		while ( i < text.size() && is_digit(text[i]) )
		{
			if ( !found && text[i] != '0' )
				found = true;
			else if ( found )
				++lead;

			++i;
		}

		if ( i < text.size() && text[i] == '.' )
		{
			++i;

			for (int64_t place = -1; i < text.size() && is_digit(text[i]); --place, ++i)
			{
				if ( !found && text[i] != '0' )
				{
					lead  = place;
					found = true;
				}
			}
		}

		if ( i < text.size() && (text[i] == 'e' || text[i] == 'E') )
		{
			++i;

			const bool negative = (i < text.size() && text[i] == '-');

			if ( i < text.size() && (text[i] == '-' || text[i] == '+') )
				++i;

			int64_t exponent = 0;
			const auto result = std::from_chars(text.data() + i, text.data() + text.size(), exponent);

			// An exponent too large for int64_t decides the result on its own.
			if ( result.ec == std::errc::result_out_of_range )
				return negative ? std::numeric_limits<int64_t>::lowest() : std::numeric_limits<int64_t>::max();

			return negative ? lead - exponent : lead + exponent;
		}

		return lead;
	}

	/**
	 * Same as std::strtod(), except that it does not depend on the locale, and that
	 * it throws instead of reporting errors through errno.  Subnormal values are accepted,
	 * values too small to represent become zero, and values too large to represent throw
	 * std::out_of_range.  Like std::strtod(), leading whitespace and a leading '+' are
	 * skipped, and parsing stops at the first character that cannot be part of the number.
	 *
	 * @param text
	 *  The text to parse.  On return, it is the part of the text that was parsed.
	 */
	static double parseDouble(std::string_view& text)
	{
		size_t start = text.find_first_not_of(" \t\n\v\f\r");

		if ( start == std::string_view::npos )
			throw std::invalid_argument("Text is not a number.");

		// std::from_chars() does not accept a leading '+'.
		if ( text[start] == '+' && start + 1 < text.size() && text[start + 1] != '-' )
			++start;

		text.remove_prefix(start);

		double ret = 0.0;
		const auto result = std::from_chars(text.data(), text.data() + text.size(), ret);

		if ( result.ec == std::errc::invalid_argument )
			throw std::invalid_argument("Text is not a number.");

		text = std::string_view(text.data(), result.ptr);

		if ( result.ec == std::errc::result_out_of_range )
		{
			if ( leadingExponent(text) > 0 )
				throw std::out_of_range("Number is too large.");

			return (text[0] == '-') ? -0.0 : 0.0;
		}

		return ret;
	}

	/**
	 * Parses all of text as an integer of type T, returning false if it is not one or is out of range.
	 */
	template<Integral T>
	static bool parseInteger(std::string_view text, T& out)
	{
		const auto result = std::from_chars(text.data(), text.data() + text.size(), out);
		return ( result.ec == std::errc{} && result.ptr == text.data() + text.size() );
	}

	Number::Number()
	{
		mValue.emplace<int64_t>(0);
	}

	Number::operator uint8_t() const
	{
		return value<uint8_t>();
	}

	Number::operator uint16_t() const
	{
		return value<uint16_t>();
	}

	Number::operator uint32_t() const
	{
		return value<uint32_t>();
	}

	Number::operator uint64_t() const
	{
		return value<uint64_t>();
	}

	Number::operator int8_t() const
	{
		return value<int8_t>();
	}

	Number::operator int16_t() const
	{
		return value<int16_t>();
	}

	Number::operator int32_t() const
	{
		return value<int32_t>();
	}

	Number::operator int64_t() const
	{
		return value<int64_t>();
	}

	Number::operator float32_t() const
	{
		return value<float32_t>();
	}

	Number::operator float64_t() const
	{
		return value<float64_t>();
	}

	String Number::toString() const
	{
		if (std::holds_alternative<int64_t>(mValue))
			return toChars(std::get<int64_t>(mValue));
		else if (std::holds_alternative<uint64_t>(mValue))
			return toChars(std::get<uint64_t>(mValue));
		else if (std::holds_alternative<float64_t>(mValue))
			return toChars(std::get<float64_t>(mValue));
		else
			throw invalid_operation("Unknown internal numeric type.");
	}

	Number Number::parse(const String& str)
	{
		// Digits, signs, and the other characters of a number are the same in UTF-8 as in ASCII.
		std::string_view text(reinterpret_cast<const char*>(str.data()), str.size());

		const double parsed_double = parseDouble(text);

		// Whole numbers without an exponent are stored as integers if they fit.  Integer
		// parsing would stop at an exponent and ignore it, and at a decimal point, which
		// only has zeros after it for a whole number.
		const bool has_exponent = (text.find_first_of("eE") != std::string_view::npos);

		if ( has_exponent || 0.0 != std::fmod(parsed_double, 1.0) )
			return Number(parsed_double);

		const std::string_view integer_text = text.substr(0, text.find('.'));

		if ( !integer_text.empty() && integer_text[0] == '-' )
		{
			int64_t value = 0;

			if ( parseInteger(integer_text, value) )
				return Number(value);
		}
		else
		{
			uint64_t value = 0;

			if ( parseInteger(integer_text, value) )
				return Number(value);
		}

		return Number(parsed_double);
	}

	const type_info& Number::storedAsInfo() const noexcept
	{
		if (std::holds_alternative<int64_t>(mValue))
			return typeid(int64_t);
		else if (std::holds_alternative<uint64_t>(mValue))
			return typeid(uint64_t);
		else if (std::holds_alternative<float64_t>(mValue))
			return typeid(float64_t);
		else
			return typeid(void);
	}

	type_index Number::storedAsIndex() const noexcept
	{
		return type_index(storedAsInfo());
	}
}