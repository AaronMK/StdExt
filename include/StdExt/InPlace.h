#ifndef _STD_EXT_IN_PLACE_H_
#define _STD_EXT_IN_PLACE_H_

#include "Number.h"
#include "Utility.h"
#include "Platform.h"
#include "Concepts.h"
#include "Callable.h"

#include "Memory/Casting.h"
#include "Memory/TaggedPtr.h"

#include <algorithm>
#include <concepts>
#include <typeindex>
#include <type_traits>
#include <utility>



#ifdef _MSC_VER
#	pragma warning( push )
#	pragma warning( disable: 26495 )
#endif

namespace StdExt
{
	/**
	 * @brief
	 *  %Container that provides in-place storage and type base access for types of
	 *  and sub-classes of base_t that, when properly aligned, occupy maxSize or
	 *  less memory.
	 *
	 * @tparam base_t
	 *  The base type of all objects that will be contained within this object.
	 *
	 * @tparam maxSize
	 *  The maximum size a properly aligned object can be for in-object storage.
	 *  This defaults to sizeof(base_t)
	 *
	 * @tparam localOnly
	 *  If true, attempting to set the value of this object to something too big to
	 *  fit in the local storage will raise a std::bad_alloc exception.  If false
	 *  oversized values will be stored on the heap, while local storage optimizations
	 *  will still be provided objects small enough to fit in local storage.
	 */
	template<Class base_t, size_t maxSize, bool localOnly = false>
	class InPlace final
	{
	private:

		using my_type = InPlace<base_t, maxSize, localOnly>;

		static constexpr size_t local_align = alignof(size_t);
		static constexpr size_t local_size  = std::max(sizeof(size_t), maxSize);

		static constexpr bool canAllocLocal(size_t _size, size_t _alignment = 1)
		{
			return can_place_aligned(_size, _alignment, local_size, local_align);
		}

		/**
		 * @brief
		 *  Base class for the internal container used by InPlace.  The subclass actually used is
		 *  determined by whether or not the contained item can fit in the local buffer.  The maxSize
		 *  template parameter of InPlace determines how big a %Container can be, and provides all
		 *  data needed for subclasses.
		 */
		class ITypeActions
		{
		public:
			/**
			 * @brief
			 *  Function for custom movement of the contents of one buffer to another.
			 */
			 virtual void move(my_type&& from, my_type& to) const
			 {
				 to.clear();
			 }

			/**
			 * @brief
			 *  Function for custom copying of the contents of one buffer to another.
			 */
			 virtual void copy(const my_type& from, my_type& to) const
			 {
				 to.clear();
			 }

			/**
			 * @brief
			 *  Destroys the contained item.
			 */
			virtual void destroy(void* obj) const
			{
			};

			/**
			 * @brief
			 *  Gets the std::type_index of the contained item.
			 */
			virtual std::type_index typeIndex() const
			{
				return std::type_index(typeid(void));
			}

			/**
			 * @brief
			 *  Gets the std::type_info of the contained item.
			 */
			virtual const std::type_info& typeInfo() const
			{
				return typeid(void);
			}

			/**
			 * @brief
			 *  True if the item can be moved.
			 */
			virtual bool canMove() const
			{
				return true;
			}

			/**
			* @brief
			*  True if the item can be copied.
			*/
			virtual bool canCopy() const
			{
				return true;
			}
		};

		/**
		 * @brief
		 *  Type specific actions for a contained item of type T.
		 *
		 * @tparam via_t
		 *  The path of classes through which a T pointer is converted to a base_t pointer,
		 *  as given to setValueVia().  Copies and local moves reuse it so that they refer
		 *  to the same base_t subobject as the original.
		 */
		template<typename T, typename... via_t>
		class TypeActions : public ITypeActions
		{
			static constexpr bool is_local = canAllocLocal(sizeof(T), alignof(T));
			static constexpr bool movable = std::is_move_constructible_v<T>;
			static constexpr bool copyable = std::is_copy_constructible_v<T>;

