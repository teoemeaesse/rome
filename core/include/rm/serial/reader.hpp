#pragma once

#include <string>
#include <string_view>

#include "rm/reflection/reflect.hpp"

namespace rome::core {
    namespace Serial {
        /**
         * @brief A format-neutral source of serialized values, positioned on one node at a time.
         */
        class Reader {
            public:
            virtual ~Reader() = default;

            /**
             * @brief Checks whether the current node is a branch.
             * @return True if the current node holds keyed children, false if it is a leaf.
             */
            virtual b8 isBranch() const = 0;

            /**
             * @brief Moves to a child of the current branch.
             * @param key The key of the child.
             * @return True if the child exists, false otherwise.
             */
            virtual b8 push(std::string_view key) = 0;

            /**
             * @brief Moves back to the parent of the current node.
             */
            virtual void pop() = 0;

            /**
             * @brief Reads the current leaf.
             * @param value Receives the value.
             * @return True if the leaf holds a value of this kind, false otherwise.
             */
            virtual b8 read(b8& value) = 0;
            virtual b8 read(u64& value) = 0;
            virtual b8 read(i64& value) = 0;
            virtual b8 read(f64& value) = 0;
            virtual b8 read(std::string& value) = 0;
        };

        /**
         * @brief Reads a reflected object. Missing keys keep their current value.
         * @param reader The reader positioned on the object.
         * @param type The reflected type of the object.
         * @param object The object to fill.
         * @return True if every present value fits its field, false otherwise.
         */
        b8 read(Reader& reader, const Type& type, void* object);

        /**
         * @brief Reads a reflected object. Missing keys keep their current value.
         * @tparam T The reflected type of the object.
         * @param reader The reader positioned on the object.
         * @param object The object to fill.
         * @return True if every present value fits its field, false otherwise.
         */
        template <Reflectable T>
        b8 read(Reader& reader, T& object) {
            return read(reader, Reflect::reflect<T>(), &object);
        }
    }  // namespace Serial
}  // namespace rome::core
