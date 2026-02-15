#include <crow.h>
#include <crow/middlewares/cors.h>
#include <iostream>
#include <chrono>
#include <string>
#include "pow_solver.h"

int main() {
    // CORSミドルウェアを有効化
    crow::App<crow::CORSHandler> app;

    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*") // 開発用。本番環境ではドメインを指定することを推奨
        .methods("POST"_method, "OPTIONS"_method)
        .headers("Content-Type", "Accept");

    app.loglevel(crow::LogLevel::Debug);

    CROW_ROUTE(app, "/compute").methods("POST"_method, "OPTIONS"_method)([](const crow::request& req) {
        // プリフライトリクエスト対応
        if (req.method == "OPTIONS"_method) {
            return crow::response(204);
        }

        crow::json::wvalue response;
        try {
            auto body = crow::json::load(req.body);
            if (!body) return crow::response(400, "Invalid JSON");

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            long long seed = (body["seed"].t() == crow::json::type::String) ? std::stoll(body["seed"].s()) : body["seed"].i();

            auto start = std::chrono::high_resolution_clock::now();
            auto result = solve_pow(key, seed, mask);
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end - start;

            response["mask"] = mask;
            response["key"] = key;
            response["seed"] = std::to_string(seed);
            response["cres"] = result.first;
            response["iterations"] = std::to_string(result.second);
            response["executionTime"] = static_cast<long long>(duration.count());

            // JSONとして明示的に返す
            crow::response res(200, response);
            res.add_header("Content-Type", "application/json");
            return res;

        } catch (const std::exception& e) {
            crow::json::wvalue error_res;
            error_res["error"] = e.what();
            crow::response res(500, error_res);
            res.add_header("Content-Type", "application/json");
            return res;
        }
    });

    std::cout << "PoW API server listening on http://localhost:8080" << std::endl;
    app.port(8080).multithreaded().run();

    return 0;
}