/**
 * @file
 *  The comparison concepts in StdExt have more stringent requirements than those in
 *  the standard library.  They must return bool, not just a type convertible to bool.
 *  It also defines a HasCompare concept, and compare functions that will prioritize
 *  a compare function for classes that implement it.
 */

#ifndef _STD_EXT_COMPARE_H_
#define _STD_EXT_COMPARE_H_

#include "Concepts.h"
#include "Operators.h"

#include <compare>
#include <utility>

namespace StdExt
{
	namespace Detail
	{
		/**
		 * @internal
		 * @brief
		 *  Never called.  Its return type is the common comparison category of
		 *  T[2 * I] <=> T[2 * I + 1] for each I, and it is used only within decltype
		 *  by OrderingResult.
		 */
		template<typename... T, size_t... I>
		auto orderingResult(std::index_sequence<I...>) -> std::common_comparison_category_t<
			std::compare_three_way_result_t<nth_type_t<2 * I, T...>, nth_type_t<2 * I + 1, T...>>...
		>;

		/**
		 * @internal
		 * @brief
		 *  Never called.  Its return type is std::true_type if T[2 * I] <=> T[2 * I + 1] is
		 *  noexcept on const operands for each I, and std::false_type otherwise.  It is used only
		 *  within decltype by compare().
		 */
		template<typename... T, size_t... I>
		auto nothrowPairCompare(std::index_sequence<I...>) -> std::bool_constant<(
			noexcept(
				std::declval<const nth_type_t<2 * I, T...>&>() <=>
				std::declval<const nth_type_t<2 * I + 1, T...>&>()
			) && ...
		)>;

		/**
		 * @internal
		 * @brief
		 *  True if the three-way comparison of each pair of T types (T[0] <=> T[1],
		 *  T[2] <=> T[3], ...) is noexcept on const operands.
		 */
		template<typename... T>
			requires (sizeof...(T) % 2 == 0)
		constexpr bool NothrowPairCompare = decltype(
			nothrowPairCompare<T...>(std::make_index_sequence<sizeof...(T) / 2>{})
		)::value;
	}

	/**
	 * @brief
	 *  The type is one of the three standard ordering classes.
	 */
	template<typename T>
	concept OrderingClass = AnyOf<T, std::weak_ordering, std::partial_ordering, std::strong_ordering>;

	/**
	 * @brief
	 *  Gets the comparison catagory result type for if pairs of each T parameter were
	 *  used in sequence, as if member types of a structural type.
	 * 
	 * @details
	 * 
	 * As if the following.
	 * 
	 * @code
	 *	struct CompareType
	 *	{
	 *		int         First;
	 *		float       Second;
	 *		std::string Third
	 *		
	 *		constexpr auto operator<=>(const CompareType& other) const = default;
	 *	};
	 *
	 *	// std::compare_three_way_result_t<CompareType>
	 *	//
	 *	// same as
	 *	//
	 *	// UniformOrderingResult<int, float, std::string>
	 * @endcode
	 *
	 *  If the three-way comparison of any T is not one of the standard ordering types,
	 *  the result is void, matching std::common_comparison_category_t.
	 */
	template<typename... T>
	using UniformOrderingResult = std::common_comparison_category_t<
		std::compare_three_way_result_t<T>...
	>;

	/**
	 * @brief
	 *  Gets the comparison catagory result type for if each pair of T types
	 *  (T[0] <=> T[1], T[2] <=> T[3], ...) are compared for a common comparison
	 *  catagory.
	 *
	 * @details
	 *  If the three-way comparison of any pair is not one of the standard ordering types,
	 *  the result is void, matching std::common_comparison_category_t.
	 */
	template<typename... T>
		requires (sizeof...(T) % 2 == 0)
	using OrderingResult = decltype(
		Detail::orderingResult<T...>(std::make_index_sequence<sizeof...(T) / 2>{})
	);
	
