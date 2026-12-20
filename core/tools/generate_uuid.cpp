#include <iostream>

#include "rm/reflection/uuid.hpp"

int main() {
    std::cout << rome::core::UUID::V1().toString();
    return 0;
}
