#include "config.hpp"
#include <cstdlib>
#include <stdexcept>

Config Config::from_env() {
    auto get_env = [](const char* key, const char* def) -> std::string {
        const char* val = std::getenv(key);
        return val ? std::string(val) : std::string(def);
    };

    auto get_env_int = [](const char* key, int def) -> int {
        const char* val = std::getenv(key);
        return val ? std::atoi(val) : def;
    };

    Config cfg;
    cfg.db_host = get_env("DB_HOST", "localhost");
    cfg.db_port = get_env_int("DB_PORT", 5432);
    cfg.db_name = get_env("DB_NAME", "sharp_sting");
    cfg.db_user = get_env("DB_USER", "postgres");
    cfg.db_password = get_env("DB_PASSWORD", "postgres");
    cfg.server_port = get_env_int("SERVER_PORT", 8080);
    return cfg;
}
