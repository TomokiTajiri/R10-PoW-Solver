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
        {"6d", 2336774587, "a6c30"},  // 実際の値を使用したテスト
        {"a3", 1402057489, "2df39"},
        {"c9", 1436334094, "4940d"}
    };

    for (size_t i = 0; i < tests.size(); ++i) {
        const auto& test = tests[i];
        std::cout << "Test " << (i + 1) << ": key='" << test.key << "', seed=" << test.seed << ", mask='" << test.mask << "'" << std::endl;

        auto start = std::chrono::high_resolution_clock::now();
        std::string result = solve_pow(test.key, test.seed, test.mask);
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;

        std::cout << "Result: '" << result << "' (length: " << result.length() << ", time: " << duration.count() << " seconds)" << std::endl;

        // 検証: 結果が16文字で、key で始まるか（文字化け防止のためASCII文字を使用）
        if (result.length() == 16 && result.substr(0, test.key.length()) == test.key) {
            std::cout << "[PASS] Valid PoW result" << std::endl;
        } else {
            std::cout << "[FAIL] Invalid result" << std::endl;
        }
        std::cout << std::endl;
    }

    std::cout << "Press Enter to exit..." << std::endl;
    std::cin.get();

    return 0;
}