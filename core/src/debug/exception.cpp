#include "rm/debug/exception.hpp"

#include <format>

#include "rm/debug/log.hpp"

namespace rome::core {
    Exception::Exception(Type type, const char* message, const char* file, u32 line, const char* function) noexcept : frames() {
        frames.emplace_back(type, message, file, line, function);
        updateMessage();
    }

    Exception::Type Exception::getType() const noexcept { return frames.at(frames.size() - 1).type; }

    Exception& Exception::withFollowUp(Type type, const char* message, const char* file, u32 line, const char* function) noexcept {
        frames.emplace_back(type, message, file, line, function);
        updateMessage();
        return *this;
    }

    const char* Exception::what() const noexcept { return message.c_str(); }

    void Exception::updateMessage() {
        message.clear();

        for (u64 i = 0; i < frames.size(); ++i) {
            const auto& frame = frames[i];
            message += std::format("#{} - {}: \"{}\"\n\t{}:{}", i, typeToString(frame.type), frame.message, frame.file, frame.line);
        }
    }
}  // namespace rome::core
