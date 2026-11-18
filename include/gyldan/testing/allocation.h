#pragma once

#include <algorithm>
#include <atomic>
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
        return base::ByteCount::bytes(live_ ? live_->load(std::memory_order_relaxed) : 0);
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

  private:
    template <class T, class Policy> friend class ControlledAllocator;

    using LiveBytes = std::atomic<std::uint64_t>;
    using AccountingOwner = std::shared_ptr<LiveBytes>;

    const AccountingOwner &accounting_owner() {
        if (!live_) {
            live_ = std::make_shared<LiveBytes>(std::uint64_t{0});
        }
        return live_;
    }

    std::optional<std::uint64_t> remaining_;
    std::uint64_t attempts_ = 0;
    AccountingOwner live_;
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
        if (count > (std::numeric_limits<std::size_t>::max() - prefix_size) / sizeof(T)) {
            throw std::bad_array_new_length();
        }
        auto &control = AllocationControl::current();
        if constexpr (Policy::template injectable<T>) {
            control.before_element_allocation();
        }
        const auto &owner = control.accounting_owner();
        const auto bytes = count * sizeof(T);
        auto *storage = static_cast<std::byte *>(
            ::operator new(prefix_size + std::max(bytes, std::size_t{1}), alignment));
        std::construct_at(reinterpret_cast<AccountingOwner *>(storage), owner);
        owner->fetch_add(static_cast<std::uint64_t>(bytes), std::memory_order_relaxed);
        return reinterpret_cast<T *>(storage + prefix_size);
    }

    void deallocate(T *pointer, std::size_t count) noexcept {
        auto *storage = reinterpret_cast<std::byte *>(pointer) - prefix_size;
        auto *owner = reinterpret_cast<AccountingOwner *>(storage);
        (*owner)->fetch_sub(static_cast<std::uint64_t>(count * sizeof(T)),
                            std::memory_order_relaxed);
        std::destroy_at(owner);
        ::operator delete(storage, alignment);
    }

    template <class U> bool operator==(const ControlledAllocator<U, Policy> &) const noexcept {
        return true;
    }

  private:
    using AccountingOwner = AllocationControl::AccountingOwner;
    static constexpr std::size_t storage_alignment = std::max(alignof(T), alignof(AccountingOwner));
    static constexpr std::align_val_t alignment{storage_alignment};

    // Retain the allocating thread's counter until its last buffer is freed.
    static constexpr std::size_t prefix_size =
        ((sizeof(AccountingOwner) + storage_alignment - 1) / storage_alignment) * storage_alignment;
};

} // namespace gyldan::testing
