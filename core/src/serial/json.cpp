#include "rm/serial/json.hpp"

#include <limits>
#include <nlohmann/json.hpp>

namespace rome::core {
    namespace Serial {
        JsonReader::JsonReader(const nlohmann::json& root) : path{&root} {}

        b8 JsonReader::isBranch() const { return path.back()->is_object(); }

        b8 JsonReader::push(const std::string_view key) {
            const nlohmann::json& node = *path.back();
            if (!node.is_object()) return false;

            const auto child = node.find(key);
            if (child == node.end()) return false;

            path.push_back(&*child);
            return true;
        }

        void JsonReader::pop() {
            if (path.size() > 1) path.pop_back();
        }

        b8 JsonReader::read(b8& value) {
            const nlohmann::json& node = *path.back();
            if (!node.is_boolean()) return false;
            value = node.get<b8>();
            return true;
        }

        b8 JsonReader::read(u64& value) {
            const nlohmann::json& node = *path.back();
            if (!node.is_number_integer()) return false;
            if (!node.is_number_unsigned() && node.get<i64>() < 0) return false;
            value = node.get<u64>();
            return true;
        }

        b8 JsonReader::read(i64& value) {
            const nlohmann::json& node = *path.back();
            if (!node.is_number_integer()) return false;
            if (node.is_number_unsigned() && node.get<u64>() > static_cast<u64>(std::numeric_limits<i64>::max())) return false;
            value = node.get<i64>();
            return true;
        }

        b8 JsonReader::read(f64& value) {
            const nlohmann::json& node = *path.back();
            if (!node.is_number()) return false;
            value = node.get<f64>();
            return true;
        }

        b8 JsonReader::read(std::string& value) {
            const nlohmann::json& node = *path.back();
            if (!node.is_string()) return false;
            value = node.get_ref<const std::string&>();
            return true;
        }
    }  // namespace Serial
}  // namespace rome::core
