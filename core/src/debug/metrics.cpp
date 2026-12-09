#include "rm/debug/metrics.hpp"

#include <cstdlib>
#include <format>
#include <new>
#include <utility>
#include <vector>

#include "rm/concurrency/thread.hpp"
#include "rm/debug/exception.hpp"
#include "rm/debug/log.hpp"

#ifdef RM_METRICS
static constinit std::atomic_bool metricsRunning = false;       ///< Whether the metrics system should be logging performance data.
static constinit thread_local rome::b8 recursionGuard = false;  ///< Used to prevent circular new / delete calls.

namespace {
    class TrackingGuard final {
        public:
        TrackingGuard() noexcept : previous(std::exchange(recursionGuard, true)) {}
        ~TrackingGuard() { recursionGuard = previous; }

        TrackingGuard(const TrackingGuard&) = delete;
        TrackingGuard(TrackingGuard&&) = delete;
        TrackingGuard& operator=(const TrackingGuard&) = delete;
        TrackingGuard& operator=(TrackingGuard&&) = delete;

        private:
        rome::b8 previous;
    };

    void* allocateMemory(std::size_t size) {
        void* ptr;
        while (!(ptr = std::malloc(size == 0 ? 1 : size))) {
            const auto handler = std::get_new_handler();
            if (!handler) throw std::bad_alloc();
            handler();
        }

        if (!recursionGuard && metricsRunning.load(std::memory_order_relaxed)) {
            TrackingGuard guard;
            try {
                auto& metrics = rome::core::Metrics::getInstance();
                if (metrics.isRegistered() && metrics.isMemoryTracking()) {
                    metrics.registerAllocation(ptr, static_cast<rome::u64>(size));
                }
            } catch (...) {
                free(ptr);
                throw;
            }
        }
        return ptr;
    }

    void deallocateMemory(void* ptr) noexcept {
        if (!ptr) return;

        if (!recursionGuard && metricsRunning.load(std::memory_order_relaxed)) {
            TrackingGuard guard;
            auto& metrics = rome::core::Metrics::getInstance();
            if (metrics.isRegistered()) {
                metrics.registerDeallocation(ptr);
            }
        }
        free(ptr);
    }
}  // namespace

void* operator new(std::size_t size) { return allocateMemory(size); }

void* operator new[](std::size_t size) { return allocateMemory(size); }

void operator delete(void* ptr) noexcept { deallocateMemory(ptr); }

void operator delete[](void* ptr) noexcept { deallocateMemory(ptr); }

void operator delete(void* ptr, std::size_t) noexcept { deallocateMemory(ptr); }

void operator delete[](void* ptr, std::size_t) noexcept { deallocateMemory(ptr); }
#else
namespace {
    void logDisabled([[maybe_unused]] const char* function) { RM_DEBUG("Metrics::%s ignored because core was built without RM_METRICS", function); }
}  // namespace
#endif

namespace rome::core {
    Metrics& Metrics::getInstance() {
        static Metrics instance;
        return instance;
    }

#ifdef RM_METRICS
    constinit thread_local Metrics::ThreadMetrics* Metrics::localMetrics = nullptr;

    Metrics::~Metrics() { stop(); }

    void Metrics::start() {
        TrackingGuard guard;
        RM_DEBUG("Starting metrics");
        metricsRunning.store(true, std::memory_order_relaxed);
        RM_DEBUG("Metrics started");
    }

    void Metrics::stop() noexcept { metricsRunning.store(false, std::memory_order_relaxed); }

    b8 Metrics::isRunning() noexcept { return metricsRunning.load(std::memory_order_relaxed); }

