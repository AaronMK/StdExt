#ifndef _STD_EXT_TEMPLATE_TRAITS_H_
#define _STD_EXT_TEMPLATE_TRAITS_H_

#include "Concepts.h"
#include "Type.h"

namespace StdExt::TemplateUtility
{
	template<typename ...args_t>
	struct Args;

	/**
	 * @brief
	 *  Represents a type as an empty object, so that any type, including void
	 *  and references, can be passed to a function for overload selection.
	 *  Args takes types directly, and gives them as a TypeArg when queried with
	 *  wrapped_arg_at.
	 *
	 * @code
	 *	Args<int, ValueArg<3>>::wrapped_arg_at<0>;  // TypeArg<int>
	 *	Args<int, ValueArg<3>>::wrapped_arg_at<1>;  // ValueArg<3>
	 * @endcode
	 */
	template<typename T>
	struct TypeArg
	{
		using tmpl_arg = T;
	};

	/**
	 * @brief
	 *  Wraps a non-type template argument so that it can be stored in Args
	 *  alongside type arguments.
	 *
	 * @code
	 *	using args_t = Args<int, ValueArg<3>>;
	 *
	 *	args_t::is_type_at<0>;   // true
	 *	args_t::type_at<0>;      // int
	 *	args_t::is_value_at<1>;  // true
	 *	args_t::value_at<1>;     // 3
	 * @endcode
	 */
	template<auto val>
	struct ValueArg
	{
		using value_type = decltype(val);
		static constexpr value_type tmpl_arg = val;

		static constexpr value_type value = val;

		/**
		 * @brief
		 *  Converts to the wrapped value, so that a ValueArg object can be used
		 *  where the value itself is expected.
		 */
		constexpr operator value_type() const
		{
			return value;
		}

		/**
		 * @brief
		 *  ValueArg objects are equal only if they are the same specialization.
		 */
		constexpr bool operator==(const ValueArg<val>& other) const
		{
			return true;
		}

		/**
		 * @brief
		 *  ValueArg objects of different specializations are never equal, even if
		 *  their values would compare as equal.
		 *
		 * @code
		 *	ValueArg<3>() == ValueArg<3>();   // true
		 *	ValueArg<3>() == ValueArg<4>();   // false
		 *	ValueArg<3>() == ValueArg<3u>();  // false
		 * @endcode
		 */
		template<auto other_val>
		constexpr bool operator==(const ValueArg<other_val>& other) const
		{
			return false;
		}
	};

	namespace Detail
	{
		/**
		 * @internal
		 * @brief
		 *  Determines if T is a specialization of TypeArg or ValueArg.  This is
		 *  the base case, for which value is false.
		 */
		template<typename T>
		struct is_template_arg : std::false_type {};

		/**
		 * @internal
		 * @brief
		 *  Specialization for TypeArg, for which value is true.
		 */
		template<typename T>
		struct is_template_arg<TypeArg<T>> : std::true_type {};

		/**
		 * @internal
		 * @brief
		 *  Specialization for ValueArg, for which value is true.
		 */
		template<auto val>
		struct is_template_arg<ValueArg<val>> : std::true_type {};
	}

	/**
	 * @brief
	 *  Passes if T is a specialization of TypeArg or ValueArg.
	 */
	template<typename T>
	concept ArgType = Detail::is_template_arg<T>::value;

	namespace Detail
	{
		/**
		 * @internal
		 * @brief
		 *  Determines if T is a specialization of ValueArg.  This is the base
		 *  case, for which value is false.
		 */
		template<typename T>
		struct is_value_arg : std::false_type {};

		/**
		 * @internal
		 * @brief
		 *  Specialization for ValueArg, for which value is true.
		 */
		template<auto val>
		struct is_value_arg<ValueArg<val>> : std::true_type {};

		/**
		 * @internal
		 * @brief
		 *  T if it is a ValueArg, otherwise T wrapped in TypeArg.  A T that is
		 *  itself a TypeArg is an ordinary type, so it is wrapped as well.
		 */
		template<typename T>
		using as_arg_t = std::conditional_t<is_value_arg<T>::value, T, TypeArg<T>>;

		/**
		 * @internal
		 * @brief
		 *  Determines if T is a specialization of Args.  This is the base
		 *  case, for which value is false.
		 */
		template<typename T>
		struct is_args : std::false_type {};

		/**
		 * @internal
		 * @brief
		 *  Specialization for Args, for which value is true.
		 */
		template<typename ...args_t>
		struct is_args<Args<args_t...>> : std::true_type {};

		/**
		 * @internal
		 * @brief
		 *  Determines if the argument at index is a specialization of ValueArg.
		 *  Returns false if index is out of range, rather than failing to compile.
		 */
		template<size_t index, typename ...args_t>
		consteval bool is_value_arg_at()
		{
			if constexpr ( index < sizeof...(args_t) )
				return is_value_arg<nth_type_t<index, args_t...>>::value;
			else
				return false;
		}

		/**
		 * @internal
		 * @brief
		 *  Implementation of Args::first_n.  Type is an Args specialization
		 *  containing the first N arguments of args_t.  There is no definition
		 *  when N is greater than the number of arguments.
		 */
		template<size_t N, typename ...args_t>
		struct first_args_n;

