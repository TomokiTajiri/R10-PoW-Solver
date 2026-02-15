#include <crow.h>
#include <iostream>
#include <chrono>
#include "pow_solver.h"

int main() {
    crow::SimpleApp app;

    // ログレベルを Warning に設定（INFO ログを隠す）
    app.loglevel(crow::LogLevel::Warning);

    // POST /compute エンドポイント（pow-service.js と同じ）
    CROW_ROUTE(app, "/compute").methods("POST"_method)([](const crow::request& req) {
        try {
            // JSON パース
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, "Invalid JSON");
            }

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            int seed = body["seed"].i();

            // PoW 計算
            auto start = std::chrono::high_resolution_clock::now();
            std::string cres = solve_pow(key, seed, mask);
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> duration = end - start;

            // JSON レスポンス
            crow::json::wvalue response;
            response["cres"] = cres;
            response["time"] = duration.count();

            return crow::response(200, response);
        } catch (const std::exception& e) {
            crow::json::wvalue error_response;
            error_response["error"] = e.what();
            return crow::response(400, error_response);
        }
    });

    // サーバー起動（ポート8080）
    std::cout << "PoW API server listening on http://localhost:8080" << std::endl;
    app.port(8080).multithreaded().run();

    return 0;
}