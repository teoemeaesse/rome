#pragma once

#include "rm/serial/serializable.hpp"

namespace rome::core {
    namespace Serial {
        /**
         * @brief Reads a UUID from its canonical string representation.
         * @param reader The reader positioned on the value.
         * @param uuid Receives the UUID.
         * @return True if the value is a canonical UUID string, false otherwise.
         */
        inline b8 readUUID(Reader& reader, UUID& uuid) {
            std::string text;
            if (!reader.read(text)) return false;

            const std::optional<UUID> parsed = UUID::fromString(text);
            if (!parsed) return false;

            uuid = *parsed;
            return true;
        }
    }  // namespace Serial
}  // namespace rome::core

RM_REFLECT_IMPL(rome::core::UUID, "rome::core::UUID", rome::core::Serializable::make<&rome::core::Serial::readUUID>());
