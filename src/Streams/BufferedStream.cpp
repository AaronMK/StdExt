#include <StdExt/Streams/BufferedStream.h>

#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

using namespace std;

namespace StdExt::Streams
{
	static constexpr size_t BLOCK_SIZE = 256;

	BufferedStream::BufferedStream()
	{
		setFlags(CAN_SEEK | MEMORY_BACKED);

		mBytesWritten = 0;
		mSeekPosition = 0;
	}
	
	BufferedStream::~BufferedStream()
	{
	}

	void* BufferedStream::dataPtr(size_t seekPos) const
	{
		if (seekPos >= mBytesWritten)
			throw out_of_range("Attempted to seek out of the range of the stream.");

		return ((char*)mBuffer.data() + seekPos);
	}

	void BufferedStream::readRaw(void* destination, size_t byteLength)
	{
		if (byteLength > bytesAvailable())
			throw out_of_range("Attempted to read beyond the range of the stream.");

		if (0 < byteLength)
		{
			memcpy(destination, dataPtr(mSeekPosition), byteLength);
			mSeekPosition += byteLength;
		}
	}

	void BufferedStream::writeRaw(const void* data, size_t byteLength)
	{
		if (0 == byteLength)
			return;

		memcpy(expandForWrite(byteLength), data, byteLength);
	}

	void BufferedStream::seek(size_t position)
	{
		// Seeking to the end of the written data is allowed, since that is where
		// the next write appends.
		if (position > mBytesWritten)
			throw out_of_range("Attempted to seek out of the range of the stream.");

		mSeekPosition = position;
	}

	size_t BufferedStream::getSeekPosition() const
	{
		return mSeekPosition;
	}

	size_t BufferedStream::bytesAvailable() const
	{
		return mBytesWritten - mSeekPosition;
	}

	bool BufferedStream::canRead(size_t numBytes)
	{
		return (numBytes <= bytesAvailable());
	}

	bool BufferedStream::canWrite(size_t numBytes, bool autoExpand)
	{
		if (numBytes <= mBuffer.size() - mSeekPosition)
			return true;

		if (!autoExpand)
			return false;

		try
		{
			reserve(numBytes);
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	void BufferedStream::clear()
	{
		mBuffer.resize(0);
		mSeekPosition = 0;
		mBytesWritten = 0;
	}

	void* BufferedStream::expandForWrite(size_t byteLength)
	{
		reserve(byteLength);
		
		void* ret = (char*)mBuffer.data() + mSeekPosition;
		mSeekPosition += byteLength;

		if (mBytesWritten < mSeekPosition)
			mBytesWritten = mSeekPosition;

		return ret;
	}

	void BufferedStream::reserve(size_t byteLength)
	{
		if (byteLength > numeric_limits<size_t>::max() - mSeekPosition)
			throw length_error("BufferedStream size would exceed the maximum of size_t.");

		size_t required = mSeekPosition + byteLength;

		if (required <= mBuffer.size())
			return;

		// Grow geometrically so a series of small writes takes amortized
		// constant time, rounding up to a whole number of blocks.
		size_t next_size = std::max(required, mBuffer.size() * 2);
		size_t remainder = next_size % BLOCK_SIZE;

		if (0 != remainder && next_size <= numeric_limits<size_t>::max() - (BLOCK_SIZE - remainder))
			next_size += BLOCK_SIZE - remainder;

		mBuffer.resize(next_size);
	}
}
