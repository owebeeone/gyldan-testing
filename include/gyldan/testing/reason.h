#pragma once

#include <functional>
#include <optional>
#include <source_location>
#include <utility>
#include <gtest/gtest.h>

namespace gyldan::testing {

template <class Error, class Reason, class Call>
std::optional<Reason>
reason_of(Reason (Error::*accessor)() const, Call &&call,
          const std::source_location location = std::source_location::current()) {
    try {
        std::invoke(std::forward<Call>(call));
    } catch (const Error &error) {
        return std::invoke(accessor, error);
    }
    ADD_FAILURE_AT(location.file_name(), static_cast<int>(location.line()))
        << "Expected a named refusal, but the call succeeded";
    return std::nullopt;
}

template <class Error, class Reason, class Call>
std::optional<Reason>
reason_of(Reason (Error::*accessor)() const noexcept, Call &&call,
          const std::source_location location = std::source_location::current()) {
    // noexcept-to-potentially-throwing conversion preserves the inferred owner/reason types.
    Reason (Error::*ordinary)() const = accessor;
    return reason_of(ordinary, std::forward<Call>(call), location);
}

} // namespace gyldan::testing
