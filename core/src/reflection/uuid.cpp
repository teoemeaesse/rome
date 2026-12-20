#include "rm/reflection/uuid.hpp"

#include <chrono>
#include <format>
#include <ratio>

#include "rm/platform/platform.hpp"

namespace rome::core {
    namespace {
        constexpr u64 UUID_EPOCH_OFFSET = 0x01B21DD213814000ULL;
        constexpr u64 NODE_MASK = 0x0000FFFFFFFFFFFFULL;
        constexpr u64 NODE_MULTICAST_BIT = 0x0000010000000000ULL;
        constexpr u16 CLOCK_SEQUENCE_MASK = 0x3FFF;
        constexpr u16 UUID_VERSION_1 = 0x1000;
        constexpr u16 UUID_VARIANT_RFC = 0x8000;

        struct GeneratorState final {
            u64 lastTimestamp = 0;
            u64 node;
            u16 clockSequence;

            GeneratorState()
                : node((Platform::randomU64() & NODE_MASK) | NODE_MULTICAST_BIT),
                  clockSequence(static_cast<u16>(Platform::randomU64() & CLOCK_SEQUENCE_MASK)) {}
        };

        u64 getTimestamp() noexcept {
            return static_cast<u64>(std::chrono::duration_cast<std::chrono::duration<i64, std::ratio<1, 10000000>>>(
                                        std::chrono::system_clock::now().time_since_epoch())
                                        .count()) +
                   UUID_EPOCH_OFFSET;
        }
    }  // namespace

    UUID UUID::V1() {
        static thread_local GeneratorState state;

        u64 timestamp = getTimestamp();
        if (timestamp <= state.lastTimestamp) {
            timestamp = state.lastTimestamp + 1;
        }
        state.lastTimestamp = timestamp;

        const u32 timeLow = static_cast<u32>(timestamp);
        const u16 timeMid = static_cast<u16>(timestamp >> 32);
        const u16 timeHigh = static_cast<u16>(((timestamp >> 48) & 0x0FFF) | UUID_VERSION_1);
        const u16 clockSequence = state.clockSequence | UUID_VARIANT_RFC;
        const u64 node = state.node;

        std::array<u8, 16> bytes;
        bytes[0] = static_cast<u8>(timeLow >> 24);
        bytes[1] = static_cast<u8>(timeLow >> 16);
        bytes[2] = static_cast<u8>(timeLow >> 8);
        bytes[3] = static_cast<u8>(timeLow);

        bytes[4] = static_cast<u8>(timeMid >> 8);
        bytes[5] = static_cast<u8>(timeMid);

        bytes[6] = static_cast<u8>(timeHigh >> 8);
        bytes[7] = static_cast<u8>(timeHigh);

        bytes[8] = static_cast<u8>(clockSequence >> 8);
        bytes[9] = static_cast<u8>(clockSequence);

        bytes[10] = static_cast<u8>(node >> 40);
        bytes[11] = static_cast<u8>(node >> 32);
        bytes[12] = static_cast<u8>(node >> 24);
        bytes[13] = static_cast<u8>(node >> 16);
        bytes[14] = static_cast<u8>(node >> 8);
        bytes[15] = static_cast<u8>(node);
        return UUID(bytes);
    }

    UUID::operator std::string() const { return toString(); }

    std::string UUID::toString() const {
        return std::format(
            "{:02x}{:02x}{:02x}{:02x}-"
            "{:02x}{:02x}-"
            "{:02x}{:02x}-"
            "{:02x}{:02x}-"
            "{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}",
            bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7], bytes[8], bytes[9],
            bytes[10], bytes[11], bytes[12], bytes[13], bytes[14], bytes[15]);
    }
}  // namespace rome::core
