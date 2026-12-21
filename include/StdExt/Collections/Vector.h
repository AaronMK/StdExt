#ifndef _STD_EXT_COLLECTIONS_VECTOR_H_
#define _STD_EXT_COLLECTIONS_VECTOR_H_	

#include "Collections.h"

#include "../Utility.h"
#include "../Number.h"
#include "../Type.h"

#include "../Serialize/Binary/Binary.h"
#include "../Memory/Alignment.h"
#include "../Memory/Utility.h"

#include <exception>
#include <type_traits>
#include <variant>

namespace StdExt::Collections
{
	/**
	 * @brief
	 *  A vector class that allows for finer control of internal functionality
	 *  than std::vector.
	 * 
	 *  This %Vector class provides std::vector like functionality, but
	 *  offers a finer level of control to the user.  The biggest advantage
	 *  is that a user specified number of items can be stored locally within
	 *  the container, instead of within a separate heap allocation.  It also
	 *  allows the user to specify granularity of block allocations for resize
	 *  operations.
	 *
	 * @tparam T
	 *  The type of elements.
	 *
	 * @tparam local_size
	 *  The number of elements for which space is reserved for local storage.
	 *  This should balance the interests of actual object size and avoiding
	 *  heap allocations.
	 * 
	 * @tparam auto_shrink
	 *  If true, the allocation of the vector will shrink to the number of blocks
	 *  needed as the number of elements shrinks.  If false, the allocation will
	 *  grow to accommodate more elements as needed or reserved, but will not shrink.
	 *
	 * @tparam block_size
	 *  When heap allocations are necessary, the size of the space allocated
	 *  will be multiples of this parameter.  Higher values will result in more
	 *  slack space but fewer reallocations as the the number of elements grows.
	 */
	template<typename T, size_t local_size = 4, bool auto_shrink = true, size_t block_size = 16>
	class Vector
	{
		static_assert(block_size > 0, "block_size must be greater than 0.");

		template<typename other_t, size_t other_local, bool other_auto_shrink, size_t other_block>
		friend class Vector;

	protected:
		using buffer_t = std::conditional_t <
			local_size == 0,
			std::monostate,
			AlignedStorage<T, local_size>
		>;

		/**
		 * @brief
		 *  The number of valid elements in the container.
		 */
		size_t mSize;

		/**
		 * @brief
		 *  Information about span of data currently being used to store elements of the vector, 
		 *  including that reserved for additional elements.  When the vector has _local_size or
		 *  fewer elements (and no reserve() for more has been requested, this will point to
		 *  mLocalData.  Otherwise, this will reference the heap allocated storage.
		 */
		std::span<T> mAllocatedSpan;
		
		/**
		 * @brief
		 *  Small count storage used locally when there are local_size items or fewer.
		 */
		buffer_t mLocalData;

		std::span<T> activeSpan() const
		{
			return mAllocatedSpan.subspan(0, mSize);
		}

		std::span<T> localSpan() const
		{
			if constexpr (local_size > 0)
			{
				return std::span<T>(const_cast<T*>(mLocalData[0]), local_size);
			}
			else
			{
				return std::span<T>();
			}
		}

		/**
		 * @brief
		 *  Returns true if the elements are stored locally within the vector.  If this is the case, a
		 *  move operation cannot simply use the mAllocatedSpan element member to take ownership of
		 *  the elements, and must perform move operations on each element instead.
		 */
		bool elementsLocal() const
		{
			return (localSpan().data() == mAllocatedSpan.data());
		}

