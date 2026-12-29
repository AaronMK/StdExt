#include <StdExt/Concurrent/Timer.h>

#include <StdExt/Memory/Casting.h>

#if defined(STD_EXT_WIN32)
#	ifndef WIN32_LEAN_AND_MEAN
#		define WIN32_LEAN_AND_MEAN
#	endif
#	include <windows.h>

#	include <algorithm>
#	include <condition_variable>
#	include <memory>
#	include <mutex>
#	include <system_error>
#	include <thread>
#elif defined(STD_EXT_APPLE)
#	include <dispatch/dispatch.h>

#	include <condition_variable>
#	include <memory>
#	include <mutex>
#	include <stdexcept>
#	include <thread>
#elif defined(STD_EXT_GCC) || defined(STD_EXT_CLANG)
#	include <signal.h>
#	include <functional>
#endif

using namespace StdExt::Chrono;
using namespace std::chrono;

namespace StdExt::Concurrent
{
	Milliseconds Timer::interval() const
	{
		return mInterval;
	}

	void Timer::setInterval(Milliseconds ms)
	{
		mInterval = ms;
	}

#if defined(STD_EXT_WIN32)

	struct SysTimer::Context
	{
		using clock_t = steady_clock;
		using lock_t  = std::unique_lock<std::mutex>;

		std::mutex              Mutex;
		std::condition_variable HandlerDone;

		PTP_TIMER           SystemTimer{nullptr};
		Timer*              ParentTimer{nullptr};

		clock_t::time_point NextTimeout{};
		clock_t::duration   Interval{};
		bool                Repeating{false};

		// True if there is a timeout to wait for.
		bool                Armed{false};

		// True while a timeout is being handled, which is done by HandlerThread.
		bool                InHandler{false};
		std::thread::id     HandlerThread{};

		// The number of threads in stop() waiting for the handler to finish.
		size_t              StopWaiters{0};

		// Set if the timer is destroyed by its own handler, which leaves
		// the clean up to be done once that handler returns.
		bool                Orphaned{false};

		bool isHandlerThread() const
		{
			return InHandler && std::this_thread::get_id() == HandlerThread;
		}

		/**
		 * Schedules the system timer for NextTimeout.  Mutex must be held.
		 */
		void schedule()
		{
			using ticks_t = std::chrono::duration<int64_t, std::ratio<1, 10'000'000>>;

			// Rounding up prevents repeatedly waking just before the timeout.
			auto remaining = std::max(ceil<ticks_t>(NextTimeout - clock_t::now()), ticks_t(0));

			// Negative values are relative to the current time.
			ULARGE_INTEGER due;
			due.QuadPart = static_cast<ULONGLONG>(-remaining.count());

			FILETIME file_time;
			file_time.dwLowDateTime  = due.LowPart;
			file_time.dwHighDateTime = due.HighPart;

			SetThreadpoolTimer(SystemTimer, &file_time, 0, 0);
		}

		/**
		 * Cancels the timeout being waited for.  Mutex must be held.
		 */
		void disarm()
		{
			Armed = false;
			SetThreadpoolTimer(SystemTimer, nullptr, 0, 0);
		}

		/**
		 * Releases everything.  Mutex must not be held, and the calling
		 * thread must not be counted as running a callback of SystemTimer.
		 */
		static void destroy(Context* context)
		{
			SetThreadpoolTimer(context->SystemTimer, nullptr, 0, 0);
			WaitForThreadpoolTimerCallbacks(context->SystemTimer, TRUE);
			CloseThreadpoolTimer(context->SystemTimer);

			delete context;
		}

		static void CALLBACK handleTimer(PTP_CALLBACK_INSTANCE instance, PVOID param, PTP_TIMER) noexcept
		{
			auto context = access_as<Context*>(param);
			lock_t lock(context->Mutex);

			// If the timer was restarted by its handler, it is scheduled when that handler returns.
			if ( !context->Armed || context->InHandler )
				return;

			auto now = clock_t::now();

			// A callback that was already queued when the timer was restarted can arrive early.
			if ( now < context->NextTimeout )
			{
				context->schedule();
				return;
			}

			if ( !context->Repeating )
			{
				context->Armed = false;
			}
			else if ( context->Interval > clock_t::duration::zero() )
			{
				// Timeouts missed because of a slow handler are skipped, while staying in phase.
				auto elapsed = (now - context->NextTimeout) / context->Interval + 1;
				context->NextTimeout += elapsed * context->Interval;
			}

			context->InHandler     = true;
			context->HandlerThread = std::this_thread::get_id();

			// Handlers can take a while, so allow the pool to use another thread for other work.
			lock.unlock();
			CallbackMayRunLong(instance);
			notify(context->ParentTimer);
			lock.lock();

			context->InHandler     = false;
			context->HandlerThread = std::thread::id{};

			if ( context->Orphaned )
			{
				lock.unlock();
				DisassociateCurrentThreadFromCallback(instance);
				destroy(context);
				return;
			}

			if ( context->Armed )
				context->schedule();

			// Notified with the lock held, since a waiting thread can destroy the context.
			context->HandlerDone.notify_all();
		}
	};

