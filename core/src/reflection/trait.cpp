#include "rm/reflection/trait.hpp"

namespace rome::core {
    Trait::Trait(const char* name, const UUID uuid) : uuid(uuid), name(name) {}
}  // namespace rome::core
