#include <gyldan/testing/worlds.h>
#include <gyldan/testing/reason.h>
#include <gyldan/testing/allocation.h>

TEST(InstalledHelpers, AllocationAccounting) {
    const auto before = gyldan::testing::AllocationControl::current().live_bytes();
    gyldan::testing::ControlledAllocator<std::byte> allocator;
    auto *memory = allocator.allocate(5);
    allocator.deallocate(memory, 5);
    EXPECT_EQ(gyldan::testing::AllocationControl::current().live_bytes(), before);
}
