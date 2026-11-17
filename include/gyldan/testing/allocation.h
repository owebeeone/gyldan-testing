#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <gyldan/base/byte_quantity.h>

namespace gyldan::testing {

class AttemptCount : public base::TypedNumber<AttemptCount, std::uint64_t> {
  public:
    static constexpr AttemptCount of(std::uint64_t count) noexcept {
        return AttemptCount(count);
    }

  private:
    friend struct base::NumberAccess;

    constexpr explicit AttemptCount(std::uint64_t count) noexcept : TypedNumber(count) {}

    static constexpr AttemptCount from_representation(std::uint64_t count) noexcept {
        return of(count);
    }
};

class AllocationControl {
  public:
    static AllocationControl &current() noexcept {
        thread_local AllocationControl control;
        return control;
    }

    void fail_after(AttemptCount successful_allocations) noexcept {
        remaining_ = base::NumberAccess::raw(successful_allocations);
    }

    void disarm() noexcept {
        remaining_.reset();
    }

    AttemptCount attempts() const noexcept {
        return AttemptCount::of(attempts_);
    }

    base::ByteCount live_bytes() const noexcept {
        return base::ByteCount::bytes(live_);
    }

    void before_element_allocation() {
        ++attempts_;
        if (remaining_) {
            if (*remaining_ == 0) {
                throw std::bad_alloc();
            }
            --*remaining_;
        }
    }

    void allocated(base::ByteCount count) noexcept {
        live_ += base::NumberAccess::raw(count);
    }

    void freed(base::ByteCount count) noexcept {
        live_ -= base::NumberAccess::raw(count);
    }

  private:
    std::optional<std::uint64_t> remaining_;
    std::uint64_t attempts_ = 0;
    std::uint64_t live_ = 0;
};

struct ByteAllocationPolicy {
    template <class T>
    static constexpr bool injectable =
        std::is_same_v<T, std::byte> || std::is_same_v<T, std::uint8_t> || std::is_same_v<T, char>;
};

template <class T, class Policy = ByteAllocationPolicy> class ControlledAllocator {
  public:
    using value_type = T;
    using is_always_equal = std::true_type;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;

    template <class U> struct rebind {
        using other = ControlledAllocator<U, Policy>;
    };

    ControlledAllocator() noexcept = default;

    template <class U> ControlledAllocator(const ControlledAllocator<U, Policy> &) noexcept {}

    T *allocate(std::size_t count) {
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
            throw std::bad_array_new_length();
        }
        if constexpr (Policy::template injectable<T>) {
            AllocationControl::current().before_element_allocation();
        }
        T *result = std::allocator<T>{}.allocate(count);
        AllocationControl::current().allocated(
            base::ByteCount::bytes(static_cast<std::uint64_t>(count * sizeof(T))));
        return result;
    }

    void deallocate(T *pointer, std::size_t count) noexcept {
        std::allocator<T>{}.deallocate(pointer, count);
        AllocationControl::current().freed(
            base::ByteCount::bytes(static_cast<std::uint64_t>(count * sizeof(T))));
    }

    template <class U> bool operator==(const ControlledAllocator<U, Policy> &) const noexcept {
        return true;
    }
};

} // namespace gyldan::testing
