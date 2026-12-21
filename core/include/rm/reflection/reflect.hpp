#pragma once

#include <string_view>

#include "rm/reflection/trait.hpp"

/**
 * @brief Declares that a type can be reflected. Slap this on a class, struct or enum to enable reflection.
 */
#define RM_REFLECT      \
    template <typename> \
    friend struct rome::core::Reflection;

/**
 * @brief Implements reflection for the containing type. You list your type's traits here.
 * @param type The name of the type to reflect.
 * @param name The name of the type. This should be unique.
 * @param ... The traits of the type, which can name it as Self.
 */
#define RM_REFLECT_IMPL(type, name, ...)                                                  \
    template <>                                                                           \
    struct rome::core::Reflection<type> {                                                 \
        using Self = type;                                                                \
        static constexpr const char* NAME = name;                                         \
        static constexpr rome::core::UUID ID = rome::core::UUID::V8(name);                \
        static rome::core::Type& get() {                                                  \
            static rome::core::Type instance = rome::core::Type::make<type>(__VA_ARGS__); \
            return instance;                                                              \
        }                                                                                 \
    }

namespace rome::core {
    /**
     * @brief The reflection of a type. Specialized by RM_REFLECT_IMPL.
     * @tparam T The unqualified type.
     */
    template <typename T>
    struct Reflection;

    /**
     * @brief Satisfied by types with an RM_REFLECT_IMPL minus qualifiers.
     */
    template <typename T>
    concept Reflectable = requires { Reflection<remove_all_qualifiers_t<T>>::NAME; };

    /**
     * @brief A generic type that can be reflected.
     */
    class Type {
        public:
        ~Type() = default;
        Type(Type&&) noexcept = default;

        inline b8 operator==(const Type& other) const noexcept { return uuid == other.uuid; }
        inline b8 operator!=(const Type& other) const noexcept { return uuid != other.uuid; }

        /**
         * @brief Creates a new type with the given traits.
         * @tparam T The underlying type.
         * @tparam ...Traits The trait types.
         * @param traits The traits for the type.
         * @return The new type.
         */
        template <typename T, typename... Traits>
        static inline Type make(Traits&&... traits) {
            STATIC_ASSERT((std::is_base_of_v<Trait, std::remove_reference_t<Traits>> && ...), "Traits must inherit from Trait");
            return Type(Reflection<T>::ID, Reflection<T>::NAME, std::forward<Traits>(traits)...);
        }

        inline const char* getName() const noexcept { return name; }
        inline const UUID& getUUID() const noexcept { return uuid; }

        /**
         * @brief Statically queries the UUID for a fully qualified type.
         * @tparam T The fully qualified type to get the UUID for.
         * @return The UUID for the type.
         */
        template <Reflectable T>
        static consteval UUID getUUID() noexcept {
            return Reflection<remove_all_qualifiers_t<T>>::ID;
        }

        /**
         * @brief Checks if the type has the given trait.
         * @tparam T The trait type.
         * @return True if the type has the trait, false otherwise.
         */
        template <typename T>
        b8 hasTrait() const noexcept {
            STATIC_ASSERT((std::is_base_of_v<Trait, T>), "T is not a trait");
            for (const auto& trait : traits) {
                if (Trait::is<T>(*trait)) {
                    return true;
                }
            }
            return false;
        }

        /**
         * @brief Gets a trait from the type.
         * @tparam T The type of the trait.
         * @return The trait from the type.
         */
        template <typename T>
        const T& getTrait() const {
            STATIC_ASSERT((std::is_base_of_v<Trait, T>), "T is not a trait");
            for (const auto& trait : traits) {
                if (Trait::is<T>(*trait)) {
                    return static_cast<const T&>(*trait);
                }
            }
            throw std::runtime_error("Type does not have trait");  // TODO: Reflection exceptions
        }

        /**
         * @brief Gets a trait from the type.
         * @tparam T The type of the trait.
         * @return The trait from the type.
         */
        template <typename T>
        T& getTrait() {
            STATIC_ASSERT((std::is_base_of_v<Trait, T>), "T is not a trait");
            for (auto& trait : traits) {
                if (Trait::is<T>(*trait)) {
                    return static_cast<T&>(*trait);
                }
            }
            throw std::runtime_error("Type does not have trait");
        }

