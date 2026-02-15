#include "pow_solver.h"
#include <MurmurHash3.h>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <thread>
#include <atomic>
#include <vector>
#include <future>
#include <random>  // mt19937 用

std::pair<std::string, long long> solve_pow(const std::string& key, long long seed, const std::string& mask) {
    const int total_len = 16;
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    const size_t charset_size = charset.size();

    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads > 8) num_threads = 8;  // 最大8スレッド（過剰スレッドを避ける）
    if (num_threads == 0) num_threads = 4;

    std::atomic<bool> found(false);
    std::promise<std::pair<std::string, long long>> result_promise;
    std::vector<std::thread> threads;

    auto worker = [&](int thread_id) {
        // 各スレッドで独立したランダムジェネレーター
        std::mt19937 rng(static_cast<unsigned int>(seed + thread_id));
        std::uniform_int_distribution<size_t> dist(0, charset_size - 1);

        long long local_iterations = 0;
        std::string suffix(total_len - key.length(), ' ');  // 事前割り当て

        while (!found) {
            local_iterations++;

            // 高速ランダム生成
            for (char& c : suffix) {
                c = charset[dist(rng)];
            }
            std::string string_to_hash = key + suffix;

            uint64_t hash[2];
            MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed), hash);

            // ハッシュを16進文字列に変換（mask長だけ）
            char hash_hex[33];  // 32文字 + null
            for (int i = 0; i < 2; ++i) {
                sprintf(hash_hex + i * 16, "%016llx", hash[i]);
            }

            std::string mask_lower = mask;
            std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);

            // 先頭 mask.length() 文字を比較
            bool matches = true;
            for (size_t i = 0; i < mask.length(); ++i) {
                if (tolower(hash_hex[i]) != mask_lower[i]) {
                    matches = false;
                    break;
                }
            }

            if (matches) {
                if (!found.exchange(true)) {
                    result_promise.set_value({string_to_hash, local_iterations});
                }
                break;
            }
        }
    };

    // スレッドを起動
    for (unsigned int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker, i);
    }

    // 結果を待つ
    auto result = result_promise.get_future().get();

    // スレッドを停止
    found = true;
    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    // 総イテレーション数を調整
    long long total_iterations = result.second * num_threads;

    return {result.first, total_iterations};
}