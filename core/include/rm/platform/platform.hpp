#pragma once

#include <signal.h>

#include <bit>
#include <concepts>
#include <filesystem>

#include "rm/prelude.hpp"

namespace rome::core {
    /**
     * @brief Static interface for compile-time platform properties
     * and runtime platform functionality.
     */
    class Platform final {
        public:
        Platform() = delete;

        /**
         * @brief Enum representing the low-level program signals.
         */
        enum Signal : u32 {
            None = 0,
            HUP = (1u << SIGHUP),
            INT = (1u << SIGINT),
            ILL = (1u << SIGILL),
            ABRT = (1u << SIGABRT),
            FPE = (1u << SIGFPE),
            SEGV = (1u << SIGSEGV),
            TERM = (1u << SIGTERM),
        };

        /**
         * @brief Performs platform initialization tasks.
         */
        static void init();

        /**
         * @brief Gets the name of the current platform.
         * @return The name of the current platform.
         */
        static constexpr const char* getName() noexcept { return PLATFORM_NAME; }

        /**
         * @brief Logs platform information.
         */
        static void log();

        /**
         * @brief Checks if the platform is Windows.
         */
        static constexpr b8 isWindows() noexcept {
#ifdef RM_WINDOWS
            return true;
#else
            return false;
#endif
        }

        /**
         * @brief Checks if the platform is macOS.
         */
        static constexpr b8 isMacOS() noexcept {
#ifdef RM_MACOS
            return true;
#else
            return false;
#endif
        }

        /**
         * @brief Checks if the platform is Linux.
         */
        static constexpr b8 isLinux() noexcept {
#ifdef RM_LINUX
            return true;
#else
            return false;
#endif
        }

        /**
         * @brief Checks if the platform is Unix-like.
         */
        static constexpr b8 isUnixLike() noexcept { return isMacOS() || isLinux(); }

        /**
         * @brief Checks if the platform is supported by Rome.
         */
        static constexpr b8 isCompatible() noexcept { return isLinux() || isMacOS(); }

        /**
         * @brief Clears a signal, marking it as handled.
         * @param signal The signal to clear.
         */
        static void clearSignal(Signal signal) noexcept;

        /**
         * @brief Checks if a signal has been received.
         * @param signal The signal to check.
         * @return True if the signal has been received.
         */
        static b8 isSignal(Signal signal) noexcept;

        /**
         * @brief Gets the current monotonic time in seconds.
         * @return Time in seconds relative to an unspecified epoch.
         */
        static f64 time() noexcept;

        /**
         * @brief Gets the current monotonic time in nanoseconds.
         * @return Time in nanoseconds relative to an unspecified epoch.
         */
        static u64 timeNS() noexcept;

        /**
         * @brief Generates a random 64-bit unsigned integer
         * using the operating system's entropy source.
         */
        static u64 randomU64();

        /**
         * @brief Gets the system's base virtual memory page size.
         * @return The page size in bytes.
         */
        static u64 getPageSize();

        /**
         * @brief Gets the absolute path of the running executable.
         */
        static std::filesystem::path getExecutablePath();

        /**
         * @brief Checks if the platform is little-endian.
         */
        static constexpr b8 isLittleEndian() noexcept { return std::endian::native == std::endian::little; }

        /**
         * @brief Checks if the platform is big-endian.
         */
        static constexpr b8 isBigEndian() noexcept { return std::endian::native == std::endian::big; }

        /**
         * @brief Reverses the byte order of a byte array.
         * @param data The data to swap.
         * @param size The size of the data in bytes.
         */
        static constexpr void swapEndian(u8* data, u64 size) noexcept {
            for (u64 i = 0; i < size / 2; ++i) {
                const u8 temp = data[i];

                data[i] = data[size - 1 - i];
                data[size - 1 - i] = temp;
            }
        }

        /**
         * @brief Reverses the byte order of a raw memory region.
         * @param data The data to swap.
         * @param size The size of the data in bytes.
         */
        static void swapEndian(void* data, u64 size) noexcept { swapEndian(static_cast<u8*>(data), size); }

        /**
         * @brief Reverses the byte order of an unsigned integer.
         * @tparam T The unsigned integer type.
         * @param value The value to swap.
         * @return The byte-swapped value.
         */
        template <std::unsigned_integral T>
            requires(!std::same_as<T, bool>)
        static constexpr T swapEndian(T value) noexcept {
            T result = 0;

            for (u64 i = 0; i < sizeof(T); i++) {
                result = static_cast<T>((result << 8) | (value & 0xFFu));

                value >>= 8;
            }

            return result;
        }
    };

    STATIC_ASSERT(Platform::isCompatible(), "Unsupported platform");

    STATIC_ASSERT(Platform::isLittleEndian() || Platform::isBigEndian(), "Mixed-endian architectures are not supported");
}  // namespace rome::core
