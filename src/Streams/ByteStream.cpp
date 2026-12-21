#include <StdExt/Streams/ByteStream.h>

#include <StdExt/Exceptions.h>

#include <algorithm>
#include <assert.h>
#include <limits>
#include <stdexcept>

using namespace std;

namespace StdExt::Streams

{
	ByteStream::ByteStream()
	{
		mFlags = INVALID;
	}

	ByteStream::~ByteStream()
	{
	}

	bool ByteStream::isValid() const
	{
		return ((mFlags & INVALID) == 0);
	}

	void* ByteStream::dataPtr(size_t seekPos) const
	{
		throw not_supported("Stream does not support direct addressing of data.");
	}

	void ByteStream::skip(size_t byteLength)
	{
		// Decide by the CAN_SEEK flag rather than by catching an exception from seek(),
		// since an exception there can also mean the skip would go past the end.
		if ((mFlags & CAN_SEEK) != 0)
		{
			size_t position = getSeekPosition();

			if (byteLength > std::numeric_limits<size_t>::max() - position)
				throw out_of_range("Attempted to skip past the end of the stream.");

			seek(position + byteLength);
			return;
		}

		constexpr size_t BufferSize = 256;
		
		size_t BytesRemaining = byteLength;
		char Buffer[BufferSize];
		
		while (BytesRemaining > 0)
		{
			size_t ReadAmt = std::min(BufferSize, BytesRemaining);
			readRaw(Buffer, ReadAmt);

			BytesRemaining -= ReadAmt;
		}
	}

	void ByteStream::readRaw(void* destination, size_t byteLength)
	{
		throw not_supported("Stream does not support reading.");
	}

	void ByteStream::writeRaw(const void* data, size_t byteLength)
	{
		throw not_supported("Stream does not support writing.");
	}

	void ByteStream::seek(size_t position)
	{
		throw not_supported("Stream does not support seeking.");
	}

	size_t ByteStream::getSeekPosition() const
	{
		throw not_supported("Stream does not support seeking.");
	}

	void ByteStream::clear()
	{
		throw not_supported("Stream does not support clearing.");
	}

	uint32_t ByteStream::getFlags() const
	{
		return mFlags;
	}

	void ByteStream::setFlags(uint32_t mask)
	{
		mFlags = mask;
	}
}