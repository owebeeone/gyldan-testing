# gyldan-testing: requirements

Status: 16 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point, not a decision.

## Purpose

gyldan-testing is what the tests of the C++ repositories share: the way a
test is run in every setting it applies to, and the helpers for temporary
folders, damaged files and helper processes. The tests themselves are written
with GoogleTest. It exists so that no
repository copies them and so that every repository's tests read the same
way.

## Where it sits

- **Uses:** [gyldan-base](../../gyldan-base/dev-docs/REQUIREMENTS.md), and,
  from outside gyldan, GoogleTest.
- **Used by:** the tests of every C++ repository, and by nothing that ships.
  See [the repository map](../../dev-docs/repo-map.md).
- **Rules for the code:**
  [C++ coding standards](../../dev-docs/CPP_CODING_STANDARDS.md).

## Requirements

### The framework and worlds

- **TEST-1.** C++ tests are written with GoogleTest. No repository uses
  another framework or a harness of its own.
- **TEST-2.** A **world** is a traits class that binds every collaborator the
  code under test takes. A test that applies to more than one world is a
  typed test over worlds: it runs once for each and is reported under each
  world's name.
- **TEST-3.** A repository states its worlds in one place. Adding a world
  makes every such test of that repository run in it.
- **TEST-4.** The build discovers every test, so that the build's test runner
  reports each test by name and can run one alone.
- **TEST-5.** What this repository adds to GoogleTest is header-only and
  needs nothing more to be linked.
- **TEST-6.** A test that expects the process to end, such as a write through
  a read-only mapping, is a GoogleTest death test where one can be used, and
  a helper process otherwise.

### Faults by name

- **TEST-10.** A helper runs a call that is expected to be refused and returns
  the named reason of the error raised, so that a test compares reasons and
  never reads a message.
- **TEST-11.** A call that was expected to be refused and was not is a failed
  check.
- **TEST-12.** The one helper serves every error type of gyldan, whatever
  name the type gives the accessor of its reason. The test names the
  accessor, and the helper takes the error type and the type of the reason
  from it.

### Temporary folders and files

- **TEST-20.** A temporary folder is made with a unique name and removes
  itself, with everything in it, when the test ends, whether the test passed
  or not.
- **TEST-21.** A helper changes bytes of a file in place, so that a test can
  damage a header, a checksum or the middle of a record and check that the
  damage is refused. It gives the test the bytes that are at a position and
  writes back what the test makes of them, so that a test can flip one bit or
  add one to a number without knowing its value.
- **TEST-22.** A helper truncates a file to a given length, for a write that
  was cut short.
- **TEST-23.** A helper writes a file with given bytes, replacing any file of
  that name, for placing a file that is not gyldan's or that is garbage.
- **TEST-24.** A temporary folder's path is unique among the folders of its
  own process and among all test processes running at the same time. Its
  name carries a name the test gives, or the running test's name when the
  test gives none, so that a folder left behind can be traced to its test.
- **TEST-25.** A temporary folder exists and is empty when it is handed to
  the test: anything an earlier run left at its path is removed first. A test
  whose code must create its own folder uses a path inside it.

### Helper processes

- **TEST-30.** A test can start a helper program as a separate process, pass
  it arguments, wait for it and read its exit status.
- **TEST-31.** A helper process is started by spawning, never by forking the
  test process. The test process may hold locks and mappings that a forked
  copy must not inherit.
- **TEST-32.** A test can kill a helper process outright, with no chance for
  it to clean up, and can tell that this is how it ended.
- **TEST-33.** Two processes can be made to start a step at the same moment,
  so that a race between them is exercised.
- **TEST-34.** A helper program that is still running when its test ends is
  killed.
- **TEST-35.** A test finds its helper programs without knowing where the
  build put them.
- **TEST-36.** A helper process is started with the environment of the test
  process.
- **TEST-37.** A helper program that cannot be found or started fails the
  test, with an error that names the program and the system's reason.
- **TEST-38.** Every wait on a helper process has a time limit, with a
  default of 20 seconds. When it passes, the helper is killed and the test
  fails, with what the helper printed in the message, so that a helper that
  hangs cannot hang the test run.
- **TEST-39.** A test can ask whether a helper process has ended, and how,
  without waiting for it.
- **TEST-42.** A test that needs a process made by `fork` has a helper
  program make it, and the helper reports for the parent and for the child
  in the lines of TEST-52. The test process itself is never forked (TEST-31).

### What a helper process reports, and how it ends

- **TEST-50.** Everything a helper process writes to its standard output and
  its standard error is captured, together and in order. The test can read
  it while the helper runs and after it ends.
- **TEST-51.** A test can wait until a helper process has reported that it
  reached a named point, which the helper does by printing a given line. The
  wait fails the test if the helper ends first or the time limit of TEST-38
  passes, with what the helper printed in the message.
- **TEST-52.** A helper program reports to its test in lines of text on its
  standard output: a word, a space, and the rest of the line, in which a
  number is written as `name=number`. A line is visible to the test as soon
  as the helper has written it.
- **TEST-53.** It supplies the reading of those lines: the lines that start
  with a given word, without the word, and the number of a given name in a
  line. A number that is not in the line fails the test.
- **TEST-54.** A test ends a helper process in one way only: the outright
  kill of TEST-32. A helper program can end itself in the same way at a point
  it chooses, by a call that works on every system.
- **TEST-55.** The ending of a helper process says whether it exited, and
  then with which exit code, was killed outright, or was ended by the system
  for a fault. Endings compare by value, and an ending gives a description
  for a failure message.