    void Metrics::registerAllocation(void* ptr, u64 size) {
        if (!ptr || !localMetrics) return;

        TrackingGuard guard;
        auto& metrics = *localMetrics;
        const auto [it, inserted] = metrics.allocations.try_emplace(ptr, size);
        if (!inserted) return;

        const u64 current = metrics.currentBytes.load(std::memory_order_relaxed) + size;
        metrics.currentBytes.store(current, std::memory_order_relaxed);
        metrics.totalBytes.store(metrics.totalBytes.load(std::memory_order_relaxed) + size, std::memory_order_relaxed);
        metrics.totalAllocations.store(metrics.totalAllocations.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        if (current > metrics.peakBytes.load(std::memory_order_relaxed)) {
            metrics.peakBytes.store(current, std::memory_order_relaxed);
        }
    }
    void Metrics::registerDeallocation(void* ptr) noexcept {
        if (!ptr || !localMetrics) return;

        TrackingGuard guard;
        auto& metrics = *localMetrics;
        const auto it = metrics.allocations.find(ptr);
        if (it == metrics.allocations.end()) return;

        const u64 current = metrics.currentBytes.load(std::memory_order_relaxed);
        const u64 size = it->second;
        metrics.currentBytes.store(current >= size ? current - size : 0, std::memory_order_relaxed);
        metrics.totalDeallocations.store(metrics.totalDeallocations.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        metrics.allocations.erase(it);
    }

    Metrics::ThreadMetrics& Metrics::getThreadMetricsUnlocked(UUID thread) const {
        const auto it = threadMetrics.find(thread);
        if (it == threadMetrics.end()) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return const_cast<ThreadMetrics&>(it->second);
    }

    void Metrics::report() const {
        TrackingGuard guard;
        std::vector<std::string> reports;
        {
            std::lock_guard<std::mutex> lock(registrarMutex);
            reports.reserve(threadMetrics.size() + 1);
            for (const auto& [thread, metrics] : threadMetrics) {
                reports.emplace_back(formatThreadMetrics(metrics));
            }
            reports.emplace_back(getGlobalMemoryMetricsUnlocked());
        }

        RM_INFO("Memory metrics:");
        for (const auto& message : reports) {
            RM_INFO(message.c_str());
        }
    }

    std::string Metrics::formatThreadMetrics(const ThreadMetrics& metrics) {
        return std::format(
            "Thread (\"{}\") heap metrics:\n"
            "          - Total allocated       {}\n"
            "          - Peak tracked          {}\n"
            "          - Current tracked       {}\n"
            "          - Total allocations     {}\n"
            "          - Matched deallocations {}",
            metrics.alias, formatBytes(metrics.totalBytes.load(std::memory_order_relaxed)),
            formatBytes(metrics.peakBytes.load(std::memory_order_relaxed)), formatBytes(metrics.currentBytes.load(std::memory_order_relaxed)),
            metrics.totalAllocations.load(std::memory_order_relaxed), metrics.totalDeallocations.load(std::memory_order_relaxed));
    }

    std::string Metrics::getMemoryMetrics(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return formatThreadMetrics(getThreadMetricsUnlocked(thread));
    }

    std::string Metrics::getMemoryMetrics() const {
        TrackingGuard guard;
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return formatThreadMetrics(*localMetrics);
    }

    std::string Metrics::getGlobalMemoryMetricsUnlocked() const {
        u64 currentBytes = 0;
        u64 totalBytes = 0;
        u64 totalAllocations = 0;
        u64 totalDeallocations = 0;
        for (const auto& [thread, metrics] : threadMetrics) {
            currentBytes += metrics.currentBytes.load(std::memory_order_relaxed);
            totalBytes += metrics.totalBytes.load(std::memory_order_relaxed);
            totalAllocations += metrics.totalAllocations.load(std::memory_order_relaxed);
            totalDeallocations += metrics.totalDeallocations.load(std::memory_order_relaxed);
        }
        return std::format(
            "Global heap metrics:\n"
            "          - Total allocated       {}\n"
            "          - Current tracked       {}\n"
            "          - Total allocations     {}\n"
            "          - Matched deallocations {}",
            formatBytes(totalBytes), formatBytes(currentBytes), totalAllocations, totalDeallocations);
    }

    std::string Metrics::getGlobalMemoryMetrics() const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getGlobalMemoryMetricsUnlocked();
    }

    std::string Metrics::getThreadAlias(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).alias;
    }

