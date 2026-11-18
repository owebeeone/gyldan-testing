# gyldan-testing

Header-only C++23 helpers around GoogleTest. This implements support needed by
gyldan-store; broader [requirements](dev-docs/REQUIREMENTS.md) include planned
file and process helpers. See [validation](dev-docs/VALIDATION.md).

| Header or CMake helper | Purpose |
| --- | --- |
| gyldan/testing/worlds.h | One WorldList, stable unique names, ordinary typed-suite registration |
| gyldan/testing/reason.h | reason_of infers error/reason, invokes once and propagates unexpected exceptions |
| gyldan/testing/allocation.h | Thread-local fault injection and live-byte accounting with ControlledAllocator |
| gyldan_check_sources(name, source_root) | Braced control flow and no C++ preprocessor conditionals |
| gyldan_check_headers(target, source_root) | Compile every public header in its own translation unit |
| gyldan_check_consumers(source_root, build_root) | Run tests/consumer against source and installed packages |

WorldList rejects empty, duplicate and nonidentifier names. Use
GYLDAN_WORLD_TESTS(Suite, Worlds), or WorldNames with normal GoogleTest
registration. Assertions, discovery, filters and execution remain GoogleTest.

reason_of(&Error::fault, call) accepts const accessors with/without noexcept.
Unexpected exceptions propagate. A successful call records a nonfatal failure
at the caller's location and returns an empty optional. Messages are never
classified.

AllocationControl::current().fail_after(AttemptCount::of(n)) refuses the next
injectable allocation after n successes. disarm() removes the schedule, and the
attempt count is cumulative. Each ControlledAllocator buffer counts toward the
allocating thread's live bytes until freed, including when another thread frees it.
Default injection targets byte/character buffers: allocator rebinds for metadata
such as MSVC debug iterator proxies are counted but not faulted inside noexcept
constructors. Supply another policy when needed. This replaces no global
allocator; store creation schedules stay in TestStore.

```cmake
find_package(gyldan-testing CONFIG REQUIRED)
target_link_libraries(my_tests PRIVATE gyldan::testing GTest::gtest_main)
gyldan_check_sources(SourceRules ${PROJECT_SOURCE_DIR})
```

The installed package finds base and GoogleTest. Development presets permit
pinned GoogleTest fetching. Source fallback for base is explicit through
GYLDAN_DEPENDENCY_ROOT. Only tests depend on this package.

```console
cmake --preset debug -DGYLDAN_DEPENDENCY_ROOT=..
cmake --build --preset debug
ctest --preset debug
gyldan-gci --repo gyldan-testing --dependency gyldan-base=gyldan-base --platforms rpi,win11-x64-ntfs,win10-x64-ntfs,macos-arm,macos-x86,wsl-gcc,wsl-clang --parallel
```

The source checker is a lexical guard, not a C++ parser or proof of semantic
rules. Fixtures exercise lexical exclusions and reported rules. Temporary
directories, corruption/truncation helpers, process spawning, kill/wait controls
and process barriers remain planned. GCI remains the separate Python runner.
