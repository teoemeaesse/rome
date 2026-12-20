#include "rm/reflection/traits/field.hpp"

namespace rome::core {
    Field::Field(const Type& type, const char* name, void* (*access)(void*)) : type(type), name(name), access(access) {}

    Fields::Fields() : Trait(NAME, getUUID<Fields>()) {}

    Field* Fields::find(const char* fieldName) {
        auto it = std::find_if(fields.begin(), fields.end(), [fieldName](const Field& f) {
            // Protect against null names or fieldName
            if (!fieldName || !f.getName()) return false;
            return std::strcmp(f.getName(), fieldName) == 0;
        });
        if (it == fields.end()) {
            return nullptr;
        }
        return &(*it);
    }

    const Field* Fields::find(const char* fieldName) const {
        auto it = std::find_if(fields.begin(), fields.end(), [fieldName](const Field& f) {
            if (!fieldName || !f.getName()) return false;
            return std::strcmp(f.getName(), fieldName) == 0;
        });
        if (it == fields.end()) {
            return nullptr;
        }
        return &(*it);
    }
}  // namespace rome::core