    std::string_view Metrics::getThreadAlias() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->alias;
    }

    u64 Metrics::getCurrentBytes(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).currentBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getCurrentBytes() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->currentBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getGlobalCurrentBytes() const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        u64 currentBytes = 0;
        for (const auto& [thread, metrics] : threadMetrics) {
            currentBytes += metrics.currentBytes.load(std::memory_order_relaxed);
        }
        return currentBytes;
    }

    u64 Metrics::getPeakBytes(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).peakBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getPeakBytes() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->peakBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getTotalBytes(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).totalBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getTotalBytes() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->totalBytes.load(std::memory_order_relaxed);
    }

    u64 Metrics::getGlobalTotalBytes() const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        u64 totalBytes = 0;
        for (const auto& [thread, metrics] : threadMetrics) {
            totalBytes += metrics.totalBytes.load(std::memory_order_relaxed);
        }
        return totalBytes;
    }

    u64 Metrics::getTotalAllocations(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).totalAllocations.load(std::memory_order_relaxed);
    }

    u64 Metrics::getTotalAllocations() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->totalAllocations.load(std::memory_order_relaxed);
    }

    u64 Metrics::getGlobalTotalAllocations() const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        u64 totalAllocations = 0;
        for (const auto& [thread, metrics] : threadMetrics) {
            totalAllocations += metrics.totalAllocations.load(std::memory_order_relaxed);
        }
        return totalAllocations;
    }

    u64 Metrics::getMissingDeallocations(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        const auto& metrics = getThreadMetricsUnlocked(thread);
        const u64 deallocations = metrics.totalDeallocations.load(std::memory_order_relaxed);
        const u64 allocations = metrics.totalAllocations.load(std::memory_order_relaxed);
        return allocations >= deallocations ? allocations - deallocations : 0;
    }

    u64 Metrics::getMissingDeallocations() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return static_cast<u64>(localMetrics->allocations.size());
    }

    u64 Metrics::getGlobalMissingDeallocations() const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        u64 missingDeallocations = 0;
        for (const auto& [thread, metrics] : threadMetrics) {
            const u64 deallocations = metrics.totalDeallocations.load(std::memory_order_relaxed);
            const u64 allocations = metrics.totalAllocations.load(std::memory_order_relaxed);
            if (allocations >= deallocations) {
                missingDeallocations += allocations - deallocations;
            }
        }
        return missingDeallocations;
    }

    b8 Metrics::isMemoryTracking(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return getThreadMetricsUnlocked(thread).memoryLogging.load(std::memory_order_relaxed);
    }

    b8 Metrics::isMemoryTracking() const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        return localMetrics->memoryLogging.load(std::memory_order_relaxed);
    }

    void Metrics::setIsMemoryTracking(UUID thread, b8 isTracking) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        getThreadMetricsUnlocked(thread).memoryLogging.store(isTracking, std::memory_order_relaxed);
    }

    void Metrics::setIsMemoryTracking(b8 isTracking) const {
        if (!localMetrics) {
            THROW_CORE_EXCEPTION(Exception::Type::NotFound, "Thread ID not registered");
        }
        localMetrics->memoryLogging.store(isTracking, std::memory_order_relaxed);
    }

    void Metrics::registerThread(std::string_view alias) {
        TrackingGuard guard;
        if (localMetrics) {
            RM_WARN("Thread already registered");
            return;
        }

        const UUID thread = ThreadInfo::getLocalID();
        bool inserted = false;
        {
            std::lock_guard<std::mutex> lock(registrarMutex);
            const auto [it, success] = threadMetrics.try_emplace(thread);
            inserted = success;
            if (inserted) {
                try {
                    it->second.alias = alias;
                } catch (...) {
                    threadMetrics.erase(it);
                    throw;
                }
                localMetrics = &it->second;
            }
        }
        if (!inserted) {
            RM_WARN("Thread ID already registered");
        }
    }

    void Metrics::unregisterThread() {
        TrackingGuard guard;
        if (!localMetrics) {
            RM_WARN("Thread not registered");
            return;
        }

        const UUID thread = ThreadInfo::getLocalID();
        std::lock_guard<std::mutex> lock(registrarMutex);
        localMetrics = nullptr;
        threadMetrics.erase(thread);
    }

    b8 Metrics::isRegistered(UUID thread) const {
        TrackingGuard guard;
        std::lock_guard<std::mutex> lock(registrarMutex);
        return threadMetrics.contains(thread);
    }

    b8 Metrics::isRegistered() const noexcept { return localMetrics != nullptr; }
