#include<StdExt/Utility.h>

#include <StdExt/Test/Test.h>

#include <array>
#include <cmath>
#include <cstdint>

using namespace StdExt;
using namespace StdExt::Test;

class AddInterface
{
public:
	virtual int add(int i) const = 0;
};

class AddOne : public AddInterface
{
public:
	int add(int i) const override
	{
		return 1 + i;
	}
};

class AddTwo : public AddInterface
{
public:
	int add(int i) const override
	{
		return 2 + i;
	}
};

void testUtility()
{
	{
		int test_int = 0;

		try
		{
			auto final_block = finalBlock(
				[&]()
				{
					test_int = 1;
				}
			);

			throw std::exception();
		}
		catch (const std::exception&)
		{
			testForResult<int>(
				"Finally block called when exception was thrown.",
				1, test_int
			);
		}
	}

	VTable<AddInterface> add_vtable;

	add_vtable.set<AddTwo>();
	testForResult("VTable calls correct implmentation after being set.", add_vtable->add(2), 4);

	add_vtable.set<AddOne>();
	testForResult("VTable calls correct implmentation after being set.", add_vtable->add(2), 3);

	{
		constexpr int draws = 1000;

		std::array<bool, 3> int_seen{};
		bool int_in_range = true;

		for (int i = 0; i < draws; ++i)
		{
			const int32_t value = StdExt::rand<int32_t>(3, 5);

			if (value < 3 || value > 5)
				int_in_range = false;
			else
				int_seen[value - 3] = true;
		}

		testForResult<bool>(
			"rand() of an integer type stays within an inclusive range and gives every value in it.",
			true, int_in_range && int_seen[0] && int_seen[1] && int_seen[2]
		);

		std::array<bool, 5> byte_seen{};
		bool byte_in_range = true;

		for (int i = 0; i < draws; ++i)
		{
			const int8_t value = StdExt::rand<int8_t>(-2, 2);

			if (value < -2 || value > 2)
				byte_in_range = false;
			else
				byte_seen[value + 2] = true;
		}

		testForResult<bool>(
			"rand() of a single byte type stays within its range and gives every value in it.",
			true,
			byte_in_range && byte_seen[0] && byte_seen[1] && byte_seen[2] && byte_seen[3] && byte_seen[4]
		);

		bool unsigned_byte_in_range = true;

		for (int i = 0; i < draws; ++i)
		{
			const uint8_t value = StdExt::rand<uint8_t>(250, 255);

			if (value < 250)
				unsigned_byte_in_range = false;
		}

		testForResult<bool>(
			"rand() of an unsigned single byte type stays within its range.",
			true, unsigned_byte_in_range
		);

		bool float_in_range = true;

		for (int i = 0; i < draws; ++i)
		{
			const float32_t value = StdExt::rand<float32_t>(-1.0f, 1.0f);

			if (value < -1.0f || value >= 1.0f)
				float_in_range = false;
		}

		testForResult<bool>(
			"rand() of a floating point type stays within a half-open range.",
			true, float_in_range
		);

		bool default_finite = true;
		bool default_negative = false;
		bool default_positive = false;

		for (int i = 0; i < draws; ++i)
		{
			const float64_t value = StdExt::rand<float64_t>();
			const float32_t small_value = StdExt::rand<float32_t>();

			if ( !std::isfinite(value) || !std::isfinite(small_value) )
				default_finite = false;

			if (value < 0.0)
				default_negative = true;
			else if (value > 0.0)
				default_positive = true;
		}

		testForResult<bool>(
			"rand() of a floating point type with the default range gives finite values.",
			true, default_finite
		);

		testForResult<bool>(
			"rand() of a floating point type with the default range gives negative and positive values.",
			true, default_negative && default_positive
		);
	}
}