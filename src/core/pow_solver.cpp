#include "pow_solver.h"
#include "random_generator.h"
#include <MurmurHash3.h>  // vcpkgのMurmurHash3ヘッダー（パスは環境による）
#include <sstream>
#include <iomanip>

std::string solve_pow(const std::string& key, int seed, const std::string& mask) {
    const int total_len = 16;  // 固定長
    while (true) {
        std::string suffix = generate_random_suffix(key.length(), total_len);
        std::string string_to_hash = key + suffix;

        // MurmurHash3でハッシュ計算（例: 128ビットx64）
        uint64_t hash[2];
        MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), seed, hash);

        // ハッシュを16進文字列に変換
        std::stringstream ss;
        ss << std::hex << std::setfill('0') << std::setw(16) << hash[0] << std::setw(16) << hash[1];
        std::string hash_str = ss.str();

        // マスクチェック
        if (hash_str.substr(0, mask.length()) == mask) {
            return string_to_hash;
        }
    }
}