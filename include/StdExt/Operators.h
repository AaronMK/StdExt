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

	#pragma endregion

	namespace detail
	{
		#pragma region Arithmatic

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

		#pragma endregion


		template<StaticFunctionPointer auto op_func, typename left_t, typename right_t>
		class AssignOpTemplate
		{
		public:
			using left_type  = left_t;
			using right_type = right_t;
			
			using result_type = std::invoke_result_t<decltype(op_func), left_t, right_t>;
			static constexpr bool is_valid = !std::same_as<result_type, InvalidType>;

			constexpr decltype(auto) operator()(left_t&& left, const right_t& right) const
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

		template<StaticFunctionPointer auto op_func, typename left_t, typename right_t>
		class BinaryOpTemplate
		{
		public:
			using left_type  = left_t;
			using right_type = right_t;
			
			using result_type = std::invoke_result_t<decltype(op_func), left_t, right_t>;
			static constexpr bool is_valid = !std::same_as<result_type, InvalidType>;

			constexpr decltype(auto) operator()(const left_t& left, const right_t& right) const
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

		template<StaticFunctionPointer auto op_func, typename T>
		class UnaryOpTemplate
		{
		public:
			using result_type = std::invoke_result_t<decltype(op_func), T>;
			static constexpr bool is_valid = !std::same_as<result_type, InvalidType>;

			constexpr decltype(auto) operator()(T&& val) const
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

	#pragma region Arithmatic

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Plus = detail::BinaryOpTemplate<&detail::plus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Minus = detail::BinaryOpTemplate<&detail::minus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Multiply = detail::BinaryOpTemplate<&detail::multiply_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Divide = detail::BinaryOpTemplate<&detail::divide_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Modulus = detail::BinaryOpTemplate<&detail::modulus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using And = detail::BinaryOpTemplate<&detail::and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseAnd = detail::BinaryOpTemplate<&detail::bitwise_and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Or = detail::BinaryOpTemplate<&detail::or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseOr = detail::BinaryOpTemplate<&detail::bitwise_or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using BitwiseXor = detail::BinaryOpTemplate<&detail::bitwise_xor_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ShiftLeft = detail::BinaryOpTemplate<&detail::shift_left_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ShiftRight = detail::BinaryOpTemplate<&detail::shift_right_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using ThreeWayCompare = detail::BinaryOpTemplate<&detail::three_way_compare_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using LessThan = detail::BinaryOpTemplate<&detail::less_than_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using LessThanEqual = detail::BinaryOpTemplate<&detail::less_than_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Equal = detail::BinaryOpTemplate<&detail::equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using NotEqual = detail::BinaryOpTemplate<&detail::not_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using GreaterThanEqual = detail::BinaryOpTemplate<&detail::greater_than_equal_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using GreaterThan = detail::BinaryOpTemplate<&detail::greater_than_impl<left_t, right_t>, left_t, right_t>;

	#pragma endregion

	#pragma region Assignment

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using Assign = detail::AssignOpTemplate<&detail::assign_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignPlus = detail::AssignOpTemplate<&detail::assign_plus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignMinus = detail::AssignOpTemplate<&detail::assign_minus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignMultiply = detail::AssignOpTemplate<&detail::assign_multiply_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignDivide = detail::AssignOpTemplate<&detail::assign_divide_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseAnd = detail::AssignOpTemplate<&detail::assign_bitwise_and_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseOr = detail::AssignOpTemplate<&detail::assign_bitwise_or_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignBitwiseXor = detail::AssignOpTemplate<&detail::assign_bitwise_xor_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignModulus = detail::AssignOpTemplate<&detail::assign_modulus_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignShiftLeft = detail::AssignOpTemplate<&detail::assign_shift_left_impl<left_t, right_t>, left_t, right_t>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename left_t, typename right_t = left_t>
	using AssignShiftRight = detail::AssignOpTemplate<&detail::assign_shift_right_impl<left_t, right_t>, left_t, right_t>;

	#pragma endregion

	#pragma region Unary

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PrefixIncrement = detail::UnaryOpTemplate<&detail::prefix_increment_impl<T>, T>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PostfixIncrement = detail::UnaryOpTemplate<&detail::postfix_increment_impl<T>, T>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PrefixDecrement = detail::UnaryOpTemplate<&detail::prefix_decrement_impl<T>, T>;

	/**
	 * @ingroup Operator_Functors
	 */
	template<typename T>
	using PostfixDecrement = detail::UnaryOpTemplate<&detail::postfix_decrement_impl<T>, T>;

	#pragma endregion
}

#endif // _STD_EXT_OPERATORS_H_