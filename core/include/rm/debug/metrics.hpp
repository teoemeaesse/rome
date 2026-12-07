#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include "rm/reflection/uuid.hpp"

namespace rome::core {
    /**
     * @brief Tracks program time and memory performance over time.
     * @note Memory allocations are tracked independently per thread.
     */
    class Metrics final {
        public:
        Metrics(const Metrics&) = delete;
        Metrics(Metrics&&) = delete;
        Metrics& operator=(const Metrics&) = delete;
        Metrics& operator=(Metrics&&) = delete;

        /**
         * @brief Gets the singleton instance of the metrics.
         */
        static Metrics& getInstance();

        /**
         * @brief Starts the metrics data gathering.
         */
        void start();

        /**
         * @brief Stops the metrics data gathering.
         */
        void stop() noexcept;

        /**
         * @brief Checks whether metrics data gathering is enabled.
         */
        static b8 isRunning() noexcept;

        /**
         * @brief Registers a heap memory allocation.
         */
        void registerAllocation(void* ptr, u64 size);

        /**
         * @brief Registers a heap memory deallocation.
         */
        void registerDeallocation(void* ptr) noexcept;

        /**
         * @brief Logs the current metrics for all registered threads.
         */
        void report() const;

        /**
         * @brief Gets a string representation of memory metrics.
         */
        std::string getMemoryMetrics(UUID thread) const;
        std::string getMemoryMetrics() const;
        std::string getGlobalMemoryMetrics() const;

        /**
         * @brief Gets the alias of a registered thread.
         */
        std::string getThreadAlias(UUID thread) const;
        std::string_view getThreadAlias() const;

        /**
         * @brief Gets the currently tracked allocated bytes.
         */
        u64 getCurrentBytes(UUID thread) const;
        u64 getCurrentBytes() const;
        u64 getGlobalCurrentBytes() const;

        /**
         * @brief Gets the peak tracked allocated bytes.
         */
        u64 getPeakBytes(UUID thread) const;
        u64 getPeakBytes() const;

        /**
         * @brief Gets the cumulative number of allocated bytes.
         */
        u64 getTotalBytes(UUID thread) const;
        u64 getTotalBytes() const;
        u64 getGlobalTotalBytes() const;

        /**
         * @brief Gets the cumulative number of allocations.
         */
        u64 getTotalAllocations(UUID thread) const;
        u64 getTotalAllocations() const;
        u64 getGlobalTotalAllocations() const;

        /**
         * @brief Gets the number of unmatched tracked allocations.
         * @note Memory is not tracked across thread boundaries, so missing deallocations in thread 1 might be present in thread 2.
         */
        u64 getMissingDeallocations(UUID thread) const;
        u64 getMissingDeallocations() const;
        u64 getGlobalMissingDeallocations() const;

        /**
         * @brief Checks whether memory tracking is enabled.
         */
        b8 isMemoryTracking(UUID thread) const;
        b8 isMemoryTracking() const;

        /**
         * @brief Enables or disables memory tracking.
         */
        void setIsMemoryTracking(UUID thread, b8 isTracking) const;
        void setIsMemoryTracking(b8 isTracking) const;

        /**
         * @brief Registers the current thread for metrics.
         */
        void registerThread(std::string_view alias);

        /**
         * @brief Unregisters the current thread from metrics.
         */
        void unregisterThread();

        /**
         * @brief Checks whether a thread is registered.
         */
        b8 isRegistered(UUID thread) const;
        b8 isRegistered() const noexcept;

        /**
         * @brief Pretty-prints an amount of bytes using binary units.
         */
        static std::string formatBytes(u64 bytes);

        private:
        Metrics() = default;
        ~Metrics();

        struct ThreadMetrics {
            std::atomic<u64> currentBytes{0};        ///< The current total heap-allocated bytes.
            std::atomic<u64> peakBytes{0};           ///< The maximum number of bytes allocated during program execution.
            std::atomic<u64> totalBytes{0};          ///< The total number of bytes allocated during program execution.
            std::atomic<u64> totalAllocations{0};    ///< The total number of heap allocations.
            std::atomic<u64> totalDeallocations{0};  ///< The total number of heap deallocations.
            std::atomic_bool memoryLogging{false};   ///< Whether to log memory allocation and deallocation.
            std::string alias;                       ///< The alias for this thread.

            std::unordered_map<void*, u64> allocations;  ///< Tracks each pointer's allocated size.
        };

        /**
         * @brief Gets thread metrics without acquiring registrarMutex.
         * @warning The caller must hold registrarMutex.
         */
        ThreadMetrics& getThreadMetricsUnlocked(UUID thread) const;

        /**
         * @brief Formats the metrics of a thread.
         */
        static std::string formatThreadMetrics(const ThreadMetrics& metrics);

        /**
         * @brief Formats global metrics without acquiring registrarMutex.
         * @warning The caller must hold registrarMutex.
         */
        std::string getGlobalMemoryMetricsUnlocked() const;

        mutable std::mutex registrarMutex;                      ///< Protects allocations and the counters from concurrent access.
        std::unordered_map<UUID, ThreadMetrics> threadMetrics;  ///< The metrics for each thread.

        static thread_local ThreadMetrics* localMetrics;  ///< The metrics for this thread.
    };

}  // namespace rome::core
