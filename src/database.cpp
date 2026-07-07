#include "database.hpp"
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <sstream>

std::unique_ptr<pqxx::connection> Database::conn_ = nullptr;

void Database::init(const Config& cfg) {
    std::ostringstream conn_str;
    conn_str << "host=" << cfg.db_host
             << " port=" << cfg.db_port
             << " dbname=" << cfg.db_name
             << " user=" << cfg.db_user
             << " password=" << cfg.db_password;

    try {
        conn_ = std::make_unique<pqxx::connection>(conn_str.str());
        spdlog::info("Connected to PostgreSQL at {}:{}", cfg.db_host, cfg.db_port);
    } catch (const std::exception& e) {
        spdlog::error("Failed to connect to database: {}", e.what());
        throw;
    }
}

pqxx::connection& Database::get() {
    if (!conn_ || !conn_->is_open()) {
        throw std::runtime_error("Database not connected");
    }
    return *conn_;
}