	SysTimer::SysTimer(Timer* timer)
	{
		auto context = std::make_unique<Context>();

		context->ParentTimer = timer;
		context->SystemTimer = CreateThreadpoolTimer(&Context::handleTimer, context.get(), nullptr);

		if ( nullptr == context->SystemTimer )
		{
			throw std::system_error(
				static_cast<int>(GetLastError()), std::system_category(), "Failed to create timer."
			);
		}

		mContext = context.release();
	}

	SysTimer::~SysTimer()
	{
		stop();

		{
			Context::lock_t lock(mContext->Mutex);

			if ( mContext->isHandlerThread() )
			{
				mContext->Orphaned = true;
				return;
			}
		}

		Context::destroy(mContext);
	}

	void SysTimer::start(const Chrono::Milliseconds& ms, bool repeating)
	{
		Context::lock_t lock(mContext->Mutex);

		// Another thread stopping the timer takes precedence over its handler restarting it.
		if ( mContext->StopWaiters > 0 && mContext->isHandlerThread() )
			return;

		mContext->Interval    = duration_cast<Context::clock_t::duration>(ms);
		mContext->NextTimeout = Context::clock_t::now() + mContext->Interval;
		mContext->Repeating   = repeating;
		mContext->Armed       = true;

		if ( !mContext->InHandler )
			mContext->schedule();
	}

#elif defined(STD_EXT_APPLE)

	static dispatch_queue_t timer_queue = 
		dispatch_queue_create("StdExt Timer Queue", DISPATCH_QUEUE_CONCURRENT);

	struct SysTimer::Context
	{
		using lock_t = std::unique_lock<std::mutex>;

		std::mutex              Mutex;
		std::condition_variable HandlerDone;

		dispatch_source_t   DispatchSource{nullptr};
		Timer*              ParentTimer{nullptr};

		dispatch_time_t     FirstTimeout{DISPATCH_TIME_FOREVER};
		uint64_t            Interval{DISPATCH_TIME_FOREVER};
		bool                Repeating{false};

		// True if there is a timeout to wait for.
		bool                Armed{false};

		// True while a timeout is being handled, which is done by HandlerThread.
		bool                InHandler{false};
		std::thread::id     HandlerThread{};

		// The number of threads in stop() waiting for the handler to finish.
		size_t              StopWaiters{0};

		bool isHandlerThread() const
		{
			return InHandler && std::this_thread::get_id() == HandlerThread;
		}

		/**
		 * Schedules the dispatch source for FirstTimeout.  Mutex must be held.
		 */
		void schedule()
		{
			dispatch_source_set_timer(DispatchSource, FirstTimeout, Interval, 0);
		}

		/**
		 * Cancels the timeout being waited for.  Mutex must be held.
		 */
		void disarm()
		{
			Armed = false;
			dispatch_source_set_timer(
				DispatchSource, DISPATCH_TIME_FOREVER, DISPATCH_TIME_FOREVER, 0
			);
		}

		// The dispatch source never runs more than one of its handlers at a time.
		static void handleTimer(void* param) noexcept
		{
			auto context = access_as<Context*>(param);
			lock_t lock(context->Mutex);

			if ( !context->Armed )
				return;

			// An event that was already pending when the timer was restarted can arrive early.
			if ( dispatch_time(DISPATCH_TIME_NOW, 0) < context->FirstTimeout )
			{
				context->schedule();
				return;
			}

			if ( !context->Repeating )
				context->Armed = false;

			context->InHandler     = true;
			context->HandlerThread = std::this_thread::get_id();

			// The parent may be destroyed by its own handler, so it can not be used after this.
			lock.unlock();
			notify(context->ParentTimer);
			lock.lock();

			context->InHandler     = false;
			context->HandlerThread = std::thread::id{};
			context->HandlerDone.notify_all();
		}

		/**
		 * Runs once the source is cancelled and none of its handlers are running.
		 */
		static void handleDestruction(void* param) noexcept
		{
			auto context = access_as<Context*>(param);

			dispatch_release(context->DispatchSource);
			delete context;
		}
	};

	SysTimer::SysTimer(Timer* timer)
	{
		auto context = std::make_unique<Context>();

		context->ParentTimer    = timer;
		context->DispatchSource = dispatch_source_create(
			DISPATCH_SOURCE_TYPE_TIMER, 0, 0, timer_queue
		);

		if ( nullptr == context->DispatchSource )
			throw std::runtime_error("Failed to create timer.");

		mContext = context.release();

		auto source = mContext->DispatchSource;

		dispatch_set_context(source, mContext);
		dispatch_source_set_event_handler_f(source, &Context::handleTimer);
		dispatch_source_set_cancel_handler_f(source, &Context::handleDestruction);
		dispatch_source_set_timer(source, DISPATCH_TIME_FOREVER, DISPATCH_TIME_FOREVER, 0);
		dispatch_activate(source);
	}

