#include <iostream>

#include "rm/reflection/uuid.hpp"

int main() {
    std::cout << rome::core::UUID().toString();
    return 0;
}
