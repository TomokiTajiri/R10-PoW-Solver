#include "pow_solver.h"
#include "random_generator.h"
#include <MurmurHash3.h>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>

std::string solve_pow(const std::string& key, int seed, const std::string& mask) {
    const int total_len = 16;  // オリジナルと同じ総長
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";  // オリジナルと同じcharset

    while (true) {
        // key + ランダム接尾辞（オリジナルと同じロジック）
        std::string suffix = generate_random_suffix(key.length(), total_len);
        std::string string_to_hash = key + suffix;

        // MurmurHash3_x64_128 でハッシュ計算（オリジナルと同じ）
        uint64_t hash[2];
        MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed), hash);

        // ハッシュを32文字の16進小文字文字列に変換（オリジナルと同じフォーマット）
        std::stringstream ss;
        for (int i = 0; i < 2; ++i) {
            ss << std::hex << std::setfill('0') << std::setw(16) << hash[i];
        }
        std::string hash_str = ss.str();

        // マスクチェック（小文字で先頭一致、オリジナルと同じ）
        std::string mask_lower = mask;
        std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);
        std::string hash_prefix = hash_str.substr(0, mask.length());
        if (hash_prefix == mask_lower) {
            return string_to_hash;
        }
    }
}