#pragma once

#include "ServerConfig.h"

#include <string>

class RedisClient {
public:
    explicit RedisClient(const ServerConfig& cfg);

    bool isEnabled() const { return !url_.empty(); }

    std::string createSessionToken(long long userId, int ttlSeconds);
    bool getUserIdByToken(const std::string& token, long long& outUserId);

private:
    std::string url_;
};