		/**
		 * @brief
		 *  Reallocates the memory store of the elements so that it can
		 *  hold size elements.
		 *
		 *  Existing elements are moved to the new location if a new
		 *  allocation actually takes place.  When this function
		 *  returns, mAllocatedSpan will point to that new location.
		 */
		void reallocate(size_t pSize, bool shrink, bool exact)
		{
			if (pSize <= mAllocatedSpan.size() && false == shrink)
				return;

			if (pSize < mSize)
				throw invalid_operation("Reallocation size requested is too small for contained elements.");

			size_t next_size;
			if (pSize <= local_size)
				next_size = local_size;
			else
				next_size = exact ? pSize : nextMultipleOf<size_t>(pSize, block_size);

			if (mAllocatedSpan.size() != next_size)
			{
				std::span<T> destination;
				if (next_size <= local_size)
				{
					destination = localSpan();
				}
				else
				{
					destination = std::span<T>(
						allocate_n<T>(next_size),
						next_size
					);
				}

				move_n<T>(activeSpan(), destination);

				if ( !elementsLocal() )
					free_n(mAllocatedSpan.data());

				mAllocatedSpan = destination;
			}
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		void copyFrom(const Vector<T, other_local, other_auto_shrink, other_block>& other)
		{
			std::ranges::destroy(activeSpan());
			mSize = 0;

			reallocate(other.mSize, true, false);
			std::uninitialized_copy_n(other.mAllocatedSpan.data(), other.mSize, mAllocatedSpan.data());
			mSize = other.mSize;
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		void moveFrom(Vector<T, other_local, other_auto_shrink, other_block>&& other)
		{
			std::ranges::destroy(activeSpan());
			mSize = 0;

			if (other.mSize > local_size && false == other.elementsLocal())
			{
				if (false == elementsLocal())
					free_n(mAllocatedSpan.data());

				mAllocatedSpan = other.mAllocatedSpan;
				mSize = other.mSize;

				other.mAllocatedSpan = other.localSpan();
				other.mSize = 0;

			}
			else
			{
				reallocate(other.mSize, true, false);
				move_n(other.activeSpan(), mAllocatedSpan);
				mSize = other.mSize;
				other.mSize = 0;

				if (false == other.elementsLocal())
					free_n<T>(other.mAllocatedSpan.data());

				other.mAllocatedSpan = other.localSpan();
			}
		}

	public:
		constexpr Vector()
			: mSize(0)
		{
		}

		template<typename ...Args>
		Vector(size_t init_size, Args ...arguments)
			: Vector()
		{
			resize(init_size, std::forward<Args>(arguments)...);
		}

		// Templates are never used as copy or move operations, so the overloads for the
		// same type are needed to prevent the compiler from generating shallow copies.

		Vector(Vector&& other)
			: Vector()
		{
			moveFrom(std::move(other));
		}

		Vector(const Vector& other)
			requires CopyConstructible<T>
			: Vector()
		{
			copyFrom(other);
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		Vector(Vector<T, other_local, other_auto_shrink, other_block>&& other)
			: Vector()
		{
			moveFrom(std::move(other));
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		Vector(const Vector<T, other_local, other_auto_shrink, other_block>& other)
			requires CopyConstructible<T>
			: Vector()
		{
			copyFrom(other);
		}

		virtual ~Vector()
		{
			std::ranges::destroy(activeSpan());

			if ( !elementsLocal() )
				free_n(mAllocatedSpan.data());
		}

		Vector& operator=(Vector&& other)
		{
			if ( this != &other )
				moveFrom(std::move(other));

			return *this;
		}

		Vector& operator=(const Vector& other)
			requires CopyConstructible<T>
		{
			if ( this != &other )
				copyFrom(other);

			return *this;
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		Vector& operator=(Vector<T, other_local, other_auto_shrink, other_block>&& other)
		{
			moveFrom(std::move(other));

			return *this;
		}

		template<size_t other_local, bool other_auto_shrink, size_t other_block>
		Vector& operator=(const Vector<T, other_local, other_auto_shrink, other_block>& other)
			requires CopyConstructible<T>
		{
			copyFrom(other);

			return *this;
		}

		/**
		 * @brief
		 *  Resizes the vector to size.  If smaller than the current size, elements
		 *  will be truncated and destroyed.  If greater than the current size, additional
		 *  elements will be created using arguments as construction parameters.
		 */
		template<typename ...Args>
		void resize(size_t size, Args ...arguments)
		{
			if (size < mSize)
			{
				std::ranges::destroy(activeSpan().subspan(size));

				mSize = size;
				reallocate(mSize, auto_shrink, true);
			}
			else if (size > mSize)
			{
				reallocate(size, auto_shrink, true);

				for(size_t index = mSize; index < size; ++index)
					new (&mAllocatedSpan[index]) T(std::forward<Args>(arguments)...);

				mSize = size;
			}
		}

		/**
		 * @brief
		 *  The number of elements stored in the vector.
		 */
		size_t size() const
		{
			return mSize;
		}

		T& operator[](size_t index)
		{
			if (index >= mSize)
				throw std::range_error("Index out of range.");

			return mAllocatedSpan[index];
		}

		const T& operator[](size_t index) const
		{
			if (index >= mSize)
				throw std::range_error("Index out of range.");

			return mAllocatedSpan[index];
		}

		template<typename ...Args>
		void emplace_back(Args ...arguments)
		{
			reallocate(mSize + 1, false, false);
			new (&mAllocatedSpan[mSize++]) T(std::forward<Args>(arguments)...);
		}

		/**
		 * @brief
		 *  Returns true and sets result to the index of value if it is found.
		 *  Returns false and keeps result unchanged if not.
		 *
		 *  This version of find can be used to avoid the throwing of an exception
		 *  when an item is not found, and fits as something that can better be used
		 *  as a test for conditional block execution.
		 */
		bool tryFind(const T& value, size_t& result, size_t start_index = 0) noexcept
		{
			for (size_t i = start_index; i < mSize; ++i)
			{
				if (mAllocatedSpan[i] == value)
				{
					result = i;
					return true;
				}
			}

			return false;
		}

		size_t find(const T& value, size_t start_index = 0)
		{
			size_t result = 0;
			if ( tryFind(value, result, start_index) )
				return result;
			else
				throw std::range_error("Item with the specified value not found.");
		}

		void erase_at(size_t index, size_t count = 1)
		{
			if ((index + count) > mSize)
				throw std::range_error("Erase parameters exceed the bounds of the vector.");

			size_t remain_count = mSize - index - count;
			remove_n<T>(mAllocatedSpan, index, count, remain_count);
			mSize -= count;

			reallocate(mSize, true, false);
		}

		template<typename ...Args>
		void insert_at(size_t index, size_t count, Args ...arguments)
		{
			if (index >= mSize)
				throw std::range_error("insert index exceeds bounds of the vector.");

			size_t move_count = mSize - index;

			reallocate(mSize + count, false, false);

			insert_n(mAllocatedSpan, index, count, move_count);

			for (size_t i = 0; i < count; ++i)
				new (&mAllocatedSpan[index + i]) T(std::forward<Args>(arguments)...);

			mSize += count;
		}

		/**
		 * @brief
		 *  Pre-allocates space for the specified number of elements
		 *  in the vector.
		 */
		void reserve(size_t count)
		{
			if (count > mAllocatedSpan.size())
				reallocate(count, false, true);
		}

		T* data()
		{
			return mAllocatedSpan.data();
		}

		const T* data() const
		{
			return mAllocatedSpan.data();
		}
	};
}

/*
 * Binary serialization of Vector.  These overloads are in the Collections namespace
 * so that argument-dependent lookup finds them from generic helpers in
 * Serialize::Binary, such as read<T>(stream), which are declared before this header.
 * See "Class Templates" in Serialize/Binary/Binary.h.
 */
namespace StdExt::Collections
{
	template<DefaultConstructible T, size_t local_size, bool auto_shrink, size_t block_size>
	void read(
		Serialize::Binary::ByteStream* stream,
		Vector<T, local_size, auto_shrink, block_size>* out
	)
	{
		using Serialize::Binary::read;

		uint32_t size = 0;
		read<uint32_t>(stream, &size);
		out->resize(size);

		for(size_t i = 0; i < out->size(); ++i)
			read(stream, &(*out)[i]);
	}

	template<DefaultConstructible T, size_t local_size, bool auto_shrink, size_t block_size>
	void write(
		Serialize::Binary::ByteStream* stream,
		const Vector<T, local_size, auto_shrink, block_size>& val
	)
	{
		using Serialize::Binary::write;

		write<uint32_t>(stream, Number::convert<uint32_t>(val.size()));

		for (size_t i = 0; i < val.size(); ++i)
			write(stream, val[i]);
	}
}

namespace StdExt::Serialize::Binary
{
	/*
	 * Makes qualified calls such as Serialize::Binary::read(stream, &vector) find the
	 * Vector overloads.
	 */
	using Collections::read;
	using Collections::write;
}

#endif // !_STD_EXT_COLLECTIONS_VECTOR_H_