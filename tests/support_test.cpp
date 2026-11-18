#include <gyldan/testing/allocation.h>
#include <gyldan/testing/reason.h>
#include <gyldan/testing/worlds.h>
#include <gtest/gtest-spi.h>
#include <array>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace gt = gyldan::testing;

namespace {
struct PlainWorld {
    static constexpr std::string_view name = "plain";
};

struct CheckingWorld {
    static constexpr std::string_view name = "checking";
};

using Worlds = gt::WorldList<PlainWorld, CheckingWorld>;

template <class World> class WorldsTest : public ::testing::Test {};

GYLDAN_WORLD_TESTS(WorldsTest, Worlds);

TYPED_TEST(WorldsTest, StableRegistrationName) {
    EXPECT_EQ(gt::world_name<TypeParam>(), TypeParam::name);
}

enum class Fault { first, second };

class Error : public std::runtime_error {
  public:
    Error() : std::runtime_error("not an assertion oracle") {}

    Fault fault() const noexcept {
        return Fault::second;
    }
};

class OtherError : public std::runtime_error {
  public:
    OtherError() : std::runtime_error("different accessor") {}

    Fault reason() const {
        return Fault::first;
    }
};

TEST(Reasons, InfersAccessorAndInvokesExactlyOnce) {
    unsigned calls = 0;
    EXPECT_EQ(gt::reason_of(&Error::fault,
                            [&] {
                                ++calls;
                                throw Error();
                            }),
              Fault::second);
    EXPECT_EQ(calls, 1U);
    EXPECT_EQ(gt::reason_of(&OtherError::reason, [] { throw OtherError(); }), Fault::first);
}

TEST(Reasons, UnexpectedExceptionPropagates) {
    EXPECT_THROW(gt::reason_of(&Error::fault, [] { throw OtherError(); }), OtherError);
}

TEST(Reasons, SuccessfulCallRecordsNonfatalFailure) {
    ::testing::TestPartResultArray results;
    std::optional<Fault> observed;
    {
        ::testing::ScopedFakeTestPartResultReporter capture(
            ::testing::ScopedFakeTestPartResultReporter::INTERCEPT_ONLY_CURRENT_THREAD, &results);
        observed = gt::reason_of(&Error::fault, [] {});
    }
    EXPECT_FALSE(observed);
    ASSERT_EQ(results.size(), 1);
    EXPECT_TRUE(results.GetTestPartResult(0).nonfatally_failed());
}

TEST(Allocation, FaultsAndLiveAccounting) {
    auto &faults = gt::AllocationControl::current();
    faults.disarm();
    const auto before = faults.live_bytes();
    {
        std::vector<std::byte, gt::ControlledAllocator<std::byte>> bytes;
        faults.fail_after(gt::AttemptCount::of(0));
        EXPECT_THROW(bytes.resize(100), std::bad_alloc);
        EXPECT_TRUE(bytes.empty());
        faults.disarm();
        bytes.resize(100);
        EXPECT_GE(faults.live_bytes(), gyldan::base::ByteCount::bytes(100));
    }
    EXPECT_EQ(faults.live_bytes(), before);
}

TEST(Allocation, CrossThreadFreeDebitsAllocatingThread) {
    using gyldan::base::ByteCount;
    gt::ControlledAllocator<std::byte> allocator;
    auto &owner = gt::AllocationControl::current();
    const auto owner_before = owner.live_bytes();
    auto *allocation = allocator.allocate(17);
    EXPECT_EQ(owner.live_bytes(), owner_before + ByteCount::bytes(17));

    auto freeing_thread_bytes = ByteCount::bytes(0);
    std::thread freeing_thread([&] {
        gt::ControlledAllocator<std::byte>{}.deallocate(allocation, 17);
        freeing_thread_bytes = gt::AllocationControl::current().live_bytes();
    });
    freeing_thread.join();

    EXPECT_EQ(freeing_thread_bytes, ByteCount::bytes(0));
    EXPECT_EQ(owner.live_bytes(), owner_before);
}

TEST(Allocation, AllocationCanOutliveAllocatingThread) {
    struct alignas(64) AlignedValue {
        std::array<int, 64 / sizeof(int)> values;
    };

    using gyldan::base::ByteCount;
    AlignedValue *allocation = nullptr;
    auto owner_bytes = ByteCount::bytes(0);
    std::thread owner([&] {
        gt::ControlledAllocator<AlignedValue> allocator;
        allocation = allocator.allocate(1);
        std::construct_at(allocation, AlignedValue{{42}});
        owner_bytes = gt::AllocationControl::current().live_bytes();
    });
    owner.join();

    auto &freeing_thread = gt::AllocationControl::current();
    const auto before = freeing_thread.live_bytes();
    EXPECT_EQ(owner_bytes, ByteCount::bytes(sizeof(AlignedValue)));
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(allocation) % alignof(AlignedValue), 0U);
    EXPECT_EQ(allocation->values.front(), 42);
    std::destroy_at(allocation);
    gt::ControlledAllocator<AlignedValue>{}.deallocate(allocation, 1);
    EXPECT_EQ(freeing_thread.live_bytes(), before);
}
} // namespace
