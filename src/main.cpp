#include <crow.h>
#include <crow/middlewares/cors.h>
#include <iostream>
#include <chrono>
#include <atomic>
#include <csignal>
#include <windows.h>
#include "pow_solver.h"

// メトリクス用のカウンター
std::atomic<long long> total_requests(0);
std::atomic<long long> successful_computations(0);
std::atomic<long long> total_iterations(0);

// グローバルに app を定義
static crow::App<crow::CORSHandler> app;

// 終了フラグ
std::atomic<bool> running(true);

// シグナルハンドラー
void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nShutting down POW service..." << std::endl;
        running = false;
        app.stop();
    }
}

int main() {
    // コンソールウィンドウのタイトルを PowServiceC++ に設定
    SetConsoleTitle("PowServiceC++");

    // コンソールを古いUI（クラシックデザイン）に設定
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode &= ~ENABLE_VIRTUAL_TERMINAL_PROCESSING;  // 仮想ターミナル処理を無効にして古いUIに
        SetConsoleMode(hOut, dwMode);
    }

    // シグナルハンドラーを設定
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .methods("POST"_method, "GET"_method, "OPTIONS"_method)
        .headers("Content-Type");

    app.loglevel(crow::LogLevel::Info); // 開発時はDebug

    // GET /
    CROW_ROUTE(app, "/").methods("GET"_method)([]() {
        crow::json::wvalue response;
        response["service"] = "POW Service C++";  // C++版サービス名
        response["version"] = "1.0.5"; // バージョンアップ
        response["status"] = "running";
        crow::json::wvalue endpoints;
        endpoints["compute"] = "POST /compute";
        endpoints["health"] = "GET /health";
        endpoints["metrics"] = "GET /metrics";
        response["endpoints"] = std::move(endpoints);
        return crow::response(200, response);
    });

    // GET /health
    CROW_ROUTE(app, "/health").methods("GET"_method)([]() {
        crow::json::wvalue response;
        response["status"] = "healthy";
        response["timestamp"] = std::to_string(std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        response["total_requests"] = std::to_string(total_requests.load());
        response["successful_computations"] = std::to_string(successful_computations.load());
        return crow::response(200, response);
    });

    // GET /metrics
    CROW_ROUTE(app, "/metrics").methods("GET"_method)([]() {
        std::string metrics = "# HELP pow_requests_total Total number of PoW requests\n";
        metrics += "# TYPE pow_requests_total counter\n";
        metrics += "pow_requests_total " + std::to_string(total_requests.load()) + "\n\n";

        metrics += "# HELP pow_computations_successful_total Total successful PoW computations\n";
        metrics += "# TYPE pow_computations_successful_total counter\n";
        metrics += "pow_computations_successful_total " + std::to_string(successful_computations.load()) + "\n\n";

        metrics += "# HELP pow_iterations_total Total iterations across all computations\n";
        metrics += "# TYPE pow_iterations_total counter\n";
        metrics += "pow_iterations_total " + std::to_string(total_iterations.load()) + "\n";

        return crow::response(200, metrics);
    });

    // POST & OPTIONS /compute
    CROW_ROUTE(app, "/compute").methods("POST"_method, "OPTIONS"_method)([](const crow::request& req) {
        if (req.method == crow::HTTPMethod::Options) {
            return crow::response(204);
        }

        total_requests.fetch_add(1, std::memory_order_relaxed);
        try {
            auto body = crow::json::load(req.body);
            if (!body || !body.has("mask") || !body.has("key") || !body.has("seed")) {
                crow::json::wvalue error_response;
                error_response["error"] = "Missing or invalid fields: mask, key, seed";
                return crow::response(400, error_response);
            }

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            long long seed = static_cast<long long>(body["seed"].i());

            if (mask.empty() || key.empty()) {
                crow::json::wvalue error_response;
                error_response["error"] = "mask and key cannot be empty";
                return crow::response(400, error_response);
            }

            auto start = std::chrono::high_resolution_clock::now();
            auto result = solve_pow(key, seed, mask);
            auto end = std::chrono::high_resolution_clock::now();

            long long compute_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

            total_iterations.fetch_add(result.second, std::memory_order_relaxed);
            successful_computations.fetch_add(1, std::memory_order_relaxed);

            // ★レスポンスに全フィールドを含めるように修正
            crow::json::wvalue response;
            response["mask"] = mask;
            response["key"] = key;
            response["seed"] = seed;
            response["cres"] = result.first;
            response["iterations"] = result.second; // ★ここが不足していたためエラーになっていました
            response["computeTimeMs"] = compute_time_ms;
            response["cached"] = false;

            return crow::response(200, response);
        } catch (const std::exception& e) {
            crow::json::wvalue error_response;
            error_response["error"] = e.what();
            return crow::response(400, error_response);
        }
    });

    std::cout << "PoW API server listening on http://localhost:3001" << std::endl;
    std::cout << "Press Ctrl+C or close the window to stop the server." << std::endl;
    
    app.port(3001).multithreaded().run();

    std::cout << "POW service stopped safely." << std::endl;
    return 0;
}