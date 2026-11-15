# gyldan-testing design

Status: 16 November 2026. First-build design for
[REQUIREMENTS.md](REQUIREMENTS.md). New API spellings and file names below are
proposals. This document does not claim the helpers or their tests already
exist. The [shared brief](../../dev-docs/DESIGN_BRIEF.md) and
[dependency contracts](../../dev-docs/DEPENDENCY_CONTRACTS.md) govern scope.

## Responsibility and boundary

This repository supplies the small, reusable layer around GoogleTest: named
typed worlds, refusal assertions, temporary resources, deliberate on-disk
damage, freshly spawned helper programs, coordinated process starts, build
discovery and common source-check plumbing. It does not supply another test
framework or a database test implementation.

Its only Gyldan dependency is base. GoogleTest is an external test dependency.
Nothing that ships in a Gyldan library or Python wheel depends on this target.
An implementation agent may add this member's headers, helper self-tests,
build integration and checker rules; modifications to other members or
external tools need their owners. This authoring task changes documentation
only.

| Concern | Owner and use here |
| --- | --- |
| Semantic quantities, UUID values, stored-object admissibility | Base defines them; this repository uses their public contracts. |
| Memory files, locks, fault schedules and crash persistence model | Files supplies them; consumer worlds bind them without testing importing files. |
| Plain/checking stores, relocation and allocation failures | Store supplies them; its conformance suites remain there. |
| Model conformance, logical records and backend factories | Core owns C++ suites; core-py owns Python suites. Concrete implementations instantiate them. |
| Segment/provider conformance | Generations owns it; mapped runs it on native segments. |
| Crash points and expected recovery results | Journal, mapped and shared own domain events and oracles. This repository coordinates child execution and reports outcomes. |
| Test framework and result reporting | GoogleTest/CTest; wrappers preserve their named tests and failure reporting. |

The production-only interpretation of FILES-1 is explicit: TEST-20 through
TEST-40 require this test-only repository to create files and operate helper
processes despite its base-only dependency. Its private OS adapters are not a
second production file service. Adding a dependency on files would create an
unnecessary test-bootstrap cycle and contradict the declared boundary.

## Module and build structure

Proposed header families are independently includable:

| Module | Responsibility |
| --- | --- |
| `worlds.h` | `WorldList`, stable world names and narrow GoogleTest typed-suite registration. |
| `reason.h` | Error-reason extraction, named refusal capture and diagnostic printers. |
| `temporary_folder.h` | Unique folder ownership and cleanup. |
| `file_damage.h` | Typed in-place patch and truncation helpers. |
| `process.h`, `process_types.h` | Fresh-image launch, lifecycle, deadlines, termination and named outcomes. |
| `start_gate.h`, `helper_channel.h` | Readiness/release protocol and small explicit parent/helper messages. |
| `helper_programs.h` | Typed helper identifiers resolved through generated build metadata. |
| `platform/<system>/gyldan/testing/platform.h` | One inline OS implementation header per target, selected by include path. |
| `cmake/GyldanTesting.cmake` | Interface target, test discovery, helper-target registration and source-check invocation. |
| `checks/` | Raw-source parser rules, fixtures and policy-provider interface. No runtime library dependency. |
| `tests/worlds.h`, `tests/helpers/` | Harness self-test worlds and helper executables; not consumer test cases. |

TEST-5's header-only rule and TEST-40's platform-source rule are reconciled by
selecting one inline implementation header, which is a source file, per OS.
There is no compiled `gyldan-testing` library or additional Gyldan object file
to link. OS entry points use the normal platform toolchain support. Common
protocol algorithms are templates over a platform policy so a self-test can
replace launch/wait/file calls with deterministic failures. Native policies
have identical interfaces and contain only resource operations.

