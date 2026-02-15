#include <iostream>
#include "pow_solver.h"

int main() {
    std::string key = "testkey";
    int seed = 12345;
    std::string mask = "0000";

    std::string result = solve_pow(key, seed, mask);
    std::cout << "PoW Result: " << result << std::endl;
    return 0;
}