#include "pow_solver.h"
#include "random_generator.h"
#include <MurmurHash3.h>  // MurmurHash3 ヘッダー
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>  // std::transform 用

std::string solve_pow(const std::string& key, int seed, const std::string& mask) {
    const int total_len = 16;
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, charset.size() - 1);

    while (true) {
        std::string suffix;
        for (size_t i = key.length(); i < total_len; ++i) {
            suffix += charset[dis(gen)];
        }
        std::string string_to_hash = key + suffix;

        // MurmurHash3_x64_128 でハッシュ計算
        uint64_t hash[2];  // 128ビット = 2つのuint64_t
        MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed), hash);

        // ハッシュを16進文字列に変換
        std::stringstream ss;
        for (int i = 0; i < 2; ++i) {
            ss << std::hex << std::setfill('0') << std::setw(16) << hash[i];
        }
        std::string hash_str = ss.str();

        // マスクチェック（小文字比較）
        std::string mask_lower = mask;
        std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);
        std::string hash_prefix = hash_str.substr(0, mask.length());
        std::transform(hash_prefix.begin(), hash_prefix.end(), hash_prefix.begin(), ::tolower);
        if (hash_prefix == mask_lower) {
            return string_to_hash;
        }
    }
}