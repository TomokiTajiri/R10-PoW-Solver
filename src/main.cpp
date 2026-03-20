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

    // POST /compute - マルチスレッド化
    CROW_ROUTE(app, "/compute").methods("POST"_method)([](const crow::request& req) {
        total_requests++;
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                crow::json::wvalue error_response;
                error_response["error"] = "Invalid JSON";
                return crow::response(400, error_response);
            }

            // Strict validation (consistent with Node.js validateMdata)
            if (!body.has("mask") || !body.has("key") || !body.has("seed")) {
                crow::json::wvalue error_response;
                error_response["error"] = "Missing required fields: mask, key, seed";
                return crow::response(400, error_response);
            }

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            long long seed = static_cast<long long>(body["seed"].i());

            // Type and value validation
            if (mask.empty()) {
                crow::json::wvalue error_response;
                error_response["error"] = "mask cannot be empty";
                return crow::response(400, error_response);
            }

            if (key.empty()) {
                crow::json::wvalue error_response;
                error_response["error"] = "key cannot be empty";
                return crow::response(400, error_response);
            }

            CROW_LOG_DEBUG << "Computing POW locally { mask: '" << mask << "', key: '" << key << "', seed: " << seed << " }";

            auto start = std::chrono::high_resolution_clock::now();
            auto result = solve_pow(key, seed, mask);
            std::string cres = result.first;
            long long iterations = result.second;
            total_iterations += iterations;
            successful_computations++;
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end - start;

            crow::json::wvalue response;
            response["cres"] = cres;
            response["cached"] = false;
            response["computeTimeMs"] = static_cast<long long>(duration.count());

            CROW_LOG_INFO << "Local POW computation successful { mask: '" << mask << "', key: '" << key << "', seed: " << seed
                          << "', cres: '" << cres << "', iterations: " << iterations << ", executionTime: " << static_cast<long long>(duration.count()) << " }";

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