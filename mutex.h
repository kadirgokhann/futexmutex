#include <atomic>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cerrno>

class FutexMutex
{

public:

	FutexMutex()
	{
		state.store(0, std::memory_order_relaxed);
	}

	void lock()
	{
		int expected = 0;

		if(state.compare_exchange_strong(expected, 1, std::memory_order_acquire))
		
			return;

		lockSlow();
	}

	void unlock()
	{
		state.store(0, std::memory_order_release);

		syscall(SYS_futex, reinterpret_cast<int*>(&state), FUTEX_WAKE, 1, nullptr, nullptr, 0);
	}

private:

	std::atomic<int> state;

	void lockSlow()
	{
		for(;;)
		{
			int val = state.load(std::memory_order_relaxed);

			if(val == 0)
			{
				int expected = 0;

				if(state.compare_exchange_strong(expected, 1, std::memory_order_acquire))
				
					return;
			}

			int r = syscall(
				SYS_futex,
				reinterpret_cast<int*>(&state),
				FUTEX_WAIT,
				1,
				nullptr,
				nullptr,
				0
			);

			if(r == 0 || errno == EAGAIN)
			
				continue;
		}
	}
};
