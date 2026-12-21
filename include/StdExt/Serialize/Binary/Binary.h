#ifndef _STD_EXT_SERIALIZE_BINARY_H_
#define _STD_EXT_SERIALIZE_BINARY_H_

#include "../Serialize.h"

#include "../../Streams/ByteStream.h"

#include "../../Concepts.h"
#include "../../Type.h"

#include <string>
#include <tuple>

/**
 * Adding Support for New Datatypes
 * ------------------
 *
 * To add serialization support for new types, add explicit specializations of
 * read<T>() and write<T>() into the StdExt::Serialize::Binary namespace.
 * These functions can simply utilize ByteStream::readRaw() and
 * ByteStream::writeRaw(), but they can also chain other read and write
 * specializations.  Failures are reported by throwing an exception, which the
 * built-in specializations and ByteStream already do.  Take the following
 * types for example:
 *
 * @code
 * struct xyCoord
 * {
 * 	int16_t x;
 * 	int16_t y;
 * };
 * 
 * struct WindowPos
 * {
 * 	xyCoord topLeft;
 * 	int16_t width;
 * 	int16_t height; 
 * };
 * @endcode 
 *
 * The following code would add serialization support for these types.  The
 * specializations are marked inline because they are defined in a header:
 *
 * @code
 * namespace StdExt::Serialize::Binary
 * {
 * 	template<>
 * 	inline void read<xyCoord>(ByteStream* stream, xyCoord* out)
 * 	{
 * 		read<int16_t>(stream, &out->x);
 * 		read<int16_t>(stream, &out->y);
 * 	}
 *
 * 	template<>
 * 	inline void write<xyCoord>(ByteStream* stream, const xyCoord& val)
 * 	{
 * 		write<int16_t>(stream, val.x);
 * 		write<int16_t>(stream, val.y);
 * 	}
 *
 * 	template<>
 * 	inline void read<WindowPos>(ByteStream* stream, WindowPos* out)
 * 	{
 * 		read<xyCoord>(stream, &out->topLeft);
 * 		read<int16_t>(stream, &out->width);
 * 		read<int16_t>(stream, &out->height);
 * 	}
 *
 * 	template<>
 * 	inline void write<WindowPos>(ByteStream* stream, const WindowPos& val)
 * 	{
 * 		write<xyCoord>(stream, val.topLeft);
 * 		write<int16_t>(stream, val.width);
 * 		write<int16_t>(stream, val.height);
 * 	}
 * }
 * @endcode
 *
 * Class Templates
 * ------------------
 *
 * A class template cannot use explicit specializations, since function templates
 * cannot be partially specialized.  Instead, declare read() and write() overloads
 * in the same namespace as the class template.  The generic helpers in this
 * namespace, such as read<T>(stream), only find overloads declared after them
 * through argument-dependent lookup, which searches the namespace of the type
 * being serialized.  Add using-declarations into this namespace so qualified calls
 * such as Serialize::Binary::read() also find them.  Inside the overloads, read
 * or write elements with a using-declaration of the Serialize::Binary function
 * followed by an unqualified call, so that elements which are themselves class
 * templates are also found.  Collections::Vector is an example.
 */
namespace StdExt::Serialize::Binary
{
	using ByteStream = StdExt::Streams::ByteStream;

	using float32_t = StdExt::float32_t;
	using float64_t = StdExt::float64_t;

	// Types to support bytestream metrics
	using seek_t = uint32_t;
	using bytesize_t = uint32_t;

	/**
	 * @brief
	 *  Reads data from the passed stream and de-serializes that data into a T value
	 *  that is stored in out.  If successful, the stream remains seeked past the data
	 *  read.  If unsuccessful, an exception is thrown.
	 *
	 *  If the read is not successful, the object to which out points should remain unchanged,
	 *  but in the interest of simplifying code, this is not required.
	 *  
	 *  This function must be specialized or overloaded for type support.  Otherwise,
	 *  the deleted default will be selected and generate a compile error.
	 */
	template<typename T>
	void read(ByteStream* stream, T *out) = delete;

	/**
	 * @brief
	 *  Serializes the passed T value and writes that data to the passed stream. 
	 *  If successful, the stream remains seeked past the data written.  If
	 *  unsuccessful, an exception is thrown.
	 *
	 *  For non-enumeration types, this function must be specialized or overloaded for
	 *  type support.  Otherwise, the deleted default will be selected and generate a
	 *  compile error.
	 */
	template<typename T>
	void write(ByteStream* stream, const T &val) = delete;

	template<>
	STD_EXT_EXPORT void read<bool>(ByteStream* stream, bool *out);

	template<>
	STD_EXT_EXPORT void write<bool>(ByteStream* stream, const bool &val);

