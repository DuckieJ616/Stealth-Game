#include "RedisClient.h"

#include <chrono>
#include <functional>
#include <iostream>
#include <random>

namespace {

std::string randomToken() {
    static thread_local std::mt19937_64 rng{
        static_cast<unsigned long long>(std::chrono::high_resolution_clock::now().time_since_epoch().count())};
    static const char chars[] =
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    std::uniform_int_distribution<int> dist(0, static_cast<int>(sizeof(chars) - 2));

    std::string token;
    token.reserve(32);
    for (int i = 0; i < 32; ++i) {
        token.push_back(chars[dist(rng)]);
    }
    return token;
}

} // namespace

RedisClient::RedisClient(const ServerConfig& cfg)
    : url_(cfg.redis_url) {
    if (url_.empty()) {
        std::cerr << "[RedisClient] REDIS_URL is empty, Redis disabled for now.\n";
    }
}

std::string RedisClient::createSessionToken(long long userId, int ttlSeconds) {
    (void)ttlSeconds;
    std::string token = randomToken();
    std::cerr << "[RedisClient] createSessionToken for user " << userId << " -> " << token << "\n";
    return token;
}

bool RedisClient::getUserIdByToken(const std::string& token, long long& outUserId) {
    if (token.empty()) return false;
    outUserId = static_cast<long long>(std::hash<std::string>{}(token) % 1000000) + 1;
    return true;
}