		/**
		 * @internal
		 * @brief
		 *  Recursion end for when no arguments are requested.
		 */
		template<typename ...args_t>
		struct first_args_n<0, args_t...>
		{
			using Type = Args<>;
		};

		/**
		 * @internal
		 * @brief
		 *  Recursion end for when one argument is requested.
		 */
		template<typename arg_t, typename ...tail_args_t>
		struct first_args_n<1, arg_t, tail_args_t...>
		{
			using Type = Args<arg_t>;
		};

		/**
		 * @internal
		 * @brief
		 *  Takes arg_t and recurses on the remaining arguments for the other N - 1.
		 *  The constraint keeps this from being ambiguous with the recursion ends.
		 */
		template<size_t N, typename arg_t, typename ...args_tail_t>
			requires ( N >= 2 )
		struct first_args_n<N, arg_t, args_tail_t...>
		{
			using Type = decltype(Args<arg_t>() + typename first_args_n<N - 1, args_tail_t...>::Type());
		};

		/**
		 * @internal
		 * @brief
		 *  Implementation of Args::last_n.  Type is an Args specialization
		 *  containing the last N arguments of args_t.
		 */
		template<size_t N, typename ...args_t>
		struct last_args_n;

		/**
		 * @internal
		 * @brief
		 *  Handles when no arguments are requested.
		 */
		template<typename ...args_t>
		struct last_args_n<0, args_t...>
		{
			using Type = Args<>;
		};

		/**
		 * @internal
		 * @brief
		 *  Drops arg_0 until only N arguments remain.  Fails a static_assert
		 *  if N is greater than the number of arguments.
		 */
		template<size_t N, typename arg_0, typename ...args_t>
			requires ( N >= 1)
		struct last_args_n<N, arg_0, args_t...>
		{
			static_assert(N <= (sizeof...(args_t) + 1), "Not enough arguments for Args::last_n.");

			/**
			 * @internal
			 * @brief
			 *  Recursion end for when the remaining arguments are the result.
			 */
			static constexpr auto type_obj()
				requires ( N == (sizeof...(args_t) + 1) )
			{
				return Args<arg_0, args_t...>();
			}

			/**
			 * @internal
			 * @brief
			 *  Drops arg_0 and recurses on the remaining arguments.
			 */
			static constexpr auto type_obj()
				requires ( N < (sizeof...(args_t) + 1) )
			{
				return typename last_args_n<N, args_t...>::Type();
			}

			/**
			 * @internal
			 * @brief
			 *  The Args specialization containing the last N arguments.
			 */
			using Type = decltype(type_obj());
		};
	}

	/**
	 * @brief
	 *  A list of template arguments, each either a type or a value.  Types are
	 *  given directly, and values are given as a ValueArg.
	 *
	 * @code
	 *	using args_t = Args<int, ValueArg<3>, std::string>;
	 *
	 *	args_t::type_at<0>;         // int
	 *	args_t::value_at<1>;        // 3
	 *	args_t::wrapped_arg_at<2>;  // TypeArg<std::string>
	 * @endcode
	 *
	 * @details
	 *  The arguments can be used to specialize another template.  Use type_at
	 *  where the template expects a type, and value_at where it expects a value.
	 *
	 * @code
	 *	using ArrayArgs = Args<int, ValueArg<3>>;
	 *
	 *	// std::array<int, 3>
	 *	std::array<ArrayArgs::type_at<0>, ArrayArgs::value_at<1>> my_array;
	 * @endcode
	 *
	 *  When the Args specialization is itself a template parameter, the compiler
	 *  needs to be told that the members are templates, and that type_at is a type.
	 *
	 * @code
	 *	template<ArgsSpecialization args_t>
	 *	using ArrayFrom = std::array<
	 *		typename args_t::template type_at<0>,
	 *		args_t::template value_at<1>
	 *	>;
	 *
	 *	ArrayFrom<Args<int, ValueArg<3>>> my_array;  // std::array<int, 3>
	 * @endcode
	 *
	 *  type_at and value_at require knowing which kind of argument is at an
	 *  index.  When that is not known, wrapped_arg_at is valid for either kind,
	 *  and tmpl_arg of the result is the type or value itself.  This allows
	 *  every argument to be handled by the same code, whatever the list contains.
	 *  Since tmpl_arg can be a type or a value, typename is needed only when it
	 *  is a type.
	 *
	 * @code
	 *	// Handles one argument of either kind.
	 *	template<ArgType arg_t>
	 *	constexpr size_t argSize()
	 *	{
	 *		if constexpr ( ValueArgSpecialization<arg_t> )
	 *			return sizeof(arg_t::tmpl_arg);
	 *		else
	 *			return sizeof(typename arg_t::tmpl_arg);
	 *	}
	 *
	 *	// Handles every argument of any Args specialization.
	 *	template<ArgsSpecialization args_t>
	 *	constexpr size_t totalSize()
	 *	{
	 *		return []<size_t ...i>(std::index_sequence<i...>)
	 *		{
	 *			return ( size_t{0} + ... + argSize<typename args_t::template wrapped_arg_at<i>>() );
	 *		}(std::make_index_sequence<args_t::count()>());
	 *	}
	 *
	 *	totalSize<Args<int, ValueArg<'c'>, double>>();  // sizeof(int) + sizeof(char) + sizeof(double)
	 * @endcode
	 */
	template<typename ...args_t>
	struct Args
	{
		template<typename ...prefix_args_t>
		using prepend = Args<prefix_args_t..., args_t...>;

