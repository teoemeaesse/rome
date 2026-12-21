#include "rm/serial/serializable.hpp"

namespace rome::core {
    Serializable::Serializable(b8 (*read)(Serial::Reader&, void*)) : Trait(NAME, getUUID<Serializable>()), readValue(read) {}
}  // namespace rome::core
