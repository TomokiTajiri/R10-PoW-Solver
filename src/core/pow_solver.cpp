#include "pow_solver.h"
#include <MurmurHash3.h>
#include <cstring>
#include <algorithm>
#include <thread>
#include <atomic>
#include <vector>
#include <future>
#include <random>

// 数値を16進数の文字に変換するためのテーブル
static const char hex_chars[] = "0123456789abcdef";

std::pair<std::string, long long> solve_pow(const std::string& key, long long seed, const std::string& mask) {
    const int total_len = 16;
    const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    const size_t charset_size = sizeof(charset) - 1;

    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads > 8) num_threads = 8;
    if (num_threads == 0) num_threads = 4;

    std::atomic<bool> found(false);
    std::promise<std::pair<std::string, long long>> result_promise;
    std::vector<std::thread> threads;

    // マスクを事前に小文字化し、判定用の数値に変換しやすくする
    std::string mask_lower = mask;
    std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);

    auto worker = [&](int thread_id) {
        std::mt19937 rng(static_cast<unsigned int>(seed + thread_id));
        std::uniform_int_distribution<size_t> dist(0, charset_size - 1);

        long long local_iterations = 0;
        
        // 【最適化】ループ外でバッファを1回だけ確保
        std::string buffer = key + std::string(total_len - key.length(), ' ');
        char* suffix_ptr = &buffer[key.length()];
        size_t suffix_len = total_len - key.length();

        while (!found) {
            local_iterations++;

            // 【最適化】高速な文字置換（メモリ確保なし）
            for (size_t i = 0; i < suffix_len; ++i) {
                suffix_ptr[i] = charset[dist(rng)];
            }

            uint64_t hash[2];
            MurmurHash3_x64_128(buffer.c_str(), buffer.length(), static_cast<uint32_t>(seed), hash);

            // 【最適化】sprintfを使わず、数値のまま比較
            // MurmurHash3_x64_128 は 64bit整数2つ(hash[0], hash[1])を返す。
            // 16進文字列の先頭から判定するため、エンディアンを考慮して比較
            bool matches = true;
            for (size_t i = 0; i < mask_lower.length(); ++i) {
                // ハッシュのi文字目に相当する4ビットを抽出して比較
                // hash[0]は先頭16文字分(0-15)、hash[1]は後半16文字分(16-31)
                int hash_idx = (i < 16) ? 0 : 1;
                int shift = (15 - (i % 16)) * 4;
                char h_char = hex_chars[(hash[hash_idx] >> shift) & 0xF];

                if (h_char != mask_lower[i]) {
                    matches = false;
                    break;
                }
            }

            if (matches) {
                if (!found.exchange(true)) {
                    result_promise.set_value({buffer, local_iterations});
                }
                break;
            }

            // 定期的に他のスレッドが発見したかチェック（1000回に1回程度にするとさらに高速）
            if (local_iterations % 1024 == 0 && found.load(std::memory_order_relaxed)) break;
        }
    };

    for (unsigned int i = 0; i < num_threads; ++i) {
        threads.emplace_back(worker, i);
    }

    auto result = result_promise.get_future().get();
    found = true;

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    return {result.first, result.second * num_threads};
}