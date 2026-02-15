#include <crow.h>
#include <crow/middlewares/cors.h>
#include <iostream>
#include <chrono>
#include "pow_solver.h"

int main() {
    crow::App<crow::CORSHandler> app;

    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .methods("POST"_method, "OPTIONS"_method)
        .headers("Content-Type");

    app.loglevel(crow::LogLevel::Debug);

    CROW_ROUTE(app, "/compute").methods("OPTIONS"_method)([]() {
        crow::response res;
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.code = 200;
        return res;
    });

    CROW_ROUTE(app, "/compute").methods("POST"_method)([](const crow::request& req) {
        try {
            auto body = crow::json::load(req.body);
            if (!body) {
                return crow::response(400, "Invalid JSON");
            }

            std::string mask = body["mask"].s();
            std::string key = body["key"].s();
            int seed = body["seed"].i();

            CROW_LOG_DEBUG << "Computing POW locally { mask: '" << mask << "', key: '" << key << "', seed: " << seed << " }";

            auto start = std::chrono::high_resolution_clock::now();
            auto result = solve_pow(key, seed, mask);  // pair を受け取り
            std::string cres = result.first;
            int iterations = result.second;
            auto end = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double, std::milli> duration = end - start;

            crow::json::wvalue response;
            response["mask"] = mask;
            response["key"] = key;
            response["seed"] = seed;
            response["cres"] = cres;
            response["iterations"] = iterations;
            response["executionTime"] = static_cast<int>(duration.count());

            CROW_LOG_INFO << "Local POW computation successful { mask: '" << mask << "', key: '" << key << "', seed: " << seed
                          << "', cres: '" << cres << "', iterations: " << iterations << ", executionTime: " << static_cast<int>(duration.count()) << " }";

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