#include "rm/concurrency/thread.hpp"

static thread_local rome::core::UUID localID = rome::core::UUID::V1();
static thread_local std::string localAlias = "Main";

namespace rome::core {
    Thread::Thread(const std::string_view alias) : id(UUID::V1()), alias(alias) {}

    Thread::~Thread() {
        if (thread.joinable()) {
            thread.join();
        }
    }

    Thread::Thread(Thread&& other) noexcept
        : id(other.id), alias(std::move(other.alias)), thread(std::move(other.thread)) {}

    Thread& Thread::operator=(Thread&& other) noexcept {
        if (this != &other) {
            if (thread.joinable()) {
                thread.join();  // Join current thread before moving
            }
            id = other.id;
            alias = std::move(other.alias);
            thread = std::move(other.thread);
        }
        return *this;
    }

    void Thread::join() {
        if (thread.joinable()) {
            thread.join();
        }
    }

    void Thread::detach() {
        if (thread.joinable()) {
            thread.detach();
        }
    }

    UUID Thread::getID() const { return id; }

    const std::string_view Thread::getAlias() const { return alias; }

    b8 Thread::isRunning() const { return thread.joinable(); }

    UUID ThreadInfo::getLocalID() { return localID; }

    const std::string_view ThreadInfo::getLocalAlias() { return localAlias; }

    void ThreadInfo::setLocalID(UUID id) { localID = id; }

    void ThreadInfo::setLocalAlias(const std::string_view alias) { localAlias = alias; }
}  // namespace rome::core
