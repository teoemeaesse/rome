#pragma once

#include <type_traits>

#include "rm/reflection/reflect.hpp"

namespace rome::core {
    class Fields;

    /**
     * @brief Splits a pointer to data member into its owner and value types.
     */
    template <typename>
    struct MemberTraits;

    template <typename S, typename M>
    struct MemberTraits<M S::*> {
        using Owner = S;
        using Value = M;
    };

    /**
     * @brief A reflectable struct or class field.
     */
    class Field {
        friend class Fields;

        public:
        inline const Type& getType() const { return type; }
        inline const char* getName() const { return name; }

        /**
         * @brief Gets the address of the field in the given container.
         * @param container The container holding the field.
         * @return The address of the field, or nullptr if the container is null.
         */
        inline void* getAddress(void* container) const noexcept { return container ? access(container) : nullptr; }

        /**
         * @brief Gets the address of the field in the given container.
         * @param container The container holding the field.
         * @return The address of the field, or nullptr if the container is null.
         */
        inline const void* getAddress(const void* container) const noexcept { return getAddress(const_cast<void*>(container)); }

        /**
         * @brief Gets the value of the field from the given container.
         * @tparam T The contained type of the field.
         * @param container The container to get the value from.
         * @return The value of the field.
         */
        template <typename T>
        inline T* getValue(void* container) noexcept {
            if (!container || !isType<T>()) {
                return nullptr;
            }
            return static_cast<T*>(access(container));
        }

        /**
         * @brief Gets the value of the field from the given container.
         * @tparam T The contained type of the field.
         * @param container The container to get the value from.
         * @return The value of the field.
         */
        template <typename T>
        inline const T* getValue(const void* container) const noexcept {
            if (!container || !isType<T>()) {
                return nullptr;
            }
            return static_cast<const T*>(getAddress(container));
        }

        /**
         * @brief Checks if the field is of the given type.
         * @tparam T The contained type to check.
         * @return True if the field is of the given type, false otherwise.
         */
        template <typename T>
        inline b8 isType() const noexcept {
            return type.getUUID() == Type::getUUID<T>();
        }

        private:
        const Type& type;        ///< The type of the field.
        const char* name;        ///< The name of the field.
        void* (*access)(void*);  ///< Maps the base class container pointer to this field's location.

        /**
         * @brief Creates a new field with the given type, name, and accessor.
         * @param type The type of the field.
         * @param name The name of the field.
         * @param access Resolves the address of the field in its container.
         */
        Field(const Type& type, const char* name, void* (*access)(void*));

        /**
         * @brief Creates a new field from a pointer to member.
         * @tparam Member A pointer to the member (e.g. &S::myMember).
         * @param name The name of the field.
         * @return A new Field instance.
         */
        template <auto Member>
        static Field make(const char* name) {
            using S = typename MemberTraits<decltype(Member)>::Owner;
            using M = typename MemberTraits<decltype(Member)>::Value;
            return Field(Reflect::reflect<M>(), name,
                         [](void* container) -> void* { return const_cast<std::remove_cv_t<M>*>(&(static_cast<S*>(container)->*Member)); });
        }
    };

    /**
     * @brief A list of reflectable fields.
     */
    class Fields : public Trait {
        public:
        static constexpr const char* NAME = "rome::core::Fields";

        Fields();

        /**
         * @brief Adds a new field to the list.
         * @tparam Member A pointer to the member (e.g. &S::myMember).
         * @param name The name of the field.
         * @return A reference to this Fields instance.
         */
        template <auto Member>
            requires std::is_member_object_pointer_v<decltype(Member)> && Reflectable<typename MemberTraits<decltype(Member)>::Value>
        Fields& with(const char* name) {
            fields.emplace_back(Field::make<Member>(name));
            return *this;
        }

        /* Non-const iterator interfaces */
        inline std::vector<Field>::iterator begin() { return fields.begin(); }
        inline std::vector<Field>::iterator end() { return fields.end(); }

        /* Const iterator interfaces */
        inline std::vector<Field>::const_iterator begin() const { return fields.begin(); }
        inline std::vector<Field>::const_iterator end() const { return fields.end(); }

        /**
         * @brief Finds the first Field with the given name.
         * @param fieldName The name of the field to find.
         * @return A pointer to the Field if found, otherwise nullptr.
         */
        Field* find(const char* fieldName);

        /**
         * @brief Finds the first Field with the given name.
         * @param fieldName The name of the field to find.
         * @return A pointer to the Field if found, otherwise nullptr.
         */
        const Field* find(const char* fieldName) const;

        private:
        std::vector<Field> fields;  ///< The list of fields.
    };
}  // namespace rome::core
