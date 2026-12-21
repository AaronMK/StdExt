#include <StdExt/Serialize/Binary/Binary.h>
#include <StdExt/Serialize/Text/Text.h>
#include <StdExt/Serialize/XML/XML.h>

#include <StdExt/Streams/BufferedStream.h>

#include <StdExt/Collections/Vector.h>

#include <StdExt/Test/Test.h>

#include <StdExt/Compare.h>
#include <StdExt/String.h>
#include <StdExt/Utility.h>

#include <compare>

using namespace StdExt;
using namespace StdExt::Test;
using namespace StdExt::Streams;

struct TestSerializable
{
	int32_t mInt32{};
	float64_t mFloat64{};
	String mString{};

	bool operator==(const TestSerializable& rhs) const
	{
		return ( mInt32 == rhs.mInt32 && 
		         approxEqual(mFloat64, rhs.mFloat64) &&
		         mString == rhs.mString
		);
	}
};

namespace StdExt::Serialize
{
	namespace Text
	{
		template<>
		void read(const StdExt::String& string, TestSerializable* out)
		{
			auto strings = string.split(u8", ");

			out->mInt32 = read<int32_t>(strings[0]);
			out->mFloat64 = read<float64_t>(strings[1]);
			out->mString = read<String>(strings[2]);
		}

		template<>
		StdExt::String write<TestSerializable>(const TestSerializable& val)
		{
			std::array<String, 3> strings;
			strings[0] = write(val.mInt32);
			strings[1] = write(val.mFloat64);
			strings[2] = write(val.mString);

			return String::join(strings, u8", ");
		}
	}
	
	namespace Binary
	{
		template<>
		void read(ByteStream* stream, TestSerializable* out)
		{
			out->mInt32 = read<int32_t>(stream);
			out->mFloat64 = read<float64_t>(stream);
			out->mString = read<String>(stream);
		}

		template<>
		void write(ByteStream* stream, const TestSerializable& out)
		{
			write(stream, out.mInt32);
			write(stream, out.mFloat64);
			write(stream, out.mString);
		}
	}

	namespace XML
	{
		template<>
		void read(const Element& element, TestSerializable* out)
		{
			out->mInt32 = element.getChild<int32_t>(u8"Int32");
			out->mFloat64 = element.getChild<float64_t>(u8"Float64");
			out->mString = element.getChild<String>(u8"String");
		}

		template<>
		void write(Element& element, const TestSerializable& val)
		{
			element.addChild(u8"Int32", val.mInt32);
			element.addChild(u8"Float64", val.mFloat64);
			element.addChild(u8"String", val.mString);
		}
	}
}

// The types and specializations below mirror the example in the
// "Adding Support for New Datatypes" documentation of Binary.h.
struct xyCoord
{
	int16_t x;
	int16_t y;
};

struct WindowPos
{
	xyCoord topLeft;
	int16_t width;
	int16_t height;
};

namespace StdExt::Serialize::Binary
{
	template<>
	inline void read<xyCoord>(ByteStream* stream, xyCoord* out)
	{
		read<int16_t>(stream, &out->x);
		read<int16_t>(stream, &out->y);
	}

	template<>
	inline void write<xyCoord>(ByteStream* stream, const xyCoord& val)
	{
		write<int16_t>(stream, val.x);
		write<int16_t>(stream, val.y);
	}

	template<>
	inline void read<WindowPos>(ByteStream* stream, WindowPos* out)
	{
		read<xyCoord>(stream, &out->topLeft);
		read<int16_t>(stream, &out->width);
		read<int16_t>(stream, &out->height);
	}

	template<>
	inline void write<WindowPos>(ByteStream* stream, const WindowPos& val)
	{
		write<xyCoord>(stream, val.topLeft);
		write<int16_t>(stream, val.width);
		write<int16_t>(stream, val.height);
	}
}

