#include <StdExt/Test/Test.h>

#include <StdExt/Chrono/Duration.h>
#include <StdExt/Chrono/Stopwatch.h>
#include <StdExt/Collections/Vector.h>
#include <StdExt/Concurrent/Timer.h>

#include <atomic>
#include <memory>
#include <thread>

using namespace StdExt;
using namespace StdExt::Chrono;
using namespace StdExt::Concurrent;
using namespace StdExt::Test;

// Linux does not yet wait for handlers in stop().
#if defined(STD_EXT_WIN32) || defined(STD_EXT_APPLE)
/**
 * Waits for a condition with a generous limit, so results do not depend on machine load.
 */
template<typename check_t>
static bool waitFor(check_t&& check)
{
	for (int i = 0; i < 5000 && !check(); ++i)
		std::this_thread::sleep_for(std::chrono::milliseconds(1));

	return check();
}

static void testTimerStop()
{
	{
		std::atomic<bool> release{false};
		std::atomic<bool> slow_started{false};
		std::atomic<int>  fast_count{0};

		CallableTimer slow([&]() { slow_started = true; waitFor([&]() { return release.load(); }); });
		CallableTimer fast([&]() { ++fast_count; });

		slow.oneShot(Milliseconds(1));
		waitFor([&]() { return slow_started.load(); });
		fast.start(Milliseconds(10));

		testByCheck(
			"Timer: A slow handler does not delay other timers.",
			[&]() { return waitFor([&]() { return fast_count >= 3; }); }
		);

		fast.stop();
		int count_at_stop = fast_count;

		release = true;
		slow.stop();
		std::this_thread::sleep_for(std::chrono::milliseconds(100));

		testForResult<int>(
			"Timer: Handler is not called after stop() returns.",
			count_at_stop, fast_count.load()
		);
	}

	{
		std::atomic<bool> started{false};
		std::atomic<bool> finished{false};

		auto handler = [&]()
		{
			started = true;
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
			finished = true;
		};

		CallableTimer timer(handler);
		timer.oneShot(Milliseconds(1));
		waitFor([&]() { return started.load(); });
		timer.stop();

		testForResult<bool>("Timer: stop() waits for a running handler.", true, finished.load());

		started  = false;
		finished = false;

		{
			CallableTimer destroyed_timer(handler);
			destroyed_timer.oneShot(Milliseconds(1));
			waitFor([&]() { return started.load(); });
		}

		testForResult<bool>("Timer: Destruction waits for a running handler.", true, finished.load());
	}

	{
		std::atomic<int>  active{0};
		std::atomic<int>  count{0};
		std::atomic<bool> overlapped{false};

		CallableTimer timer(
			[&]()
			{
				if ( ++active > 1 )
					overlapped = true;

				std::this_thread::sleep_for(std::chrono::milliseconds(20));
				++count;
				--active;
			}
		);

		timer.start(Milliseconds(2));
		waitFor([&]() { return count >= 5; });
		timer.stop();

		testForResult<bool>("Timer: Handlers of the same timer do not overlap.", false, overlapped.load());
	}
}
#endif

