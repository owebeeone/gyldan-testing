# gyldan-testing design

Status: 16 November 2026. First-build design for
[REQUIREMENTS.md](REQUIREMENTS.md). New API spellings and file names below are
proposals except the implemented first slice documented in [README](../README.md)
and [VALIDATION](VALIDATION.md): worlds, refusal assertions, allocation controls
and shared CMake/source checks. File and process helpers remain planned.
The [shared brief](../../dev-docs/DESIGN_BRIEF.md) and
[dependency contracts](../../dev-docs/DEPENDENCY_CONTRACTS.md) govern scope.

## Responsibility and boundary

This repository supplies the small, reusable layer around GoogleTest: named
typed worlds, refusal assertions, temporary resources, deliberate on-disk
damage, freshly spawned helper programs, coordinated process starts, build
discovery and common source-check plumbing. It does not supply another test
framework or a database test implementation.

Its only Gyldan dependency is base. GoogleTest is an external test dependency.
Nothing that ships in a Gyldan library or Python wheel depends on this target.
Consume base's [typed quantities](../../gyldan-base/dev-docs/REQUIREMENTS.md#typed-numbers)
and [named errors](../../gyldan-base/dev-docs/REQUIREMENTS.md#errors), and apply the
stated [C++ rules](../../dev-docs/CPP_CODING_STANDARDS.md).
An implementation agent may add this member's headers, helper self-tests,
build integration and checker rules; modifications to other members or
external tools need their owners. The owner subsequently authorized this first
support implementation alongside store; the remaining file/process plan is
not claimed implemented.

| Concern | Owner and use here |
| --- | --- |
| Semantic quantities, UUID values, stored-object admissibility | Base defines them; this repository uses their public contracts. |
| Memory files, locks, fault schedules and crash persistence model | Files supplies them; consumer worlds bind them without testing importing files. |
| Plain/checking stores, relocation and allocation failures | Store supplies them; its conformance suites remain there. |
| Model conformance, logical records and backend factories | Core owns C++ suites; core-py owns Python suites. Concrete implementations instantiate them. |
| Segment/provider conformance | Generations owns it; mapped runs it on native segments. |
| Crash points and expected recovery results | Journal, mapped and shared own domain events and oracles. This repository coordinates child execution and reports outcomes. |
| Test framework and result reporting | GoogleTest/CTest; wrappers preserve their named tests and failure reporting. |

TEST-41 explicitly gives this test-only repository its own OS calls for
temporary files, folders and helper processes. FILES-1 governs the database
production OS boundary, so testing remains base-only. Its private OS adapters
are not a second production file service. Adding a dependency on files would create an
unnecessary test-bootstrap cycle and contradict the declared boundary.

## Module and build structure

Proposed header families are independently includable:

| Module | Responsibility |
| --- | --- |
| `worlds.h` | `WorldList`, stable world names and narrow GoogleTest typed-suite registration. |
| `reason.h` | Error-reason extraction, named refusal capture and diagnostic printers. |
| `temporary_folder.h` | Unique folder ownership and cleanup. |
| `file_damage.h` | Read-modify-write and overwrite patches, truncation and whole-file replacement. |
| `process.h`, `process_types.h` | Fresh-image launch, lifecycle, deadlines, termination and named outcomes. |
| `start_gate.h`, `helper_reports.h` | Readiness/release protocol, promptly visible text reports and report parsing. |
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

The test passes the named reason accessor and call to the one `reason_of`
helper. The accessor determines both the error class and reason type, including
accessors with different names such as `reason()` and `fault()`. A proposed
member-function-pointer adapter handles the requirements' const/noexcept
accessor shape; any further accessor forms are implementation choices, not a
requirement for consumers to specialize a trait. Invoke the call exactly once,
catch the inferred error class, and invoke that accessor on the caught error.
Never inspect `what()` to classify a fault.

The proposed result is `std::optional<Reason>`, as in the requirements. The
observed named reason is present only when that error was caught. A call that
returns successfully records a nonfatal GoogleTest failure at the caller's
source location and returns no reason. An unexpected exception remains a test
failure and is propagated with its original type; it never becomes a matching
reason. This avoids using a fatal GoogleTest assertion in a non-void helper or
fabricating a default enumerator for success. Human-readable error text may
be included after a failure, but is never an assertion oracle.

Support quantities have semantic types: `ExitCode`, `ProcessId`,
`ParticipantCount`, `TimeLimit`, `Deadline`, `AttemptCount` and `ReportedNumber`.
Duration aliases retain their time units. Raw OS integers are converted only
in selected platform adapters; conversion of parsed report numbers happens at
one named boundary into the test's required semantic quantity. The proposed
`number_in` signature's raw integer return is not a requirement and will be
replaced by this semantic result. Source positions and output strings own
their contents; diagnostic objects do not borrow destroyed exceptions or
argument buffers.

## Temporary folders and deliberate file damage

`TemporaryFolder` exclusively owns one directory under the platform temporary
root. Its generated name contains a sanitized caller-supplied label, or the
current GoogleTest suite/test name when no label is supplied, plus a unique
suffix. Keep the complete native path and support Unicode in its parent.
The generation/claim collaborator is replaceable in self-tests so collisions
and prior-run residue are deterministic cases.

Uniqueness covers all folders in one process and simultaneous test processes.
The proposed algorithm first claims a candidate name exclusively using a native
reservation that remains held for the folder's lifetime. A candidate claimed
by another live owner is skipped. Under that claim, remove any residue at the
chosen folder path from an earlier run, then create the empty directory before
returning it. Failure removes only resources acquired by this attempt and
releases the claim. The reservation and stale-removal protocol must be tested
against concurrent claimants before adoption; an unguarded existence check
followed by deletion is insufficient. A test whose subject must create a
folder receives a child path inside this already-created empty directory.

The owner is movable and noncopyable. Acquire cleanup ownership immediately
when the first native resource is claimed. Normal destruction recursively
removes only the owned tree and releases its reservation. Cleanup does not
follow a symlink/reparse point outside the tree or interpret a user-provided
absolute child path as a cleanup target. Test this using an external sentinel.
A fixture closes helpers and mappings before directory removal;
`HelperProcess` is destroyed before its folder owner. An explicit `cleanup()`
reports a named cleanup error. The destructor does not throw, but records
failure in the test's cleanup sink, so an access-denied leak cannot silently
pass. Bounded retries handle delayed native close without an unbounded hang.

TEST-20 covers success, failed assertions and exception unwinding. A test
process that is itself killed cannot run RAII cleanup; native crash tests kill
a separately owned helper so the surviving parent retains cleanup ownership.
No background janitor or machine-wide temporary-folder sweep is added.

`patch_bytes(path, ByteOffset, ByteCount, change)` opens an existing regular
file, validates the complete range against its length and reads that range
into owned bytes. It invokes `change` once with a mutable span of those bytes,
then writes the resulting bytes at the same position. The callback's span is
borrowed only for that call. A callback exception or a failed validation/read
leaves the file unchanged. This lets tests flip a bit or increment a field
without knowing its initial value. The overwrite overload accepts `ByteView`
and shares the range checks and positional writer. Successful patches preserve
the file's length and all bytes outside the selected range. Check offset/count
addition and native conversions before access; a zero-byte patch is a no-op
after validation. Reject unexpected links. A partial OS write failure is
reported and does not promise rollback; the fixture discards that damaged copy.

`truncate_file(path, ByteCount)` changes the file to the requested length after
checking its native offset conversion. The principal use is shrinking a fixture
at a cut-short write boundary; no extra shrink-only public restriction is
imposed by TEST-22. `write_file(path, ByteView)` creates a file or replaces its
complete contents, including shortening a longer file and creating an empty
file for an empty view. The input view is borrowed only during the call.
Validation happens before mutation; partial write or resize failure reports
the error and leaves the fixture unsuitable for reuse. These are fixture
operations, not atomic production file replacement services.

No helper automatically repairs checksums or metadata. Close native handles
before reopening the database under test. The helpers make visible on-disk
corruption; they neither simulate durability nor replace files' in-memory
crash model. Durable corruption setup belongs to the consumer, which must not
assume that closing a helper file flushes a drive cache.

## Fresh-image helper processes

`HelperProcess::start` resolves a helper name through a generated build
registry and launches that exact executable with an argument vector. A typed
identifier wrapper is a proposed convenience. The build supplies
configuration-specific target paths, so one selected CTest case and a whole
suite find the same helper even in multi-configuration builds or paths with
spaces. No shell, PATH search, guessed location or shell command concatenation
is used. An absent registry entry or OS launch failure raises `HelperFailed`
with `cannot_start`, the requested program name and the system diagnostic.
There is no live child or leaked handle on launch failure.

The POSIX adapter uses `posix_spawn` and explicit file actions; it never uses
a fork-then-exec launcher. Windows uses `CreateProcessW` with the exact
application path and a tested argument encoder for the helper runtime. Reject
embedded NULs. An argument-echo helper checks empty strings, whitespace,
quotes, backslashes and non-ASCII input. Native path conversion belongs to the
adapter. The child inherits the test process's environment; do not substitute
an empty environment or silently filter it. Tests inspect one dedicated
variable rather than dumping the inherited environment in diagnostics.

Only declared control and output handles are inherited. Mark parent fixture
handles close-on-exec/non-inheritable and use explicit platform inheritance
controls. Redirect both child standard output and standard error to the same
capture channel at launch, preserving their observed write order in one byte
stream. Bytes still buffered inside the child have not yet been written;
`report` below makes its line visible immediately. Separate pipes merged later
cannot provide this ordering and are not the chosen design.

The process owner is movable and noncopyable, with `empty`, `running` and
`reaped` states. It owns the native handle, output collector and terminal
result. Capture drains while the child runs, including during waits, so output
larger than the pipe buffer cannot deadlock a writer. `output()` returns an
owning snapshot of everything captured so far; after completion it retains the
complete captured output. There is no silent truncation. Collector storage
cost grows with output length; a capture/allocation failure fails the test and
ends the helper instead of losing bytes while reporting success.

Every wait, including line waits and process synchronization, has a monotonic
deadline and defaults to 20 seconds. A timed-out wait forcibly kills and reaps
the helper, drains the remaining available output and raises `HelperFailed`
with `timed_out` and captured output. Cleanup is bounded too. `wait()` caches
and returns the same terminal result on repeated calls. `ended()` polls
without waiting: it returns no value while running, otherwise the same cached
terminal result. Polling does not discard output or consume a status that a
later wait needs.

`kill()` is the only test-requested termination operation. It forces immediate
termination without child cleanup and is followed by reap; there is no gentle
termination/escalation API. A helper calls `end_abruptly()` to force its own
termination using the same cross-platform semantics. The proposed `Ended`
value contains `exited` and a typed exit code, `killed`, or `faulted`, compares
by value, and supplies a readable description. Native signal/exception details
may supplement the description. Platform adapters map normal exit, forced
kill/self-kill and native faults into these outcomes; normal exit codes must
not be mistaken for forced termination. A kill racing with a child that already
exited retains the actual observed outcome rather than claiming the request
proves termination.

A running owner destroyed during any test path forcibly ends and reaps its
child; it never detaches. A test requiring fork behavior spawns a helper first;
that helper may fork on a supporting system and report both parent and child
through the text protocol. Both descendants remain part of fixture cleanup,
using explicit registration or a platform containment mechanism. The test
runner itself is never forked. Native validation must establish this lifecycle
and outcome mapping on each target; no unsupported platform is treated as a
passing skipped test.

## Text reports and helper failures

`report(word, rest)` emits one line on stdout: the word, one space, the rest,
and a newline. It completes and flushes the write before returning so a waiting
test can observe it immediately. Numbers use named unsigned decimal fields
such as `parent pid=42`. Prefixes and fields belong to the test, not a database
protocol. Helpers reporting from both sides of a fork use distinguishable
words and flush their complete lines; the OS adapter keeps short protocol
lines within its noninterleaved write mechanism. Ordinary stdout/stderr text
is captured without being required to follow the report grammar.

`await_line` matches a complete requested line among captured lines; it does
not depend on pipe read boundaries or match a substring of another line.
Already captured lines count. If the helper ends before producing that line,
raise `HelperFailed` with `ended_before_line` and the final captured output.
The requested line wins if it is present in the final drain even when process
termination is observed first. If its deadline passes while the helper is
still running, use `timed_out`, kill/reap and include the output.

`lines_starting(output, word)` selects complete report lines with that exact
word followed by its separator, returns their remainder without the word or
separator, and preserves stream order. It does not mistake a longer prefix
for the requested word. `number_in(line, name)` locates the exact named numeric
field and converts it with checked range handling to `ReportedNumber`. A
missing valid field raises `HelperFailed` with `number_missing`; malformed or
out-of-range fields cannot yield a fabricated numeric value. The parsing
implementation owns byte offsets internally and does not expose raw counters
as semantic APIs.

One `HelperFailed` type covers process start, time limits, awaited lines and
report numbers, with named reasons `cannot_start`, `timed_out`,
`ended_before_line` and `number_missing`. Diagnostic context includes the
program, awaited line/field, native reason or captured output as applicable.
Tests classify failures by the reason accessor; strings are for explanation.
File-fixture and cleanup errors are separate local helper errors with named
reasons; they do not expand this four-reason process/report contract without
an owner decision.

Report parsing scans the supplied text in stream order. Output snapshots and
line results own copies; their time and storage costs are proportional to the
bytes returned. The collector retains all captured bytes until its owner is
destroyed. Patches use storage proportional to the selected range; overwrite
and whole-file writes can stream their borrowed input. Polling never waits for
process completion, and all blocking orchestration is bounded by deadlines.
Tests use explicit gates and reports rather than elapsed-time assumptions;
concurrent output order is the OS-observed stream order, not a predetermined
schedule between independent writers.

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
(for example, after journal sync or before publication). The text-report prefix
names the event and an optional typed sequence; a declared control channel
provides the acknowledgement. Testing knows no journal protocol.
Observers are substituted collaborators in test builds, not unsolicited
shared-state instrumentation in production algorithms.

Use GoogleTest death tests for local expected-fatal operations when their
execution model is appropriate. A write through a read-only mapping should
run in an isolated fatal-test fixture, with no unrelated resources or threads
to inherit. When fresh image state, multiple processes, platform behavior or
specific kill timing matters, use `HelperProcess` instead. TEST-31 applies to
the test process: when a death-test mode would fork that process, use a
freshly spawned helper instead. The dedicated fork-semantics fixture forks
only inside an already spawned helper and reads both process reports
(TEST-42).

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
documents syntax-based linting and C/C++/Rust support. Exercise the candidate
parser against the rule fixtures before adopting or pinning it; this is
development tooling, not a shipped library dependency or justification to modify the parser upstream.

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

Stored-object field completeness is a separate proposed policy supplied and
owned by base. Generic checker hooks can compare declared nonstatic fields
with an explicit schema, including in inactive platform sources. Adopting that
schema and its completeness rule belongs to base, not to a TEST requirement.
Base owns allowed leaf types, recursive admissibility and the compiler fixtures
that instantiate its concepts to check types. The syntax pass does not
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
| TEST-1 | Narrow GoogleTest adapter | Compile a consumer suite with ordinary GoogleTest assertions; no second runner or competing registry. |
| TEST-2 | Named typed worlds | Two worlds execute the same body, each with a stable name and separate result. |
| TEST-3 | One world registry | Add a third self-test world once; every applicable suite discovers all three without editing test bodies. |
| TEST-4 | Executable discovery | Compare enumerated cases with CTest names and run one typed case alone; unavailable discovery cannot report zero-test success. |
| TEST-5 | Inline interface target | Include all headers from two translation units and link with base/GoogleTest plus ordinary platform support; no testing binary library. |
| TEST-6 | Death-test/helper selection | Expected-fatal fixtures report the correct ending without a death-test mode that forks the test process. |
| TEST-10 | Accessor-driven reason capture | Invoke once and capture the exact reason; altered error text does not change the assertion. |
| TEST-11 | Failed check on missing refusal | Successful call fails and returns no reason; an unrelated exception remains a failure. |
| TEST-12 | Accessor type deduction | Two unrelated exception types with differently named accessors use the same helper with no per-type trait specialization. |
| TEST-20 | RAII folder ownership | Nested resources disappear after success, failed assertion and exception; external symlink sentinel survives; cleanup error is visible. |
| TEST-21 | Read-modify-write and overwrite patches | Flip an initially unknown byte and overwrite a second range; verify untouched bytes/length, callback-once behavior, exception-before-write and reported partial-write failure. |
| TEST-22 | Checked length change | Truncate at every byte of a fixture; reject invalid native conversion before mutation and verify exact resulting lengths. |
| TEST-23 | Whole-file writer | Create a new fixture, replace a longer one with shorter bytes and replace with empty bytes; each reopened result matches exactly. |
| TEST-24 | Named exclusive candidate claims | Create many concurrent folders in one and several processes; paths differ and carry explicit or current-test labels. |
| TEST-25 | Residue removal before return | Inject an exclusively claimable path with prior contents; construction returns an existing empty directory; a live owner's candidate is never cleared. |
| TEST-30 | Registry-based spawn and wait | Echo arguments, wait for success/failure exits and repeat waits after reap without losing the result. |
| TEST-31 | Fresh-image launch | Parent holds locks/mappings; child has no undeclared resources; source and native checks find no test-process fork launcher. |
| TEST-32 | Forced kill/reap | Kill a ready child, verify absent cleanup marker and killed ending; race with normal exit retains its real ending. |
| TEST-33 | Readiness and one release | Neither child passes before release; both proceed afterward; early death/missing participant fails with bounded cleanup. |
| TEST-34 | Process RAII | Return, failed assertion and exception while a child runs all end/reap it before folder cleanup. |
| TEST-35 | Build-derived helper registry | Single/multi-configuration builds, regenerated moved paths, Unicode/spaces and one selected case find the correct executable. |
| TEST-36 | Inherited environment | Set a dedicated parent variable, spawn and read its unchanged value from the child report. |
| TEST-37 | Named start failure | Missing name, nonexistent executable and native launch refusal yield `cannot_start` with program/native diagnostics and no leaked resources. |
| TEST-38 | Default bounded deadlines | Verify the 20-second default by controlled-clock tests; short native timeout kills/reaps a hanging child and includes its output. |
| TEST-39 | Nonblocking terminal poll | Poll a running child without waiting, then an exited child; repeated poll and wait agree by value. |
| TEST-40 | Selected inline platform headers | Build/run native self-tests on macOS, Linux and Windows; raw-source checks inspect every platform directory on any host. |
| TEST-41 | Isolated test-only OS adapters | Build/link the harness and files' tests without a testing-to-files dependency; production dependency inspection has no path to testing. |
| TEST-42 | Fork within spawned helper | On fork-supporting systems, read distinct parent and child reports, verify their outcomes, and leave no descendant after timeout/cleanup. |
| TEST-50 | One merged output channel | Alternate flushed stdout/stderr writes; read the ordered prefix while running and complete output after exit; exceed pipe capacity without deadlock or loss. |
| TEST-51 | Complete-line wait | Find an already captured/new line across arbitrary read chunks; early exit and timeout use distinct reasons and retain output; final-drain line wins over exit. |
| TEST-52 | Immediate report lines | A helper reports and blocks; the parent sees the line before releasing it and validates the word/space/named-number grammar. |
| TEST-53 | Report parsing | Extract exact-word lines in order, parse a named number and refuse a missing one; longer prefixes and unrelated fields do not match. |
| TEST-54 | Forced termination only | Parent kill and helper self-kill skip cleanup and produce killed outcomes on each platform; no graceful-termination entry point. |
| TEST-55 | Value-comparable ending | Normal success/nonzero exit, killed/self-killed and native fault compare as expected and have meaningful descriptions. |
| TEST-56 | Unified named process/report error | All four fault paths raise `HelperFailed` with their exact reason; assertions remain independent of message wording. |

Control-flow and conditional-compilation source checks come from the standing
rules, separately from the TEST requirements. Their fixtures include every
unbraced and empty body, allowed braced `else if`, misleading comment/string
braces, an error only in an inactive platform file, conditional directives and
parser errors. Base owns any added policy fixtures for omitted stored fields
and permitted noncopyable stored-reference fields; generic hooks can run them
without making their adoption a harness-completion prerequisite. A negative
fixture must fail for the intended rule; mere nonzero tool exit is insufficient
evidence.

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
2. Implement accessor-deduced refusal capture and named helper errors. Add
   folder naming, exclusive claim/residue cleanup and file read-modify-write,
   overwrite, truncate and replacement helpers with deterministic policy tests
   and native checks on every target.
3. Implement fresh-image spawn, inherited environment, explicit handle lists
   and one continuously drained output channel. Add bounded wait, nonblocking
   poll, kill/self-kill, outcome mapping and complete cleanup/failure cases.
4. Add report emission/parsing, complete-line waits and two-phase start gates.
   Exercise early exit, timeout, high-volume output and fork-inside-helper
   reporting; run a native contention case and suitable death-test examples.
5. Validate the non-preprocessing parser against the standing-rule fixtures
   and owner-declared inventory. Offer generic hooks for provider-owned policy
   fixtures; base integrates its schema audit independently. Keep compiler
   semantic fixtures separate from raw-source syntax checks.
6. Complete the native matrix and discovery checks using this repository's
   tiny worlds and helper programs. Isolated harness completion requires only
   base, GoogleTest and normal platform support. Separately, store, files and
   core owners instantiate their own suites during downstream integration;
   those implementations are not prerequisites for completing testing.

Completion requires passing evidence for every TEST requirement in the table,
no leaked child or normal-test temporary resource, individually selectable
world/test results, documented failure/timeout behavior, no shipped dependency
on testing, and source-check fixtures proving inactive platform coverage.
No testing requirement is deferred. Exact adapter and registry names are
local API choices; downstream owners instantiate their own conformance suites
and do not need to share domain implementations with this repository. The
external parser choice is an implementation feasibility check, not an assumed upstream modification or a
reason to delay the independent harness algorithms.
