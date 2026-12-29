#ifndef _STD_EXT_CONCURRENT_TIMER_H_
#define _STD_EXT_CONCURRENT_TIMER_H_

#include "../Concepts.h"
#include "../Platform.h"

#include "../Chrono/Duration.h"

#if defined(STD_EXT_APPLE)
#	include <dispatch/dispatch.h>

#	include <atomic>
#	include <mutex>
#elif !defined(STD_EXT_WIN32)
#	include <time.h>
#endif

#include <optional>

namespace StdExt::Concurrent
{
	class Timer;

#if defined(STD_EXT_WIN32)

	/**
	 * @internal
	 * @brief
	 *  Wraps a system threadpool timer that lasts as long as its parent Timer.  It never
	 *  runs more than one callback of the parent at a time.
	 */
	class STD_EXT_EXPORT SysTimer final
	{
	private:
		struct Context;
		Context* mContext;

		static void notify(Timer* timer);

	public:
		SysTimer(const SysTimer&) = delete;
		SysTimer& operator=(const SysTimer&) = delete;

		explicit SysTimer(Timer* timer);
		~SysTimer();

		void start(const Chrono::Milliseconds& ms, bool repeating);
		void stop();
	};
#elif defined(STD_EXT_GCC) || defined(STD_EXT_CLANG)
	class STD_EXT_EXPORT SysTimer final
	{
		timer_t mHandle{};
	public:
		SysTimer(Timer* parent, bool one_shot);
		~SysTimer();
	};
#elif defined(STD_EXT_APPLE)
	class STD_EXT_EXPORT SysTimer final
	{
	private:
		struct TimerContext
		{
			std::recursive_mutex InTimer;
			dispatch_source_t    DispatchSource;
			Timer*               ParentTimer;
		};

		TimerContext* mContext;

		static void handleTimer(void* ctxt);
		static void handleDestruction(void* ctxt);

	public:
		SysTimer(Timer* timer, const Chrono::Milliseconds& ms, bool one_shot);
		~SysTimer();
	};
#endif

	/**
	 * @brief
	 *  A timer class that runs within the context of the system threadpool.
	 *
	 * @details
	 *  Timeouts of the same timer do not overlap, but those of different timers can run at the
	 *  same time on different threads.
	 *
	 * @note
	 *  Derived classes must call stop() in their destructor.  By the time the destructor of
	 *  Timer does so, the members that onTimeout() uses have already been destroyed.
	 */
	class STD_EXT_EXPORT Timer
	{
	private:
		friend class SysTimer;
		friend class TimerHelper;

		Chrono::Milliseconds mInterval;
	#if defined(STD_EXT_WIN32)
		SysTimer mSysTimer;
	#else
		std::optional<SysTimer> mSysTimer;
	#endif

	public:
		Timer(const Timer&) = delete;
		Timer(Timer&&) = delete;

		Timer& operator=(const Timer&) = delete;
		Timer& operator=(Timer&&) = delete;

		Timer();
		virtual ~Timer();

		/**
		 * @brief
		 *  Sets the interval of the timer.
		 */
		void setInterval(Chrono::Milliseconds ms);

		/**
		 * @brief
		 *  Gets the timer interval.
		 */
		Chrono::Milliseconds interval() const;

		/**
		 * @brief
		 *  Sets the interval and starts the timer.  If the timer is
		 *  already running, its interval will be updated.
		 */
		void start(Chrono::Milliseconds ms);

		/**
		 * @brief
		 *  Starts a timer that has already had its interval set.
		 */
		void start();
		
		/**
		 * @brief
		 *  Triggers the timer event once after the passed interval.
		 */
		void oneShot(Chrono::Milliseconds ms);

		/**
		 * @brief
		 *   Triggers the timer event once after the previously set interval.
		 */
		void oneShot();

		/**
		 * @brief
		 *  Stops the timer if it is running.
		 *
		 * @details
		 *  On Windows and Apple platforms, this waits for a timeout that is being handled to
		 *  finish, and onTimeout() will not be called after it returns.  When called from within
		 *  onTimeout(), it does not wait, but there will be no further calls.
		 *
		 * @note
		 *  Since it can wait for onTimeout(), do not call this while holding a lock that
		 *  onTimeout() acquires.
		 */
		void stop();

	protected:

		/**
		 * @brief
		 *  Handler for timouts.
		 */
		virtual void onTimeout() = 0;
	};

	template<CallableWith<void> callable_t>
	class CallableTimer : public Timer
	{
	private:
		callable_t mHandler;

	public:
		CallableTimer(callable_t&& callable)
			: Timer(), mHandler( std::move(callable) )
		{
		}

		CallableTimer(const callable_t& callable)
			: Timer(), mHandler( callable )
		{
		}

		virtual ~CallableTimer()
		{
			// Must be done before mHandler is destroyed.
			stop();
		}

	protected:
		virtual void onTimeout() override
		{
			mHandler();
		}
	};
}

#endif // !_STD_EXT_CONCURRENT_TIMER_H_