	template<>
	STD_EXT_EXPORT void read<uint8_t>(ByteStream* stream, uint8_t *out);

	template<>
	STD_EXT_EXPORT void write<uint8_t>(ByteStream* stream, const uint8_t &val);

	template<>
	STD_EXT_EXPORT void read<uint16_t>(ByteStream* stream, uint16_t *out);

	template<>
	STD_EXT_EXPORT void write<uint16_t>(ByteStream* stream, const uint16_t &val);

	template<>
	STD_EXT_EXPORT void read<uint32_t>(ByteStream* stream, uint32_t *out);

	template<>
	STD_EXT_EXPORT void write<uint32_t>(ByteStream* stream, const uint32_t &val);

	template<>
	STD_EXT_EXPORT void read<uint64_t>(ByteStream* stream, uint64_t *out);

	template<>
	STD_EXT_EXPORT void write<uint64_t>(ByteStream* stream, const uint64_t &val);

	template<>
	STD_EXT_EXPORT void read<int8_t>(ByteStream* stream, int8_t *out);

	template<>
	STD_EXT_EXPORT void write<int8_t>(ByteStream* stream, const int8_t &val);

	template<>
	STD_EXT_EXPORT void read<int16_t>(ByteStream* stream, int16_t *out);

	template<>
	STD_EXT_EXPORT void write<int16_t>(ByteStream* stream, const int16_t &val);

	template<>
	STD_EXT_EXPORT void read<int32_t>(ByteStream* stream, int32_t *out);

	template<>
	STD_EXT_EXPORT void write<int32_t>(ByteStream* stream, const int32_t &val);

	template<>
	STD_EXT_EXPORT void read<int64_t>(ByteStream* stream, int64_t *out);

	template<>
	STD_EXT_EXPORT void write<int64_t>(ByteStream* stream, const int64_t &val);

	template<>
	STD_EXT_EXPORT void read<float32_t>(ByteStream* stream, float32_t *out);

	template<>
	STD_EXT_EXPORT void write<float32_t>(ByteStream* stream, const float32_t &val);

	template<>
	STD_EXT_EXPORT void read<float64_t>(ByteStream* stream, float64_t *out);

	template<>
	STD_EXT_EXPORT void write<float64_t>(ByteStream* stream, const float64_t &val);

	template<>
	STD_EXT_EXPORT void read<std::u8string>(ByteStream* stream, std::u8string *out);

	template<>
	STD_EXT_EXPORT void write<std::u8string>(ByteStream* stream, const std::u8string &val);

	template<>
	STD_EXT_EXPORT void write<std::string_view>(ByteStream* stream, const std::string_view &val);

	//////////////////////

	template<Enumeration T>
	void read(ByteStream* stream, T* out)
	{
		// Uses the two-argument form because the single-argument read<T>(stream)
		// is declared later in this file, so it is not visible from here.
		std::underlying_type_t<T> raw_value{};
		read<std::underlying_type_t<T>>(stream, &raw_value);

		*out = static_cast<T>(raw_value);
	}

	template<Enumeration T>
	void write(ByteStream* stream, const T& val)
	{
		write<std::underlying_type_t<T>>(stream, (std::underlying_type_t<T>)val);
	}
	
	template<typename T>
	void read(ByteStream* stream, T *out, size_t count)
	{
		for (size_t i = 0; i < count; i++)
			read<T>(stream, &out[i]);
	}

	template<typename T>
	void write(ByteStream* stream, const T *vals, size_t count)
	{
		for (size_t i = 0; i < count; i++)
			write<T>(stream, vals[i]);
	}

	template<DefaultConstructible T>
	T read(ByteStream* stream)
	{
		T out;
		read(stream, &out);

		return out;
	}

	/**
	 * @brief
	 *  Reads each element of a tuple in order.
	 *
	 * @details
	 *  Elements are read with unqualified calls so that overloads for class templates,
	 *  found by argument-dependent lookup, are used as well as specializations in
	 *  this namespace.
	 */
	template<DefaultConstructible... tuple_types>
	std::tuple<tuple_types...> readTuple(ByteStream* stream)
	{
		std::tuple<tuple_types...> outTuple;

		std::apply(
			[stream](tuple_types&... elements)
			{
				(read(stream, &elements), ...);
			},
			outTuple
		);

		return outTuple;
	}

	/**
	 * @brief
	 *  Writes each element of a tuple in order.
	 */
	template<typename... tuple_types>
	void writeTuple(const std::tuple<tuple_types...>& inTuple, ByteStream* stream)
	{
		std::apply(
			[stream](const tuple_types&... elements)
			{
				(write(stream, elements), ...);
			},
			inTuple
		);
	}
}

#endif // _STD_EXT_SERIALIZE_BINARY_H_