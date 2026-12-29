#ifndef _STD_EXT_MEMORY_CASTING_H_
#define _STD_EXT_MEMORY_CASTING_H_

#include "../Concepts.h"
#include "../Platform.h"

#include <type_traits>
#include <typeinfo>

namespace StdExt
{
	/**
	 * @brief
	 *  Casts a pointer, taking care of any necessary constant or other casting needed
	 *  to force the conversion to work.
	 */
	template<PointerType out_t>
	out_t force_cast_pointer(PointerType auto ptr)
	{
		return static_cast<out_t>(
			const_cast<void*>(
				static_cast<const void*>(ptr)
			)
		);
	}

	namespace Detail
	{
		/**
		 * @brief
		 *  Fails if base_ptr_t points to a base class of what derived_ptr_t points to, and that
		 *  base is ambiguous or inaccessible.  Passes for all other types.
		 *
		 * @details
		 *  MSVC accepts casts involving ambiguous or inaccessible bases in requires expressions,
		 *  only to fail when compiling the actual cast, so this has to be checked explicitly.
		 */
		template<typename derived_ptr_t, typename base_ptr_t>
		concept UsableBase =
			!std::is_class_v< std::remove_pointer_t<derived_ptr_t> > ||
			!std::is_class_v< std::remove_pointer_t<base_ptr_t> > ||
			!std::is_base_of_v< std::remove_pointer_t<base_ptr_t>, std::remove_pointer_t<derived_ptr_t> > ||
			std::is_convertible_v<
				std::remove_cv_t< std::remove_pointer_t<derived_ptr_t> >*,
				std::remove_cv_t< std::remove_pointer_t<base_ptr_t> >*
			>;

		template<typename from_t, typename to_t>
		concept StaticCastable =
			UsableBase<from_t, to_t> && UsableBase<to_t, from_t> &&
			requires (from_t ptr) { static_cast<to_t>(ptr); };

		// Casts from an ambiguous or inaccessible base are valid here, since they are
		// resolved at runtime.
		template<typename from_t, typename to_t>
		concept DynamicCastable =
			UsableBase<from_t, to_t> &&
			requires (from_t ptr) { dynamic_cast<to_t>(ptr); };

		/**
		 * @brief
		 *  Pointer to via_t with the const and volatile qualifiers of what ptr_t points to.
		 */
		template<typename ptr_t, typename via_t>
		using via_ptr_t = std::conditional_t<
			std::is_volatile_v< std::remove_pointer_t<ptr_t> >,
			std::conditional_t<
				std::is_const_v< std::remove_pointer_t<ptr_t> >, const volatile via_t, volatile via_t
			>,
			std::conditional_t<
				std::is_const_v< std::remove_pointer_t<ptr_t> >, const via_t, via_t
			>
		>*;

		/**
		 * @brief
		 *  True if a from_t can be cast to next_t, and then to each of rest_t in turn.
		 */
		template<typename from_t, typename next_t, typename... rest_t>
		consteval bool isCastPath()
		{
			if constexpr ( !StaticCastable<from_t, next_t> && !DynamicCastable<from_t, next_t> )
				return false;
			else if constexpr ( sizeof...(rest_t) > 0 )
				return isCastPath<next_t, rest_t...>();
			else
				return true;
		}

		/**
		 * @brief
		 *  Casts ptr to next_t, and then to each of rest_t in turn.
		 */
		template<typename next_t, typename... rest_t, typename from_t>
		auto castThrough(from_t ptr)
		{
			constexpr bool is_static = StaticCastable<from_t, next_t>;

			// Implicit conversions cannot fail, so there is nothing to check.
			constexpr bool use_dynamic =
				!std::is_convertible_v<from_t, next_t> &&
				DynamicCastable<from_t, next_t> &&
				( Config::Debug || !is_static );

			next_t next;

			if constexpr ( use_dynamic )
			{
				next = dynamic_cast<next_t>(ptr);

				if ( next == nullptr && ptr != nullptr )
					throw std::bad_cast();

				// dynamic_cast can also succeed by crossing to a sibling class, which is
				// not the object that the static_cast of a release build would give.
				if constexpr ( is_static )
				{
					if ( next != ptr )
						throw std::bad_cast();
				}
			}
			else
			{
				next = static_cast<next_t>(ptr);
			}

			if constexpr ( sizeof...(rest_t) > 0 )
				return castThrough<rest_t...>(next);
			else
				return next;
		}
	}

	/**
	 * @brief
	 *  Casts a pointer to out_t, optionally specifying the inheritance path used by casting
	 *  through each of via_t in turn.
	 *
	 * @details
	 *  A path is necessary when there is more than one subobject that the cast could refer to,
	 *  such as when two base classes of a type each derive non-virtually from the same class.
	 *  The path can go up or down the inheritance hierarchy.
	 *
	 *  In debug configurations, casts to a derived class are checked if the class being cast from
	 *  is polymorphic, and std::bad_cast is thrown upon failure.  In release configurations,
	 *  they are simple, quick, unchecked casts.  Casts that can only be done at runtime, which are
	 *  those between sibling classes or from a virtual base class, are checked in all
	 *  configurations.  A null pointer always results in a null pointer.
	 *
	 *  Constness cannot be cast away, and pointers to unrelated types cannot be cast.  Use
	 *  force_cast_pointer() for those.
	 *
	 * @code
	 *  struct Animal { virtual ~Animal() = default; };
	 *  struct Dog : Animal {};
	 *  struct Cat : Animal {};
	 *  struct CatDog : Dog, Cat {};
	 *
	 *  CatDog cat_dog;
	 *  Animal* animal = cast_pointer<Animal*, Cat>(&cat_dog);  // The Animal of the Cat base.
	 *  CatDog* same   = cast_pointer<CatDog*, Cat>(animal);
	 * @endcode
	 *
	 * @tparam out_t
	 *  The pointer type to cast to.
	 *
	 * @tparam via_t
	 *  The classes, not pointers to them, to cast through.  They take on the const and volatile
	 *  qualifiers of what ptr points to.
	 */
	template<PointerType out_t, typename... via_t>
		requires (std::is_class_v<via_t> && ...)
	out_t cast_pointer(PointerType auto ptr)
		requires ( Detail::isCastPath<decltype(ptr), Detail::via_ptr_t<decltype(ptr), via_t>..., out_t>() )
	{
		return Detail::castThrough<Detail::via_ptr_t<decltype(ptr), via_t>..., out_t>(ptr);
	}

	template<PointerType T>
	static T access_as(PointerType auto data)
	{
		return force_cast_pointer<T>(data);
	}

	template<ReferenceType T>
	static T access_as(PointerType auto data)
	{
		using cast_t = std::add_pointer_t<
			std::remove_reference_t<T>
		>;

		return *force_cast_pointer<cast_t>(data);
	}
}

#endif // !_STD_EXT_MEMORY_CASTING_H_