#include <atomic>
#include <cassert>
#include <chrono>
#include <coroutine>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include <StdExt/Concurrent/PredicatedCondition.h>

#include <StdExt/Concurrent/Utility.h>
#include <StdExt/FunctionTraits.h>
#include <StdExt/Test/Test.h>


using namespace StdExt::Concurrent;
using namespace StdExt::Test;
using namespace StdExt;

using namespace std::chrono;

enum class PredEndType
{
	None,
	Success,
	Destroyed,
	Timeout
};

static void testPredicatedTimeouts()
{
	{
		PredicatedCondition condition;
		std::atomic<int> test_count{0};
		PredEndType result = PredEndType::None;

		std::thread waiter(
			[&]()
			{
				try
				{
					condition.wait(
						[&]()
						{
							// The first test is done by wait() itself.
							if ( 0 == test_count++ )
								return false;

							// Outlast the timeout, so that it passes during trigger().
							std::this_thread::sleep_for(milliseconds(1000));
							return true;
						},
						[&]() { result = PredEndType::Success; },
						Chrono::Milliseconds(500)
					);
				}
				catch (const time_out&)
				{
					result = PredEndType::Timeout;
				}
			}
		);

		while ( 0 == test_count )
			std::this_thread::yield();

		condition.trigger();
		waiter.join();

		testForResult(
			"PredicatedCondition: Wait succeeds if it times out while its predicate is being satisfied.",
			result, PredEndType::Success
		);
	}

	{
		constexpr int thread_count = 8;
		constexpr int round_count  = 50;

		std::atomic<int> timeout_count{0};
		std::atomic<int> end_count{0};

		for (int round = 0; round < round_count; ++round)
		{
			std::vector<std::thread> waiters;
			auto condition = std::make_unique<PredicatedCondition>();
			std::atomic<int> waiting_count{0};

			// Destroying the condition near the timeout must not affect waits that time out.
			for (int i = 0; i < thread_count; ++i)
			{
				waiters.emplace_back(
					[&, target = condition.get()]()
					{
						bool counted = false;

						try
						{
							target->wait(
								[&]()
								{
									if ( !std::exchange(counted, true) )
										++waiting_count;

									return false;
								},
								Chrono::Milliseconds(5)
							);
						}
						catch (const time_out&)
						{
							++timeout_count;
							++end_count;
						}
						catch (const object_destroyed&)
						{
							++end_count;
						}
					}
				);
			}

			while ( waiting_count < thread_count )
				std::this_thread::yield();

			std::this_thread::sleep_for(milliseconds(round % 2 ? 5 : 20));
			condition.reset();

			for (auto& waiter : waiters)
				waiter.join();
		}

		testForResult<int>(
			"PredicatedCondition: Simultaneous timeouts and destruction end every wait.",
			thread_count * round_count, end_count.load()
		);

		testByCheck(
			"PredicatedCondition: Waits time out when never triggered.",
			[&]() { return timeout_count > 0; }
		);
	}
}

void testPredicated()
{
	testPredicatedTimeouts();

	std::array<PredEndType, 5> wait_results;
	wait_results.fill(PredEndType::None);

	std::atomic<bool> cond_triggered = false;
	std::atomic<size_t> start_count = 0;

	PredicatedCondition pred_cond;

	auto wait_on_index = [&](size_t index)
	{
		if (++start_count == 4)
			pred_cond.trigger();

		try
		{
			int timeout = 0;

			if ( 3 == index )
				timeout = 1;

			if ( 4 == index )
				timeout = 3;

			pred_cond.wait(
				[&]() -> bool
				{
					return cond_triggered && (index % 2 == 0) && (4 != index);
				},
				[&]()
				{
					wait_results[index] = PredEndType::Success;
				},
				Chrono::Seconds(timeout)
			);
		}
		catch (const object_destroyed&)
		{
			wait_results[index] = PredEndType::Destroyed;
		}
		catch (const time_out&)
		{
			wait_results[index] = PredEndType::Timeout;
		}
	};

	std::array<std::thread, 5> wait_threads{
		std::thread(wait_on_index, 0),
		std::thread(wait_on_index, 1),
		std::thread(wait_on_index, 2),
		std::thread(wait_on_index, 3),
		std::thread(wait_on_index, 4)
	};
	
	pred_cond.wait([&]() { return (start_count >= 4); } );
	std::this_thread::sleep_for(seconds(2));

	pred_cond.trigger(
		[&]()
		{
			cond_triggered = true;
		}, 2
	);

	pred_cond.destroy();

	for (auto& t : wait_threads)
		t.join();

	testForResult(
		"PredicatedCondition: Wait with satisfied precondition had its action run.",
		wait_results[0], PredEndType::Success
	);

	testForResult(
		"PredicatedCondition: Wait with no timeout and unsatisfied condition "
		"had an object_destroyed exception thrown.",
		wait_results[1], PredEndType::Destroyed
	);

	testForResult(
		"PredicatedCondition: Multiple conditions that are satisfied will be woken.",
		wait_results[2], PredEndType::Success
	);

	testForResult(
		"PredicatedCondition: Wait will timeout before a destroy call if "
		"the timeout is shorter.",
		wait_results[3], PredEndType::Timeout
	);

	testForResult(
		"PredicatedCondition: Pre-condition with a timeout locnger than the time to "
		"a destroy call will still raise an object_destroyed exception.",
		wait_results[4], PredEndType::Destroyed
	);
}