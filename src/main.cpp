#include <crow.h>
#include <crow/middlewares/cors.h>  // CORS ミドルウェア
#include <iostream>
#include <chrono>
#include "pow_solver.h"

int main() {
    crow::App<crow::CORSHandler> app;  // CORS ミドルウェアを有効化

    // CORS 設定（すべてのオリジンを許可）
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")  // すべてのオリジンを許可
        .methods("POST"_method)  // POST メソッドを許可
        .headers("Content-Type");  // Content-Type ヘッダーを許可

    // 開発中はログレベルを Info に設定
    app.loglevel(crow::LogLevel::Info);

    // POST /compute エンドポイント
    CROW_ROUTE(app, "/compute").methods("POST"_method)([](const crow::request& req) {
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, "Invalid JSON");
            }

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            int seed = body["seed"].i();

            auto start = std::chrono::high_resolution_clock::now();
            std::string cres = solve_pow(key, seed, mask);
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> duration = end - start;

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

    std::cout << "PoW API server listening on http://localhost:8080" << std::endl;
    app.port(8080).multithreaded().run();

    return 0;
}