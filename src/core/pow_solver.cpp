#include "pow_solver.h"
#include "random_generator.h"
#include <murmurhash3.h>  // murmurhash パッケージのヘッダー
#include <sstream>
#include <iomanip>
#include <cstring>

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

        // murmurhash でハッシュ計算（APIに合わせて調整）
        // 例: murmurhash は uint64_t を返す場合（128ビットは2つのuint64_t）
        uint64_t hash_value = murmurhash(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed));
        // もし128ビットが必要なら、murmurhash_x64_128 などの関数を確認

        // ハッシュを16進文字列に変換（例: uint64_t を16バイトとして扱う）
        uint8_t* hash_bytes = reinterpret_cast<uint8_t*>(&hash_value);
        std::stringstream ss;
        for (int i = 0; i < 8; ++i) {  // uint64_t は8バイト
            ss << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(hash_bytes[i]);
        }
        std::string hash_str = ss.str();

        // マスクチェック
        if (hash_str.substr(0, mask.length()) == mask) {
            return string_to_hash;
        }
    }
}