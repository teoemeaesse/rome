#pragma once

#include <nlohmann/json_fwd.hpp>
#include <vector>

#include "rm/serial/reader.hpp"

namespace rome::core {
    namespace Serial {
        /**
         * @brief Reads a json document depth-first, one node at a time.
         */
        class JsonReader final : public Reader {
            public:
            /**
             * @brief Creates a reader positioned on the root of a json document.
             * @param root The json document. Must outlive the reader.
             */
            explicit JsonReader(const nlohmann::json& root);
            JsonReader(const nlohmann::json&&) = delete;

            b8 isBranch() const override;
            b8 push(std::string_view key) override;
            void pop() override;
            b8 read(b8& value) override;
            b8 read(u64& value) override;
            b8 read(i64& value) override;
            b8 read(f64& value) override;
            b8 read(std::string& value) override;

            private:
            std::vector<const nlohmann::json*> path;  ///< The search stack, from the root to the current node.
        };
    }  // namespace Serial
}  // namespace rome::core
