#include <StdExt/Streams/SocketStream.h>
#include <StdExt/Streams/BufferedStream.h>
#include <StdExt/Streams/MemoryStream.h>
#include <StdExt/Streams/FileStream.h>
#include <StdExt/Streams/TestByteStream.h>

#include <StdExt/Buffer.h>
#include <StdExt/Memory/Alignment.h>
#include <StdExt/Serialize/XML/Element.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

#include <StdExt/String.h>
#include <StdExt/Utility.h>

#include <StdExt/Test/Test.h>

using namespace StdExt;
using namespace StdExt::Test;
using namespace StdExt::Streams;
using namespace StdExt::Serialize::Binary;

void testStreams()
{
	constexpr const char8_t* LongString = u8"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	constexpr const char8_t* MediumString = u8"CDEFGHIJKLMNOPQRSTUVWX";
	constexpr const char8_t* SmallString = u8"GHIJKLMNOPQRST";

	std::array<U8String, 3> strings;
	strings[0] = U8String(LongString);
	strings[1] = U8String(MediumString);
	strings[2] = U8String(SmallString);
	
	std::vector<U8String> string_vec;
	string_vec.reserve(50);

	for (size_t i = 0; i < 50; ++i)
	{
		string_vec.push_back(
			strings[ rand<size_t>(0, 2) ]
		);
	}

	auto checkStreamIO = [&](ByteStream& read_stream, ByteStream& write_stream)
		{
			size_t read_index = 0;
			size_t write_index = 0;

			while (read_index < string_vec.size())
			{
				if ( read_index >= write_index || 
				     ( write_index < string_vec.size() && rand<size_t>(0, 5) > 0 )
				)
				{
					write(&write_stream, string_vec[write_index++]);
				}
				else
				{
					U8String stream_out = read<U8String>(&read_stream);

					if (stream_out != string_vec[read_index++])
						throw std::runtime_error("Unexpected string from SocketString in test.");
				}
			}

			return true;
		};

	
	SocketStream ss;

	testForResult<bool>(
		"SocketStream inputs and outputs data as expected.",
		true, checkStreamIO(ss, ss)
	);

	// Runs check, treating any exception as a failed check.
	auto noThrow = [](auto&& check) -> bool
	{
		try
		{
			return check();
		}
		catch (...)
		{
			return false;
		}
	};

#pragma region BufferedStream
	{
		std::array<uint8_t, 1000> large_data;

		for (size_t i = 0; i < large_data.size(); ++i)
			large_data[i] = static_cast<uint8_t>(i * 7);

		BufferedStream bs;
		bs.writeRaw(large_data.data(), large_data.size());
		bs.seek(0);

		std::array<uint8_t, 1000> read_data{};
		bs.readRaw(read_data.data(), read_data.size());

		testForResult<bool>(
			"BufferedStream round-trips a write larger than one growth block.",
			true, read_data == large_data
		);

		testForResult<size_t>(
			"BufferedStream::bytesAvailable() is 0 at the end of the data.",
			0, bs.bytesAvailable()
		);

		testForResult<bool>(
			"BufferedStream::canRead(0) is true at the end of the data.",
			true, bs.canRead(0)
		);

		testForResult<bool>(
			"BufferedStream::canRead() is false past the end of the data.",
			false, bs.canRead(1)
		);

		bs.seek(990);

		testForResult<bool>(
			"BufferedStream::canRead() is true for a read ending exactly at the end.",
			true, bs.canRead(10)
		);

		testForResult<size_t>(
			"BufferedStream::bytesAvailable() counts every remaining byte.",
			10, bs.bytesAvailable()
		);

		testByCheck(
			"BufferedStream::seek() allows seeking to the end of the data.",
			[&]()
			{
				return noThrow([&]() { bs.seek(1000); return bs.getSeekPosition() == 1000; });
			}
		);

		testForException<std::out_of_range>(
			"BufferedStream::seek() past the end throws out_of_range.",
			[&]() { bs.seek(1001); }
		);

		testForException<std::out_of_range>(
			"BufferedStream::readRaw() past the end throws out_of_range.",
			[&]() { uint8_t byte; bs.seek(1000); bs.readRaw(&byte, 1); }
		);
	}

	{
		BufferedStream bs;

		for (uint32_t i = 0; i < 2000; ++i)
			write<uint32_t>(&bs, i);

		bs.seek(0);

		testByCheck(
			"BufferedStream handles many small writes that grow the buffer.",
			[&]()
			{
				for (uint32_t i = 0; i < 2000; ++i)
				{
					if (read<uint32_t>(&bs) != i)
						return false;
				}

				return 0 == bs.bytesAvailable();
			}
		);
	}

	{
		BufferedStream bs;

		testForResult<bool>(
			"BufferedStream::canWrite() with autoExpand reserves room for the write.",
			true, bs.canWrite(5000, true) && bs.canWrite(5000, false)
		);

		write<uint32_t>(&bs, 1);
		write<uint32_t>(&bs, 2);
		write<uint32_t>(&bs, 3);
		bs.seek(0);

		testByCheck(
			"ByteStream::skip() moves past data on a seekable stream.",
			[&]()
			{
				return noThrow([&]() { bs.skip(4); return read<uint32_t>(&bs) == 2; });
			}
		);

		testForException<std::out_of_range>(
			"ByteStream::skip() past the end of a seekable stream throws out_of_range.",
			[&]() { bs.skip(5); }
		);
	}
#pragma endregion

#pragma region SocketStream
	{
		SocketStream ss;
		write<uint32_t>(&ss, 10);
		write<uint32_t>(&ss, 20);
		write<uint32_t>(&ss, 30);

		testByCheck(
			"ByteStream::skip() reads past data on a stream that cannot seek.",
			[&]()
			{
				return noThrow([&]() { ss.skip(4); return read<uint32_t>(&ss) == 20; });
			}
		);

		testByCheck(
			"SocketStream::dataPtr() uses seekPos as an offset from the read position.",
			[&]()
			{
				uint32_t value = 0;
				std::memcpy(&value, ss.dataPtr(0), sizeof(uint32_t));

				return 30 == value;
			}
		);

		testForException<std::out_of_range>(
			"SocketStream::dataPtr() past the unread data throws out_of_range.",
			[&]() { ss.dataPtr(4); }
		);

		testByCheck(
			"SocketStream::writeRaw() accepts an empty write.",
			[&]()
			{
				return noThrow([&]() { ss.writeRaw(nullptr, 0); return ss.bytesAvailable() == 4; });
			}
		);
	}
#pragma endregion

#pragma region MemoryStream
	{
		std::array<uint8_t, 8> backing = { 1, 2, 3, 4, 5, 6, 7, 8 };
		MemoryStream ms(backing.data(), backing.size());

		testByCheck(
			"MemoryStream::readRaw() returns data without throwing.",
			[&]()
			{
				return noThrow(
					[&]()
					{
						std::array<uint8_t, 8> out{};
						ms.readRaw(out.data(), out.size());
						return out == backing;
					}
				);
			}
		);

		testForResult<size_t>(
			"MemoryStream::bytesAvailable() is 0 at the end.",
			0, ms.bytesAvailable()
		);

		testForException<std::out_of_range>(
			"MemoryStream::readRaw() past the end throws out_of_range.",
			[&]() { uint8_t byte; ms.readRaw(&byte, 1); }
		);

		testByCheck(
			"MemoryStream::seek() allows seeking to the end.",
			[&]()
			{
				return noThrow([&]() { ms.seek(8); return ms.getSeekPosition() == 8; });
			}
		);

		testForException<std::out_of_range>(
			"MemoryStream::seek() past the end throws out_of_range.",
			[&]() { ms.seek(9); }
		);

		ms.seek(0);

		testForResult<bool>(
			"MemoryStream::canWrite() is true for a writable stream.",
			true, ms.canWrite(8)
		);

		testForResult<bool>(
			"MemoryStream::canWrite() is false past the end.",
			false, ms.canWrite(9)
		);

		testByCheck(
			"MemoryStream::clear() resets a writable stream.",
			[&]()
			{
				return noThrow([&]() { ms.seek(4); ms.clear(); return ms.getSeekPosition() == 0; });
			}
		);
	}

	{
		const std::array<uint8_t, 4> const_backing = { 1, 2, 3, 4 };
		MemoryStream ms(static_cast<const void*>(const_backing.data()), const_backing.size());

		testForResult<bool>(
			"MemoryStream over const memory is read-only.",
			false, ms.canWrite(1)
		);

		testForException<invalid_operation>(
			"MemoryStream over const memory refuses writes.",
			[&]() { uint8_t byte = 9; ms.writeRaw(&byte, 1); }
		);
	}
#pragma endregion

#pragma region TestByteStream
	{
		TestByteStream tbs;
		tbs.writeRaw(nullptr, 16);

		testByCheck(
			"TestByteStream::seek() allows seeking to the end.",
			[&]()
			{
				return noThrow([&]() { tbs.seek(16); return tbs.getSeekPosition() == 16; });
			}
		);

		testForException<std::out_of_range>(
			"TestByteStream::seek() past the end throws out_of_range.",
			[&]() { tbs.seek(17); }
		);
	}
#pragma endregion

#pragma region Buffer
	{
		Buffer source(16);
		std::memcpy(source.data(), "0123456789ABCDEF", 16);

		Buffer target(4);
		target = source;

		testByCheck(
			"Buffer copy assignment copies the data.",
			[&]()
			{
				return 16 == target.size() &&
					target.data() != source.data() &&
					0 == std::memcmp(target.data(), "0123456789ABCDEF", 16);
			}
		);

		Buffer& self_ref = target;
		target = self_ref;

		testByCheck(
			"Buffer self copy assignment keeps the data.",
			[&]()
			{
				return 16 == target.size() &&
					0 == std::memcmp(target.data(), "0123456789ABCDEF", 16);
			}
		);

		Buffer moved_to(std::move(source));

		testByCheck(
			"A moved-from Buffer can be resized.",
			[&]()
			{
				return noThrow([&]() { source.resize(8); return 8 == source.size(); });
			}
		);

		Buffer empty_buffer;
		Buffer empty_copy(empty_buffer);

		testByCheck(
			"Copying an empty Buffer makes an empty Buffer.",
			[&]() { return 0 == empty_copy.size() && nullptr == empty_copy.data(); }
		);

		moved_to.resize(32, 64);

		testByCheck(
			"Buffer::resize() to a new alignment keeps the data and aligns it.",
			[&]()
			{
				return 32 == moved_to.size() &&
					0 == reinterpret_cast<uintptr_t>(moved_to.data()) % 64 &&
					0 == std::memcmp(moved_to.data(), "0123456789ABCDEF", 16);
			}
		);
	}

	{
		void* ptr = realloc_aligned(nullptr, 32, 16);

		testForResult<bool>(
			"realloc_aligned() with a null pointer allocates.",
			true, nullptr != ptr
		);

		testForResult<bool>(
			"realloc_aligned() to a size of 0 frees and returns nullptr.",
			true, nullptr == realloc_aligned(ptr, 0, 16)
		);
	}
#pragma endregion

#pragma region Binary serialization of basic types
	{
		BufferedStream bs;
		write<bool>(&bs, true);
		write<bool>(&bs, false);
		bs.seek(0);

		bool first = false;
		bool second = true;
		read<bool>(&bs, &first);
		read<bool>(&bs, &second);

		testForResult<bool>(
			"Binary read<bool>() stores the value it reads.",
			true, first && !second
		);
	}

	{
		BufferedStream bs;
		write<std::string_view>(&bs, std::string_view("view text"));
		bs.seek(0);

		std::u8string out = read<std::u8string>(&bs);

		testForResult<bool>(
			"Binary write<std::string_view>() is defined and uses the string format.",
			true, out == u8"view text"
		);
	}
#pragma endregion

#pragma region FileStream
	{
		namespace fs = std::filesystem;

		fs::path file_path = fs::temp_directory_path() /
			("stdext_stream_test_" + std::to_string(rand<uint32_t>()) + ".bin");

		String path_string(file_path.u8string().c_str());

		{
			FileStream unopened;
		}

		testByCheck(
			"FileStream can be destroyed without being opened.",
			[]() { return true; }
		);

		{
			FileStream file;

			testByCheck(
				"FileStream::open() opens a new file.",
				[&]()
				{
					return noThrow([&]() { return file.open(path_string, false) && file.isOpen(); });
				}
			);

			testByCheck(
				"FileStream reads back multi-byte values that it wrote.",
				[&]()
				{
					return noThrow(
						[&]()
						{
							write<uint32_t>(&file, 0x11223344);
							write<uint32_t>(&file, 0x55667788);
							file.seek(0);

							return read<uint32_t>(&file) == 0x11223344 &&
								read<uint32_t>(&file) == 0x55667788;
						}
					);
				}
			);

			testByCheck(
				"FileStream::seek() then write overwrites data instead of appending.",
				[&]()
				{
					return noThrow(
						[&]()
						{
							file.seek(0);
							write<uint32_t>(&file, 0xAABBCCDD);
							file.seek(0);

							return read<uint32_t>(&file) == 0xAABBCCDD &&
								read<uint32_t>(&file) == 0x55667788 &&
								file.bytesAvailable() == 0;
						}
					);
				}
			);

			testByCheck(
				"FileStream switches from reading to writing without a seek.",
				[&]()
				{
					return noThrow(
						[&]()
						{
							file.seek(0);
							read<uint32_t>(&file);
							write<uint32_t>(&file, 0x01020304);
							file.seek(4);

							return read<uint32_t>(&file) == 0x01020304;
						}
					);
				}
			);

			testByCheck(
				"FileStream::canRead() checks the remaining size of the file.",
				[&]()
				{
					return noThrow(
						[&]()
						{
							file.seek(4);
							return file.canRead(4) && !file.canRead(5) && file.bytesAvailable() == 4;
						}
					);
				}
			);

			testForException<std::out_of_range>(
				"FileStream::readRaw() past the end throws out_of_range.",
				[&]() { std::array<uint8_t, 8> out{}; file.seek(4); file.readRaw(out.data(), out.size()); }
			);

			testForResult<size_t>(
				"FileStream::readRaw() past the end leaves the position unchanged.",
				4, file.getSeekPosition()
			);

			FileStream moved_file(std::move(file));

			testByCheck(
				"Moving a FileStream keeps its flags and file.",
				[&]()
				{
					return moved_file.isValid() && moved_file.isOpen() && moved_file.canWrite(1) &&
						!file.isValid() && !file.isOpen();
				}
			);

			testByCheck(
				"FileStream::clear() truncates the file.",
				[&]()
				{
					return noThrow(
						[&]()
						{
							moved_file.clear();
							return moved_file.isOpen() && moved_file.bytesAvailable() == 0 &&
								moved_file.getSeekPosition() == 0;
						}
					);
				}
			);

			testByCheck(
				"FileStream can be written and read back after clear().",
				[&]()
				{
					return noThrow(
						[&]()
						{
							// Clear once with a pending write, and once after a read.
							write<uint32_t>(&moved_file, 0x11111111);
							moved_file.clear();

							write<uint32_t>(&moved_file, 0x22222222);
							moved_file.seek(0);
							read<uint32_t>(&moved_file);
							moved_file.clear();

							write<uint16_t>(&moved_file, 0x3333);
							moved_file.seek(0);

							return moved_file.bytesAvailable() == 2 &&
								read<uint16_t>(&moved_file) == 0x3333;
						}
					);
				}
			);
		}

		auto readFile = [&]()
		{
			std::ifstream in(file_path, std::ios::binary);
			return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
		};

		{
			Serialize::XML::Element long_element(String::literal(u8"LongElementName"));
			long_element.addChild(u8"First", 1);
			long_element.addChild(u8"Second", 2);
			long_element.save(path_string);

			Serialize::XML::Element short_element(String::literal(u8"Short"));
			short_element.save(path_string);

			String expected = short_element.toString();

			testForResult<bool>(
				"XML Element::save() replaces longer existing file contents.",
				true,
				readFile() == std::string(reinterpret_cast<const char*>(expected.data()), expected.size())
			);
		}

		std::error_code ec;
		fs::remove(file_path, ec);
	}
#pragma endregion

}