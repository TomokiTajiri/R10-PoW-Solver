#include <iostream>
#include <chrono>
#include <vector>
#include "pow_solver.h"

int main() {
    // テストケース（オリジナルリポジトリのロジックに基づく実際の PoW パラメータに近いデータ）
    // Rakuten の典型的な例: mask は "0000" など、ハッシュの先頭が一致するまで試行
    struct TestCase {
        std::string key;
        int seed;
        std::string mask;
    };

    std::vector<TestCase> tests = {
        {"testkey", 12345, "0000"},  // 簡単なテスト（オリジナル風）
        {"challenge", 67890, "abcd"},  // 中間テスト
        {"c9", 1436334094, "4940d"}  // 実際の PoW に近いテスト
    };

    for (size_t i = 0; i < tests.size(); ++i) {
        const auto& test = tests[i];
        std::cout << "Test " << (i + 1) << ": key='" << test.key << "', seed=" << test.seed << ", mask='" << test.mask << "'" << std::endl;

        auto start = std::chrono::high_resolution_clock::now();
        std::string result = solve_pow(test.key, test.seed, test.mask);
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        std::cout << "Result: '" << result << "' (length: " << result.length() << ", time: " << duration.count() << " seconds)" << std::endl;

        // 検証: 結果が16文字で、key で始まるか
        if (result.length() == 16 && result.substr(0, test.key.length()) == test.key) {
            std::cout << "✓ Valid PoW result" << std::endl;
        } else {
            std::cout << "✗ Invalid result" << std::endl;
        }
        std::cout << std::endl;
    }

    std::cout << "Press Enter to exit..." << std::endl;
    std::cin.get();

    return 0;
}