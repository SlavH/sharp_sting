#include "bcrypt.hpp"
#include <cstring>
#include <stdexcept>
#include <vector>
#include <string>
#include <array>
#include <windows.h>
#include <bcrypt.h>
#include <nettle/blowfish.h>

static std::vector<uint8_t> random_bytes(size_t len) {
    std::vector<uint8_t> buf(len);
    NTSTATUS status = ::BCryptGenRandom(nullptr, buf.data(), static_cast<ULONG>(buf.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (status < 0) {
        throw std::runtime_error("Failed to generate random bytes");
    }
    return buf;
}

static const char bcrypt_b64[] =
    "./ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

static void bcrypt_b64_encode(const uint8_t* data, size_t len, std::string& out) {
    const uint8_t* p = data;
    const uint8_t* end = data + len;
    while (p < end) {
        uint32_t c1 = *p++;
        out += bcrypt_b64[c1 >> 2];
        c1 = (c1 & 0x03) << 4;
        if (p >= end) {
            out += bcrypt_b64[c1];
            break;
        }
        uint32_t c2 = *p++;
        c1 |= (c2 >> 4) & 0x0f;
        out += bcrypt_b64[c1];
        c1 = (c2 & 0x0f) << 2;
        if (p >= end) {
            out += bcrypt_b64[c1];
            break;
        }
        uint32_t c3 = *p++;
        c1 |= (c3 >> 6) & 0x03;
        out += bcrypt_b64[c1];
        out += bcrypt_b64[c3 & 0x3f];
    }
}

std::string bcrypt_gensalt(int rounds) {
    if (rounds < 4) rounds = 4;
    if (rounds > 31) rounds = 31;

    auto bytes = random_bytes(16);
    std::string salt = "$2b$";
    if (rounds < 10) salt += "0";
    salt += std::to_string(rounds);
    salt += "$";
    bcrypt_b64_encode(bytes.data(), 16, salt);
    return salt;
}

std::string bcrypt_hashpw(const std::string& password, const std::string& salt) {
    if (salt.size() < 29) {
        throw std::invalid_argument("Invalid salt");
    }

    std::string scheme_prefix = salt.substr(0, 4);
    if (scheme_prefix != "$2b$" && scheme_prefix != "$2a$" && scheme_prefix != "$2y$") {
        throw std::invalid_argument("Invalid bcrypt prefix");
    }

    int log2rounds;
    try {
        log2rounds = std::stoi(salt.substr(4, 2));
    } catch (...) {
        throw std::invalid_argument("Invalid bcrypt salt format");
    }

    std::string salt_b64 = salt.substr(7, 22);
    uint8_t salt_bin[16] = {0};
    size_t si = 0, i = 0;
    // 4 chars → 3 bytes, repeat 5 times to decode 20 chars → 15 bytes
    for (int g = 0; g < 5 && i + 4 <= salt_b64.size(); ++g) {
        uint32_t val = 0;
        for (int j = 0; j < 4; ++j) {
            const char* p = strchr(bcrypt_b64, salt_b64[i++]);
            if (!p) throw std::invalid_argument("Invalid base64");
            val = (val << 6) | static_cast<uint32_t>(p - bcrypt_b64);
        }
        salt_bin[si++] = (val >> 16) & 0xFF;
        salt_bin[si++] = (val >> 8) & 0xFF;
        salt_bin[si++] = val & 0xFF;
    }
    // Last 2 chars → 1 byte (16th byte)
    if (i + 2 <= salt_b64.size()) {
        uint32_t val = 0;
        for (int j = 0; j < 2; ++j) {
            const char* p = strchr(bcrypt_b64, salt_b64[i++]);
            if (!p) throw std::invalid_argument("Invalid base64");
            val = (val << 6) | static_cast<uint32_t>(p - bcrypt_b64);
        }
        salt_bin[si++] = (val >> 4) & 0xFF;
    }

    auto key_bytes = reinterpret_cast<const uint8_t*>(password.data());
    size_t key_len = password.size();

    char hash_buf[BLOWFISH_BCRYPT_HASH_SIZE] = {0};
    int ret = blowfish_bcrypt_hash(
        reinterpret_cast<uint8_t*>(hash_buf),
        key_len, key_bytes,
        scheme_prefix.size(),
        reinterpret_cast<const uint8_t*>(scheme_prefix.data()),
        log2rounds, salt_bin);

    if (ret != 1 || hash_buf[0] == '\0') {
        throw std::runtime_error("bcrypt hashing failed");
    }

    return std::string(hash_buf);
}

bool bcrypt_checkpw(const std::string& password, const std::string& hash) {
    if (hash.size() < 60 ||
        (hash.substr(0, 4) != "$2b$" &&
         hash.substr(0, 4) != "$2a$" &&
         hash.substr(0, 4) != "$2y$")) {
        return false;
    }
    try {
        std::string salt = hash.substr(0, 29);
        std::string computed = bcrypt_hashpw(password, salt);
        return computed == hash;
    } catch (...) {
        return false;
    }
}
