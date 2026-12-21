#pragma once

#include "rm/serial/reader.hpp"

namespace rome::core {
    /**
     * @brief Splits a value read function into the type it reads.
     */
    template <typename>
    struct ReadTraits;

    template <typename T>
    struct ReadTraits<b8 (*)(Serial::Reader&, T&)> {
        using Value = T;
    };

    /**
     * @brief Serializes a type as a single value instead of field by field.
     */
    class Serializable : public Trait {
        public:
        static constexpr const char* NAME = "rome::core::Serializable";

        /**
         * @brief Creates the trait from a read function.
         * @tparam Read Reads one value of the type (e.g. b8 (*)(Serial::Reader&, T&)).
         * @return The trait.
         */
        template <auto Read>
            requires requires { typename ReadTraits<decltype(Read)>::Value; }
        static Serializable make() {
            using T = typename ReadTraits<decltype(Read)>::Value;
            return Serializable([](Serial::Reader& reader, void* object) -> b8 { return Read(reader, *static_cast<T*>(object)); });
        }

        /**
         * @brief Reads one value into the object.
         * @param reader The reader positioned on the value.
         * @param object The object to fill.
         * @return True if the value fits the type, false otherwise.
         */
        inline b8 read(Serial::Reader& reader, void* object) const { return readValue(reader, object); }

        private:
        b8 (*readValue)(Serial::Reader&, void*);  ///< Reads one value into a type-erased object.

        /**
         * @brief Creates the trait from a type-erased read function.
         * @param read Reads one value into a type-erased object.
         */
        explicit Serializable(b8 (*read)(Serial::Reader&, void*));
    };
}  // namespace rome::core