		template<typename ...postfix_args_t>
		using append = Args<args_t..., postfix_args_t...>;

		/**
		 * @brief
		 *  True if argument index is a value, meaning a specialization of ValueArg.
		 *  False if it is a type or if index is out of range.
		 */
		template<size_t index>
		static constexpr bool is_value_at = Detail::is_value_arg_at<index, args_t...>();

		/**
		 * @brief
		 *  True if argument index is a type, meaning not a specialization of ValueArg.
		 *  False if it is a value or if index is out of range.
		 */
		template<size_t index>
		static constexpr bool is_type_at = ( index < sizeof...(args_t) ) && !is_value_at<index>;

		/**
		 * @brief
		 *  The argument at index as it is stored, which is the ValueArg
		 *  specialization for value arguments.
		 */
		template<size_t index>
			requires ( index < sizeof...(args_t) )
		using arg_at = nth_type_t<index, args_t...>;

		/**
		 * @brief
		 *  The argument at index as an ArgType: TypeArg for a type, and the
		 *  ValueArg itself for a value.  The result is always an empty type that
		 *  can be constructed, so it can be used to select an overload.  Only
		 *  valid if index is in range.
		 *
		 * @code
		 *	template<typename T>
		 *	void handle(TypeArg<T>);
		 *
		 *	template<auto val>
		 *	void handle(ValueArg<val>);
		 *
		 *	handle(Args<void, ValueArg<3>>::wrapped_arg_at<0>());  // First overload
		 *	handle(Args<void, ValueArg<3>>::wrapped_arg_at<1>());  // Second overload
		 * @endcode
		 */
		template<size_t index>
			requires ( index < sizeof...(args_t) )
		using wrapped_arg_at = Detail::as_arg_t<arg_at<index>>;

		/**
		 * @brief
		 *  The type at index.  Only valid if is_type_at<index> is true, so
		 *  it can be tested for in a requires expression.
		 */
		template<size_t index>
			requires ( is_type_at<index> )
		using type_at = arg_at<index>;

		/**
		 * @brief
		 *  The value at index.  Only valid if is_value_at<index> is true, so
		 *  it can be tested for in a requires expression.
		 */
		template<size_t index>
			requires ( is_value_at<index> )
		static constexpr auto value_at = arg_at<index>::value;

		/**
		 * @brief
		 *  The type of the value at index.  Only valid if is_value_at<index> is true,
		 *  so it can be tested for in a requires expression.
		 */
		template<size_t index>
			requires ( is_value_at<index> )
		using value_type_at = typename arg_at<index>::value_type;

		static constexpr size_t count()
		{
			return sizeof...(args_t);
		}

		template<size_t N>
		using first_n = Detail::first_args_n<N, args_t...>::Type;

		template<size_t N>
		using last_n = Detail::last_args_n<N, args_t...>::Type;

		template<size_t index>
		constexpr auto valueAt() const
		{
			static_assert(is_value_at<index>, "");
			return value_at<index>;
		}

		/**
		 * @brief
		 *  Concatenates the arguments of both operands.
		 */
		template<typename ...args_right_t>
		constexpr auto operator+(Args<args_right_t...> right) const
		{
			return append<args_right_t...>();
		}

		constexpr bool operator==(const Args<args_t...>& other) const
		{
			return true;
		}

		template<typename ...other_args_t>
		constexpr bool operator==(const Args<other_args_t...>& other) const
		{
			return false;
		}
	};

	/**
	 * @brief
	 *  Passes if T is a specialization of ValueArg.
	 */
	template<typename T>
	concept ValueArgSpecialization = Detail::is_value_arg<T>::value;

	/**
	 * @brief
	 *  Passes if T is a specialization of Args.
	 */
	template<typename T>
	concept ArgsSpecialization = Detail::is_args<T>::value;

	/**
	 * @brief
	 *  Passes if T is a specialization of Args whose argument at index is a type.
	 *
	 * @code
	 *	template<TypeArgAt<0> args_t>
	 *	void foo();  // Selected for Args<int, ValueArg<3>>
	 *
	 *	template<ValueArgAt<0> args_t>
	 *	void foo();  // Selected for Args<ValueArg<3>, int>
	 * @endcode
	 */
	template<typename T, size_t index>
	concept TypeArgAt = ArgsSpecialization<T> && T::template is_type_at<index>;

	/**
	 * @brief
	 *  Passes if T is a specialization of Args whose argument at index is a value.
	 */
	template<typename T, size_t index>
	concept ValueArgAt = ArgsSpecialization<T> && T::template is_value_at<index>;
}

#endif // !_STD_EXT_TEMPLATE_TRAITS_H_