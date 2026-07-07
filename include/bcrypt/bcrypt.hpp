#pragma once
#include <string>

std::string bcrypt_hashpw(const std::string& password, const std::string& salt);
std::string bcrypt_gensalt(int rounds = 10);
bool bcrypt_checkpw(const std::string& password, const std::string& hash);
