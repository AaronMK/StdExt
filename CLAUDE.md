# StdExt

C++20 library. Public headers are in `include/StdExt`, sources in `src`, tests in `test`.

## Build and test

```
cmake -S . -B build
cmake --build build --config Debug --parallel
```

- This builds the `StdExt` library and the `test` executable. With single-configuration
  generators (the default on macOS and Linux), set the configuration with
  `-DCMAKE_BUILD_TYPE=Debug` in the first command instead.
- `test` returns 0 even when checks fail. Look for `TEST FAILURE` in its error output, and
  make sure that it ran to the end instead of aborting part way.
- Test Debug and Release. Some checks and assertions only exist in Debug.
- Source files use tabs and CRLF line endings.

## Compiler notes

- MSVC 14.52 rejects partial specializations that use constrained `auto` template parameters
  (C2753). Use `template<auto x> requires Concept<decltype(x)>`, as in `Callable.h`.
- MSVC accepts casts involving ambiguous or private base classes in `requires` expressions.
  See `UsableBase` in `Memory/Casting.h`.

## Pending platform checks

The changes below were made in December 2026 and only built and run on Windows (MSVC 14.44 and
14.52). When working on one of these platforms, tell the user which of its items are still
pending, and offer to do them. Delete each item once it is done, and this section when it is
empty.

### macOS

- [ ] Build, and run the full test suite in Debug and Release. These have never run on macOS:
  - `testWideConversions()` in `test/String_Test.cpp`, which checks exact `wchar_t` values
    through the iconv code paths.
  - The incomplete character check in `convert()` in `src/String.cpp`.
  - The `UsableBase` constraint on `cast_pointer()` in `Memory/Casting.h`.
  - `testTimerStop()` in `test/Concurrent/Timer_test.cpp`.
- [ ] Found by reading `src/Concurrent/Timer.cpp`, not confirmed: if a timer's handler stops
  its own timer and keeps running, destroying the timer from another thread may not wait for
  the handler. If confirmed, fix it and enable `testTimerWithinHandler()` for macOS, which is
  currently only for Windows.

### Linux

- [ ] Build, and run the full test suite in Debug and Release. The macOS list applies, except
  for `testTimerStop()`, which is disabled on Linux.
- [ ] `Timer::stop()` uses `timer_delete()`, which does not wait for a running handler. Make it
  wait, then enable `testTimerStop()` and `testTimerWithinHandler()`.
- [ ] `Timer::oneShot()` without arguments is declared but not defined, so using it does not
  link.
