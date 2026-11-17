#pragma once

#include <array>
#include <string>
#include <string_view>
#include <gtest/gtest.h>

namespace gyldan::testing {
namespace detail {
template <class... Worlds> struct CheckedWorlds {
    static consteval bool valid() {
        constexpr std::array names{std::string_view(Worlds::name)...};
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (names[i].empty()) {
                return false;
            }
            for (const char c : names[i]) {
                if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '_')) {
                    return false;
                }
            }
            for (std::size_t j = 0; j < i; ++j) {
                if (names[i] == names[j]) {
                    return false;
                }
            }
        }
        return sizeof...(Worlds) != 0;
    }

    static_assert(valid(),
                  "World names must be nonempty, unique ASCII alphanumeric/underscore identifiers");
    using type = ::testing::Types<Worlds...>;
};
} // namespace detail

template <class... Worlds> using WorldList = typename detail::CheckedWorlds<Worlds...>::type;

template <class World> std::string world_name() {
    return std::string(World::name);
}

struct WorldNames {
    // Signature required by GoogleTest's name-generator callback.
    template <class World> static std::string GetName(int) {
        return world_name<World>();
    }
};

} // namespace gyldan::testing

// Registration only: assertions and execution remain ordinary GoogleTest.
#define GYLDAN_WORLD_TESTS(Suite, Worlds)                                                          \
    TYPED_TEST_SUITE(Suite, Worlds, ::gyldan::testing::WorldNames)
