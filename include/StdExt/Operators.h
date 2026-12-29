/**
 * @defgroup Operator_Functors Operator Functors
 * 
 * @brief
 *  Functor types implementing operators, with additional functionality to corresponding classes
 *  in the standard library.
 * 
 * @details
 *  These type take the types of the operands on which they will run as template parameters, and
 *  can accept different type for the left and right sides.  
 *
 *  Providing types that are not valid for operator will not generate a compile error, but the
 *  specialized type not contain the call operator.  Its <i>is_valid</i> is a constexpr field
 *  that is true when the types would be valid for the operator.
 */

#ifndef _STD_EXT_OPERATORS_H_
#define _STD_EXT_OPERATORS_H_

#include "Type.h"
#include "Callable.h"

#include <functional>
#include <utility>
#include <type_traits>

namespace StdExt
{
	#pragma region Concepts

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the + operator,
	 *  which is the requirement for Plus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasPlusWith = requires (const left_t& left, const right_t& right)
	{
		left + right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the - operator,
	 *  which is the requirement for Minus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasMinusWith = requires (const left_t& left, const right_t& right)
	{
		left - right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the * operator,
	 *  which is the requirement for Multiply<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasMultiplyWith = requires (const left_t& left, const right_t& right)
	{
		left * right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the / operator,
	 *  which is the requirement for Divide<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasDivideWith = requires (const left_t& left, const right_t& right)
	{
		left / right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the % operator,
	 *  which is the requirement for Modulus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasModulusWith = requires (const left_t& left, const right_t& right)
	{
		left % right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the && operator,
	 *  which is the requirement for And<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAndWith = requires (const left_t& left, const right_t& right)
	{
		left && right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the || operator,
	 *  which is the requirement for Or<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasOrWith = requires (const left_t& left, const right_t& right)
	{
		left || right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the & operator,
	 *  which is the requirement for BitwiseAnd<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasBitwiseAndWith = requires (const left_t& left, const right_t& right)
	{
		left & right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the | operator,
	 *  which is the requirement for BitwiseOr<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasBitwiseOrWith = requires (const left_t& left, const right_t& right)
	{
		left | right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the ^ operator,
	 *  which is the requirement for BitwiseXor<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasBitwiseXorWith = requires (const left_t& left, const right_t& right)
	{
		left ^ right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the << operator,
	 *  which is the requirement for ShiftLeft<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasShiftLeftWith = requires (const left_t& left, const right_t& right)
	{
		left << right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the >> operator,
	 *  which is the requirement for ShiftRight<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasShiftRightWith = requires (const left_t& left, const right_t& right)
	{
		left >> right;
	};

	/**
	 * @brief
	 *  Passes if a const left_t and a const right_t can be operands of the <=> operator,
	 *  which is the requirement for ThreeWayCompare<left_t, right_t> to be valid.
	 *
	 * @details
	 *  Only the legality of the expression is tested.  The result can be of any type,
	 *  not just one of the standard ordering types.  Constrain the result separately
	 *  (for example with OrderingClass) when an ordering type is needed.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasThreeWayCompareWith = requires (const left_t& left, const right_t& right)
	{
		left <=> right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the = operator,
	 *  which is the requirement for Assign<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignWith = requires (left_t& left, const right_t& right)
	{
		left = right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the += operator,
	 *  which is the requirement for AssignPlus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignPlusWith = requires (left_t& left, const right_t& right)
	{
		left += right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the -= operator,
	 *  which is the requirement for AssignMinus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignMinusWith = requires (left_t& left, const right_t& right)
	{
		left -= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the *= operator,
	 *  which is the requirement for AssignMultiply<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignMultiplyWith = requires (left_t& left, const right_t& right)
	{
		left *= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the /= operator,
	 *  which is the requirement for AssignDivide<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignDivideWith = requires (left_t& left, const right_t& right)
	{
		left /= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the %= operator,
	 *  which is the requirement for AssignModulus<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignModulusWith = requires (left_t& left, const right_t& right)
	{
		left %= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the &= operator,
	 *  which is the requirement for AssignBitwiseAnd<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignBitwiseAndWith = requires (left_t& left, const right_t& right)
	{
		left &= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the |= operator,
	 *  which is the requirement for AssignBitwiseOr<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignBitwiseOrWith = requires (left_t& left, const right_t& right)
	{
		left |= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the ^= operator,
	 *  which is the requirement for AssignBitwiseXor<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignBitwiseXorWith = requires (left_t& left, const right_t& right)
	{
		left ^= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the <<= operator,
	 *  which is the requirement for AssignShiftLeft<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignShiftLeftWith = requires (left_t& left, const right_t& right)
	{
		left <<= right;
	};

	/**
	 * @brief
	 *  Passes if a right_t can be applied to a left_t with the >>= operator,
	 *  which is the requirement for AssignShiftRight<left_t, right_t> to be valid.
	 */
	template<typename left_t, typename right_t = left_t>
	concept HasAssignShiftRightWith = requires (left_t& left, const right_t& right)
	{
		left >>= right;
	};

	/**
	 * @brief
	 *  Passes if T supports the prefix ++ operator, which is the
	 *  requirement for PrefixIncrement<T> to be valid.
	 */
	template<typename T>
	concept HasPrefixIncrement = requires (T& v)
	{
		++v;
	};

	/**
	 * @brief
	 *  Passes if T supports the postfix ++ operator, which is the
	 *  requirement for PostfixIncrement<T> to be valid.
	 */
	template<typename T>
	concept HasPostfixIncrement = requires (T& v)
	{
		v++;
	};

	/**
	 * @brief
	 *  Passes if T supports the prefix -- operator, which is the
	 *  requirement for PrefixDecrement<T> to be valid.
	 */
	template<typename T>
	concept HasPrefixDecrement = requires (T& v)
	{
		--v;
	};

	/**
	 * @brief
	 *  Passes if T supports the postfix -- operator, which is the
	 *  requirement for PostfixDecrement<T> to be valid.
	 */
	template<typename T>
	concept HasPostfixDecrement = requires (T& v)
	{
		v--;
	};

	/**
	 * @brief
	 *  Passes if a const T supports the unary - operator and T is neither an unsigned
	 *  integral type nor bool, which is the requirement for Negate<T> to be valid.
	 *
	 * @details
	 *  Unsigned integers and bool are excluded even though the language accepts them,
	 *  because negating them does not produce a negative value of their own type:
	 *  unsigned values wrap around and bool is promoted to int.
	 */
	template<typename T>
	concept HasNegate =
		!Unsigned<std::remove_cvref_t<T>> && !std::same_as<bool, std::remove_cvref_t<T>> &&
		requires (const T& v)
		{
			-v;
		};

	/**
	 * @brief
	 *  Passes if a const T supports the ! operator, which is the
	 *  requirement for Not<T> to be valid.
	 */
	template<typename T>
	concept HasNot = requires (const T& v)
	{
		!v;
	};

	/**
	 * @brief
	 *  Passes if a const T supports the ~ operator and T is not bool, which is the
	 *  requirement for BitwiseNot<T> to be valid.
	 *
	 * @details
	 *  bool is excluded even though the language accepts it, because it is promoted
	 *  to int, making ~true equal to -2 instead of false.  Use Not for bool.
	 */
	template<typename T>
	concept HasBitwiseNot =
		!std::same_as<bool, std::remove_cvref_t<T>> &&
		requires (const T& v)
		{
			~v;
		};

	#pragma endregion

	namespace Detail
	{
		#pragma region Arithmetic

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) plus_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasPlusWith<left_t, right_t> )
				return left + right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) minus_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasMinusWith<left_t, right_t> )
				return left - right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) multiply_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasMultiplyWith<left_t, right_t> )
				return left * right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) divide_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasDivideWith<left_t, right_t> )
				return left / right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) modulus_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasModulusWith<left_t, right_t> )
				return left % right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) and_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasAndWith<left_t, right_t> )
				return left && right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) bitwise_and_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasBitwiseAndWith<left_t, right_t> )
				return left & right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) or_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasOrWith<left_t, right_t> )
				return left || right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) bitwise_or_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasBitwiseOrWith<left_t, right_t> )
				return left | right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) bitwise_xor_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasBitwiseXorWith<left_t, right_t> )
				return left ^ right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) shift_left_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasShiftLeftWith<left_t, right_t> )
				return left << right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) shift_right_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasShiftRightWith<left_t, right_t> )
				return left >> right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) three_way_compare_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( HasThreeWayCompareWith<left_t, right_t> )
				return left <=> right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) less_than_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L < R; } )
				return left < right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) less_than_equal_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L <= R; } )
				return left <= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) equal_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L == R; } )
				return left == right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) not_equal_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L != R; } )
				return left != right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) greater_than_equal_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L >= R; } )
				return left >= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) greater_than_impl(const left_t& left, const right_t& right)
		{
			if constexpr ( requires (left_t L, right_t R) { L > R; } )
				return left > right;
			else
				return InvalidType();
		}

		#pragma endregion

		#pragma region Assignment

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignWith<left_t, right_t> )
				return left = right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_plus_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignPlusWith<left_t, right_t> )
				return left += right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_minus_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignMinusWith<left_t, right_t> )
				return left -= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_multiply_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignMultiplyWith<left_t, right_t> )
				return left *= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_divide_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignDivideWith<left_t, right_t> )
				return left /= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_modulus_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignModulusWith<left_t, right_t> )
				return left %= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_bitwise_and_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignBitwiseAndWith<left_t, right_t> )
				return left &= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_bitwise_or_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignBitwiseOrWith<left_t, right_t> )
				return left |= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_bitwise_xor_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignBitwiseXorWith<left_t, right_t> )
				return left ^= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_shift_left_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignShiftLeftWith<left_t, right_t> )
				return left <<= right;
			else
				return InvalidType();
		}

		template<typename left_t, typename right_t>
		static constexpr decltype(auto) assign_shift_right_impl(left_t&& left, const right_t& right)
		{
			if constexpr ( HasAssignShiftRightWith<left_t, right_t> )
				return left >>= right;
			else
				return InvalidType();
		}

		#pragma endregion

		#pragma region Unary

		template<typename T>
		static constexpr decltype(auto) prefix_increment_impl(T&& val)
		{
			if constexpr ( HasPrefixIncrement<T> )
				return ++val;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) postfix_increment_impl(T&& val)
		{
			if constexpr ( HasPostfixIncrement<T> )
				return val++;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) prefix_decrement_impl(T&& val)
		{
			if constexpr ( HasPrefixDecrement<T> )
				return --val;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) postfix_decrement_impl(T&& val)
		{
			if constexpr ( HasPostfixDecrement<T> )
				return val--;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) negate_impl(const T& val)
		{
			if constexpr ( HasNegate<T> )
				return -val;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) not_impl(const T& val)
		{
			if constexpr ( HasNot<T> )
				return !val;
			else
				return InvalidType();
		}

		template<typename T>
		static constexpr decltype(auto) bitwise_not_impl(const T& val)
		{
			if constexpr ( HasBitwiseNot<T> )
				return ~val;
			else
				return InvalidType();
		}

		#pragma endregion


		/**
		 * @internal
		 * @brief
		 *  Functor for a binary operator implemented by op_func.
		 *
		 * @tparam mutating
		 *  True for operators that modify their left operand, such as the assignment
		 *  operators, which take the left operand as left_t&&.  Otherwise the left
		 *  operand is taken as const left_t&.
		 */
		template<StaticFunctionPointer auto op_func, typename left_t, typename right_t, bool mutating = false>
		class BinaryOpTemplate
		{
			using left_param_t = std::conditional_t<mutating, left_t&&, const left_t&>;

		public:
			using left_type  = left_t;
			using right_type = right_t;

			using result_type = std::invoke_result_t<decltype(op_func), left_t, right_t>;
			static constexpr bool is_valid = !std::same_as<result_type, InvalidType>;

			constexpr decltype(auto) operator()(left_param_t left, const right_t& right) const
				requires (is_valid)
			{
				return std::invoke(op_func, left, right);
			}

			template<typename return_t, typename in_left_t, typename in_right_t>
			constexpr operator CallablePtr<return_t(in_left_t, in_right_t)>() const
				requires (is_valid)
			{
				static_assert( CallableWith<decltype(op_func), return_t, in_left_t, in_right_t> );

				CallablePtr<return_t(in_left_t, in_right_t)> ret;
				ret.template bind<op_func>();

				return ret;
			}
		};

		/**
		 * @internal
		 * @brief
		 *  Functor for a binary operator that modifies its left operand, such as
		 *  the assignment operators.
		 */
		template<StaticFunctionPointer auto op_func, typename left_t, typename right_t>
		using AssignOpTemplate = BinaryOpTemplate<op_func, left_t, right_t, true>;

		/**
		 * @internal
		 * @brief
		 *  Functor for a unary operator implemented by op_func.
		 *
		 * @tparam mutating
		 *  True for operators that modify their operand, such as increment and
		 *  decrement, which take the operand as T&&.  Otherwise the operand is
		 *  taken as const T&.
		 */
		template<StaticFunctionPointer auto op_func, typename T, bool mutating = false>
		class UnaryOpTemplate
		{
			using param_t = std::conditional_t<mutating, T&&, const T&>;

		public:
			using result_type = std::invoke_result_t<decltype(op_func), T>;
			static constexpr bool is_valid = !std::same_as<result_type, InvalidType>;

			constexpr decltype(auto) operator()(param_t val) const
				requires (is_valid)
			{
				return std::invoke(op_func, val);
			}

			template<typename return_t, typename in_t>
			constexpr operator CallablePtr<return_t(in_t)>() const
				requires (is_valid)
			{
				static_assert( CallableWith<decltype(op_func), return_t, in_t> );

				CallablePtr<return_t(in_t)> ret;
				ret.template bind<op_func>();

				return ret;
			}
		};
	}

	#pragma region Arithmetic

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Plus = Detail::BinaryOpTemplate<&Detail::plus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Minus = Detail::BinaryOpTemplate<&Detail::minus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Multiply = Detail::BinaryOpTemplate<&Detail::multiply_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Divide = Detail::BinaryOpTemplate<&Detail::divide_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Modulus = Detail::BinaryOpTemplate<&Detail::modulus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using And = Detail::BinaryOpTemplate<&Detail::and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseAnd = Detail::BinaryOpTemplate<&Detail::bitwise_and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Or = Detail::BinaryOpTemplate<&Detail::or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseOr = Detail::BinaryOpTemplate<&Detail::bitwise_or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseXor = Detail::BinaryOpTemplate<&Detail::bitwise_xor_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ShiftLeft = Detail::BinaryOpTemplate<&Detail::shift_left_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ShiftRight = Detail::BinaryOpTemplate<&Detail::shift_right_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ThreeWayCompare = Detail::BinaryOpTemplate<&Detail::three_way_compare_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using LessThan = Detail::BinaryOpTemplate<&Detail::less_than_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using LessThanEqual = Detail::BinaryOpTemplate<&Detail::less_than_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Equal = Detail::BinaryOpTemplate<&Detail::equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using NotEqual = Detail::BinaryOpTemplate<&Detail::not_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using GreaterThanEqual = Detail::BinaryOpTemplate<&Detail::greater_than_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using GreaterThan = Detail::BinaryOpTemplate<&Detail::greater_than_impl<left_t, right_t>, left_t, right_t>;

	#pragma endregion

	#pragma region Assignment

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Assign = Detail::AssignOpTemplate<&Detail::assign_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignPlus = Detail::AssignOpTemplate<&Detail::assign_plus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignMinus = Detail::AssignOpTemplate<&Detail::assign_minus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignMultiply = Detail::AssignOpTemplate<&Detail::assign_multiply_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignDivide = Detail::AssignOpTemplate<&Detail::assign_divide_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseAnd = Detail::AssignOpTemplate<&Detail::assign_bitwise_and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseOr = Detail::AssignOpTemplate<&Detail::assign_bitwise_or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseXor = Detail::AssignOpTemplate<&Detail::assign_bitwise_xor_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignModulus = Detail::AssignOpTemplate<&Detail::assign_modulus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignShiftLeft = Detail::AssignOpTemplate<&Detail::assign_shift_left_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignShiftRight = Detail::AssignOpTemplate<&Detail::assign_shift_right_impl<left_t, right_t>, left_t, right_t>;

	#pragma endregion

	#pragma region Unary

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PrefixIncrement = Detail::UnaryOpTemplate<&Detail::prefix_increment_impl<T>, T, true>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PostfixIncrement = Detail::UnaryOpTemplate<&Detail::postfix_increment_impl<T>, T, true>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PrefixDecrement = Detail::UnaryOpTemplate<&Detail::prefix_decrement_impl<T>, T, true>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PostfixDecrement = Detail::UnaryOpTemplate<&Detail::postfix_decrement_impl<T>, T, true>;

	/**
	 * @ingroup Operator_Functors
	 *
	 * @brief
	 *  Unary - operator.  Not valid for unsigned integral types or bool.  See HasNegate.
	 */
	template<typename T>
	using Negate = Detail::UnaryOpTemplate<&Detail::negate_impl<T>, T>;

	/**
	 * @ingroup Operator_Functors
	 *
	 * @brief
	 *  Logical ! operator.
	 */
	template<typename T>
	using Not = Detail::UnaryOpTemplate<&Detail::not_impl<T>, T>;

	/**
	 * @ingroup Operator_Functors
	 *
	 * @brief
	 *  Bitwise ~ operator.  Not valid for bool.  See HasBitwiseNot.
	 */
	template<typename T>
	using BitwiseNot = Detail::UnaryOpTemplate<&Detail::bitwise_not_impl<T>, T>;

	#pragma endregion
}

#endif // _STD_EXT_OPERATORS_H_