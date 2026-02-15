#include <iostream>
#include <chrono>
#include <vector>  // std::vector 用
#include "pow_solver.h"

int main() {
    // テストケース（オリジナルリポジトリのJavaScript実装から想定されるデータ）
    struct TestCase {
        std::string key;
        int seed;
        std::string mask;
        std::string expected_prefix;  // 期待されるハッシュの先頭（検証用）
    };

    std::vector<TestCase> tests = {
        {"test", 123, "0000", "0000"},  // 簡単なテスト
        {"challenge", 456, "abcd", "abcd"},  // 別のテスト
        { "6f", 371, "6e9a4", "6e9a4"} // 実際の値を使用したテスト
    };

    for (size_t i = 0; i < tests.size(); ++i) {
        const auto& test = tests[i];
        std::cout << "Test " << (i + 1) << ": key='" << test.key << "', seed=" << test.seed << ", mask='" << test.mask << "'" << std::endl;

        // 実行時間計測開始
        auto start = std::chrono::high_resolution_clock::now();

        // PoW 解決
        std::string result = solve_pow(test.key, test.seed, test.mask);

        // 実行時間計測終了
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        std::cout << "Result: '" << result << "' (time: " << duration.count() << " seconds)" << std::endl;

        // 簡易検証（結果がkeyで始まり、長さが16文字かチェック）
        if (result.substr(0, test.key.length()) == test.key && result.length() == 16) {
            std::cout << "✓ Valid format" << std::endl;
        } else {
            std::cout << "✗ Invalid format" << std::endl;
        }

        std::cout << std::endl;
    }

    // コンソールを閉じないように待つ
    std::cout << "Press Enter to exit..." << std::endl;
    std::cin.get();

    return 0;
}