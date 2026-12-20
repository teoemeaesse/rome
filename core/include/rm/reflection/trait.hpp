#pragma once

#include <concepts>

#include "rm/debug/exception.hpp"

namespace rome::core {
    /**
     * @brief A reflectable property of a type.
     */
    class Trait {
        public:
        virtual ~Trait() = default;

        inline b8 operator==(const Trait& other) const noexcept { return uuid == other.uuid; }
        inline b8 operator!=(const Trait& other) const noexcept { return uuid != other.uuid; }

        /**
         * @brief Gets the UUID for the trait.
         * @tparam T The type of the trait.
         * @return The UUID for the trait, derived from its NAME.
         */
        template <typename T>
            requires std::derived_from<T, Trait>
        static consteval UUID getUUID() noexcept {
            return UUID::V8(T::NAME);
        }

        /**
         * @brief Checks if the trait is of the given type.
         * @tparam T The type of the trait.
         * @param trait The trait to check.
         * @return True if the trait is of the given type, false otherwise.
         */
        template <typename T>
            requires std::derived_from<T, Trait>
        static inline b8 is(const Trait& trait) noexcept {
            return trait.getUUID() == getUUID<T>();
        }

        inline UUID getUUID() const noexcept { return uuid; }
        inline const char* getName() const noexcept { return name; }

        protected:
        /**
         * @brief Creates a new trait with the given name.
         * @param name The name of the trait.
         * @param uuid The UUID of the trait.
         */
        Trait(const char* name, const UUID uuid);

        private:
        const UUID uuid;   ///< The UUID of the trait.
        const char* name;  ///< The name of the trait. Should be unique for each trait type.
    };
}  // namespace rome::core
