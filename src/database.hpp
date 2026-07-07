#pragma once
#include <pqxx/pqxx>
#include <memory>
#include "config.hpp"

class Database {
public:
    static void init(const Config& cfg);
    static pqxx::connection& get();

private:
    static std::unique_ptr<pqxx::connection> conn_;
};