#if defined(STD_EXT_WIN32) || defined(STD_EXT_APPLE)
static void testTimerWithinHandler()
{
	{
		std::atomic<int>  count{0};
		std::atomic<bool> stopped{false};
		std::atomic<bool> finished{false};
		Timer* timer_ptr = nullptr;

		{
			CallableTimer timer(
				[&]()
				{
					++count;
					timer_ptr->stop();
					stopped = true;
					std::this_thread::sleep_for(std::chrono::milliseconds(100));
					finished = true;
				}
			);

			timer_ptr = &timer;
			timer.start(Milliseconds(5));

			testByCheck(
				"Timer: stop() can be called by the handler.",
				[&]() { return waitFor([&]() { return stopped.load(); }); }
			);
		}

		testForResult<bool>(
			"Timer: Destruction waits for a handler that stopped its own timer.",
			true, finished.load()
		);

		testForResult<int>("Timer: Handler is not called again after stopping its own timer.", 1, count.load());
	}

	{
		std::atomic<int> count{0};
		Timer* timer_ptr = nullptr;

		CallableTimer timer(
			[&]()
			{
				if ( ++count < 3 )
					timer_ptr->oneShot(Milliseconds(1));
			}
		);

		timer_ptr = &timer;
		timer.oneShot(Milliseconds(1));
		waitFor([&]() { return count >= 3; });
		std::this_thread::sleep_for(std::chrono::milliseconds(50));

		testForResult<int>("Timer: Handler can restart its own timer.", 3, count.load());
	}

	{
		std::atomic<bool> started{false};
		std::atomic<int>  count{0};
		Timer* timer_ptr = nullptr;

		CallableTimer timer(
			[&]()
			{
				++count;
				started = true;
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				timer_ptr->oneShot(Milliseconds(1));
			}
		);

		timer_ptr = &timer;
		timer.oneShot(Milliseconds(1));
		waitFor([&]() { return started.load(); });
		timer.stop();
		std::this_thread::sleep_for(std::chrono::milliseconds(100));

		testForResult<int>("Timer: Handler can not restart a timer that is being stopped.", 1, count.load());
	}

	{
		std::atomic<bool> destroyed{false};
		std::unique_ptr<Timer> timer;
		auto handler = [&]()
		{
			// The timer owns this functor, so its captures can not be used after the reset.
			auto& destroyed_ref = destroyed;
			timer.reset();
			destroyed_ref = true;
		};

		timer = std::make_unique<CallableTimer<decltype(handler)>>(handler);
		timer->start(Milliseconds(1));

		testByCheck(
			"Timer: Handler can destroy its own timer.",
			[&]() { return waitFor([&]() { return destroyed.load(); }); }
		);
	}

	{
		std::atomic<int>  count{0};
		std::atomic<bool> late_call{false};

		for (int i = 0; i < 500; ++i)
		{
			std::atomic<bool> alive{true};
			CallableTimer timer([&]() { ++count; if ( !alive ) late_call = true; });

			timer.start(Milliseconds(0));
			timer.start(Milliseconds(0));

			if ( i % 2 )
				std::this_thread::yield();

			timer.stop();
			alive = false;
		}

		testForResult<bool>("Timer: No late calls when rapidly started and stopped.", false, late_call.load());
	}
}
#endif

void testTimer()
{
	#if defined(STD_EXT_WIN32) || defined(STD_EXT_APPLE)
	testTimerStop();
	#endif

	#if defined(STD_EXT_WIN32) || defined(STD_EXT_APPLE)
	testTimerWithinHandler();
	#endif

	{
		Stopwatch stopwatch;
		uint32_t  timer_count = 0;

		constexpr auto tick_period = Milliseconds(500);
		constexpr auto total_time = Milliseconds(2250);
		bool timing_accurate = true;

		Collections::Vector<double, 4> trigger_times;

		CallableTimer timer(
			[&]()
			{
				++timer_count;
				double total_ms    = Milliseconds(stopwatch.time()).count();
				double expected_ms = timer_count * tick_period.count();

				if ( !approxEqual(total_ms, expected_ms, 0.05f) )
					timing_accurate = false;

				trigger_times.emplace_back(total_ms);
			}
		);

		timer.start(tick_period);
		stopwatch.start();
		std::this_thread::sleep_for(total_time);
		timer.stop();

		testForResult<bool>(
			"Timer: Triggered at expected intervals.",
			true, timing_accurate
		);
		
		testForResult<uint32_t>(
			"Timer: Triggered the expected number of times.",
			4, timer_count
		);
	}

	{
		uint32_t  timer_count = 0;
		constexpr auto one_shot_time = Milliseconds(500);

		{
			CallableTimer timer(
				[&]()
				{
					++timer_count;
				}
			);

			timer.oneShot(one_shot_time);
			std::this_thread::sleep_for(Milliseconds(250));
			timer.stop();
			std::this_thread::sleep_for(Milliseconds(500));

			testForResult<uint32_t>(
				"Timer: OneShot is not triggered when stopped before timeout.",
				0, timer_count
			);
		}

		testForResult<uint32_t>(
			"Timer: OneShot is not triggered when on destruction.",
			0, timer_count
		);
	}

	{
		uint32_t  timer_count = 0;
		constexpr auto one_shot_time = Milliseconds(250);

		CallableTimer timer(
			[&]()
			{
				++timer_count;
			}
		);

		timer.oneShot(one_shot_time);
		std::this_thread::sleep_for(one_shot_time * 3);

		testForResult<uint32_t>(
			"Timer: OneShot is only triggered once.",
			1, timer_count
		);
	}
}