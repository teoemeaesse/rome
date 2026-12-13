#include "rm/platform/platform.hpp"

#ifdef RM_LINUX

#include <sys/random.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdlib>

#include "rm/debug/log.hpp"

namespace rome::core {
    namespace {
        constinit volatile sig_atomic_t sigInt = 0;
        constinit volatile sig_atomic_t sigTerm = 0;
        constinit volatile sig_atomic_t sigAbrt = 0;
        constinit volatile sig_atomic_t sigSegv = 0;
        constinit volatile sig_atomic_t sigFpe = 0;
        constinit volatile sig_atomic_t sigIll = 0;
        constinit volatile sig_atomic_t sigHup = 0;

        /**
         * @brief Handles asynchronous program signals.
         */
        void handleSignal(int signal) noexcept {
            switch (signal) {
                case SIGINT:
                    sigInt = 1;
                    break;

                case SIGTERM:
                    sigTerm = 1;
                    break;

                case SIGHUP:
                    sigHup = 1;
                    break;

                default:
                    break;
            }
        }

        /**
         * @brief Handles fatal program signals.
         *
         * Fatal signals cannot safely be deferred to the main loop.
         */
        void handleFatalSignal(int signal) noexcept { _exit(128 + signal); }

        /**
         * @brief Registers a signal handler.
         */
        void registerSignal(int signal, void (*handler)(int)) {
            struct sigaction action{};

            action.sa_handler = handler;
            action.sa_flags = 0;

            if (sigemptyset(&action.sa_mask) == -1) {
                RM_FATAL("Failed to initialize signal mask for signal %d", signal);
                std::exit(EXIT_FAILURE);
            }

            if (sigaction(signal, &action, nullptr) == -1) {
                RM_FATAL("Failed to register signal handler for signal %d", signal);
                std::exit(EXIT_FAILURE);
            }
        }
    }  // namespace

    void Platform::init() {
        registerSignal(SIGINT, handleSignal);
        registerSignal(SIGTERM, handleSignal);
        registerSignal(SIGHUP, handleSignal);

        registerSignal(SIGABRT, handleFatalSignal);
        registerSignal(SIGSEGV, handleFatalSignal);
        registerSignal(SIGFPE, handleFatalSignal);
        registerSignal(SIGILL, handleFatalSignal);

        RM_INFO("Registered signal listeners");
    }

    void Platform::log() { RM_INFO("Running on %s", getName()); }

    void Platform::clearSignal(Signal signal) noexcept {
        switch (signal) {
            case Signal::HUP:
                sigHup = 0;
                break;

            case Signal::INT:
                sigInt = 0;
                break;

            case Signal::ILL:
                sigIll = 0;
                break;

            case Signal::ABRT:
                sigAbrt = 0;
                break;

            case Signal::FPE:
                sigFpe = 0;
                break;

            case Signal::SEGV:
                sigSegv = 0;
                break;

            case Signal::TERM:
                sigTerm = 0;
                break;

            default:
                break;
        }
    }

    b8 Platform::isSignal(Signal signal) noexcept {
        switch (signal) {
            case Signal::HUP:
                return sigHup != 0;

            case Signal::INT:
                return sigInt != 0;

            case Signal::ILL:
                return sigIll != 0;

            case Signal::ABRT:
                return sigAbrt != 0;

            case Signal::FPE:
                return sigFpe != 0;

            case Signal::SEGV:
                return sigSegv != 0;

            case Signal::TERM:
                return sigTerm != 0;

            default:
                return false;
        }
    }

    f64 Platform::time() noexcept { return std::chrono::duration<f64>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

    u64 Platform::timeNS() noexcept {
        return static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    u64 Platform::randomU64() {
        u64 value = 0;
        u8* buffer = reinterpret_cast<u8*>(&value);
        u64 remaining = sizeof(value);

        while (remaining > 0) {
            const ssize_t result = getrandom(buffer, remaining, 0);

            if (result < 0 && errno == EINTR) {
                continue;
            }

            if (result <= 0) {
                RM_FATAL("Failed to obtain random bytes");
                std::exit(EXIT_FAILURE);
            }

            buffer += result;
            remaining -= static_cast<u64>(result);
        }

        return value;
    }

    u64 Platform::getPageSize() {
        static const u64 pageSize = []() -> u64 {
            const long size = sysconf(_SC_PAGESIZE);

            if (size <= 0) {
                RM_FATAL("Failed to determine system page size");
                std::exit(EXIT_FAILURE);
            }

            return static_cast<u64>(size);
        }();

        return pageSize;
    }

    std::filesystem::path Platform::getExecutablePath() {
        std::error_code error;
        const std::filesystem::path path = std::filesystem::read_symlink("/proc/self/exe", error);
        if (error) {
            RM_FATAL("Failed to determine executable path");
            std::exit(EXIT_FAILURE);
        }

        return path;
    }
}  // namespace rome::core

#endif