	/**
	 * @brief
	 *  The type has a less than operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasLessThanWith = requires (T L, with_t R)
	{
		{ L < R } -> std::same_as<bool>;
	};

	/**
	 * @brief
	 *  The type has a less than or equal operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasLessThanEqualWith = requires (T L, with_t R)
	{
		{ L <= R } -> std::same_as<bool>;
	};

	/**
	 * @brief
	 *  The type has an equality operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasEqualsWith = requires (T L, with_t R)
	{
		{ L == R } -> std::same_as<bool>;
	};

	/**
	 * @brief
	 *  The type has an inequality operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasNotEqualWith = requires (T L, with_t R)
	{
		{ L != R } -> std::same_as<bool>;
	};

	/**
	 * @brief
	 *  The type has a greater than or equal operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasGreaterThanEqualWith = requires (T L, with_t R)
	{
		{ L >= R } -> std::same_as<bool>;
	};

	/**
	 * @brief
	 *  The type has a greater than operator with with_t that returns bool.
	 */
	template<typename T, typename with_t>
	concept HasGreaterThanWith = requires (T L, with_t R)
	{
		{ L > R } -> std::same_as<bool>;
	};
	
	/**
	 * @brief
	 *  The type has a less than operator that returns bool.
	 */
	template<typename T>
	concept HasLessThan = HasLessThanWith<T, T>;

	/**
	 * @brief
	 *  The type has a less than or equal operator that returns bool.
	 */
	template<typename T>
	concept HasLessThanEqual = HasLessThanEqualWith<T, T>;

	/**
	 * @brief
	 *  The type has an equality operator that returns bool.
	 */
	template<typename T>
	concept HasEquals = HasEqualsWith<T, T>;

	/**
	 * @brief
	 *  The type has an inequality operator that returns bool.
	 */
	template<typename T>
	concept HasNotEqual = HasNotEqualWith<T, T>;

	/**
	 * @brief
	 *  The type has a greater than or equal operator that returns bool.
	 */
	template<typename T>
	concept HasGreaterThanEqual = HasGreaterThanEqualWith<T, T>;

	/**
	 * @brief
	 *  The type has a greater than operator that returns bool.
	 */
	template<typename T>
	concept HasGreaterThan = HasGreaterThanWith<T, T>;

	/**
	 * @brief
	 *  The type has a mechanism that can be used by StdExt::equals()
	 *  to evaluate equality.
	 */
	template<typename T>
	concept EqualityComperable = 
		HasEquals<T> ||
		HasThreeWayCompareWith<T>;

	/**
	 * @brief
	 *  The type has a mechanism that can be used by StdExt::compare()
	 *  to compare with a value of same type.
	 */
	template<typename T>
	concept Comperable = 
		HasThreeWayCompareWith<T> ||
		(HasLessThan<T> && HasGreaterThan<T>);

	/**
	 * @brief
	 *  The type has a mechanism that can be used by StdExt::equals()
	 *  to evaluate equality with a value of type with_t.
	 */
	template<typename T, typename with_t>
	concept EqualityComperableWith = 
		HasEqualsWith<T, with_t> ||
		HasThreeWayCompareWith<T, with_t>;

	/**
	 * @brief
	 *  Equality comparison that uses the three-way comparison if the standard operator
	 *  does not return bool.  The result of the three-way comparison is compared with
	 *  zero, so it does not need to be one of the standard ordering types.
	 */
	template<typename left_t, typename right_t>
	static constexpr bool isEqual(const left_t& left, const right_t& right)
	{
		constexpr bool use_operator = HasEqualsWith<const left_t, const right_t>;

		static_assert(
			use_operator || HasThreeWayCompareWith<left_t, right_t>,
			"left_t and right_t must be comperable."
		);

		if constexpr ( use_operator )
			return left == right;
		else
			return ( (left <=> right) == 0 );
	}

	/**
	 * @brief
	 *  Non-equality comparison that uses the three-way comparison if the standard operator
	 *  does not return bool.  The result of the three-way comparison is compared with
	 *  zero, so it does not need to be one of the standard ordering types.
	 */
	template<typename left_t, typename right_t>
	static constexpr bool isNotEqual(const left_t& left, const right_t& right)
	{
		constexpr bool use_operator = HasNotEqualWith<const left_t, const right_t>;

		static_assert(
			use_operator || HasThreeWayCompareWith<left_t, right_t>,
			"left_t and right_t must be comperable."
		);

		if constexpr ( use_operator )
			return left != right;
		else
			return ( (left <=> right) != 0 );
	}

