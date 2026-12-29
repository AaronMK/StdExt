#include <StdExt/InPlace.h>

#include "TestClasses.h"

#include <StdExt/Test/Test.h>

#include <stdexcept>
#include <typeindex>


using namespace StdExt;
using namespace StdExt::Test;

namespace
{
	struct FirstBase
	{
		virtual ~FirstBase() = default;
		int first = 1;
	};

	/**
	 * Used as the InPlace base type.  In the derived types below it is the second
	 * base class, so it sits at a nonzero offset within them.
	 */
	struct SecondBase
	{
		virtual ~SecondBase() = default;
		int second = 2;
	};

	struct MultiDerived : public FirstBase, public SecondBase
	{
		int third = 3;
	};

	struct LargeMultiDerived : public MultiDerived
	{
		char padding[256]{};
	};

	struct CountedDerived : public FirstBase, public SecondBase
	{
		static inline int destruct_count = 0;

		CountedDerived() = default;
		CountedDerived(const CountedDerived&) = default;
		CountedDerived(CountedDerived&&) = default;

		~CountedDerived()
		{
			++destruct_count;
		}

		char padding[256]{};
	};

	struct ThrowingDerived : public FirstBase, public SecondBase
	{
		ThrowingDerived()
		{
			throw std::runtime_error("ThrowingDerived construction failure.");
		}
	};

	struct PrivateSecond : private SecondBase
	{
	};

	struct LeftPart : public SecondBase
	{
		LeftPart()
		{
			second = 10;
		}
	};

	struct RightPart : public SecondBase
	{
		RightPart()
		{
			second = 20;
		}
	};

	/**
	 * Has two SecondBase subobjects, one through LeftPart and one through RightPart,
	 * so SecondBase is an ambiguous base class.
	 */
	struct Diamond : public LeftPart, public RightPart
	{
	};

	struct LargeDiamond : public Diamond
	{
		char padding[256]{};
	};

	struct DeepLeft : public Diamond
	{
	};

	struct DeepRight : public Diamond
	{
		DeepRight()
		{
			RightPart::second = 40;
		}
	};

	/**
	 * Has two Diamond subobjects, so reaching a SecondBase subobject takes a path
	 * of more than one class.
	 */
	struct DeepDiamond : public DeepLeft, public DeepRight
	{
	};
}

