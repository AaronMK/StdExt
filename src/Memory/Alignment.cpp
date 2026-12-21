#include <StdExt/Memory/Alignment.h>

#include <StdExt/Platform.h>
#include <StdExt/Utility.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

#if defined(STD_EXT_APPLE)
#	include <malloc/malloc.h>
#endif

#if defined(STD_EXT_GCC) || defined(STD_EXT_CLANG)
#	include <malloc.h>
#endif

namespace StdExt
{
	void* alloc_aligned(size_t size, size_t alignment)
	{
		// apple-clang seems to have more strict parameter requirements.
		#if defined (STD_EXT_APPLE)
		alignment = nextMultipleOf<size_t>(alignment, sizeof(void*));
		size = nextMultipleOf<size_t>(size, alignment);
		#endif

		#if defined(STD_EXT_WIN32)
			return (size > 0) ? _aligned_malloc(size, alignment) : nullptr;
		#else
			return (size > 0) ? aligned_alloc(alignment, size) : nullptr;
		#endif
	}

	void free_aligned(void* ptr)
	{
		#if defined(STD_EXT_WIN32)
		if (nullptr != ptr)
			_aligned_free(ptr);
		#else
			free(ptr);
		#endif
	}

	void* realloc_aligned(void* ptr, size_t size, size_t alignment)
	{
	#if defined(STD_EXT_WIN32)
		// _aligned_realloc() already allocates for a null ptr and frees for a zero size.
		return _aligned_realloc(ptr, size, alignment);
	#else
		if (nullptr == ptr)
			return alloc_aligned(size, alignment);

		if (0 == size)
		{
			free_aligned(ptr);
			return nullptr;
		}

		#if defined (STD_EXT_APPLE)
			auto old_size = malloc_size(ptr);
		#else
			auto old_size = malloc_usable_size(ptr);
		#endif

		void* ret = alloc_aligned(size, alignment);

		// Like realloc(), leave the original allocation intact on failure.
		if (nullptr == ret)
			return nullptr;

		memcpy(ret, ptr, std::min(old_size, size));
		free(ptr);
		
		return ret;
	#endif
	}
}