        protected:
        /**
         * @brief Creates a new type with the given name and UUID.
         * @param uuid The UUID of the type.
         * @param name The name of the type.
         * @param traits The traits of the type.
         */
        template <typename... Traits>
        Type(UUID uuid, const char* name, Traits&&... traits) : uuid(uuid), name(name) {
            STATIC_ASSERT((std::is_base_of_v<Trait, std::remove_reference_t<Traits>> && ...), "Traits must inherit from Trait");
            (this->traits.push_back(MakeUnique<std::remove_reference_t<Traits>>(std::forward<Traits>(traits))), ...);
        }

        private:
        const UUID uuid;                    ///< The UUID of the type.
        const char* name;                   ///< The name of the type.
        std::vector<Unique<Trait>> traits;  ///< The traits of the type.
    };

    /**
     * @brief Information about a reflected type such as its base type, size, qualifiers, etc.
     */
    class TypeInfo {
        public:
        ~TypeInfo() = default;

        inline operator Type&() noexcept { return type; }
        inline operator const Type&() const noexcept { return type; }

        inline Type& getType() noexcept { return type; }
        inline u64 getSize() const noexcept { return size; }
        inline b8 isConstType() const noexcept { return isConst; }
        inline b8 isVolatileType() const noexcept { return isVolatile; }
        inline b8 isPointerType() const noexcept { return isPointer; }
        inline b8 isArrayType() const noexcept { return isArray; }
        inline b8 isReferenceType() const noexcept { return isReference; }
        inline b8 isRValueReferenceType() const noexcept { return isRValue; }
        inline b8 isLValueReferenceType() const noexcept { return isLValue; }

        /**
         * @brief Reflects the given type, storing some of its metadata.
         * @tparam T The fully-qualified type to reflect.
         * @return The reflection information for the type.
         */
        template <typename T>
        static TypeInfo make(Type& type) {
            return TypeInfo(type, sizeof(remove_all_qualifiers_t<T>), std::is_const_v<T>, std::is_volatile_v<T>, std::is_pointer_v<T>,
                            std::is_array_v<T>, std::is_reference_v<T>, std::is_rvalue_reference_v<T>, std::is_lvalue_reference_v<T>);
        }

        private:
        Type& type;            ///< The type that this info is for.
        const u64 size;        ///< The size of the type in bytes.
        const b8 isConst;      ///< True if the type is const, false otherwise.
        const b8 isVolatile;   ///< True if the type is volatile, false otherwise.
        const b8 isPointer;    ///< True if the type is a pointer, false otherwise.
        const b8 isArray;      ///< True if the type is an array, false otherwise.
        const b8 isReference;  ///< True if the type is a reference, false otherwise.
        const b8 isRValue;     ///< True if the type is an rvalue reference, false otherwise.
        const b8 isLValue;     ///< True if the type is an lvalue reference, false otherwise.

        /**
         * @brief Creates a new type info for the given type.
         * @param type The base type to reflect.
         * @param size The size of the type in bytes.
         * @param isConst True if the type is const, false otherwise.
         * @param isVolatile True if the type is volatile, false otherwise.
         * @param isPointer True if the type is a pointer, false otherwise.
         * @param isArray True if the type is an array, false otherwise.
         * @param isRef True if the type is a reference, false otherwise.
         * @param isRValue True if the type is an rvalue reference, false otherwise.
         * @param isLValue True if the type is an lvalue reference, false otherwise.
         */
        TypeInfo(Type& type, u64 size, b8 isConst, b8 isVolatile, b8 isPointer, b8 isArray, b8 isRef, b8 isRValue, b8 isLValue)
            : type(type),
              size(size),
              isConst(isConst),
              isVolatile(isVolatile),
              isPointer(isPointer),
              isArray(isArray),
              isReference(isRef),
              isRValue(isRValue),
              isLValue(isLValue) {}
    };

    /**
     * @brief Reflection queries for any reflected type.
     */
    struct Reflect {
        /**
         * @brief Reflects the given type, storing some of its metadata.
         * @tparam T The fully-qualified type to reflect.
         * @return The reflection information and metadata for the type.
         */
        template <Reflectable T>
        static TypeInfo& reflect() {
            static TypeInfo info = TypeInfo::make<T>(Reflection<remove_all_qualifiers_t<T>>::get());
            return info;
        }

        /**
         * @brief Gets the reflected name for a type at compile time.
         * @tparam T The fully-qualified type to query.
         * @return The reflected name for the unqualified type.
         */
        template <Reflectable T>
        static consteval const char* getName() noexcept {
            return Reflection<remove_all_qualifiers_t<T>>::NAME;
        }
    };

    template <typename T>
    struct is_reflectable : std::bool_constant<Reflectable<T>> {};

    template <typename T>
    constexpr b8 is_reflectable_v = is_reflectable<T>::value;
}  // namespace rome::core