#else
    Metrics::~Metrics() = default;

    void Metrics::start() { logDisabled(__func__); }

    void Metrics::stop() noexcept { logDisabled(__func__); }

    b8 Metrics::isRunning() noexcept {
        logDisabled(__func__);
        return false;
    }

    void Metrics::registerAllocation(void*, u64) { logDisabled(__func__); }

    void Metrics::registerDeallocation(void*) noexcept { logDisabled(__func__); }

    void Metrics::report() const { logDisabled(__func__); }

    std::string Metrics::getMemoryMetrics(UUID) const {
        logDisabled(__func__);
        return {};
    }

    std::string Metrics::getMemoryMetrics() const {
        logDisabled(__func__);
        return {};
    }

    std::string Metrics::getGlobalMemoryMetrics() const {
        logDisabled(__func__);
        return {};
    }

    std::string Metrics::getThreadAlias(UUID) const {
        logDisabled(__func__);
        return {};
    }

    std::string_view Metrics::getThreadAlias() const {
        logDisabled(__func__);
        return {};
    }

    u64 Metrics::getCurrentBytes(UUID) const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getCurrentBytes() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getGlobalCurrentBytes() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getPeakBytes(UUID) const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getPeakBytes() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getTotalBytes(UUID) const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getTotalBytes() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getGlobalTotalBytes() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getTotalAllocations(UUID) const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getTotalAllocations() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getGlobalTotalAllocations() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getMissingDeallocations(UUID) const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getMissingDeallocations() const {
        logDisabled(__func__);
        return 0;
    }

    u64 Metrics::getGlobalMissingDeallocations() const {
        logDisabled(__func__);
        return 0;
    }

    b8 Metrics::isMemoryTracking(UUID) const {
        logDisabled(__func__);
        return false;
    }

    b8 Metrics::isMemoryTracking() const {
        logDisabled(__func__);
        return false;
    }

    void Metrics::setIsMemoryTracking(UUID, b8) const { logDisabled(__func__); }

    void Metrics::setIsMemoryTracking(b8) const { logDisabled(__func__); }

    void Metrics::registerThread(std::string_view) { logDisabled(__func__); }

    void Metrics::unregisterThread() { logDisabled(__func__); }

    b8 Metrics::isRegistered(UUID) const {
        logDisabled(__func__);
        return false;
    }

    b8 Metrics::isRegistered() const noexcept {
        logDisabled(__func__);
        return false;
    }
#endif

    std::string Metrics::formatBytes(u64 bytes) {
        if (bytes >= GiB) {
            return std::format("{} bytes ({:.2f} GiB)", bytes, static_cast<f64>(bytes) / GiB);
        }
        if (bytes >= MiB) {
            return std::format("{} bytes ({:.2f} MiB)", bytes, static_cast<f64>(bytes) / MiB);
        }
        if (bytes >= KiB) {
            return std::format("{} bytes ({:.2f} KiB)", bytes, static_cast<f64>(bytes) / KiB);
        }
        return std::format("{} bytes", bytes);
    }

}  // namespace rome::core
