#include "pow_solver.h"
#include "random_generator.h"
#include <MurmurHash3.h>  // smhasher のヘッダー（vcpkgでインストールされたパス）
#include <sstream>
#include <iomanip>

#include <cstring>  // memcpy 用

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

        // MurmurHash3 でハッシュ計算
        uint8_t hash[16];  // 128ビット = 16バイト
        MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed), hash);

        // ハッシュを16進文字列に変換
        std::stringstream ss;
        for (int i = 0; i < 16; ++i) {
            ss << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(hash[i]);
        }
        std::string hash_str = ss.str();

        // マスクチェック（大文字小文字を考慮）
        if (hash_str.substr(0, mask.length()) == mask) {
            return string_to_hash;
        }
    }
}