The build selects the platform include directory; project headers do not use
`#if`, `#ifdef` or conditional attributes. Headers use a nonconditional include
mechanism. External GoogleTest and OS header internals are outside this source
rule; exclude those source trees rather than suppressing violations in owned
code. All control-flow bodies are compound statements.

Provide an interface target with base, GoogleTest and the selected headers as
usage requirements. Link consumers to GoogleTest's selected main or their own
small GoogleTest main when helper registration requires it. Do not hide test
registration in a static initializer that needs a custom main in every member.

Use CMake's executable-driven `gtest_discover_tests` so each typed
instantiation is visible to CTest and individually selectable. The official
[CMake GoogleTest module](https://cmake.org/cmake/help/latest/module/GoogleTest.html)
documents this route and its cross-compilation emulator requirement. Native
three-platform runs remain required; discovery on one host is not evidence
that another target ran. Cross-compiled binaries use a configured runner or
report discovery as unavailable, never as a zero-test success.

## Worlds and reusable suites

A world is a traits class naming the collaborators required by the test suite,
not an object owning all of Gyldan. The suite declares a small capability
contract. For example, store allocation conformance needs a factory,
transaction lifecycle and byte-image inspection; it does not require a folder
or database. Each consumer repository declares its worlds once in
`tests/worlds.h` and uses that list for every applicable typed suite.

`WorldList<W...>` is a light alias/adaptor to GoogleTest types. The optional
`GYLDAN_WORLD_TESTS` macro performs registration only; it must not redefine
assertion behavior, manually loop over worlds, or swallow one world's failure.
Names are explicit stable identifiers such as `plain`, `checking`, `heap`,
`mapped`, `memory_files` and `disk_files`, supplied by each world's traits.
Reject empty, invalid or duplicate names at registration/configuration. A
world rename is a visible test-name change, not a compiler-dependent demangled
type name.

Common domain suites remain with their provider. Testing provides the
registration/name glue for GoogleTest typed and type-parameterized tests.
[GoogleTest's advanced guide](https://google.github.io/googletest/advanced.html)
describes those mechanisms. An owner can register a conformance suite once;
consumers instantiate it against their own worlds without the provider
including or linking its consumers.

Capability-specific suites use an explicit subset from the one world registry.
Do not register an in-memory mapping world merely to make a Cartesian product
look complete: files deliberately has no fake mmap. A declared required world
must compile and run; routine unsupported-world `GTEST_SKIP` is not a way to
claim conformance. Native-process tests have a separately named suite from
pure protocol tests, with their required world stated explicitly.

Every fixture starts with fresh state. Randomized schedules use a supplied
seed and record the seed plus operation sequence on failure. The harness does
not introduce ambient randomness into data generation or expected results.
Base's counting UUID source, files' deterministic crash choices and store's
allocation controls remain owner-provided collaborators.

## Refusal assertions and typed diagnostics

`reason_of<Error>(call)` invokes the call exactly once. On the expected error,
it extracts a named reason using a small `ReasonTraits<Error>` adapter. The
default uses `error.reason()`; a consumer may adapt an exception whose type
itself names the reason without changing that production exception. The helper
does not inspect `what()` to classify a fault.

The proposed result is `RefusalCapture<Reason>` rather than an uninitialized
or fabricated `Reason`. It holds one of `observed`, `not_refused` or
`different_error`, with a reason only for the first state. Comparison with a
reason succeeds only for `observed`; its GoogleTest printer names the capture
state. Missing refusal records a nonfatal GoogleTest failure at the supplied
source location before returning the invalid capture. An unexpected exception
is recorded as a different error and retained for diagnostics/rethrow by the
fixture; it never masquerades as the requested error. No arbitrary default
enumerator represents success.

This revises the requirements' proposed return spelling while satisfying
TEST-10/11. A fatal GoogleTest assertion cannot safely be placed in an arbitrary
non-void helper; the official
[assertion placement guidance](https://google.github.io/googletest/advanced.html#assertion-placement)
is the reason the result has an explicit invalid state. Tests still compare
named reasons and never depend on message wording. Formatting error text is
permitted for human diagnostics after failure, not as a success-path side
effect or an assertion oracle.

Support quantities have semantic types: `ExitStatus`, `ProcessId`,
`ParticipantCount`, `Deadline`, `AttemptCount` and `MessageSequence`. Raw OS
integers are converted only in selected platform adapters. Source positions
are retained by value and output strings own their contents; diagnostic
objects do not borrow a destroyed exception or argument buffer.

## Temporary folders and deliberate file damage

`TemporaryFolder` exclusively owns one newly created directory under the
platform temporary root. Creation uses an atomic exclusive directory operation
with collision retry; uniqueness does not depend on a weak random seed. Use a
short ASCII generated component, keep the complete native path and support
Unicode in its parent. Acquire cleanup ownership immediately after creation,
before any subsequent fallible setup. The owner is movable and noncopyable.

Normal destruction recursively removes only that owned tree. Cleanup does not
follow a symlink/reparse point outside it and never interprets a user-provided
absolute child path as a cleanup target. Tests deliberately create such a link
and verify an external sentinel survives. A fixture closes helper resources
and mappings before directory removal; `HelperProcess` is destroyed before its
folder owner. An explicit `cleanup()` reports a named cleanup error. The
destructor does not throw, but records failure in the test's cleanup sink, so
an access-denied leak cannot silently pass. Bounded retries handle delayed
native close without an unbounded test hang.

TEST-20 covers test success, failed assertions and exception unwinding. A test
process that is itself killed cannot run RAII cleanup; native crash tests kill
a separately owned helper so the surviving parent retains cleanup ownership.
No background janitor or machine-wide temporary-folder sweep is added.

`patch_bytes(path, ByteOffset, ByteView)` opens an existing regular file
without following an unexpected link, verifies that the whole requested range
is within its current length, then completes positional writes without moving
the file or changing its length. Zero-byte patches are a no-op after argument
validation. The byte view is borrowed only for the call. A partial OS failure
raises a named helper failure; it does not claim rollback of already written
damage. The fixture then discards/recreates the damaged copy.

`truncate_file(path, ByteCount)` only shrinks an existing regular file. It
checks conversion to the native offset type before altering the file. Neither
helper calls a production checksum encoder to repair metadata automatically:
the test explicitly chooses which bytes become inconsistent. Close native
handles before reopening the database under test.

These helpers make visible on-disk corruption for native validation. They do
not simulate durability, certify power-loss persistence, or replace files'
in-memory `CrashState` model. A test needing a durable corrupt fixture uses an
explicit consumer-owned preparation step, rather than assuming helper close
flushes a drive cache.

## Fresh-image helper processes

`HelperProcess::start` resolves a typed `HelperProgram` through a generated
registry and launches that exact executable with an argument vector. No shell,
PATH search, executable-name guessing, or concatenated shell command is used.
The build registers helper targets and generates configuration-specific paths
using target metadata; TEST-35 therefore works for multi-configuration builds
and paths containing spaces. A user selecting one CTest test receives the same
registry as a whole-suite run.

The POSIX adapter uses `posix_spawn`/its explicit file actions; it does not
implement a fork-then-exec launcher. The Windows adapter uses `CreateProcessW`
with the exact application path and a tested argument encoder for the helper's
runtime. Reject embedded NULs. Round-trip empty strings, whitespace, quotes,
backslashes and non-ASCII input through an argument-echo helper. Native path
conversion is owned by the adapter, never by individual tests.

Only declared control-channel handles are inherited. Mark all parent fixture
handles close-on-exec/non-inheritable, and use the platform's explicit
inheritance list/file actions. Start the child in its declared working
directory and with controlled test environment overrides; do not depend on
the caller's current directory. Launch failure leaves no live child and closes
all temporary handles, including failure after partial channel setup.

The process owner has states `empty`, `running`, and `reaped`. It owns the
native process handle until reaped and is movable, not copyable. `wait()` is
idempotent after a terminal result and returns the same named outcome.
Tests use a deadline-aware overload; a timeout is a named harness failure,
followed by kill and reap, rather than a fabricated exit status.

`kill()` requests immediate termination without executing child destructors.
POSIX uses an uncatchable kill; Windows uses forced process termination.
Always wait/reap afterward. A child that already exited is reported according
to the observed native outcome; a racing kill request alone does not prove
the child was killed. The proposed `Ended` result distinguishes normal exit,
forced termination and unexpected signal/exception crash, retaining typed
native diagnostic information. This is an additive refinement of the two-case
illustrative enum in the requirements.

A running owner destroyed during any test path forcibly ends and reaps its
child. Destruction never detaches a helper. Fixtures that need descendants
must register them explicitly or use a platform containment capability; the
initial helper protocol does not spawn uncontrolled grandchildren. Timeout
and cleanup failures preserve enough path, helper ID and lifecycle information
to diagnose the failure without dumping environment secrets.

## Start gates, crash points and death tests

`StartGate` has a fixed typed participant count and phases `joining`, `ready`,
`released`, and `closed`. Its argument contains an opaque gate token and child
role. Each child signals readiness after it has opened its database/resources
and immediately before the step under test; only then does it block for the
common release. The parent waits for every expected participant, detects an
early exit, then opens the gate exactly once. A bounded deadline fails a
missing participant and cleans up all children. Sleep-based guesses are not a
substitute for readiness.

The platform implementation may use a shared read pipe with one release token
per ready POSIX child and a single manual-reset event on Windows. Readiness
responses use explicit per-child channels. Keep the POSIX release within the
platform's atomic write bound or reject an excessive participant count before
launch. A single parent release makes every child eligible; operating-system
scheduling does not promise execution in the same processor cycle. Race tests
repeat the operation with recorded schedules and assert observable exclusion
or publication properties, never a fragile equality of timestamps.

For precise kill points, a child sends a named domain event and blocks awaiting
an acknowledgement. The parent can acknowledge, release competing children,
or kill at that point. Event vocabulary belongs to the component under test
(for example, after journal sync or before publication). Testing's channel
transports an opaque event ID and sequence; it knows no journal protocol.
Observers are substituted collaborators in test builds, not unsolicited
shared-state instrumentation in production algorithms.

Use GoogleTest death tests for local expected-fatal operations when their
execution model is appropriate. A write through a read-only mapping should
run in an isolated fatal-test fixture, with no unrelated resources or threads
to inherit. When fresh image state, multiple processes, platform behavior or
specific kill timing matters, use `HelperProcess` instead. TEST-31 applies to
our helper launcher; do not silently use GoogleTest's POSIX fork-based death
mechanism as a substitute for that contract. The files owner's dedicated
fork-semantics test may deliberately fork *inside an already spawned helper*;
the GoogleTest parent remains uninvolved.

## Syntax-aware source checks

The standing source rules require checks across all owned platform files, not
only the compiler's selected translation units. Provide one explicit inventory
input per member covering public headers, private headers, tests, helpers and
every platform directory. Workspace invocation obtains member roots through
the supported workspace inventory; it must not trust a root Git-ignore search
that silently skips members. External/generated dependencies are distinguished
from owned generated output; generated Gyldan code remains subject to its
applicable policy.

Run a non-preprocessing concrete-syntax parser over that inventory. A
Tree-sitter-backed tool such as ast-grep is the proposed implementation route;
its [official introduction](https://ast-grep.github.io/guide/introduction.html)
documents syntax-based linting and C/C++/Rust support. Local inspection during
this design pass found clang but neither ast-grep nor Python Tree-sitter
bindings. No tool was installed and no parser result is claimed. The first
implementation step must exercise the candidate parser against the rule
fixtures before adopting/pinning it; this is development tooling, not a shipped
library dependency or justification to modify the parser upstream.

For C/C++, inspect control-flow body nodes for `if`, `else`, `for` (including
range-for), `while` and `do`: require a compound statement even when empty.
Allow an `else` body that is another `if` only when all branch bodies are
braced. Recognize comments, strings, macros and tokens with syntax, not regular
expressions counting braces. Inspect raw directive nodes and reject project
conditional preprocessor regions; do not let preprocessing erase the offending
branch. Owned macro replacement lists containing control-flow syntax need
dedicated parse-context fixtures or a separate syntax pass; an opaque macro
node is not evidence that its replacement obeys the rule. The initial world
registration macro contains no control flow. Treat parser errors affecting a
checked region as failure needing a fixture/policy resolution, not a clean
result.

The first implementation's language inventory is C++. If Rust is introduced,
register its parser rules before accepting it: conditional sections must be
inside `cfg_if!` blocks or enclosing modules, and conditional attributes may
not attach to individual unbraced declarations/imports. Attribute ownership
travels with the declaration. Ordinary nonconditional attributes are allowed.
Rules are scoped by language and requirement provenance; do not automatically
ban all attributes or require Rust infrastructure in this C++ first build.

Stored-object field completeness is a separate policy supplied by base.
The raw-source pass compares every declared nonstatic field with the explicit
storage schema and rejects omitted fields, including in inactive platform
sources. Base owns allowed leaf types and recursive admissibility; compiler
fixtures instantiate its concepts to check types. The syntax pass does not
claim to resolve every alias or prove an integer was not derived from a
pointer. Store owns the separate layout/lease checks. Together these checks
give useful evidence without pretending a syntax parser is a whole-program
memory-safety proof.

Semantic-number/representation-boundary checks may identify public bare
integer declarations and unapproved conversion-helper sites. An allowlist
entry must name its requirement or documented boundary; it cannot silently
waive a stated rule. Proposed standards (such as universally replacing bool
results) remain advisory until adopted by an authorized local design. Record
existing-code migrations separately; accepting a new checker does not mean
the entire workspace was migrated. The checker reports rule ID, file, span and
rule provenance, and emits no automatic edits in the first implementation.

## Acceptance and requirement coverage

The tests below belong to this repository. Native tests run on macOS, Linux
and Windows; deterministic policy tests run on any host. GoogleTest failures
raised by the refusal helper and cleanup sink are themselves tested using
GoogleTest's supported failure-capture facilities, outside measured operations.

| Requirement | Design mechanism | Acceptance evidence to implement |
| --- | --- | --- |
| TEST-1 | Narrow GoogleTest adapter | Compile a consumer suite with ordinary GoogleTest assertions; no second runner or competing test registry. |
| TEST-2 | Named typed worlds | Two distinguishable worlds execute the same test body, each appearing under its own stable name and separate result. |
| TEST-3 | Single world registry | Add a third self-test world in one declaration; discover every applicable suite in all three without editing test bodies. |
| TEST-4 | Executable test discovery | Compare enumerated GoogleTest cases with CTest names; select one typed case alone; missing runner/discovery is an error. |
| TEST-5 | Interface target and inline headers | Include all headers from two translation units and link with base/GoogleTest plus normal platform support only; no testing binary library. |
| TEST-6 | Death/helper selection | Local fatal fixture dies as expected; a native mapping fault uses a valid death test or fresh-image helper with the expected named ending. |
| TEST-10 | ReasonTraits and RefusalCapture | Invoke once, capture exact expected reason and compare it; altered error text does not change the assertion result. |
| TEST-11 | Explicit invalid capture/failure | Successful call and wrong exception both fail the helper self-test; neither produces a fabricated matching reason. |
| TEST-20 | Exclusive folder ownership/cleanup | Distinct concurrent folders; remove nested files on success, failed assertion and exception; external symlink sentinel survives; cleanup error is visible. |
| TEST-21 | Validated positional patch | Change only selected bytes, including first/middle/last; reject overflow/overrun and preserve length; partial write fault is reported. |
| TEST-22 | Checked shrinking truncate | Truncate at every byte of a fixture; reject growth and out-of-range conversion; reopening observes exact length. |
| TEST-30 | Registry-based spawn/wait | Argument echo, successful/failed child exit, missing executable, wait-after-reap and native status conversion. |
| TEST-31 | Fresh image and explicit handles | Parent holds a lock/mapping; child starts with no undeclared resource access; source/syscall inspection finds no fork launcher. |
| TEST-32 | Forced kill and reap | Child confirms readiness, parent kills, cleanup marker is absent, native outcome records forced termination; race with normal exit remains correctly classified. |
| TEST-33 | Readiness plus common release | No participant passes before release; all ready children proceed; early death/missing participant fails with bounded cleanup; repeated contention tests exercise both winners. |
| TEST-34 | Process RAII | End scopes by return, failed assertion and exception while child runs; verify child has ended and was reaped before folder cleanup. |
| TEST-35 | Generated helper registry | Single- and multi-configuration layouts, moved build directory after regeneration, spaces/Unicode in paths, and one selected CTest case find the right helper. |
| TEST-40 | Selected inline platform files | Build/run complete native self-tests on all three targets and run raw-source checks over all three directories on any host. |

Source-check acceptance is additional work required by the user's standing
rules and the base storage policy, not an invented TEST requirement. Fixtures
include every unbraced and empty body, allowed braced `else if`, misleading
comment/string braces, an error only in an inactive platform file, conditional
directives, parser errors, omitted stored fields and a permitted noncopyable
stored-reference field. A negative fixture must fail for the intended rule;
mere nonzero tool exit is insufficient evidence.

## Validation limits

Native acceptance is required on macOS, Linux and Windows. Syntax checks
across all platform sources complement execution on those targets. A killed
helper establishes process-death behavior; power-loss tests use the files
component's persistence model and each consumer's recovery oracle. No
machine-independent timing threshold is imposed here. See the relevant
[shared rationale](../../dev-docs/DESIGN_RATIONALE.md). Runtime and parser
acceptance tests remain implementation work.

## Implementation sequence and completion

1. Establish the interface target, two tiny worlds and GoogleTest/CTest named
   discovery. Prove header-only inclusion and exact helper-target resolution
   before building more harness abstractions.
2. Implement reason capture, named errors and temporary-folder RAII against
   fake platform policies; then native patch/truncate/cleanup on each target.
3. Implement fresh-image spawn, controlled handle inheritance, wait/kill/reap
   and the argument-echo/lifecycle helpers. Complete all cleanup-failure cases.
4. Add two-phase start gates and named event channels. Use them in a small
   native contention test; add appropriate death-test examples without a
   fork-based HelperProcess fallback.
5. Prove the non-preprocessing parser rules against all source-check fixtures,
   then connect base's field-schema policy and owner-declared source inventory.
   Keep compiler semantic fixtures separate from raw-source syntax checks.
6. Have store instantiate its capability suites, files its disk/memory suites,
   and core one fake model factory through the same world support. Confirm
   this repository imports none of those domains. Run the native matrix and
   test-discovery checks before consumers treat the harness as complete.

Completion requires passing evidence for TEST-1 through TEST-40 as listed,
no leaked child or normal-test temporary resource, individually selectable
world/test results, documented failure/timeout behavior, no shipped dependency
on testing, and source-check fixtures proving inactive platform coverage.
Exact adapter/registry names are bounded provider-consumer handshakes; there
is no deferred testing requirement. The external parser choice is an
implementation feasibility check, not an assumed upstream modification or a
reason to delay the independent harness algorithms.
