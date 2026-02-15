#include "random_generator.h"

std::string generate_random_suffix(int key_len, int total_len) {
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";  // オリジナルと同じ
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, charset.size() - 1);
    std::string result;
    const int suffix_len = total_len - key_len;  // key の長さを引いた接尾辞長
    for (int i = 0; i < suffix_len; ++i) {
        result += charset[dis(gen)];
    }
    return result;
}