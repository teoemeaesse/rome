#include "rm/serial/reader.hpp"

#include <array>
#include <utility>

#include "rm/debug/log.hpp"
#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/external/string.hpp"
#include "rm/reflection/traits/field.hpp"
#include "rm/serial/serializable.hpp"

namespace rome::core {
    namespace Serial {
        using LeafReader = b8 (*)(Reader&, void*);

        struct Leaf {
            UUID uuid;
            LeafReader read;
        };

        template <typename T>
        static b8 readLeaf(Reader& reader, void* object) {
            T& value = *static_cast<T*>(object);
            if constexpr (std::is_same_v<T, b8> || std::is_same_v<T, std::string>) {
                return reader.read(value);
            } else if constexpr (std::is_floating_point_v<T>) {
                f64 wide = 0;
                if (!reader.read(wide)) return false;
                value = static_cast<T>(wide);
                return true;
            } else {
                std::conditional_t<std::is_unsigned_v<T>, u64, i64> wide = 0;
                if (!reader.read(wide) || !std::in_range<T>(wide)) return false;
                value = static_cast<T>(wide);
                return true;
            }
        }

        static constexpr std::array LEAVES = {
            Leaf{Type::getUUID<b8>(), readLeaf<b8>},   Leaf{Type::getUUID<u8>(), readLeaf<u8>},
            Leaf{Type::getUUID<u16>(), readLeaf<u16>}, Leaf{Type::getUUID<u32>(), readLeaf<u32>},
            Leaf{Type::getUUID<u64>(), readLeaf<u64>}, Leaf{Type::getUUID<i8>(), readLeaf<i8>},
            Leaf{Type::getUUID<i16>(), readLeaf<i16>}, Leaf{Type::getUUID<i32>(), readLeaf<i32>},
            Leaf{Type::getUUID<i64>(), readLeaf<i64>}, Leaf{Type::getUUID<f32>(), readLeaf<f32>},
            Leaf{Type::getUUID<f64>(), readLeaf<f64>}, Leaf{Type::getUUID<std::string>(), readLeaf<std::string>},
        };

        static LeafReader findLeaf(const UUID& uuid) {
            for (const Leaf& leaf : LEAVES) {
                if (leaf.uuid == uuid) return leaf.read;
            }
            return nullptr;
        }

        b8 read(Reader& reader, const Type& type, void* object) {
            if (const LeafReader leaf = findLeaf(type.getUUID())) return leaf(reader, object);
            if (type.hasTrait<Serializable>()) return type.getTrait<Serializable>().read(reader, object);

            const char* typeName = type.getName();
            if (!type.hasTrait<Fields>()) {
                RM_ERROR("Type '%s' has no fields to read", typeName);
                return false;
            }
            if (!reader.isBranch()) {
                RM_ERROR("Expected a branch for '%s'", typeName);
                return false;
            }

            for (const Field& field : type.getTrait<Fields>()) {
                if (!reader.push(field.getName())) continue;
                const b8 success = read(reader, field.getType(), field.getAddress(object));
                reader.pop();

                if (!success) {
                    RM_ERROR("Invalid value for field '%s' of '%s'", field.getName(), typeName);
                    return false;
                }
            }
            return true;
        }
    }  // namespace Serial
}  // namespace rome::core
