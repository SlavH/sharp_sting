#include "handlers/auth.hpp"
#include "validators/validation.hpp"
#include "database.hpp"
#include "bcrypt/bcrypt.hpp"
#include <spdlog/spdlog.h>
#include <pqxx/pqxx>
#include <sstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

static std::string json_error(const std::string& code, const std::string& message) {
    json j = {
        {"success", false},
        {"error", {{"code", code}, {"message", message}}}
    };
    return j.dump();
}

static std::string json_error_details(const std::string& code, const std::string& message, const json& details) {
    json j = {
        {"success", false},
        {"error", {{"code", code}, {"message", message}, {"details", details}}}
    };
    return j.dump();
}

static std::string json_success(const std::string& id, const std::string& username,
                                 const std::string& email, const std::string& role) {
    json j = {
        {"success", true},
        {"message", "User registered successfully."},
        {"user", {
            {"id", id},
            {"username", username},
            {"email", email},
            {"role", role}
        }}
    };
    return j.dump();
}

void handle_register(const httplib::Request& req, httplib::Response& res) {
    spdlog::info("Register request body: {}", req.body);
    spdlog::info("Content-Type: {}", req.get_header_value("Content-Type"));
    json body;
    try {
        body = json::parse(req.body);
    } catch (const std::exception&) {
        res.status = 400;
        res.set_content(json_error("validation_error", "Invalid JSON body"), "application/json");
        return;
    }

    auto get_str = [&](const std::string& key, const std::string& def = "") -> std::string {
        if (body.contains(key) && body[key].is_string()) {
            return body[key].get<std::string>();
        }
        return def;
    };

    std::string username = get_str("username");
    std::string email = get_str("email");
    std::string phone = get_str("phone");
    std::string password = get_str("password");
    std::string role = get_str("role", "individual");
    std::string company_name = get_str("company_name");
    std::string inn = get_str("inn");

    std::string metadata_str;
    if (body.contains("metadata") && body["metadata"].is_object()) {
        metadata_str = body["metadata"].dump();
    }

    json err_list = json::array();
    std::string err;

    auto add_err = [&](const std::string& field, const std::string& msg) {
        err_list.push_back({{"field", field}, {"message", msg}});
    };

    if (!validation::validate_username(username, err)) add_err("username", err);
    if (!validation::validate_email(email, err)) add_err("email", err);
    if (!validation::validate_phone(phone, err)) add_err("phone", err);
    if (!validation::validate_password(password, err)) add_err("password", err);
    if (!validation::validate_role(role, err)) {
        if (role == "admin") {
            res.status = 403;
            res.set_content(json_error("registration_forbidden",
                "Registration with role 'admin' is not allowed"), "application/json");
            return;
        }
        add_err("role", err);
    }

    if (role == "business_account") {
        if (!validation::validate_company_name(company_name, err)) add_err("company_name", err);
    }
    if (!validation::validate_inn(inn, err)) add_err("inn", err);
    if (!validation::validate_metadata(metadata_str, err)) add_err("metadata", err);

    if (!err_list.empty()) {
        res.status = 400;
        res.set_content(json_error_details("validation_error", "Validation failed", err_list), "application/json");
        return;
    }

    spdlog::info("Validation passed, starting bcrypt...");
    std::string password_hash;
    try {
        std::string salt = bcrypt_gensalt();
        spdlog::info("Salt generated: {}", salt);
        password_hash = bcrypt_hashpw(password, salt);
        spdlog::info("Password hash: {}", password_hash);
    } catch (const std::exception& e) {
        spdlog::error("Password hashing failed: {}", e.what());
        res.status = 500;
        res.set_content(json_error("internal_error", "Internal server error"), "application/json");
        return;
    }

    try {
        auto& conn = Database::get();
        pqxx::work txn(conn);

        std::string sql =
            "INSERT INTO users (username, email, phone, password_hash, role, company_name, inn, metadata) "
            "VALUES ($1, $2, $3, $4, $5, $6, $7, $8::jsonb) "
            "RETURNING id";

        pqxx::params db_params;
        db_params.append(username);
        db_params.append(email);
        db_params.append(phone);
        db_params.append(password_hash);
        db_params.append(role);
        if (company_name.empty()) { db_params.append(); } else { db_params.append(company_name); }
        if (inn.empty()) { db_params.append(); } else { db_params.append(inn); }
        if (metadata_str.empty()) { db_params.append(); } else { db_params.append(metadata_str); }

        auto r = txn.exec(sql, db_params);

        txn.commit();

        std::string user_id = r[0][0].as<std::string>();

        spdlog::info("User registered: id={}, username={}, role={}", user_id, username, role);

        res.status = 200;
        res.set_content(json_success(user_id, username, email, role), "application/json");

    } catch (const pqxx::unique_violation& e) {
        spdlog::warn("Registration conflict: {}", e.what());
        res.status = 400;
        res.set_content(json_error("registration_failed",
            "A user with this username or email already exists"), "application/json");
    } catch (const pqxx::sql_error& e) {
        spdlog::error("SQL error: {}", e.what());
        res.status = 500;
        res.set_content(json_error("internal_error", "Database error"), "application/json");
    } catch (const std::exception& e) {
        spdlog::error("Registration error: {}", e.what());
        res.status = 500;
        res.set_content(json_error("internal_error", "Internal server error"), "application/json");
    }
}