	template<Arithmetic T>
	static constexpr double relativeDifference(T left, T right)
	{
		if (left == right)
			return 0.0;

		const double d_left  = static_cast<double>(left);
		const double d_right = static_cast<double>(right);
		const double d_min   = std::min(d_left, d_right);

		if ( 0.0 == d_min)
			return std::numeric_limits<double>::quiet_NaN();

		return std::abs((d_left - d_right) / d_min);
	}

	/**
	 * @brief
	 *  Tests for approximate equality of left and right.  For floating point types,
	 *  this will pass if the relative error is within the threshold parameter.
	 *  For integral types, this compiles down to a standard equality test.
	 */
	template<Arithmetic left_t, Arithmetic right_t>
	static constexpr bool approxEqual(left_t left, right_t right, float threshold = 0.0001)
	{
		if constexpr (Integral<left_t> && Integral<right_t>)
		{
			return (left == right);
		}
		else if constexpr (Integral<left_t> || Integral<right_t>)
		{
			return approxEqual(
				static_cast<double>(left),
				static_cast<double>(right)
			);
		}
		else
		{
			using float_t = std::common_type_t<left_t, right_t>;
			constexpr float_t zero = static_cast<float_t>(0.0);

			if (left == right)
				return true;

			if (left == zero || right == zero)
				return false;

			if (std::isnan(left) && std::isnan(right))
				return false;

			const float_t relative_error = std::abs((left - right) / std::min<float_t>(left, right));
			return (relative_error <= static_cast<float_t>(threshold));
		}
	}

	/**
	 * @brief
	 *  Runs approximate compare logic for arithmetic types.
	 */
	template<Arithmetic left_t, Arithmetic right_t>
	constexpr auto approxCompare(const left_t& left, const right_t& right)
	{
		if constexpr ( FloatingPoint<left_t> || FloatingPoint<right_t> )
		{
			if ( approxEqual<float64_t>(left, right) )
				return std::partial_ordering::equivalent;
			else
				return left <=> right;
		}
		else
		{
			return left <=> right;
		}
	}

	/**
	 * @brief
	 *  Runs approximate compare logic iteratively on each set of two parameters until it
	 *  finds a pair that are not equal and returns the result of that compare operation.
	 *  If all pairs are equal, zero is returned.
	 */
	template<Arithmetic t_a, std::same_as<t_a> t_b, Arithmetic ...args_t>
	constexpr auto approxCompare(t_a left, const t_b right, args_t ...args)
	{
		static_assert(sizeof...(args) % 2 == 0);

		auto comp_result = approxCompare<t_a>(left, right);

		if ( std::is_neq(comp_result) )
		{
			return comp_result;
		}
		else
		{
			if constexpr ( sizeof...(args) > 0 )
				return approxCompare(args...);
			else
				return 0;
		}
	}

	/**
	 * @brief
	 *  Runs a comparison operation on iteratively on each set of two parameters until it
	 *  finds a pair that are not equal and returns the result of that compare operation.
	 *
	 * @details
	 *  It is noexcept if the three-way comparison of every pair is noexcept.
	 */
	template<typename left_t, typename right_t, typename ...args_t>
	constexpr auto compare(const left_t& left, const right_t& right, const args_t& ...args)
		noexcept( Detail::NothrowPairCompare<left_t, right_t, args_t...> )
	{
		static_assert(sizeof...(args) % 2 == 0, "Agrument count must be a multiple of 2.");
		static_assert( OrderingClass< OrderingResult<left_t, right_t, args_t...> >, "Each pair of types must support ordering.");
		using return_t = OrderingResult<left_t, right_t, args_t...>;


		if constexpr ( 0 == sizeof...(args_t) )
		{
			return static_cast<return_t>(left <=> right);
		}
		else
		{
			const auto comp_result = left <=> right;

			if ( std::is_eq(comp_result) )
			{
				return static_cast<return_t>( compare(args...) );
			}
			
			return static_cast<return_t>(comp_result);
		}
	}
}

#endif // _STD_EXT_COMPARE_H_
