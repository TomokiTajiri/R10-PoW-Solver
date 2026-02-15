#include "random_generator.h"

std::string generate_random_suffix(int key_len, int total_len) {
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, charset.size() - 1);
    std::string result;
    for (int i = key_len; i < total_len; ++i) {
        result += charset[dis(gen)];
    }
    return result;
}