- **TEST-56.** Each failure of this group and of TEST-37 and TEST-38 is one
  error with a named reason: a helper that cannot be started, a time limit
  passed, a helper that ended before the line awaited, and a number that is
  not in a line.

### Platforms

- **TEST-40.** Everything here works on macOS, Linux and Windows. What differs
  between systems is in one header per system, chosen by the build's include
  path, so that TEST-5 still holds.
- **TEST-41.** It makes its own operating-system calls for what its helpers
  do: starting, waiting on and killing a process, and making, changing and
  removing files and folders. It uses
  [gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md) for none of
  them, because the tests of gyldan-files use this repository. Nothing here
  is part of the database or is used by code that ships, so the database's
  own operating-system calls are still all in gyldan-files.

## Interface (proposed)

Namespace `gyldan::testing`.

```cpp
// Worlds (TEST-2, TEST-3): a repository lists its worlds once.
template<class... Worlds> struct WorldList;
#define GYLDAN_WORLD_TESTS(Suite, Worlds)      // makes Suite a typed test suite over Worlds
//   TYPED_TEST(Suite, name) { /* TypeParam is the world */ }
template<class World> std::string world_name();   // what a run is reported under

// Faults by name (TEST-10 to TEST-12). The error's named reason; nothing, and
// a failed check, if the call raises no Error.
template<class Error, class Reason, std::invocable Call>
std::optional<Reason> reason_of(Reason (Error::*accessor)() const noexcept, Call&& call);
//   EXPECT_EQ(reason_of(&base::Damaged::reason, call), base::Damage::cut_short);

// Temporary folders and files
class TemporaryFolder {
public:
    TemporaryFolder();                                    // named after the running test
    explicit TemporaryFolder(std::string_view name);
    ~TemporaryFolder();
    const std::filesystem::path& path() const noexcept;   // exists; empty at first
};
template<std::invocable<std::span<std::uint8_t>> Change>                   // TEST-21
void patch_bytes(const std::filesystem::path&, base::ByteOffset at, base::ByteCount count, Change&& change);
void patch_bytes(const std::filesystem::path&, base::ByteOffset at, base::ByteView bytes);   // overwrites
void truncate_file(const std::filesystem::path&, base::ByteCount length);
void write_file(const std::filesystem::path&, base::ByteView bytes);       // TEST-23

// Helper processes
enum class Ending { exited, killed, faulted };
class ExitCode;                                // typed number: success(), of(int)
struct Ended {                                 // TEST-55
    Ending ending;
    std::optional<ExitCode> code;              // for one that exited
    std::string describe() const;              // for a failure message
    friend bool operator==(const Ended&, const Ended&) noexcept = default;
};

using TimeLimit = std::chrono::milliseconds;
inline constexpr TimeLimit standard_limit = std::chrono::seconds(20);      // TEST-38

class HelperProcess {
public:
    static HelperProcess start(std::string_view program, std::span<const std::string> arguments);
                                                       // throws HelperFailed if it cannot be started
    Ended wait(TimeLimit limit = standard_limit);      // throws HelperFailed past the limit
    std::optional<Ended> ended();                      // TEST-39: nothing while it runs
    void kill();
    std::string output() const;                        // TEST-50: everything printed so far
    void await_line(std::string_view line, TimeLimit limit = standard_limit);   // TEST-51
};

// What a helper reported (TEST-53)
std::vector<std::string> lines_starting(std::string_view output, std::string_view word);
std::uint64_t number_in(std::string_view line, std::string_view name);      // throws HelperFailed

// For helper programs (TEST-52, TEST-54)
void report(std::string_view word, std::string_view rest = {});   // one line, visible at once
[[noreturn]] void end_abruptly();                                 // as an outright kill

class StartGate {                              // TEST-33
public:
    explicit StartGate(const TemporaryFolder&);
    std::string argument() const;              // what to pass to each helper
    void open();
};

enum class HelperFault { cannot_start, timed_out, ended_before_line, number_missing };
class HelperFailed : public std::runtime_error {                  // TEST-56
public:
    HelperFault reason() const noexcept;
};
```

## Tests required

- A typed test over two worlds runs in both and reports each under its
  world's name.
- A refused call's reason returned, for error types whose accessors have
  different names; a call that is not refused fails the check.
- A temporary folder is gone after a test that passed and after one that
  threw. It exists and is empty at first, with something left at its path
  beforehand; folders made at once in one process and in several processes
  all differ; its name carries the name given.
- Bytes of a file changed through what was there, and overwritten; a file
  truncated; a file written whole over another.
- A helper process that exits, one that is killed, one that ends itself
  outright, and one that is still running when its test ends, each ending
  compared by value.
- A helper program found by name, and one that cannot be started, refused by
  its reason with the program named.
- A helper started with the test's environment.
- A helper's output read while it runs and after it ends, with standard
  output and standard error together.
- Waiting for a line: one that comes; one the helper ends without printing;
  one that does not come within the limit.
- A wait on a helper that never ends: the helper is killed and the failure
  carries its output.
- Asking whether a helper has ended, while it runs and after.
- Reported lines read back by word, and a named number read, with a missing
  one refused.
- Two helpers held at the gate start their step only once it is opened.
- On a system that has `fork`: a helper program that forks, with the lines of
  the parent and of the child both read by the test (TEST-42).

## Out of scope

- Stand-ins for files and locks:
  [gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md) supplies them.
- Stores for testing structures:
  [gyldan-store](../../gyldan-store/dev-docs/REQUIREMENTS.md) supplies them.
- Support for the Python tests.

## Open decisions

None.
