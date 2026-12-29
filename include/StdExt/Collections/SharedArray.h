#ifndef _STD_EXT_COLLECTIONS_SHARED_ARRAY_H_
#define _STD_EXT_COLLECTIONS_SHARED_ARRAY_H_

#include "Collections.h"
#include "../Type.h"

#include "../Memory/Alignment.h"
#include "../Memory/Casting.h"

#include <cassert>
#include <atomic>
#include <cstddef>
#include <memory>
#include <new>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

namespace StdExt::Collections
{
#if defined(STD_EXT_DEBUG)
	namespace Detail
	{
		/**
		 * @internal
		 * @brief
		 *  Selects a debugger-friendly view type for the elements of a SharedArray<T>:
		 *  std::span<T> in general, and std::basic_string_view<T> for character types.
		 *
		 * @details
		 *  A partial specialization is used instead of std::conditional_t because naming
		 *  std::basic_string_view<T> instantiates its default std::char_traits<T> argument,
		 *  which is deprecated for non-character types.
		 */
		template<typename T>
		struct SharedArrayView
		{
			using type = std::span<T>;
		};

		template<Character T>
		struct SharedArrayView<T>
		{
			using type = std::basic_string_view<T>;
		};
	}
#endif

	template<typename T>
	class SharedArray final
	{
	#if defined(STD_EXT_DEBUG)
		/**
		 * @internal
		 * @brief
		 *  Debugger-friendly view of the elements.
		 */
		using block_view_t = typename Detail::SharedArrayView<T>::type;
	#endif

	private:
		struct ControlBlock
		{
		#if defined(STD_EXT_DEBUG)
			block_view_t view;
		#endif

			std::atomic<int> refCount = 1;
			size_t size = 0;
			alignas(T) char allocStart = 0;
		};

		mutable ControlBlock* mControlBlock = nullptr;

		static ControlBlock* incrementBlock(ControlBlock* block)
		{
			if (block)
				++block->refCount;

			return block;
		}

		void decrementBlock()
		{
			if (nullptr != mControlBlock && 0 == --mControlBlock->refCount)
			{
				std::ranges::destroy(span());
				free_aligned(mControlBlock);
			}

			mControlBlock = nullptr;
		}

	public:
		constexpr SharedArray() = default;

		template<typename ...args_t>
		SharedArray(size_t count, args_t ...arguments)
			: SharedArray()
		{
			if (count > 0)
			{
				constexpr auto offset = offsetof(ControlBlock, allocStart);

				auto allocation = alloc_aligned(
					offset + sizeof(T) * count, alignof(ControlBlock)
				);

				if (nullptr == allocation)
					throw std::bad_alloc();

				ControlBlock* block = new (allocation)ControlBlock;
				block->size = count;

				#if defined(STD_EXT_DEBUG)
					block->view = block_view_t(
						access_as<T*>(&block->allocStart),
						block->size
					);
				#endif

				T* elements = access_as<T*>(&block->allocStart);

				// If an element's construction throws, the std::uninitialized_* algorithms and
				// the loop below destroy the elements already constructed, and the catch frees
				// the allocation.  The array is not taken on until every element exists.
				try
				{
					if constexpr ( sizeof...(args_t) == 0 )
					{
						// Trivially default constructible elements are left uninitialized.
						if constexpr ( std::is_trivially_default_constructible_v<T> )
							std::uninitialized_default_construct_n(elements, count);
						else
							std::uninitialized_value_construct_n(elements, count);
					}
					else if constexpr ( CopyConstructible<T> )
					{
						std::uninitialized_fill_n(elements, count, T(std::forward<args_t>(arguments)...));
					}
					else
					{
						size_t constructed = 0;

						try
						{
							for (; constructed < count; ++constructed)
								std::construct_at(elements + constructed, arguments...);
						}
						catch (...)
						{
							std::destroy_n(elements, constructed);
							throw;
						}
					}
				}
				catch (...)
				{
					free_aligned(allocation);
					throw;
				}

				mControlBlock = block;
			}
		}

		SharedArray(const SharedArray& other) noexcept
		{
			mControlBlock = incrementBlock(other.mControlBlock);
		}

		SharedArray(SharedArray&& other) noexcept
		{
			mControlBlock = std::exchange(other.mControlBlock, nullptr);
		}

		~SharedArray()
		{
			decrementBlock();
		}

		SharedArray& operator=(const SharedArray& other)
		{
			// Increment before decrementing so that self-assignment, or assignment
			// from another reference to the same block, never frees the block.
			ControlBlock* next_block = incrementBlock(other.mControlBlock);
			decrementBlock();
			mControlBlock = next_block;

			return *this;
		}

		SharedArray& operator=(SharedArray&& other) noexcept
		{
			if (this != &other)
			{
				decrementBlock();
				mControlBlock = std::exchange(other.mControlBlock, nullptr);
			}

			return *this;
		}

		size_t size() const
		{
			return (mControlBlock) ? mControlBlock->size : 0;
		}

		std::span<T> span()
		{
			return (mControlBlock) ?
				std::span<T>(
					access_as<T*>(&mControlBlock->allocStart),
					mControlBlock->size
				) :
				std::span<T>();
		}

		/**
		 * @brief
		 *  Pointer to the first element, or nullptr for a null array.
		 */
		T* data()
		{
			return (mControlBlock) ? access_as<T*>(&mControlBlock->allocStart) : nullptr;
		}

		/**
		 * @brief
		 *  Pointer to the first element, or nullptr for a null array.
		 */
		const T* data() const
		{
			return (mControlBlock) ? access_as<const T*>(&mControlBlock->allocStart) : nullptr;
		}

		std::span<const T> span() const
		{
			return (mControlBlock) ?
				std::span<const T>(
					access_as<const T*>(&mControlBlock->allocStart),
					mControlBlock->size
				) :
				std::span<const T>();
		}

		T& operator[](size_t index)
		{
			assert(index < size());
			return access_as<T*>(&mControlBlock->allocStart)[index];
		}

		const T& operator[](size_t index) const
		{
			assert(index < size());
			return access_as<const T*>(&mControlBlock->allocStart)[index];
		}

		bool operator==(const SharedArray& other) const
		{
			return (mControlBlock == other.mControlBlock);
		}

		bool operator!=(const SharedArray& other) const
		{
			return (mControlBlock != other.mControlBlock);
		}

		operator bool() const
		{
			return (nullptr != mControlBlock);
		}

		void makeNull() noexcept
		{
			decrementBlock();
		}

		bool isNull() const
		{
			return (nullptr == mControlBlock);
		}
	};
}

#endif // !_STD_EXT_COLLECTIONS_SHARED_ARRAY_H_