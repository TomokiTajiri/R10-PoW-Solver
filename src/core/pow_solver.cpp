#include "pow_solver.h"
#include <MurmurHash3.h>
#include <cstring>
#include <algorithm>
#include <thread>
#include <atomic>
#include <vector>
#include <random>
#include <stdexcept>

static const char hex_chars[] = "0123456789abcdef";

std::pair<std::string, long long> solve_pow(const std::string& key, long long seed, const std::string& mask) {
    constexpr size_t total_len = 16;
    static const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    constexpr size_t charset_size = sizeof(charset) - 1; // 62文字

    // マスクを小文字化
    std::string mask_lower = mask;
    std::transform(mask_lower.begin(), mask_lower.end(), mask_lower.begin(), ::tolower);

    // 【安全対策1】マスクに 16進数(0-9, a-f) 以外の文字が含まれていたら即座にエラーを投げる
    for (char c : mask_lower) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            throw std::invalid_argument("Mask contains non-hexadecimal characters (must be 0-9, a-f)");
        }
    }

    unsigned int num_threads = std::thread::hardware_concurrency();
    if (num_threads > 8) num_threads = 8;
    if (num_threads == 0) num_threads = 4;

    std::atomic<bool> found(false);
    std::atomic<long long> total_iterations(0);
    std::string final_cres;

    const size_t mask_len = std::min(mask_lower.length(), (size_t)32);
    const size_t key_len = std::min(key.length(), total_len);
    const size_t suffix_len = total_len - key_len;

    // 【安全対策2】Node.js版と同様に最大試行回数の上限を設定 (全体で約800万回)
    const long long max_iterations_per_thread = 8000000LL / num_threads;

    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    for (unsigned int t_id = 0; t_id < num_threads; ++t_id) {
        threads.emplace_back([&, t_id]() {
            std::mt19937_64 rng(seed + t_id * 1000003ULL);
            std::uniform_int_distribution<size_t> dist(0, charset_size - 1);

            long long local_iterations = 0;
            char buffer[16];
            std::memcpy(buffer, key.data(), key_len);

            uint64_t hash[2]; // MurmurHash3_x64_128 は 64bit x 2

            while (!found.load(std::memory_order_relaxed) && local_iterations < max_iterations_per_thread) {
                local_iterations++;

                // キー以降をランダム文字で埋める
                for (size_t i = 0; i < suffix_len; ++i) {
                    buffer[key_len + i] = charset[dist(rng)];
                }

                // MurmurHash3_x64_128 計算
                MurmurHash3_x64_128(buffer, total_len, static_cast<uint32_t>(seed), hash);

                // マスク判定 (ビットシフトで正確に16進文字比較)
                bool matches = true;
                for (size_t i = 0; i < mask_len; ++i) {
                    int hash_idx = (i < 16) ? 0 : 1;
                    int shift = (15 - (i % 16)) * 4;
                    char h_char = hex_chars[(hash[hash_idx] >> shift) & 0xF];

                    if (h_char != mask_lower[i]) {
                        matches = false;
                        break;
                    }
                }

                if (matches) {
                    bool expected = false;
                    if (found.compare_exchange_strong(expected, true)) {
                        final_cres = std::string(buffer, total_len);
                    }
                    break;
                }

                // 他のスレッドが発見済みか定期チェック
                if ((local_iterations & 2047) == 0 && found.load(std::memory_order_relaxed)) {
                    break;
                }
            }

            total_iterations.fetch_add(local_iterations, std::memory_order_relaxed);
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    if (!found.load()) {
        throw std::runtime_error("POW solution not found within iteration limit");
    }

    return {final_cres, total_iterations.load()};
}