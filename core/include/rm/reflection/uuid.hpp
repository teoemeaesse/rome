#pragma once

#include <array>
#include <bit>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>

#include "rm/prelude.hpp"

namespace rome::core {
    /**
     * @brief A 128-bit UUID (Universally Unique Identifier).
     * @note Currently supports UUIDv1 generation.
     * @note Generation uses thread-local state to avoid contention.
     */
    class UUID final {
        public:
        /**
         * @brief Generates a UUIDv1.
         */
        UUID();

        UUID(const UUID&) noexcept = default;
        UUID(UUID&&) noexcept = default;
        UUID& operator=(const UUID&) noexcept = default;
        UUID& operator=(UUID&&) noexcept = default;

        ~UUID() = default;

        /**
         * @brief Compares two UUIDs for equality.
         */
        constexpr bool operator==(const UUID&) const noexcept = default;

        /**
         * @brief Compares two UUIDs lexicographically.
         * @note Does not imply chronological ordering for UUIDv1.
         */
        constexpr auto operator<=>(const UUID&) const noexcept = default;

        /**
         * @brief Converts the UUID to its canonical string representation.
         */
        operator std::string() const;

        /**
         * @brief Converts the UUID to its canonical string representation.
         * @return A lowercase, hyphenated, 36-character string.
         */
        [[nodiscard]] std::string toString() const;

        /**
         * @brief Gets the UUID version.
         * @return The UUID version number.
         */
        [[nodiscard]] constexpr u8 getVersion() const noexcept { return bytes[6] >> 4; }

        private:
        std::array<u8, 16> bytes;

        friend struct std::hash<rome::core::UUID>;
    };

    STATIC_ASSERT(sizeof(UUID) == 16);
    STATIC_ASSERT(std::is_trivially_copyable_v<UUID>);
    STATIC_ASSERT(std::is_trivially_destructible_v<UUID>);
}  // namespace rome::core

namespace std {
    template <>
    struct hash<rome::core::UUID> {
        [[nodiscard]] constexpr std::size_t operator()(const rome::core::UUID& uuid) const noexcept {
            const auto data = std::bit_cast<std::array<std::uint64_t, 2>>(uuid.bytes);

            std::uint64_t result = data[0] ^ std::rotl(data[1], 32);

            // MurmurHash3 64-bit finalizer.
            result ^= result >> 33;
            result *= 0xff51afd7ed558ccdULL;
            result ^= result >> 33;
            result *= 0xc4ceb9fe1a85ec53ULL;
            result ^= result >> 33;

            if constexpr (sizeof(std::size_t) == 4) {
                return static_cast<std::size_t>(result ^ (result >> 32));
            } else {
                return static_cast<std::size_t>(result);
            }
        }
    };
}  // namespace std
