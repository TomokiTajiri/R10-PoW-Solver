#include "pow_solver.h"
#include "random_generator.h"
#include <MurmurHash3.h>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>
#include <thread>
#include <atomic>
#include <vector>
#include <future>

std::pair<std::string, long long> solve_pow(const std::string& key, long long seed, const std::string& mask) {
    const int total_len = 16;
    const std::string charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;  // デフォルト4

    std::atomic<bool> found(false);
    std::promise<std::pair<std::string, long long>> result_promise;
    std::vector<std::thread> threads;

    auto worker = [&](int thread_id) {
        long long local_iterations = 0;
        while (!found) {
            local_iterations++;
            std::string suffix = generate_random_suffix(key.length(), total_len);
            std::string string_to_hash = key + suffix;

            uint64_t hash[2];
            MurmurHash3_x64_128(string_to_hash.c_str(), string_to_hash.length(), static_cast<uint32_t>(seed), hash);

            std::stringstream ss;
            for (int i = 0; i < 2; ++i) {
                ss << std::hex << std::setfill('0') << std::setw(16) << hash[i];
            }
            std::string hash_str = ss.str();

            std::string mask_lower = mask;
            std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);
            std::string hash_prefix = hash_str.substr(0, mask.length());
            if (hash_prefix == mask_lower) {
                if (!found.exchange(true)) {  // 最初に見つけたスレッドのみ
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

    // 総イテレーション数を調整（全スレッドのイテレーションを合計）
    long long total_iterations = result.second * num_threads;  // 簡易的に

    return {result.first, total_iterations};
}