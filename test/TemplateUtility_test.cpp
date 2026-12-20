#include <StdExt/TemplateUtility.h>

using namespace StdExt::TemplateUtility;

#include <array>
#include <tuple>
#include <string>
#include <iostream>
#include <utility>

struct TestPoint { int x; int y; };

using MixedArgs = Args<int, ValueArg<3>, void, ValueArg<'c'>, ValueArg<TestPoint{1, 2}>>;

// Helpers for ValueArg conversions.
struct FromInt { FromInt(int) {} };

consteval bool pickedInt(int) { return true; }
consteval bool pickedInt(double) { return false; }

template<typename value_arg_t>
concept BraceInitsInt = requires { int{value_arg_t()}; };

// Client meta-programming: selecting overloads with concepts.
enum class FirstArg { NotArgs, None, Type, Value };

template<typename T>
consteval FirstArg firstArg() { return FirstArg::NotArgs; }

template<ArgsSpecialization T>
consteval FirstArg firstArg() { return FirstArg::None; }

template<TypeArgAt<0> T>
consteval FirstArg firstArg() { return FirstArg::Type; }

template<ValueArgAt<0> T>
consteval FirstArg firstArg() { return FirstArg::Value; }

// Client meta-programming: branching with if constexpr.
template<ArgsSpecialization args_t, size_t index>
consteval size_t valueOrSize()
{
	if constexpr ( args_t::template is_value_at<index> )
		return args_t::template value_at<index>;
	else
		return sizeof(typename args_t::template type_at<index>);
}

// Client meta-programming: walking every argument, of any count.
template<ArgsSpecialization args_t, size_t ...indexes>
consteval size_t countValues(std::index_sequence<indexes...>)
{
	return ( size_t{0} + ... + (args_t::template is_value_at<indexes> ? 1 : 0) );
}

template<ArgsSpecialization args_t>
consteval size_t countValues()
{
	return countValues<args_t>(std::make_index_sequence<args_t::count()>());
}

// Client meta-programming: specializing another template.
template<ArgsSpecialization args_t>
using ArrayFrom = std::array<
	typename args_t::template type_at<0>,
	args_t::template value_at<1>
>;

// Client meta-programming: handling one argument of either kind.
template<ArgType arg_t>
constexpr size_t argSize()
{
	if constexpr ( ValueArgSpecialization<arg_t> )
		return sizeof(arg_t::tmpl_arg);
	else
		return sizeof(typename arg_t::tmpl_arg);
}

// Client meta-programming: handling every argument, whatever its kind.
template<ArgsSpecialization args_t>
constexpr size_t totalSize()
{
	return []<size_t ...i>(std::index_sequence<i...>)
	{
		return ( size_t{0} + ... + argSize<typename args_t::template wrapped_arg_at<i>>() );
	}(std::make_index_sequence<args_t::count()>());
}

// Client meta-programming: selecting overloads with a wrapped argument.
template<typename T>
consteval bool isWrappedType(TypeArg<T>) { return true; }

template<auto val>
consteval bool isWrappedType(ValueArg<val>) { return false; }

// Client meta-programming: detecting which members are valid.
template<typename T, size_t index>
concept HasArgAt = requires { typename T::template arg_at<index>; };

template<typename T, size_t index>
concept HasWrappedArgAt = requires { typename T::template wrapped_arg_at<index>; };

template<typename T, size_t index>
concept HasTypeAt = requires { typename T::template type_at<index>; };

template<typename T, size_t index>
concept HasValueAt = requires { T::template value_at<index>; };

template<typename T, size_t index>
concept HasValueTypeAt = requires { typename T::template value_type_at<index>; };

