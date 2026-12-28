#include <StdExt/Compare.h>
#include <StdExt/Test/Test.h>

#include <stdexcept>
#include <string>

using namespace StdExt;

class TestNoComp
{
private:
	int A;
	int B;

public:
	TestNoComp()
		: A(0), B(0)
	{
	}
};

class TestDefaultStrongComp
{
private:
	int A;
	int B;

public:
	TestDefaultStrongComp()
		: A(0), B(0)
	{
	}

	constexpr auto operator<=>(const TestDefaultStrongComp&) const = default;
};

class TestWeakCompWithEquality
{
private:
	int A;
	int B;

public:
	consteval TestWeakCompWithEquality()
		: A(0), B(0)
	{
	}

	constexpr TestWeakCompWithEquality(int _A, int _B)
		: A(_A), B(_B)
	{
	}

	constexpr std::weak_ordering operator<=>(const TestWeakCompWithEquality& other) const
	{
		return std::weak_ordering(A <=> other.A);
	}

	constexpr bool operator==(const TestWeakCompWithEquality& other) const
	{
		return A == other.A;
	}
};

class TestWeakCompNoEquality
{
private:
	int A;
	int B;

public:
	consteval TestWeakCompNoEquality()
		: A(0), B(0)
	{
	}

	constexpr TestWeakCompNoEquality(int _A, int _B)
		: A(_A), B(_B)
	{
	}

	constexpr std::weak_ordering operator<=>(const TestWeakCompNoEquality& other) const
	{
		return std::weak_ordering(A <=> other.A);
	}
};

class TestPartialCompDefault
{
private:
	int         A;
	float       B;
	std::string C;

public:
	consteval TestPartialCompDefault()
		: A(0), B(0.0f)
	{
	}

	constexpr TestPartialCompDefault(int _A, float _B)
		: A(_A), B(_B)
	{
	}

	constexpr auto operator<=>(const TestPartialCompDefault& other) const = default;
};

/**
 * Has a three-way comparison whose result is not one of the standard ordering types.
 */
struct IntThreeWay
{
	int value = 0;

	constexpr int operator<=>(const IntThreeWay& other) const
	{
		return value - other.value;
	}
};

/**
 * Has an equality operator that can only be used on non-const values.
 */
struct NonConstEquality
{
	int value = 0;

	constexpr bool operator==(NonConstEquality& other)
	{
		return value == other.value;
	}

	constexpr std::strong_ordering operator<=>(const NonConstEquality& other) const
	{
		return value <=> other.value;
	}
};

/**
 * Has a three-way comparison that is not noexcept, and throws if the values are equal.
 */
struct ThrowingCompare
{
	int value = 0;

	std::strong_ordering operator<=>(const ThrowingCompare& other) const
	{
		if (value == other.value)
			throw std::runtime_error("Equal values compared.");

		return value <=> other.value;
	}
};

void testCompare()
{
	static_assert(  HasThreeWayCompareWith<std::string> );
	static_assert(  HasThreeWayCompareWith<TestDefaultStrongComp> );
	static_assert( !HasThreeWayCompareWith<TestNoComp> );
	static_assert( !HasThreeWayCompareWith<std::string, float> );

	// Legality of <=> is what matters, not whether the result is an ordering type.
	static_assert(  HasThreeWayCompareWith<IntThreeWay> );
	static_assert( !OrderingClass<std::compare_three_way_result_t<IntThreeWay>> );
	static_assert(  EqualityComperable<IntThreeWay> );
	static_assert(  Comperable<IntThreeWay> );

	// IntThreeWay has no operator==, so isEqual and isNotEqual compare the result of
	// <=> with zero.  The language does the same for the ordering operators.
	static_assert(  isEqual(IntThreeWay{1}, IntThreeWay{1}) );
	static_assert( !isEqual(IntThreeWay{1}, IntThreeWay{2}) );
	static_assert(  isNotEqual(IntThreeWay{1}, IntThreeWay{2}) );
	static_assert(  (IntThreeWay{1} < IntThreeWay{2}) );
	static_assert( !(IntThreeWay{1} > IntThreeWay{2}) );

	// The operator== here cannot be used on const values, so <=> is used instead.
	static_assert(  isEqual(NonConstEquality{1}, NonConstEquality{1}) );
	static_assert(  isNotEqual(NonConstEquality{1}, NonConstEquality{2}) );

	static_assert(  OrderingClass<std::weak_ordering> );
	static_assert(  OrderingClass<std::partial_ordering> );
	static_assert(  OrderingClass<std::strong_ordering> );
	static_assert( !OrderingClass<int> );
	static_assert( !OrderingClass<std::string> );

	static_assert(
		std::same_as<
			std::compare_three_way_result_t<TestPartialCompDefault>,
			UniformOrderingResult<int, float, std::string>
		>
	);

	static_assert( std::same_as<UniformOrderingResult<int>, std::strong_ordering> );
	static_assert( std::same_as<UniformOrderingResult<std::string, int>, std::strong_ordering> );
	static_assert( std::same_as<UniformOrderingResult<int, float>, std::partial_ordering> );

	// Each pair is compared, so pairs of differing types combine their categories.
	static_assert( std::same_as<OrderingResult<int, int>, std::strong_ordering> );
	static_assert( std::same_as<OrderingResult<int, int, float, double>, std::partial_ordering> );
	static_assert(
		std::same_as<
			OrderingResult<int, long, std::string, const char*, float, float>,
			std::partial_ordering
		>
	);

	// A result that is not an ordering type gives void, even for a single type or pair.
	static_assert( std::same_as<UniformOrderingResult<IntThreeWay>, void> );
	static_assert( std::same_as<UniformOrderingResult<IntThreeWay, int>, void> );
	static_assert( std::same_as<OrderingResult<IntThreeWay, IntThreeWay>, void> );
	static_assert( std::same_as<OrderingResult<int, int, IntThreeWay, IntThreeWay>, void> );

	// compare() is noexcept only if the three-way comparison of every pair is.
	static_assert(  noexcept(compare(1, 2)) );
	static_assert(  noexcept(compare(1, 2, 1.0f, 2.0)) );
	static_assert( !noexcept(compare(ThrowingCompare{}, ThrowingCompare{})) );
	static_assert( !noexcept(compare(1, 1, ThrowingCompare{}, ThrowingCompare{})) );
	static_assert( !noexcept(compare(ThrowingCompare{}, ThrowingCompare{}, 1, 1)) );

	Test::testForResult<std::strong_ordering>(
		"compare() returns the first unequal pair without comparing later pairs.",
		std::strong_ordering::less, compare(1, 2, ThrowingCompare{}, ThrowingCompare{})
	);

	Test::testForException<std::runtime_error>(
		"compare() propagates an exception thrown by the three-way comparison of a pair.",
		[]()
		{
			compare(1, 1, ThrowingCompare{3}, ThrowingCompare{3});
		}
	);
}