#include <StdExt/Test/Test.h>

#include <StdExt/Collections/Collections.h>
#include <StdExt/Collections/SharedArray.h>
#include <StdExt/Collections/Vector.h>
#include <StdExt/String.h>

#include "TestClasses.h"

using namespace StdExt;
using namespace StdExt::Test;
using namespace StdExt::Collections;

#include <array>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace
{
	/**
	 * Counts live instances and throws from the construction that would make
	 * throwOnConstruction instances, to test that a SharedArray constructor which
	 * throws destroys what it constructed.
	 */
	struct ThrowingCounter
	{
		static inline int live = 0;
		static inline int constructions = 0;
		static inline int throwOnConstruction = 0;

		static void reset(int throw_on)
		{
			live = 0;
			constructions = 0;
			throwOnConstruction = throw_on;
		}

		static void construct()
		{
			if ( ++constructions == throwOnConstruction )
				throw std::runtime_error("ThrowingCounter construction failure.");

			++live;
		}

		ThrowingCounter() { construct(); }
		ThrowingCounter(int) { construct(); }
		ThrowingCounter(const ThrowingCounter&) { construct(); }
		~ThrowingCounter() { --live; }
	};

	/**
	 * ThrowingCounter that cannot be copied, so SharedArray constructs each element
	 * from the passed arguments.
	 */
	struct ThrowingNoCopy : ThrowingCounter
	{
		ThrowingNoCopy(int value) : ThrowingCounter(value) {}
		ThrowingNoCopy(const ThrowingNoCopy&) = delete;
	};
}