void testTemplateUtility()
{
	// Type or value at an index.
	static_assert( MixedArgs::count() == 5 );
	static_assert( MixedArgs::is_type_at<0> && !MixedArgs::is_value_at<0> );
	static_assert( !MixedArgs::is_type_at<1> && MixedArgs::is_value_at<1> );
	static_assert( MixedArgs::is_type_at<2> && !MixedArgs::is_value_at<2> );
	static_assert( !MixedArgs::is_type_at<5> && !MixedArgs::is_value_at<5> );
	static_assert( !Args<>::is_type_at<0> && !Args<>::is_value_at<0> );

	// What the type or value is.
	static_assert( std::is_same_v<MixedArgs::type_at<0>, int> );
	static_assert( std::is_same_v<MixedArgs::type_at<2>, void> );
	static_assert( MixedArgs::value_at<1> == 3 );
	static_assert( MixedArgs::value_at<3> == 'c' );
	static_assert( MixedArgs::value_at<4>.y == 2 );
	static_assert( std::is_same_v<MixedArgs::value_type_at<1>, int> );
	static_assert( std::is_same_v<MixedArgs::value_type_at<3>, char> );
	static_assert( std::is_same_v<MixedArgs::value_type_at<4>, TestPoint> );
	static_assert( std::is_same_v<MixedArgs::arg_at<0>, int> );
	static_assert( std::is_same_v<MixedArgs::arg_at<1>, ValueArg<3>> );

	// Members that don't apply to an argument can be detected, not just rejected.
	static_assert( HasArgAt<MixedArgs, 0> && HasArgAt<MixedArgs, 1> && !HasArgAt<MixedArgs, 5> );
	static_assert( HasTypeAt<MixedArgs, 0> && !HasTypeAt<MixedArgs, 1> && !HasTypeAt<MixedArgs, 5> );
	static_assert( !HasValueAt<MixedArgs, 0> && HasValueAt<MixedArgs, 1> && !HasValueAt<MixedArgs, 5> );
	static_assert( !HasValueTypeAt<MixedArgs, 0> && HasValueTypeAt<MixedArgs, 1> && !HasValueTypeAt<MixedArgs, 5> );
	static_assert( !HasArgAt<Args<>, 0> && !HasTypeAt<Args<>, 0> && !HasValueAt<Args<>, 0> );

	// Identifying specializations.
	static_assert( ArgsSpecialization<Args<>> );
	static_assert( ArgsSpecialization<Args<int>> );
	static_assert( ArgsSpecialization<MixedArgs> );
	static_assert( !ArgsSpecialization<int> );
	static_assert( !ArgsSpecialization<std::tuple<int>> );
	static_assert( !ArgsSpecialization<ValueArg<3>> );
	static_assert( !ArgsSpecialization<const Args<int>> );
	static_assert( !ArgsSpecialization<Args<int>&> );
	static_assert( ValueArgSpecialization<ValueArg<3>> );
	static_assert( !ValueArgSpecialization<int> );
	static_assert( !ValueArgSpecialization<Args<ValueArg<3>>> );
	static_assert( !ValueArgSpecialization<const ValueArg<3>> );
	static_assert( ArgType<TypeArg<int>> );
	static_assert( ArgType<TypeArg<void>> );
	static_assert( ArgType<ValueArg<3>> );
	static_assert( ArgType<ValueArg<TestPoint{1, 2}>> );
	static_assert( !ArgType<int> );
	static_assert( !ArgType<Args<TypeArg<int>>> );
	static_assert( !ArgType<const TypeArg<int>> );
	static_assert( !ArgType<ValueArg<3>&> );

	// Arguments can specialize another template, as shown in the documentation of Args.
	{
		using ArrayArgs = Args<int, ValueArg<3>>;

		static_assert( std::is_same_v<
			std::array<ArrayArgs::type_at<0>, ArrayArgs::value_at<1>>,
			std::array<int, 3>
		> );
		static_assert( std::is_same_v<ArrayFrom<ArrayArgs>, std::array<int, 3>> );
	}

	// Arguments can be handled without knowing which are types and which are values.
	static_assert( totalSize<Args<>>() == 0 );
	static_assert( totalSize<Args<int, ValueArg<'c'>, double>>() == sizeof(int) + sizeof(char) + sizeof(double) );
	static_assert( totalSize<Args<ValueArg<'c'>, int>>() == sizeof(char) + sizeof(int) );

	// Wrapped arguments are TypeArg for types and ValueArg for values.
	{
		using args_t = Args<int, ValueArg<3>, std::string, void, int&>;

		static_assert( std::is_same_v<args_t::wrapped_arg_at<0>, TypeArg<int>> );
		static_assert( std::is_same_v<args_t::wrapped_arg_at<1>, ValueArg<3>> );
		static_assert( std::is_same_v<args_t::wrapped_arg_at<2>, TypeArg<std::string>> );
		static_assert( std::is_same_v<args_t::wrapped_arg_at<3>, TypeArg<void>> );
		static_assert( std::is_same_v<args_t::wrapped_arg_at<4>, TypeArg<int&>> );
		static_assert( std::is_same_v<args_t::wrapped_arg_at<0>::tmpl_arg, int> );
		static_assert( args_t::wrapped_arg_at<1>::tmpl_arg == 3 );
		static_assert( ArgType<args_t::wrapped_arg_at<0>> && ArgType<args_t::wrapped_arg_at<1>> );
		static_assert( HasWrappedArgAt<args_t, 4> && !HasWrappedArgAt<args_t, 5> && !HasWrappedArgAt<Args<>, 0> );

		static_assert( isWrappedType(args_t::wrapped_arg_at<0>()) );
		static_assert( !isWrappedType(args_t::wrapped_arg_at<1>()) );
		static_assert( isWrappedType(args_t::wrapped_arg_at<3>()) );
		static_assert( isWrappedType(args_t::wrapped_arg_at<4>()) );
	}

	// A TypeArg given as an argument is a type like any other, so it is wrapped too.
	static_assert( Args<TypeArg<int>>::is_type_at<0> );
	static_assert( std::is_same_v<Args<TypeArg<int>>::type_at<0>, TypeArg<int>> );
	static_assert( std::is_same_v<Args<TypeArg<int>>::wrapped_arg_at<0>, TypeArg<TypeArg<int>>> );

	// Args holds no data, whatever its arguments.
	static_assert( std::is_empty_v<Args<>> );
	static_assert( std::is_empty_v<MixedArgs> );

	// Concatenation works with const operands and empty lists.
	{
		constexpr Args<int> const_args{};

		static_assert( std::is_same_v<Args<int, float>, decltype(const_args + Args<float>())> );
		static_assert( std::is_same_v<Args<int>, decltype(Args<>() + Args<int>())> );
		static_assert( std::is_same_v<Args<int>, decltype(Args<int>() + Args<>())> );
		static_assert( std::is_same_v<Args<>, decltype(Args<>() + Args<>())> );
	}

	// Concepts for an argument's kind.
	static_assert( TypeArgAt<MixedArgs, 0> && !TypeArgAt<MixedArgs, 1> && !TypeArgAt<MixedArgs, 5> );
	static_assert( !ValueArgAt<MixedArgs, 0> && ValueArgAt<MixedArgs, 1> && !ValueArgAt<MixedArgs, 5> );
	static_assert( !TypeArgAt<int, 0> && !ValueArgAt<int, 0> );

	// Client meta-programs.
	static_assert( firstArg<int>() == FirstArg::NotArgs );
	static_assert( firstArg<std::tuple<int>>() == FirstArg::NotArgs );
	static_assert( firstArg<Args<>>() == FirstArg::None );
	static_assert( firstArg<Args<int, ValueArg<3>>>() == FirstArg::Type );
	static_assert( firstArg<Args<ValueArg<3>, int>>() == FirstArg::Value );

	static_assert( valueOrSize<Args<int, ValueArg<size_t{3}>>, 0>() == sizeof(int) );
	static_assert( valueOrSize<Args<int, ValueArg<size_t{3}>>, 1>() == 3 );

	static_assert( countValues<Args<>>() == 0 );
	static_assert( countValues<Args<int, float>>() == 0 );
	static_assert( countValues<MixedArgs>() == 3 );

	// Equality.
	static_assert( Args<>() == Args<>() );
	static_assert( Args<int, float>() == Args<int, float>() );
	static_assert( MixedArgs() == MixedArgs() );
	static_assert( Args<int, ValueArg<3>>() == Args<int, ValueArg<3>>() );

	static_assert( !(Args<int>() == Args<float>()) );
	static_assert( !(Args<>() == Args<int>()) );
	static_assert( !(Args<int>() == Args<int, float>()) );
	static_assert( !(Args<int, float>() == Args<float, int>()) );
	static_assert( !(Args<ValueArg<1>>() == Args<ValueArg<2>>()) );
	static_assert( !(Args<int>() == Args<ValueArg<1>>()) );
	static_assert( !(Args<int, ValueArg<1>>() == Args<int, ValueArg<2>>()) );
	static_assert( !(Args<ValueArg<1>>() == Args<ValueArg<1u>>()) );

	static_assert( Args<int>() != Args<float>() );
	static_assert( !(Args<int>() != Args<int>()) );

	// Equality gives the same answer whatever the const-ness of the operands.
	{
		constexpr Args<int> const_int{};
		constexpr Args<float> const_float{};
		Args<int> mutable_int{};
		Args<float> mutable_float{};

		static_assert( const_int == const_int );
		static_assert( !(const_int == const_float) );
		static_assert( const_int == mutable_int );
		static_assert( mutable_int == const_int );
		static_assert( mutable_int == mutable_int );
		static_assert( !(mutable_int == mutable_float) );
		static_assert( !(const_int == mutable_float) );
		static_assert( !(mutable_float == const_int) );
	}

	// ValueArg equality.
	static_assert( ValueArg<3>() == ValueArg<3>() );
	static_assert( ValueArg<TestPoint{1, 2}>() == ValueArg<TestPoint{1, 2}>() );

	static_assert( !(ValueArg<3>() == ValueArg<4>()) );
	static_assert( !(ValueArg<3>() == ValueArg<3u>()) );
	static_assert( !(ValueArg<3u>() == ValueArg<3>()) );
	static_assert( !(ValueArg<3>() == ValueArg<3.0>()) );
	static_assert( !(ValueArg<TestPoint{1, 2}>() == ValueArg<TestPoint{1, 3}>()) );
	static_assert( !(ValueArg<TestPoint{3, 3}>() == ValueArg<3>()) );

	static_assert( ValueArg<3>() != ValueArg<3u>() );
	static_assert( !(ValueArg<3>() != ValueArg<3>()) );

	{
		constexpr ValueArg<3> const_three{};
		constexpr ValueArg<3u> const_unsigned_three{};
		ValueArg<3> mutable_three{};
		ValueArg<3u> mutable_unsigned_three{};

		static_assert( const_three == const_three );
		static_assert( const_three == mutable_three );
		static_assert( mutable_three == const_three );
		static_assert( mutable_three == mutable_three );
		static_assert( !(const_three == const_unsigned_three) );
		static_assert( !(const_three == mutable_unsigned_three) );
		static_assert( !(mutable_unsigned_three == const_three) );
		static_assert( !(mutable_three == mutable_unsigned_three) );
	}

	// ValueArg conversion to the wrapped value.
	static_assert( std::is_empty_v<ValueArg<3>> );
	static_assert( static_cast<int>(ValueArg<3>()) == 3 );
	static_assert( static_cast<TestPoint>(ValueArg<TestPoint{1, 2}>()).y == 2 );
	static_assert( std::convertible_to<ValueArg<3>, int> );
	static_assert( std::convertible_to<ValueArg<3>, double> );
	static_assert( !std::convertible_to<ValueArg<3>, FromInt> );
	static_assert( ValueArg<3>() + 1 == 4 );
	static_assert( ValueArg<3>() + ValueArg<4>() == 7 );
	static_assert( pickedInt(ValueArg<3>()) );
	static_assert( !pickedInt(ValueArg<3.5>()) );
	static_assert( ValueArg<true>() ? true : false );
	static_assert( BraceInitsInt<ValueArg<3>> );
	static_assert( !BraceInitsInt<ValueArg<3.5>> );

	// Comparing to a plain value compares the value, not the type.
	static_assert( ValueArg<3>() == 3 );
	static_assert( 3 == ValueArg<3>() );
	static_assert( ValueArg<3>() != 4 );

	// Other members keep arguments of both kinds intact.
	static_assert( std::is_same_v<
		Args<int, ValueArg<3>, float>,
		Args<int, ValueArg<3>>::append<float>
	> );

	static_assert( std::is_same_v<
		Args<float, int, ValueArg<3>>,
		Args<int, ValueArg<3>>::prepend<float>
	> );

	static_assert( std::is_same_v<
		Args<int, ValueArg<3>, void>,
		MixedArgs::first_n<3>
	> );

	static_assert( std::is_same_v<
		Args<ValueArg<'c'>, ValueArg<TestPoint{1, 2}>>,
		MixedArgs::last_n<2>
	> );

	static_assert( std::is_same_v<
		Args<int, ValueArg<3>, float>,
		decltype(Args<int, ValueArg<3>>() + Args<float>())
	> );

	static_assert( std::is_same_v<
		Args<int, float, double, int>,
		Args<int, float>::append<double, int>
	> );

	static_assert( std::is_same_v<
		Args<int, float, double, int>,
		Args<double, int>::prepend<int, float>
	> );

	static_assert( std::is_same_v<
		Args<int, float, double, int>,
		decltype(Args<int, float>() + Args<double, int>())
	> );
	
	static_assert( std::is_same_v<
		Args<int, float, double>,
		Args<int, float, double, std::string, bool>::first_n<3>
	> );

	static_assert( std::is_same_v<
		Args<>,
		Args<int, float, double, std::string, bool>::first_n<0>
	> );

	static_assert( std::is_same_v<
		Args<>,
		Args<>::first_n<0>
	> );

	static_assert( std::is_same_v<
		Args<int>,
		Args<int, float, double, std::string, bool>::first_n<1>
	> );

	static_assert( std::is_same_v<
		Args<int, float>,
		Args<int, float>::first_n<2>
	> );

	static_assert( std::is_same_v<
		Args<double, std::string, bool>,
		Args<int, float, double, std::string, bool>::last_n<3>
	> );

	static_assert( std::is_same_v<
		Args<>,
		Args<int, float, double, std::string, bool>::last_n<0>
	> );
}