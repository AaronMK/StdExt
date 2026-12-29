#include <StdExt/Streams/FileStream.h>
#include <StdExt/Number.h>

#include <stdexcept>
#include <filesystem>
#include <utility>

#ifndef _CRT_SECURE_NO_WARNINGS
#	define _CRT_SECURE_NO_WARNINGS
#endif

#include <climits>
#include <cstdio>
#include <cstring>
#include <stdexcept>

#if defined(STD_EXT_WIN32)
#	include <io.h>
#endif

using namespace std;

#if defined(STD_EXT_WIN32)
#	define char_prefix(str) L##str
	using name_char_t = wchar_t;

	static void fopen(FILE** file, const wchar_t* filename, const wchar_t* mode)
	{
		if (0 != _wfopen_s(file, filename, mode) )
			throw std::runtime_error("Failed to open file.");
	}

	// The Windows runtime does not support a null path in freopen(), so the
	// file is truncated in place.
	static void truncate(FILE* file)
	{
		// Seeking flushes pending writes and discards any buffered input.
		if (0 != fseek(file, 0, SEEK_SET) || 0 != _chsize_s(_fileno(file), 0) )
			throw std::runtime_error("Failed to truncate file.");

		clearerr(file);
	}
#elif defined(STD_EXT_APPLE)
#	define char_prefix(str) str
	using name_char_t = char;

	static void fopen(FILE** file, const char* filename, const char* mode)
	{
		FILE* result = fopen(filename, mode);

		if ( nullptr == result )
			throw std::runtime_error("Failed to open file.");

		*file = result;
	}

	static void freopen(FILE** stream, const char* mode, FILE* oldStream)
	{
		FILE* result = freopen(static_cast<const char*>(nullptr), mode, oldStream);

		if ( nullptr == result )
			throw std::runtime_error("Failed to reopen file.");

		*stream = result;
	}
#else
#	define char_prefix(str) str
	using name_char_t = char;

	static void fopen(FILE** file, const char* filename, const char* mode)
	{
		FILE* result = fopen64(filename, mode);

		if ( nullptr == result )
			throw std::runtime_error("Failed to open file.");

		*file = result;
	}

	static void freopen(FILE** stream, const char* mode, FILE* oldStream)
	{
		FILE* result = freopen64(nullptr, mode, oldStream);

		if ( nullptr == result )
			throw std::runtime_error("Failed to reopen file.");

		*stream = result;
	}
#endif

namespace StdExt::Streams
{
	FileStream::FileStream()
		: mFile(nullptr)
	{
	}

	FileStream::FileStream(const String& path, bool readonly)
		: mFile(nullptr)
	{
		open(path, readonly);
	}

	FileStream::FileStream(FileStream &&other)
		: ByteStream(other),
		  mFile(std::exchange(other.mFile, nullptr)),
		  mLastOp(std::exchange(other.mLastOp, LastOp::None))
	{
		other.setFlags(INVALID);
	}

	FileStream::~FileStream()
	{
		close();
	}

	void FileStream::readRaw(void* destination, size_t byteLength)
	{
		if (0 == byteLength)
			return;

		if ((getFlags() & WRITE_ONLY) != 0)
			throw invalid_operation("Attempting to read a write-only stream.");

		if (nullptr == mFile)
			throw invalid_operation("Attempting to read on an unopened file.");

		prepareFor(LastOp::Read);
		size_t bytesRead = fread(destination, 1, byteLength, mFile);

		if (bytesRead != byteLength)
		{
			bool at_end = (0 != feof(mFile));

			// Return to where the read started, as documented for failed reads.
			clearerr(mFile);
			fseek(mFile, -Number::convert<long>(bytesRead), SEEK_CUR);
			mLastOp = LastOp::None;

			if (at_end)
				throw out_of_range("Attempted to read past the end of the file.");
			else
				throw std::runtime_error("Unknown file error.");
		}
	}

	void FileStream::writeRaw(const void* data, size_t byteLength)
	{
		if (nullptr == mFile)
			throw invalid_operation("Attempting to write on an unopened file.");

		if ((getFlags() & READ_ONLY) != 0)
			throw invalid_operation("Attempting to write on a read only stream.");

		if (0 == byteLength)
			return;

		prepareFor(LastOp::Write);

		if (fwrite(data, 1, byteLength, mFile) != byteLength)
			throw std::runtime_error("Failed to write to the file.");
	}

