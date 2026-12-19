#include "rm/vfs/chunker.hpp"

#include <sys/mman.h>

#include <format>
#include <utility>

#include "rm/debug/exception.hpp"
#include "rm/debug/log.hpp"

namespace rome::core {
    Chunker::Chunker() : sectors() {}

    Chunker::Sector::Sector()
        : buffer(static_cast<byte*>(mmap(nullptr, Chunker::SECTOR_SIZE, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0))), chunks(0) {
        if (buffer == MAP_FAILED) {
            buffer = nullptr;
            THROW_CORE_EXCEPTION(Exception::Type::OutOfMemory, std::format("Failed to map a {}-byte sector of memory", Chunker::SECTOR_SIZE).c_str());
        }
    }

    Chunker::Sector::~Sector() {
        if (buffer == MAP_FAILED || buffer == nullptr) return;
        if (munmap(buffer, SECTOR_SIZE) == -1) {
            RM_ERROR(std::format("munmap call failed at sector {}: {} bytes", static_cast<const void*>(buffer), SECTOR_SIZE).c_str());
        } else {
            buffer = nullptr;
            chunks = 0;
        }
    }

    Chunker::Sector::Sector(Sector&& other) noexcept : buffer(std::exchange(other.buffer, nullptr)), chunks(std::exchange(other.chunks, 0)) {}

    Chunker::Sector& Chunker::Sector::operator=(Sector&& other) noexcept {
        if (this == &other) return *this;

        if (buffer != nullptr) {
            if (munmap(buffer, SECTOR_SIZE) == -1) {
                RM_ERROR("Failed to unmap sector {}", buffer);
                return *this;
            }
        }

        buffer = std::exchange(other.buffer, nullptr);
        chunks = std::exchange(other.chunks, 0);

        return *this;
    }
}  // namespace rome::core