template<Arithmetic T>
void testArithmeticBinary()
{
	BufferedStream bs;
	T num = rand<T>();

	Serialize::Binary::write(&bs, num);
	bs.seek(0);

	T deserialized_num = Serialize::Binary::read<T>(&bs);

	std::string msg_str("Core Binary Serialize Test: ");
	msg_str += std::string(typeid(T).name());

	testForResult<T>(msg_str, num, deserialized_num);
}

template<Arithmetic T>
void testArithmeticString()
{
	T num = rand<T>();

	auto num_serialized = Serialize::Text::write(num);
	T deserialized_num = Serialize::Text::read<T>(num_serialized);

	std::string msg_str("Core String Serialize Test: ");
	msg_str += std::string(typeid(T).name());

	testForResult<T>(msg_str, num, deserialized_num);
}

template<Arithmetic T>
void testArithmeticXml()
{
	T num = rand<T>();

	Serialize::XML::Element element( String::literal(u8"TestElement") );
	Serialize::XML::write(element, num);

	std::string msg_str("Core XML Serialize Test: ");
	msg_str += std::string(typeid(T).name());

	testForResult<T>( msg_str, num, Serialize::XML::read<T>(element) );
}

void testSerialize()
{
	testArithmeticString<int16_t>();
	testArithmeticString<int32_t>();
	testArithmeticString<int64_t>();
	testArithmeticString<uint16_t>();
	testArithmeticString<uint32_t>();
	testArithmeticString<uint64_t>();
	testArithmeticString<float32_t>();
	testArithmeticString<float64_t>();

	testArithmeticBinary<int16_t>();
	testArithmeticBinary<int32_t>();
	testArithmeticBinary<int64_t>();
	testArithmeticBinary<uint16_t>();
	testArithmeticBinary<uint32_t>();
	testArithmeticBinary<uint64_t>();
	testArithmeticBinary<float32_t>();
	testArithmeticBinary<float64_t>();

	testArithmeticXml<int16_t>();
	testArithmeticXml<int32_t>();
	testArithmeticXml<int64_t>();
	testArithmeticXml<uint16_t>();
	testArithmeticXml<uint32_t>();
	testArithmeticXml<uint64_t>();
	testArithmeticXml<float32_t>();
	testArithmeticXml<float64_t>();

	{
		TestSerializable ts;
		ts.mFloat64 = StdExt::rand<float64_t>();
		ts.mInt32 = StdExt::rand<int32_t>();
		ts.mString = String::literal(u8"Test String");

		auto ts_serialized = Serialize::Text::write(ts);
		auto ts_deserialized = Serialize::Text::read<TestSerializable>(ts_serialized);

		testForResult<TestSerializable>(
			"String Serialization of Class Test",
			ts, ts_deserialized
		);
	}

	{
		BufferedStream bs;
		
		TestSerializable ts;
		ts.mFloat64 = StdExt::rand<float64_t>();
		ts.mInt32 = StdExt::rand<int32_t>();
		ts.mString = String::literal(u8"Test String");

		Serialize::Binary::write(&bs, ts);
		bs.seek(0);

		TestSerializable ts_deserialized;
		Serialize::Binary::read<TestSerializable>(&bs, &ts_deserialized);

		testForResult(
			"Binary Serialization of Class Test",
			ts, ts_deserialized
		);
	}

	{
		using vector_t = Collections::Vector<int32_t, 2, true, 4>;

		vector_t original;
		original.emplace_back(11);
		original.emplace_back(-22);
		original.emplace_back(33);

		BufferedStream bs;
		Serialize::Binary::write(&bs, original);
		bs.seek(0);

		vector_t deserialized;
		Serialize::Binary::read(&bs, &deserialized);

		testByCheck(
			"Binary Serialization of Collections::Vector",
			[&]()
			{
				return
					deserialized.size() == 3 &&
					deserialized[0] == 11 &&
					deserialized[1] == -22 &&
					deserialized[2] == 33;
			}
		);

		bs.seek(0);
		vector_t returned = Serialize::Binary::read<vector_t>(&bs);

		testByCheck(
			"Binary Serialization of Collections::Vector through the generic read<T>(stream).",
			[&]()
			{
				return
					returned.size() == 3 &&
					returned[0] == 11 &&
					returned[1] == -22 &&
					returned[2] == 33;
			}
		);
	}

	{
		using inner_t  = Collections::Vector<int32_t>;
		using nested_t = Collections::Vector<inner_t>;

		nested_t original;
		original.emplace_back();
		original[0].emplace_back(1);
		original.emplace_back();
		original[1].emplace_back(2);
		original[1].emplace_back(3);

		BufferedStream bs;
		Serialize::Binary::write(&bs, original);
		bs.seek(0);

		nested_t deserialized;
		Serialize::Binary::read(&bs, &deserialized);

		testByCheck(
			"Binary Serialization of nested Collections::Vector",
			[&]()
			{
				return
					deserialized.size() == 2 &&
					deserialized[0].size() == 1 &&
					deserialized[0][0] == 1 &&
					deserialized[1].size() == 2 &&
					deserialized[1][0] == 2 &&
					deserialized[1][1] == 3;
			}
		);
	}

	{
		enum class TestEnum : uint16_t
		{
			First  = 3,
			Second = 500
		};

		BufferedStream bs;
		Serialize::Binary::write(&bs, TestEnum::Second);
		bs.seek(0);

		TestEnum deserialized = TestEnum::First;
		Serialize::Binary::read(&bs, &deserialized);

		testForResult<TestEnum>(
			"Binary Serialization of an enumeration",
			TestEnum::Second, deserialized
		);
	}

	{
		WindowPos original{ { -3, 4 }, 640, 480 };

		BufferedStream bs;
		Serialize::Binary::write(&bs, original);
		bs.seek(0);

		auto deserialized = Serialize::Binary::read<WindowPos>(&bs);

		testByCheck(
			"Binary Serialization following the documented example for new datatypes.",
			[&]()
			{
				return
					deserialized.topLeft.x == -3 &&
					deserialized.topLeft.y == 4 &&
					deserialized.width == 640 &&
					deserialized.height == 480;
			}
		);
	}

	{
		enum class TupleEnum : uint8_t
		{
			Alpha = 1,
			Beta  = 7
		};

		using vector_t = Collections::Vector<int32_t>;
		using tuple_t  = std::tuple<int32_t, TupleEnum, vector_t, uint16_t>;

		vector_t vec;
		vec.emplace_back(4);
		vec.emplace_back(5);

		tuple_t original(-12, TupleEnum::Beta, vec, uint16_t(900));

		BufferedStream bs;
		Serialize::Binary::writeTuple(original, &bs);
		size_t written_size = bs.getSeekPosition();
		bs.seek(0);

		auto deserialized = Serialize::Binary::readTuple<int32_t, TupleEnum, vector_t, uint16_t>(&bs);

		testByCheck(
			"Binary Serialization of a tuple writes and reads every element.",
			[&]()
			{
				const vector_t& out_vec = std::get<2>(deserialized);

				return
					std::get<0>(deserialized) == -12 &&
					std::get<1>(deserialized) == TupleEnum::Beta &&
					out_vec.size() == 2 &&
					out_vec[0] == 4 &&
					out_vec[1] == 5 &&
					std::get<3>(deserialized) == 900;
			}
		);

		testForResult<size_t>(
			"Binary Serialization of a tuple consumes exactly the written data.",
			bs.getSeekPosition(), written_size
		);
	}

	{
		Serialize::XML::Element element(String::literal(u8"TestElement"));

		TestSerializable ts;
		ts.mFloat64 = StdExt::rand<float64_t>();
		ts.mInt32 = StdExt::rand<int32_t>();
		ts.mString = String::literal(u8"Test String");

		Serialize::XML::write(element, ts);

		TestSerializable ts_deserialized;
		Serialize::XML::read<TestSerializable>(element, &ts_deserialized);

		testForResult(
			"XML Serialization of Class Test",
			ts, ts_deserialized
		);
	}
}