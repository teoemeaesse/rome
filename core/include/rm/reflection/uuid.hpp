#pragma once

#include <array>
#include <bit>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include "rm/platform/platform.hpp"
#include "rm/prelude.hpp"

namespace rome::core {
    /**
     * @brief A 128-bit UUID (Universally Unique Identifier).
     * @note Supports time-based UUIDv1 and name-based UUIDv8 generation.
     */
    class UUID final {
        public:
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

        /**
         * @brief Generates a time-based UUIDv1.
         * @return A UUID unique to this moment.
         */
        [[nodiscard]] static UUID V1();

        /**
         * @brief Creates a name-based UUIDv8 from the FNV-1a-128 hash of a name.
         * @param name The name to hash.
         * @return A name-based UUIDv8.
         */
        [[nodiscard]] static consteval UUID V8(const std::string_view name) {
            using u128 = unsigned __int128;
            constexpr u128 PRIME = (u128{1} << 88) | 0x13B;

            u128 hash = (u128{0x6c62272e07bb0142ULL} << 64) | 0x62b821756295c58dULL;
            for (const char c : name) hash = (hash ^ static_cast<u8>(c)) * PRIME;

            auto bytes = std::bit_cast<std::array<u8, 16>>(hash);
            if (Platform::isLittleEndian()) Platform::swapEndian(bytes.data(), bytes.size());
            bytes[6] = static_cast<u8>((bytes[6] & 0x0F) | 0x80);
            bytes[8] = static_cast<u8>((bytes[8] & 0x3F) | 0x80);
            return UUID(bytes);
        }

        /**
         * @brief Gets the nil UUID, with every bit set to zero.
         * @return The nil UUID.
         */
        [[nodiscard]] static constexpr UUID Nil() noexcept { return UUID(std::array<u8, 16>{}); }

        /**
         * @brief Parses a UUID from its canonical string representation.
         * @param text A hyphenated, 36-character string in either case.
         * @return The UUID, or nullopt if the text is not in canonical form.
         */
        [[nodiscard]] static constexpr std::optional<UUID> fromString(const std::string_view text) noexcept {
            if (text.size() != 36) return std::nullopt;

            std::array<u8, 16> bytes{};
            u64 position = 0;
            for (u8& value : bytes) {
                if (position == 8 || position == 13 || position == 18 || position == 23) {
                    if (text[position++] != '-') return std::nullopt;
                }
                const i32 high = fromHex(text[position++]);
                const i32 low = fromHex(text[position++]);
                if (high < 0 || low < 0) return std::nullopt;
                value = static_cast<u8>((high << 4) | low);
            }
            return UUID(bytes);
        }

        private:
        friend struct std::hash<rome::core::UUID>;

        std::array<u8, 16> bytes;

        constexpr explicit UUID(const std::array<u8, 16>& bytes) noexcept : bytes(bytes) {}

        static constexpr i32 fromHex(const char c) noexcept {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        }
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