void testInPlace()
{
#	pragma region InPlace<T>
	{
		InplaceOpaqueTest OpaqueTest;

		using in_place_t = InPlace<TestBase, sizeof(TestBase)>;

		in_place_t in_place_1;

		testForResult<bool>(
			"Default InPlace is empty.",
			true, in_place_1.isEmpty()
		);

		testForResult<TestBase*>(
			"Default InPlace get() returns nullptr.",
			nullptr, in_place_1.get()
		);

		in_place_1.setValue<TestBase>();

		testForResult<bool>(
			"setValue() populates InPlace with a valid object.",
			true, in_place_1->isValid()
		);

		testForResult<TestMoveOnly*>(
			"Casting to a subclass of actual value fails.",
			nullptr, in_place_1.cast<TestMoveOnly>()
		);

		testForResult<bool>(
			"InPlace properly reports contents can be copied.",
			true, in_place_1.canCopy()
		);

		in_place_t in_place_2(std::move(in_place_1));

		testForResult<bool>(
			"InPlace is empty after being a move argument.",
			true, in_place_1.isEmpty()
		);

		testForResult<bool>(
			"InPlace compied from move is valid.",
			true, in_place_2->isValid()
		);

		in_place_1.setValue<TestMoveOnly>();

		testForResult<bool>(
			"InPlace properly reports contents can't be copied.",
			false, in_place_1.canCopy()
		);

		testForResult<bool>(
			"InPlace properly reports contents can be moved.",
			true, in_place_1.canMove()
		);

		testForResult<bool>(
			"Casting to a subclass of template base suceeds when content is that class.",
			true, nullptr != in_place_1.cast<TestMoveOnly>()
		);

		testForResult<TestNoCopyMove*>(
			"Casting to a sibling class of actual value fails.",
			nullptr, in_place_1.cast<TestNoCopyMove>()
		);

		testForException<invalid_operation>(
			"Assingment throws exception when right contains a non-copyable type.",
			[&]()
			{
				in_place_2 = in_place_1;
			}
		);
		
		testForResult<std::type_index>(
			"Correct type index of contents is returned.",
			std::type_index(typeid(TestMoveOnly)), in_place_1.typeIndex()
		);
	}
#	pragma endregion

#	pragma region InPlace<T> with base type at a nonzero offset
	{
		using in_place_t = InPlace<SecondBase, sizeof(MultiDerived)>;

		in_place_t local_item;
		local_item.setValue<MultiDerived>();

		testForResult<int>(
			"InPlace returns the correct base pointer when the base is not the first base class.",
			2, local_item->second
		);

		testForResult<SecondBase*>(
			"InPlace get() matches the base subobject of the contained item.",
			static_cast<SecondBase*>(local_item.cast<MultiDerived>()), local_item.get()
		);

		testForResult<int>(
			"InPlace operator* returns the correct base when the base is not the first base class.",
			2, (*local_item).second
		);

		in_place_t local_copy(local_item);

		testForResult<int>(
			"Copy of InPlace returns the correct base pointer for a base at a nonzero offset.",
			2, local_copy->second
		);

		in_place_t local_moved(std::move(local_copy));

		testForResult<int>(
			"Move of local InPlace returns the correct base pointer for a base at a nonzero offset.",
			2, local_moved->second
		);

		in_place_t heap_item;
		heap_item.setValue<LargeMultiDerived>();

		testForResult<int>(
			"Heap-stored InPlace returns the correct base pointer for a base at a nonzero offset.",
			2, heap_item->second
		);

		in_place_t heap_moved(std::move(heap_item));

		testForResult<int>(
			"Move of heap InPlace returns the correct base pointer for a base at a nonzero offset.",
			2, heap_moved->second
		);

		testForResult<bool>(
			"Heap InPlace is empty after being a move argument.",
			true, heap_item.isEmpty()
		);

		auto& heap_alias = heap_moved;
		heap_moved = std::move(heap_alias);

		testForResult<int>(
			"Self move-assignment of InPlace keeps its contents.",
			2, heap_moved->second
		);
	}

	{
		using in_place_t = InPlace<SecondBase, sizeof(MultiDerived)>;

		CountedDerived::destruct_count = 0;

		{
			in_place_t destination;
			destination.setValue<CountedDerived>();

			in_place_t source;
			source.setValue<CountedDerived>();

			destination = std::move(source);

			testForResult<int>(
				"Heap move-assignment destroys the destination's previous contents.",
				1, CountedDerived::destruct_count
			);
		}

		testForResult<int>(
			"Each heap-stored InPlace item is destroyed exactly once.",
			2, CountedDerived::destruct_count
		);
	}

	{
		using in_place_t = InPlace<SecondBase, sizeof(MultiDerived)>;

		CountedDerived::destruct_count = 0;

		{
			in_place_t item;
			item.setValue<CountedDerived>();

			testForException<std::runtime_error>(
				"setValue() propagates an exception thrown by the constructor.",
				[&]()
				{
					item.setValue<ThrowingDerived>();
				}
			);

			testForResult<bool>(
				"InPlace is empty after setValue() fails.",
				true, item.isEmpty()
			);
		}

		testForResult<int>(
			"Previous contents are destroyed exactly once when setValue() fails.",
			1, CountedDerived::destruct_count
		);
	}
#	pragma endregion

#	pragma region InPlace<T> with an ambiguous base type
	{
		using in_place_t = InPlace<SecondBase, sizeof(Diamond)>;

		static_assert(  in_place_t::insertable_v<MultiDerived> );
		static_assert( !in_place_t::insertable_v<MultiDerived, FirstBase> );
		static_assert( !in_place_t::insertable_v<PrivateSecond> );
		static_assert( !in_place_t::insertable_v<Diamond> );
		static_assert( !in_place_t::insertable_v<Diamond, Diamond> );
		static_assert(  in_place_t::insertable_v<Diamond, LeftPart> );
		static_assert(  in_place_t::insertable_v<Diamond, RightPart> );
		static_assert( !in_place_t::insertable_v<DeepDiamond, RightPart> );
		static_assert(  in_place_t::insertable_v<DeepDiamond, DeepRight, RightPart> );

		in_place_t left_item;
		left_item.setValueVia<Diamond, LeftPart>();

		testForResult<int>(
			"setValueVia() uses the base subobject reached through the first path.",
			10, left_item->second
		);

		in_place_t right_item;
		right_item.setValueVia<Diamond, RightPart>();

		testForResult<int>(
			"setValueVia() uses the base subobject reached through the second path.",
			20, right_item->second
		);

		testForResult<SecondBase*>(
			"setValueVia() get() matches the base subobject of the path.",
			static_cast<RightPart*>(right_item.cast<Diamond>()), right_item.get()
		);

		in_place_t right_copy(right_item);

		testForResult<int>(
			"Copy of InPlace set by setValueVia() uses the same base subobject.",
			20, right_copy->second
		);

		in_place_t right_moved(std::move(right_copy));

		testForResult<int>(
			"Local move of InPlace set by setValueVia() uses the same base subobject.",
			20, right_moved->second
		);

		left_item = right_moved;

		testForResult<int>(
			"Copy assignment of InPlace set by setValueVia() uses the same base subobject.",
			20, left_item->second
		);

		in_place_t heap_item;
		heap_item.setValueVia<LargeDiamond, RightPart>();

		testForResult<int>(
			"Heap-stored InPlace set by setValueVia() uses the base subobject of the path.",
			20, heap_item->second
		);

		in_place_t heap_copy(heap_item);

		testForResult<int>(
			"Copy of heap InPlace set by setValueVia() uses the same base subobject.",
			20, heap_copy->second
		);

		in_place_t heap_moved(std::move(heap_item));

		testForResult<int>(
			"Heap move of InPlace set by setValueVia() uses the same base subobject.",
			20, heap_moved->second
		);

		in_place_t deep_item;
		deep_item.setValueVia<DeepDiamond, DeepRight, RightPart>();

		testForResult<int>(
			"setValueVia() follows a path of more than one class.",
			40, deep_item->second
		);

		in_place_t no_path_item;
		no_path_item.setValueVia<MultiDerived>();

		testForResult<int>(
			"setValueVia() with no path behaves as setValue().",
			2, no_path_item->second
		);
	}
#	pragma endregion
}