		public:
			virtual void move(my_type&& from, my_type& to) const override
			{
				if constexpr( !movable )
				{
					throw invalid_operation("Attempting to move an InPlace<T> which has unmovable contents.");
				}
				else if constexpr ( is_local )
				{
					T& from_ref = access_as<T&>(from.bufData());

					to.template setValueVia<T, via_t...>(std::move(from_ref));
					from.clear();
				}
				else
				{
					// Destroys any existing contents of the destination and frees its
					// heap allocation, if any, before taking over the source's allocation.
					to.clear();

					to.mAlignmentData = from.mAlignmentData;
					from.mAlignmentData.pack(0, nullptr);

					to.mBase = std::exchange(from.mBase, nullptr);

					to.mTypeActions.template set< TypeActions<T, via_t...> >();
					from.mTypeActions.template set<ITypeActions>();
				}
			}

			virtual void copy(const my_type& from, my_type& to) const override
			{
				if constexpr( !copyable )
				{
					throw invalid_operation("Attempting to copy an InPlace<T> which has non-copyable contents.");
				}
				else
				{
					const T& from_ref = access_as<const T&>(from.bufData());
					to.template setValueVia<T, via_t...>(from_ref);
				}
			}

			virtual void destroy(void* obj) const override
			{
				destruct_at<T>( access_as<T*>(obj) );
			}

			virtual std::type_index typeIndex() const override
			{
				return std::type_index(typeid(T));
			}

			virtual const std::type_info& typeInfo() const override
			{
				return typeid(T);
			}

			virtual bool canMove() const override
			{
				return movable;
			}

			virtual bool canCopy() const override
			{
				return copyable;
			}
		};

		/**
		 * @brief
		 *  Pointer to the base_t subobject of the contained item, or nullptr when empty.
		 *
		 * @details
		 *  This is set from a typed pointer to the contained item so that the compiler
		 *  applies any offset of base_t within it.  That offset is nonzero when base_t is
		 *  not the first base class, so it cannot be derived by casting the storage
		 *  pointer directly.  When the item was set with setValueVia(), it is the base_t
		 *  subobject reached through the given path.
		 */
		base_t* mBase = nullptr;

		VTable<ITypeActions> mTypeActions;

		/**
		 * @brief
		 *  Local storage for objects that fit within local_size bytes at local_align
		 *  alignment.
		 */
		alignas(local_align) char mLocalBuffer[local_size];

		/**
		 * @brief
		 *  The tag holds the alignment of the active allocation; the pointer addresses the
		 *  start of the contained object.
		 */
		TaggedPtr<uint8_t, void*> mAlignmentData;

		template<Integral T>
		static uint8_t toU8(T val)
		{
			if constexpr ( Config::Debug )
				return Number::convert<uint8_t>(val);
			else
				return static_cast<uint8_t>(val);
		}

		const void* bufData() const noexcept
		{
			return mAlignmentData.ptr();
		}

		void* bufData() noexcept
		{
			return mAlignmentData.ptr();
		}

		bool bufIsLocal() const noexcept
		{
			const char* ptr = (const char*)mAlignmentData.ptr();
			return ( nullptr == ptr || (ptr >= &mLocalBuffer[0] && ptr < &mLocalBuffer[local_size]) );
		}

		void bufClear() noexcept
		{
			if ( !bufIsLocal() )
				free_aligned(mAlignmentData.ptr());

			mAlignmentData.pack(0, nullptr);
		}

		void* bufResize(size_t _size, size_t _alignment)
		{
			if ( !bufIsLocal() )
				free_aligned(mAlignmentData.ptr());

			void* data_start = &mLocalBuffer[0];
			size_t local_buffer_size = local_size;
			void* local_aligned_ptr = std::align(_alignment, _size, data_start, local_buffer_size);

			if ( local_aligned_ptr )
			{
				mAlignmentData.pack(toU8(_alignment), local_aligned_ptr);
				return local_aligned_ptr;
			}

			void* new_ptr = alloc_aligned(_size, _alignment);
			mAlignmentData.pack(toU8(_alignment), new_ptr);
			return new_ptr;
		}

		/**
		 * @brief
		 *  True if each type of T is a public and unambiguous base class of the type before it.
		 *
		 * @details
		 *  This is stricter than the cast paths accepted by cast_pointer(), which can also go
		 *  down or across the hierarchy.  Only upward paths are accepted so that converting the
		 *  contained item to base_t never needs a runtime check.
		 */
		template<typename... T, size_t... I>
		static consteval bool isDerivationPath(std::index_sequence<I...>)
		{
			return ( std::derived_from<nth_type_t<I, T...>, nth_type_t<I + 1, T...>> && ... );
		}