void testCollections()
{
	{
		using sliding_t = SlidingStorage<std::string, 4>;
		
		sliding_t sliding_storage;
		sliding_storage.reallocate(4, 4);
		sliding_storage.append("test string 1");
		
		sliding_t move_target( std::move(sliding_storage) );
		move_target.append("test string 2");
		move_target.reallocate(1, 1);
	}

#	pragma region StdExt::Collections::move_n
	{
		TestBase::resetId();
		std::array<TestBase, 10> test_objects{};

		testByCheck(
			"StdExt::Collections::move_n(T* source, T* destination, size_t amt)",
			[&test_objects]()
			{
				move_n(&test_objects[0], &test_objects[5], 5);
			},
			[&test_objects]() -> bool
			{
				return 
					!test_objects[0] &&
					!test_objects[1] &&
					!test_objects[2] &&
					!test_objects[3] &&
					!test_objects[4] &&
					 test_objects[5].id() == 1 &&
					 test_objects[6].id() == 2 &&
					 test_objects[7].id() == 3 &&
					 test_objects[8].id() == 4 &&
					 test_objects[9].id() == 5;
			}
		);

		testByCheck(
			"StdExt::Collections::move_n() memory overlaps. (Destination before source.)",
			[&test_objects]()
			{
				move_n(&test_objects[5], &test_objects[3], 5);
			},
			[&test_objects]() -> bool
			{
				return 
					!test_objects[0] &&
					!test_objects[1] &&
					!test_objects[2] &&
					 test_objects[3].id() == 1 &&
					 test_objects[4].id() == 2 &&
					 test_objects[5].id() == 3 &&
					 test_objects[6].id() == 4 &&
					 test_objects[7].id() == 5 &&
					!test_objects[8] &&
					!test_objects[9];
			}
		);

		testByCheck(
			"StdExt::Collections::move_n() memory overlaps. (Source before destination.)",
			[&test_objects]()
			{
				move_n(&test_objects[3], &test_objects[5], 5);
			},
			[&test_objects]() -> bool
			{
				return 
					!test_objects[0] &&
					!test_objects[1] &&
					!test_objects[2] &&
					!test_objects[3] &&
					!test_objects[4] &&
					 test_objects[5].id() == 1 &&
					 test_objects[6].id() == 2 &&
					 test_objects[7].id() == 3 &&
					 test_objects[8].id() == 4 &&
					 test_objects[9].id() == 5;
			}
		);

		// Sets up the state used by the insert_n() and remove_n() tests below:
		// copies of ids 1-5 at [0, 5), ids 1-3 at [5, 8), and [8, 10) destroyed.
		std::uninitialized_copy_n(&test_objects[5], 5, &test_objects[0]);
		std::destroy_n(&test_objects[8], 2);

		testByCheck(
			"StdExt::Collections::insert_n()",
			[&test_objects]()
			{
				insert_n(&test_objects[0], 6, 2, 2);
			},
			[&test_objects]() -> bool
			{
				return 
					 test_objects[0].id() == 1 &&
					 test_objects[1].id() == 2 &&
					 test_objects[2].id() == 3 &&
					 test_objects[3].id() == 4 &&
					 test_objects[4].id() == 5 &&
					 test_objects[5].id() == 1 &&
					!test_objects[6] &&
					!test_objects[7] &&
					 test_objects[8].id() == 2 &&
					 test_objects[9].id() == 3;
			}
		);

		test_objects[6] = TestBase();
		test_objects[7] = TestBase();

		testByCheck(
			"StdExt::Collections::insert_n()",
			[&test_objects]()
			{
				remove_n(&test_objects[0], 6, 2, 2);
			},
			[&test_objects]() -> bool
			{
				return 
					 test_objects[0].id() == 1 &&
					 test_objects[1].id() == 2 &&
					 test_objects[2].id() == 3 &&
					 test_objects[3].id() == 4 &&
					 test_objects[4].id() == 5 &&
					 test_objects[5].id() == 1 &&
					 test_objects[6].id() == 2 &&
					 test_objects[7].id() == 3 &&
					!test_objects[8] &&
					!test_objects[9];
			}
		);
	}
#	pragma endregion

	TestBase::resetId();

#	pragma region StdExt::Collections::Vector
	{
		using element_t = std::shared_ptr<int>;
		using vector_t  = Vector<element_t, 2, true, 4>;
		using other_t   = Vector<element_t, 6, false, 8>;

		// The reference count of tracker, less one, is the number of living elements.
		const element_t tracker = std::make_shared<int>(1);

		const auto fill = [&](auto& vec, size_t count)
		{
			for (size_t i = 0; i < count; ++i)
				vec.emplace_back(tracker);
		};

		const auto holds = [&](const auto& vec, size_t count)
		{
			if ( vec.size() != count )
				return false;

			for (size_t i = 0; i < count; ++i)
			{
				if ( vec[i] != tracker )
					return false;
			}

			return true;
		};

		const auto living = [&]()
		{
			return static_cast<size_t>(tracker.use_count() - 1);
		};

		// Local in both types, local in only one, and on the heap in both.
		for (size_t count : {1, 4, 20})
		{
			const std::string suffix = " (" + std::to_string(count) + " elements)";

			const auto test_copy_move = [&]<typename source_t>(const std::string& type_desc)
			{
				const std::string end = type_desc + suffix;

				testByCheck(
					"Vector: Copy construction makes independent elements" + end,
					[&]()
					{
						source_t source;
						fill(source, count);
						vector_t copy(source);

						return
							holds(source, count) && holds(copy, count) &&
							copy.data() != source.data() && living() == 2 * count;
					}
				);

				testByCheck(
					"Vector: Move construction empties the source" + end,
					[&]()
					{
						source_t source;
						fill(source, count);
						vector_t target(std::move(source));

						const bool moved = 
							holds(target, count) && source.size() == 0 && living() == count;

						fill(source, count);
						return moved && holds(source, count) && living() == 2 * count;
					}
				);

				for (size_t target_count : {1, 20})
				{
					testByCheck(
						"Vector: Copy assignment replaces elements" + end,
						[&]()
						{
							source_t source;
							vector_t target;
							fill(source, count);
							fill(target, target_count);
							target = source;

							return
								holds(source, count) && holds(target, count) &&
								target.data() != source.data() && living() == 2 * count;
						}
					);

					testByCheck(
						"Vector: Move assignment replaces elements" + end,
						[&]()
						{
							source_t source;
							vector_t target;
							fill(source, count);
							fill(target, target_count);
							target = std::move(source);

							return holds(target, count) && source.size() == 0 && living() == count;
						}
					);
				}
			};

			test_copy_move.template operator()<vector_t>(", same type");
			test_copy_move.template operator()<other_t>(", different parameters");

			testByCheck(
				"Vector: Self assignment keeps elements" + suffix,
				[&]()
				{
					vector_t vec;
					fill(vec, count);

					vector_t& self = vec;
					vec = self;
					const bool copied = holds(vec, count);
					vec = std::move(self);

					return copied && holds(vec, count) && living() == count;
				}
			);
		}

		testByCheck(
			"Vector: Elements survive moving between local and heap storage.",
			[&]()
			{
				vector_t vec;
				fill(vec, 20);
				vec.resize(2);
				const bool shrunk = holds(vec, 2) && living() == 2;
				fill(vec, 18);

				return shrunk && holds(vec, 20) && living() == 20;
			}
		);

		testForResult<size_t>(
			"Vector: All elements are destroyed with their vectors.",
			0, living()
		);
	}

	{
		Vector<TestBase, 4, true, 4> test_vec;

		testForResult<size_t>(
			"Default constructor creates a zero length vector.",
			0, test_vec.size()
		);

		test_vec.resize(4);

		testForResult<size_t>(
			"Resize properly resizes the vector.",
			4, test_vec.size()
		);

		testByCheck(
			"resize() constructs objects for increase in size.",
			[&test_vec]() -> bool
			{
				return 
					test_vec[0].id() == 1 &&
					test_vec[1].id() == 2 &&
					test_vec[2].id() == 3 &&
					test_vec[3].id() == 4;
			}
		);

		testForResult(
			"Contents of vector are within local storage when size is within local parameter.",
			true,
			memory_overlaps(
				&test_vec, 1,
				&test_vec[3], 1
			)
		);
		test_vec.reserve(5);
		TestBase* addr_of_3 = &test_vec[3];

		testForResult(
			"Contents of vector are not local when size above local parameter reserved.",
			false,
			memory_overlaps(
				&test_vec, 1,
				&test_vec[3], 1
			)
		);

		testForResult<size_t>(
			"Reserve does not resize the number of elements.",
			4, test_vec.size()
		);

		testByCheck(
			"Elements have been properly moved from local storage to non-local storage.",
			[&test_vec]() -> bool
			{
				return 
					test_vec[0].id() == 1 &&
					test_vec[1].id() == 2 &&
					test_vec[2].id() == 3 &&
					test_vec[3].id() == 4;
			}
		);

		test_vec.emplace_back();

		testForResult(
			"Contents don't move when adding and element does not go above reseved space.",
			addr_of_3, &test_vec[3]
		);

		testForResult<size_t>(
			"Adding an element changes the size.",
			5, test_vec.size()
		);

		testForResult<size_t>(
			"Added element properly constructed.",
			5, test_vec[4].id()
		);

		testByCheck(
			"Resizing below the number of elements succeeds.",
			[&]()
			{
				test_vec.resize(4);
			},
			[&]()
			{
				return (test_vec.size() == 4);
			}
		);
		
		testForResult(
			"Resizing back to local threshold makes contents local again.",
			true,
			memory_overlaps(
				&test_vec, 1,
				&test_vec[3], 1
			)
		);

		testForException<std::range_error>(
			"Attempting to erase outside bounds of vector throws exception.",
			[&]()
			{
				test_vec.erase_at(2, 3);
			}
		);

		testByCheck(
			"Erasing at an index properly resizies vector and moves elements.",
			[&]()
			{
				test_vec.erase_at(1, 2);
			},
			[&]()
			{
				return 
					test_vec.size() == 2 &&
					test_vec[0].id() == 1 &&
					test_vec[1].id() == 4;
			}
		);

		testByCheck(
			"Erasing at an index properly resizes vector, moves elements, and constructs filler elements.",
			[&]()
			{
				test_vec.insert_at(1, 3);
			},
			[&]()
			{
				return 
					test_vec.size() == 5 &&
					test_vec[0].id() == 1 &&
					test_vec[1].id() == 6 &&
					test_vec[2].id() == 7 &&
					test_vec[3].id() == 8 &&
					test_vec[4].id() == 4;
			}
		);
	}
#	pragma endregion

#	pragma region StdExt::Collections::SharedArray
	{
		SharedArray<int> shared_int_array{};
		
		testForResult<size_t>(
			"Default constructor creates a zero length vector.",
			0, shared_int_array.size()
		);

		shared_int_array = SharedArray<int>(3, 1);
		
		testForResult<size_t>(
			"Default constructor creates a zero length vector.",
			3, shared_int_array.size()
		);

		testByCheck(
			"SharedArray constructs elements with passed value.",
			[&]()
			{
				return
					shared_int_array[0] == 1 &&
					shared_int_array[1] == 1 &&
					shared_int_array[2] == 1;
			}
		);

		SharedArray<int> shared_int_array_copy = shared_int_array;

		testForResult<int*>(
			"Copy of SharedArray shares data with original.",
			&shared_int_array_copy[0], &shared_int_array[0]
		);

		shared_int_array_copy[1] = 2; 
		
		testForResult<int>(
			"Data change shows in SharedArrays managing the same data.",
			2, shared_int_array[1]
		);

		testByCheck(
			"Correct span is returned from SharedArray",
			[&]()
			{
				auto sp = shared_int_array.span();
				return
					sp.data() == &shared_int_array[0] &&
					sp.size() == 3;
			}
		);

		{
			SharedArray<int> sole_owner(3, 7);
			auto& sole_owner_alias = sole_owner;

			sole_owner = sole_owner_alias;

			testByCheck(
				"Self copy-assignment of a sole-owner SharedArray keeps its data.",
				[&]()
				{
					return sole_owner.size() == 3 && sole_owner[0] == 7 && sole_owner[2] == 7;
				}
			);

			sole_owner = std::move(sole_owner_alias);

			testByCheck(
				"Self move-assignment of a SharedArray keeps its data.",
				[&]()
				{
					return sole_owner.size() == 3 && sole_owner[1] == 7;
				}
			);
		}

		SharedArray<String> shared_string_array(4, u8"This is going to be a long string.");

		testForResult<const char8_t*>(
			"Copy constructor used to create elements after the first element.",
			shared_string_array[0].data(), shared_string_array[3].data()
		);

		testByCheck(
			"A null SharedArray has a null data() and an empty span().",
			[]()
			{
				SharedArray<int> null_array;
				const SharedArray<int>& const_null_array = null_array;

				return
					nullptr == null_array.data() && nullptr == const_null_array.data() &&
					null_array.span().empty() && 0 == null_array.size();
			}
		);

		static_assert( std::is_nothrow_move_constructible_v<SharedArray<String>> );
		static_assert( std::is_nothrow_move_assignable_v<SharedArray<String>> );

		ThrowingCounter::reset(3);
		testForException<std::runtime_error>(
			"SharedArray default construction that throws propagates the exception.",
			[]() { SharedArray<ThrowingCounter> elements(4); }
		);
		testForResult<int>(
			"SharedArray default construction that throws destroys the constructed elements.",
			0, ThrowingCounter::live
		);

		// The value the elements are copied from is the first construction.
		ThrowingCounter::reset(3);
		testForException<std::runtime_error>(
			"SharedArray copy construction of elements that throws propagates the exception.",
			[]() { SharedArray<ThrowingCounter> elements(4, 1); }
		);
		testForResult<int>(
			"SharedArray copy construction of elements that throws destroys what was constructed.",
			0, ThrowingCounter::live
		);

		ThrowingCounter::reset(3);
		testForException<std::runtime_error>(
			"SharedArray construction of non-copyable elements that throws propagates the exception.",
			[]() { SharedArray<ThrowingNoCopy> elements(4, 1); }
		);
		testForResult<int>(
			"SharedArray construction of non-copyable elements that throws destroys the constructed elements.",
			0, ThrowingCounter::live
		);
	}
#	pragma endregion
}