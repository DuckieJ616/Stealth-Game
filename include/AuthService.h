#pragma once

#include "MySqlClient.h"
#include "RedisClient.h"

#include <string>

struct AuthResult {
    bool success{false};
    long long user_id{0};
    int elo{0};
    std::string token;
    std::string error;
};

class AuthService {
public:
    AuthService(MySqlClient& mysql, RedisClient& redis)
        : mysql_(mysql), redis_(redis) {}

    bool registerUser(const std::string& username, const std::string& password, AuthResult& out);
    bool loginUser(const std::string& username, const std::string& password, AuthResult& out);

private:
    std::string hashPassword(const std::string& password);

    MySqlClient& mysql_;
    RedisClient& redis_;
};