		template<typename T, typename... via_t>
		struct insertable
		{
			static constexpr bool value =
				( !localOnly || canAllocLocal(sizeof(T), alignof(T)) ) &&
				isDerivationPath<T, via_t..., base_t>( std::make_index_sequence<sizeof...(via_t) + 1>{} );
		};

		/**
		 * @brief
		 *  Constructs the contained item from arguments already owned by setValue()
		 *  or setValueVia().
		 */
		template<typename sub_t, typename... via_t, typename... args_t>
		void emplace(args_t&& ...arguments)
		{
			// Leave this object empty and valid before constructing, so that the
			// destructor does not destroy the old object again if the constructor throws.
			clear();

			auto next_data = bufResize(sizeof(sub_t), alignof(sub_t));
			sub_t* item = new(next_data) sub_t(std::forward<args_t>(arguments)...);

			mBase = cast_pointer<base_t*, via_t...>(item);
			mTypeActions.template set< TypeActions<sub_t, via_t...> >();
		}

	public:

		/**
		 * Passes for type T if the type can be inserted into this inplace object.
		 *
		 * base_t must be a public and unambiguous base class of T.  If via_t types are
		 * given, they are a path as accepted by setValueVia(): each must be a public and
		 * unambiguous base class of the type before it, starting from T, and base_t of the
		 * last.  If the container is local only, T must be able to fit properly aligned
		 * in the local space.
		 */
		template<typename T, typename... via_t>
		static constexpr bool insertable_v = insertable<T, via_t...>::value;

		/**
		 * @brief
		 *  Constructs an empty object.
		 */
		InPlace()
		{
			mAlignmentData.pack(0, nullptr);
			mTypeActions.template set<ITypeActions>();
		}

		/**
		 * @brief
		 *  Copy constructor.  This will throw an exception if the object contained in
		 *  <I>other</I> is not copy constructable.
		 */
		InPlace(const my_type& other)
			: InPlace()
		{
			other.mTypeActions->copy(other, *this);
		}

		/**
		 * @brief
		 *  Move constructor.  This will throw an exception if the object contained in
		 *  <I>other</I> is not move constructable.
		 */
		InPlace(my_type&& other)
			: InPlace()
		{
			auto other_actions = other.mTypeActions;
			other_actions->move(std::move(other), *this);
		}

		/**
		 * @brief
		 *  Destructor also destructs the contained object.
		 */
		~InPlace()
		{
			mTypeActions->destroy( bufData() );
			bufClear();
		}

		/**
		 * @brief
		 *  Sets the contained value to a sub_t constructed from <i>arguments</i>.
		 *
		 * @details
		 *  base_t must be a public and unambiguous base class of sub_t.  Use setValueVia()
		 *  when sub_t has more than one base_t subobject.
		 */
		template<typename sub_t>
			requires insertable_v<sub_t>
		void setValue(auto ...arguments)
		{
			emplace<sub_t>(std::move(arguments)...);
		}

		/**
		 * @brief
		 *  Sets the contained value to a sub_t constructed from <i>arguments</i>, using the
		 *  base_t subobject reached by converting through each of via_t in turn.
		 *
		 * @details
		 *  When sub_t has more than one base_t subobject, such as when two of its base
		 *  classes each derive non-virtually from base_t, base_t is an ambiguous base of
		 *  sub_t.  via_t names the path to the base_t subobject that get() and the other
		 *  accessors will return.  Each type in the path must be a public and unambiguous
		 *  base class of the type before it, starting from sub_t, and base_t must be a
		 *  public and unambiguous base class of the last.  Copies and moves of this
		 *  container use the same subobject.
		 *
		 *  With no via_t types, this is the same as setValue().
		 *
		 * @code
		 *  struct Animal { virtual ~Animal() = default; };
		 *  struct Dog : Animal {};
		 *  struct Cat : Animal {};
		 *  struct CatDog : Dog, Cat {};
		 *
		 *  InPlace<Animal, sizeof(CatDog)> item;
		 *  item.setValueVia<CatDog, Cat>();  // get() returns the Animal of the Cat base.
		 * @endcode
		 *
		 * @tparam sub_t
		 *  The type of the item to construct.
		 *
		 * @tparam via_t
		 *  The classes through which a sub_t pointer is converted to a base_t pointer.
		 */
		template<typename sub_t, typename... via_t>
			requires insertable_v<sub_t, via_t...>
		void setValueVia(auto ...arguments)
		{
			emplace<sub_t, via_t...>(std::move(arguments)...);
		}