	void FileStream::seek(size_t position)
	{
		if (nullptr == mFile)
			throw invalid_operation("Attempting to seek on an unopened file.");

		long l_position = Number::convert<long>(position);

		if (0 != fseek(mFile, l_position, SEEK_SET))
			throw out_of_range("Attempted to seek outside the bounds of the file.");

		mLastOp = LastOp::None;
	}

	size_t FileStream::getSeekPosition() const
	{
		if (nullptr == mFile)
			return 0;

		long position = ftell(mFile);

		if (position < 0)
			throw std::runtime_error("Failed to get the position in the file.");

		return static_cast<size_t>(position);
	}

	size_t FileStream::bytesAvailable() const
	{
		if (nullptr == mFile)
			return 0;

		long currentSeek = ftell(mFile);

		if (currentSeek < 0 || 0 != fseek(mFile, 0, SEEK_END))
			throw std::runtime_error("Failed to get the size of the file.");

		long endSeek = ftell(mFile);
		fseek(mFile, currentSeek, SEEK_SET);

		if (endSeek < currentSeek)
			return 0;

		return static_cast<size_t>(endSeek - currentSeek);
	}

	bool FileStream::canRead(size_t numBytes)
	{
		if (nullptr == mFile || 0 != (getFlags() & WRITE_ONLY))
			return false;

		return (numBytes <= bytesAvailable());
	}

	bool FileStream::canWrite(size_t numBytes, bool autoExpand)
	{
		return ( nullptr != mFile && 0 == ( getFlags() & READ_ONLY) );
	}


	void FileStream::clear()
	{
		if (0 != (getFlags() & READ_ONLY))
			throw invalid_operation("Attempting to clear a read-only file stream.");

		if ( nullptr != mFile )
		{
			mLastOp = LastOp::None;

		#if defined(STD_EXT_WIN32)
			truncate(mFile);
		#else
			// freopen() closes the original file even when it fails, so the handle
			// is released before the call to avoid keeping a closed FILE*.
			FILE* oldFile = std::exchange(mFile, nullptr);

			try
			{
				freopen(&mFile, char_prefix("wb+"), oldFile);
			}
			catch (...)
			{
				setFlags(INVALID);
				throw;
			}
		#endif
		}
	}

	bool FileStream::open(const String& path, bool readonly)
	{
		#ifdef _WIN32
		std::wstring ntPath = convertString<wchar_t>(path).toStdString();
		#else
		filesystem::path f_path(path.view());
		auto ntPath = f_path.native();
		#endif

		if (nullptr != mFile)
			return false;

		if (readonly)
		{
			fopen(&mFile, ntPath.c_str(), char_prefix("rb"));
		}
		else
		{
			// "wb+" rather than "ab+" for new files, since append mode would
			// send every write to the end regardless of seek().
			if ( exists(path) )
				fopen(&mFile, ntPath.c_str(), char_prefix("rb+"));
			else
				fopen(&mFile, ntPath.c_str(), char_prefix("wb+"));
		}

		// Flags are set only after a successful open, since fopen() throws on failure.
		mLastOp = LastOp::None;
		setFlags(readonly ? (READ_ONLY | CAN_SEEK) : CAN_SEEK);

		return true;
	}

	void FileStream::close()
	{
		if (nullptr != mFile)
			fclose(mFile);

		mFile = nullptr;
		mLastOp = LastOp::None;
		setFlags(INVALID);
	}

	void FileStream::prepareFor(LastOp op)
	{
		// The C standard requires a positioning call between output followed by
		// input, or input followed by output, on a stream opened for update.
		if (LastOp::None != mLastOp && op != mLastOp)
			fseek(mFile, 0, SEEK_CUR);

		mLastOp = op;
	}

	bool FileStream::isOpen()
	{
		return (nullptr != mFile);
	}

	FILE* FileStream::rawHandle()
	{
		return mFile;
	}

	FileStream& FileStream::operator=(FileStream &&other)
	{
		if (this != &other)
		{
			close();

			ByteStream::operator=(other);
			mFile = std::exchange(other.mFile, nullptr);
			mLastOp = std::exchange(other.mLastOp, LastOp::None);

			other.setFlags(INVALID);
		}

		return *this;
	}

	bool FileStream::exists(const String& path)
	{
		namespace fs = std::filesystem;
		return std::filesystem::exists( std::filesystem::path(path.view()) );
	}
}