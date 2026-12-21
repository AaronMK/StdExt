#include <StdExt/Buffer.h>
#include <StdExt/Number.h>
#include <StdExt/Utility.h>
#include <StdExt/Memory/Alignment.h>

#include <StdExt/Serialize/Binary/Binary.h>
#include <StdExt/Streams/ByteStream.h>

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <cstring>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace StdExt
{
	/**
	 * Allocates size bytes, throwing std::bad_alloc instead of returning
	 * nullptr when a non-empty allocation fails.
	 */
	static void* checked_alloc(size_t size, size_t alignment)
	{
		if (0 == size)
			return nullptr;

		void* result = alloc_aligned(size, alignment);

		if (nullptr == result)
			throw std::bad_alloc();

		return result;
	}

	Buffer::Buffer()
	{
		mSize = 0;
		mBuffer = nullptr;
		mAlignment = 1;
	}

	Buffer::Buffer(Buffer&& other) noexcept
	{
		mSize = std::exchange(other.mSize, 0);
		mBuffer = std::exchange(other.mBuffer, nullptr);
		mAlignment = std::exchange(other.mAlignment, 1);
	}

	Buffer::Buffer(const Buffer& other)
	{
		mBuffer = checked_alloc(other.mSize, other.mAlignment);

		if (other.mSize > 0)
			memcpy(mBuffer, other.mBuffer, other.mSize);

		mSize = other.mSize;
		mAlignment = other.mAlignment;
	}

	Buffer::Buffer(size_t size, size_t alignment)
		: Buffer()
	{
		resize(size, alignment);
	}


	Buffer::~Buffer()
	{
		if (nullptr != mBuffer)
			free_aligned(mBuffer);
	}

	size_t Buffer::size() const
	{
		return mSize;
	}

	void Buffer::resize(size_t size, size_t alignment)
	{
		if (0 == alignment)
			alignment = mAlignment;

		if (false == std::has_single_bit(alignment))
			throw std::invalid_argument("'alignment' must be a power of 2.");

		if (0 == size)
		{
			if (nullptr != mBuffer)
				free_aligned(mBuffer);

			mBuffer = nullptr;
			mSize = 0;
			mAlignment = alignment;

			return;
		}

		if (nullptr != mBuffer && alignment == mAlignment)
		{
			void* result = realloc_aligned(mBuffer, size, alignment);

			if (nullptr == result)
				throw std::bad_alloc();

			mBuffer = result;
		}
		else
		{
			// A new allocation is needed when there is no existing memory, or when
			// the alignment changes, which realloc_aligned() does not support.
			void* result = checked_alloc(size, alignment);

			if (nullptr != mBuffer)
			{
				memcpy(result, mBuffer, std::min(size, mSize));
				free_aligned(mBuffer);
			}

			mBuffer = result;
		}

		mAlignment = alignment;
		mSize = size;
	}

	const void * Buffer::data() const
	{
		return mBuffer;
	}

	void * Buffer::data()
	{
		return mBuffer;
	}

	Buffer& Buffer::operator=(Buffer&& other) noexcept
	{
		if (this != &other)
		{
			if (nullptr != mBuffer)
				free_aligned(mBuffer);

			mSize = std::exchange(other.mSize, 0);
			mBuffer = std::exchange(other.mBuffer, nullptr);
			mAlignment = std::exchange(other.mAlignment, 1);
		}

		return *this;
	}

	Buffer& Buffer::operator=(const Buffer& other)
	{
		if (this != &other)
		{
			// Copying into a temporary first leaves this buffer unchanged if
			// the allocation throws.
			*this = Buffer(other);
		}

		return *this;
	}
}

namespace StdExt::Serialize::Binary
{
	template<>
	void read<StdExt::Buffer>(ByteStream* stream, StdExt::Buffer* out)
	{
		uint32_t length = read<uint32_t>(stream);

		StdExt::Buffer bufferOut(length);
		stream->readRaw(bufferOut.data(), length);

		(*out) = std::move(bufferOut);
	}

	template<>
	void write<StdExt::Buffer>(ByteStream* stream, const StdExt::Buffer& val)
	{
		uint32_t size = Number::convert<uint32_t>(val.size());

		write<uint32_t>(stream, size);
		stream->writeRaw(val.data(), size);
	}
}