		/**
		 * @brief
		 *  Returns a true if the container is empty.
		 */
		bool isEmpty() const
		{
			return (get() == nullptr);
		}

		/**
		 * @brief
		 *  Empties the container, destructing any contained object.
		 */
		void clear()
		{
			mTypeActions->destroy(bufData());

			mTypeActions.template set<ITypeActions>();
			bufClear();

			mBase = nullptr;
		}

		/**
		 * @brief
		 *  Gets a pointer to the contained object.
		 */
		base_t* get()
		{
			return mBase;
		}

		/**
		 * @brief
		 *  Gets a pointer to the contained object.
		 */
		const base_t* get() const
		{
			return mBase;
		}

		/**
		 * @brief
		 *  Pointer based dereferencing of stored object.
		 */
		base_t* operator->()
		{
			return get();
		}

		/**
		 * @brief
		 *  Pointer based dereferencing of stored object.
		 */
		const base_t* operator->() const
		{
			return get();
		}

		/**
		 * @brief
		 *  Dereferencing of stored object.
		 */
		base_t& operator*()
		{
			return *mBase;
		}

		/**
		 * @brief
		 *  Dereferencing of stored object.
		 */
		const base_t& operator*() const
		{
			return *mBase;
		}

		/**
		 * @brief
		 *  Assignment operator.  This will throw an exception if the object contained in
		 *  <I>other</I> is not copy constructable.
		 */
		InPlace& operator=(const my_type& other)
		{
			if ( this != &other )
				other.mTypeActions->copy(other, *this);

			return *this;
		}

		/**
		 * @brief
		 *  Move assignment operator.  This will throw an exception if the object contained in
		 *  <I>other</I> is not move constructable.
		 */
		InPlace& operator=(my_type&& other)
		{
			if ( this != &other )
			{
				auto other_actions = other.mTypeActions;
				other_actions->move(std::move(other), *this);
			}

			return *this;
		}

		/**
		 * @brief
		 *  Gets the type_index of the contained object, or returns the type_index of void if
		 *  empty.
		 */
		std::type_index typeIndex() const
		{
			return mTypeActions->typeIndex();
		}

		/**
		 * @brief
		 *  Gets the type_info of the contained object, or returns the type_info of void if
		 *  empty.
		 */
		const std::type_info& typeInfo() const
		{
			return mTypeActions->typeInfo();
		}

		/**
		 * @brief
		 *  Attempts to dynamically cast the contained object to <I>sub_t</I>.
		 */
		template<typename sub_t>
		sub_t* cast()
		{
			return dynamic_cast<sub_t*>(get());
		}

		/**
		 * @brief
		 *  Attempts to dynamically cast the contained object to <I>sub_t</I>.
		 */
		template<typename sub_t>
		const sub_t* cast() const
		{
			return dynamic_cast<const sub_t*>(get());
		}

		/**
		 * @brief
		 *  Pointer conversion.
		 */
		operator base_t*()
		{
			return get();
		}

		/**
		 * @brief
		 *  Pointer conversion.
		 */
		operator const base_t*() const
		{
			return get();
		}

		/**
		 * @brief
		 *  True if this container is not empty.
		 */
		operator bool() const
		{
			return (nullptr != get());
		}

		/**
		 * @brief
		 *  True if the object in the container can be moved.  If this is false,
		 *  any attempts to move this %InPlace object will throw an exception.
		 */
		bool canMove() const
		{
			return mTypeActions->canMove();
		}

		/**
		 * @brief
		 *  True if the object in the container can be copied.  If this is false,
		 *  any attempts to copy this %InPlace object will throw an exception.
		 */
		bool canCopy() const
		{
			return mTypeActions->canCopy();
		}
	};

	template<typename T>
	static constexpr float InPlace_Overhead()
	{
		constexpr float ipSize = (float)sizeof(StdExt::InPlace<T, sizeof(T)>);
		constexpr float tSize = (float)sizeof(T);

		return (ipSize - tSize) / tSize;
	}
}


#ifdef _MSC_VER
#	pragma warning( pop )
#endif

#endif // _STD_EXT_IN_PLACE_H_
