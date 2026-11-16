# Shared test support validation

16 November 2026. Implemented slice: typed-world registration, named-reason
assertions, injectable byte-buffer allocators/accounting, shared source checks,
isolated-header compilation and CMake consumer checks.

All **10 CTest checks passed in Debug and Release** through GCI on all seven
configured targets: native Pi ARM64/GCC 14.2, Windows x64/MSVC 19.44 on Windows 11,
Windows x64/MSVC 19.33 on Windows 10, macOS ARM64 and Rosetta x86_64/Apple Clang 21,
and WSL x86_64/GCC 14.3 and Clang 18.1.8. Every platform also installed the
package. Source and installed consumers independently found base/GoogleTest
and exercised the exported checker module using its actual installed path.

Controller evidence: `~/.gci/runs/20261116-201144-qey9y8ap/summary.json` and
per-target logs. Combined working-source manifest:
`5d2663f880f1a4a4bae42adca81b42bcb3446b41e828f95464f3163268f34b9c`.

Clang AddressSanitizer and UndefinedBehaviorSanitizer also passed all ten
checks with the sanitize preset through GCI:
`~/.gci/runs/20261116-201024-gmo_s__3/summary.json`, manifest
`88c54910342d940aa35c4e9e9098baf96dd7bc0f0cc044a6462e9d8448ce2fb8`.
The later ordinary-matrix snapshot additionally invokes the installed checker
from the consumer fixture; it changes no C++ helper implementation.

The tests cover one registration per named world, error/accessor inference,
exactly-once invocation, propagation of an unexpected error, failure reporting
when no error occurs, injected allocation failure, live-byte accounting and
lexical checker fixtures. Public headers compile separately. Store additionally
uses these helpers across its plain/checking conformance suite.

GCI's explicit dependency bundle was exercised on every target; its Python
regression suite passed nine checks, including deterministic working-source
capture, scratch exclusion, integrity validation, incremental updates and
parallel/sequential execution. GCI remains a separate Python tool.

Temporary folders, file damage/truncation, helper-process spawning/termination
and process barriers remain design work. The lexical checker does not prove
semantic coding rules. No performance or cross-process claims are made, and
GitHub Actions was neither triggered nor inspected.