	SysTimer::~SysTimer()
	{
		stop();

		// The context is released by handleDestruction(), after any handler has returned.
		dispatch_source_cancel(mContext->DispatchSource);
	}

	void SysTimer::start(const Chrono::Milliseconds& ms, bool repeating)
	{
		Context::lock_t lock(mContext->Mutex);

		// Another thread stopping the timer takes precedence over its handler restarting it.
		if ( mContext->StopWaiters > 0 && mContext->isHandlerThread() )
			return;

		int64_t ns_interval = duration_cast<nanoseconds>(ms).count();

		mContext->FirstTimeout = dispatch_time(DISPATCH_TIME_NOW, ns_interval);
		mContext->Interval     = repeating ?
			static_cast<uint64_t>(ns_interval) : DISPATCH_TIME_FOREVER;
		mContext->Repeating    = repeating;
		mContext->Armed        = true;

		mContext->schedule();
	}

#endif

#if defined(STD_EXT_WIN32) || defined(STD_EXT_APPLE)

	void SysTimer::notify(Timer* timer)
	{
		timer->onTimeout();
	}

	void SysTimer::stop()
	{
		Context::lock_t lock(mContext->Mutex);
		mContext->disarm();

		if ( mContext->InHandler && !mContext->isHandlerThread() )
		{
			++mContext->StopWaiters;
			mContext->HandlerDone.wait(lock, [this]() { return !mContext->InHandler; });
			--mContext->StopWaiters;
		}
	}

	Timer::Timer()
		: mInterval(0), mSysTimer(this)
	{
	}

	Timer::~Timer()
	{
		stop();
	}

	void Timer::start(Chrono::Milliseconds ms)
	{
		mInterval = ms;
		mSysTimer.start(ms, true);
	}

	void Timer::start()
	{
		start(mInterval);
	}

	void Timer::oneShot(Chrono::Milliseconds ms)
	{
		mInterval = ms;
		mSysTimer.start(ms, false);
	}

	void Timer::oneShot()
	{
		oneShot(mInterval);
	}

	void Timer::stop()
	{
		mSysTimer.stop();
	}

#else

	static timespec fromMs(const std::chrono::milliseconds& ms)
	{
		timespec ret;
		auto floor_seconds = floor<seconds>(ms);
		auto nano_seconds  = nanoseconds(ms - milliseconds(floor_seconds));

		ret.tv_sec  = floor_seconds.count();
		ret.tv_nsec = nano_seconds.count();

		return ret;
	}

	static milliseconds toMs(const timespec& ts)
	{
		auto nanosecs = nanoseconds(seconds(ts.tv_sec)) + nanoseconds(ts.tv_nsec);
		return duration_cast<milliseconds>(nanosecs);
	}

	class TimerHelper
	{
	public:
		static void doIntervalNotify(sigval sig)
		{
			Timer* timer_ptr = access_as<Timer*>(sig.sival_ptr);
			timer_ptr->onTimeout();
		}
		
		static void doOneshotNotify(sigval sig)
		{
			Timer* timer_ptr = access_as<Timer*>(sig.sival_ptr);
			timer_ptr->onTimeout();
			timer_ptr->mSysTimer.reset();
		}
	};

	SysTimer::SysTimer(Timer* parent, bool one_shot)
	{
		itimerspec itspec;
		itspec.it_interval = fromMs(parent->mInterval);
		itspec.it_value = itspec.it_interval;

		sigevent sig_event;
		sig_event.sigev_notify = SIGEV_THREAD;
		sig_event.sigev_value.sival_ptr = parent;
		sig_event.sigev_notify_function = one_shot ?
			&TimerHelper::doOneshotNotify :
			&TimerHelper::doIntervalNotify;
		sig_event.sigev_notify_attributes = nullptr;

		timer_create(CLOCK_REALTIME, &sig_event, &mHandle);
		timer_settime(mHandle, 0, &itspec, nullptr);
	}
	
	SysTimer::~SysTimer()
	{
		timer_delete(mHandle);
	}

	Timer::Timer()
		: mSysTimer{}
	{
	}

	Timer::~Timer()
	{
		stop();
	}

	void Timer::start(Chrono::Milliseconds ms)
	{
		mInterval = ms;
		mSysTimer.emplace(this, false);
	}

	void Timer::start()
	{
		start(mInterval);
	}
	
	void Timer::oneShot(Chrono::Milliseconds ms)
	{
		mInterval = ms;
		mSysTimer.emplace(this, true);
	}

	void Timer::stop()
	{
		mSysTimer.reset();
	}

#endif

}