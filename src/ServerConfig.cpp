#include "ServerConfig.h"

#include <cstdlib>

namespace {

int readIntEnv(const char* name, int defaultValue) {
    if (const char* v = std::getenv(name)) {
        try {
            return std::stoi(v);
        } catch (...) {}
    }
    return defaultValue;
}

std::string readStrEnv(const char* name, const std::string& defaultValue = {}) {
    if (const char* v = std::getenv(name)) {
        return std::string(v);
    }
    return defaultValue;
}

} // namespace

ServerConfig ServerConfig::fromEnv() {
    ServerConfig cfg;
    cfg.http_port = readIntEnv("HTTP_PORT", 8080);
    cfg.ws_port = readIntEnv("WS_PORT", 9000);
    cfg.mysql_url = readStrEnv("MYSQL_URL");
    cfg.redis_url = readStrEnv("REDIS_URL");
    cfg.token_secret = readStrEnv("TOKEN_SECRET", "snakearena-dev-secret");
    return cfg;
}
