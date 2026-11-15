# gyldan-testing: requirements

Status: 16 November 2026. Requirements, with proposed interfaces. A signature
marked *proposed* is a starting point for review, not a decision.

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

### Temporary folders and files

- **TEST-20.** A temporary folder is made with a unique name and removes
  itself, with everything in it, when the test ends, whether the test passed
  or not.
- **TEST-21.** A helper changes given bytes of a file in place, so that a
  test can damage a header, a checksum or the middle of a record and check
  that the damage is refused.
- **TEST-22.** A helper truncates a file to a given length, for a write that
  was cut short.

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

### Platforms

- **TEST-40.** Everything here works on macOS, Linux and Windows. What differs
  between systems is in one source file per system, chosen by the build.

## Interface (proposed)

Namespace `gyldan::testing`.

```cpp
// Worlds (TEST-2, TEST-3): a repository lists its worlds once.
template<class... Worlds> struct WorldList;
#define GYLDAN_WORLD_TESTS(Suite, Worlds)      // makes Suite a typed test suite over Worlds
//   TYPED_TEST(Suite, name) { /* TypeParam is the world */ }
template<class World> std::string world_name();   // what a run is reported under

// Faults by name
template<class Error, std::invocable Call>
auto reason_of(Call&& call);                   // the error's named reason; fails the check if none is raised

// Temporary folders and files
class TemporaryFolder {
public:
    TemporaryFolder();
    ~TemporaryFolder();
    const std::filesystem::path& path() const noexcept;
};
void patch_bytes(const std::filesystem::path&, base::ByteOffset at, base::ByteView bytes);
void truncate_file(const std::filesystem::path&, base::ByteCount length);

// Helper processes
enum class Ending { exited, killed };
struct Ended { Ending ending; ExitStatus status; };

class HelperProcess {
public:
    static HelperProcess start(std::string_view program, std::span<const std::string> arguments);
    Ended wait();
    void kill();
};
class StartGate {                              // TEST-33
public:
    explicit StartGate(const TemporaryFolder&);
    std::string argument() const;              // what to pass to each helper
    void open();
};
```

## Tests required

- A typed test over two worlds runs in both and reports each under its
  world's name.
- A temporary folder is gone after a test that passed and after one that
  threw.
- A helper process that exits, one that is killed, and one that is still
  running when its test ends.

## Out of scope

- Stand-ins for files and locks:
  [gyldan-files](../../gyldan-files/dev-docs/REQUIREMENTS.md) supplies them.
- Stores for testing structures:
  [gyldan-store](../../gyldan-store/dev-docs/REQUIREMENTS.md) supplies them.
- Support for the Python tests.

## Open decisions

None.
