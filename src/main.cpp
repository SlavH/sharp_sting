#include "config.hpp"
#include "database.hpp"
#include "handlers/auth.hpp"
#include <httplib.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

int main() {
    auto console = spdlog::stdout_color_mt("console");
    spdlog::set_default_logger(console);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");
    spdlog::set_level(spdlog::level::info);

    Config cfg;
    try {
        cfg = Config::from_env();
    } catch (const std::exception& e) {
        spdlog::error("Failed to load config: {}", e.what());
        return 1;
    }

    spdlog::info("Starting server on port {}", cfg.server_port);
    spdlog::info("Database: {}:{}", cfg.db_host, cfg.db_port);

    try {
        Database::init(cfg);
    } catch (const std::exception& e) {
        spdlog::error("Failed to initialize database: {}", e.what());
        spdlog::warn("Starting server without database connection (will retry on request)");
    }

    httplib::Server svr;

    svr.Post("/auth/register", handle_register);

    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    svr.listen("0.0.0.0", cfg.server_port);

    return 0;
}
