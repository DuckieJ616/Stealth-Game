#include "AuthService.h"

#include <iostream>

std::string AuthService::hashPassword(const std::string& password) {
    return "hash_" + password;
}

bool AuthService::registerUser(const std::string& username, const std::string& password, AuthResult& out) {
    if (username.empty() || password.empty()) {
        out.success = false;
        out.error = "username or password empty";
        return false;
    }

    if (mysql_.userExists(username)) {
        out.success = false;
        out.error = "user already exists";
        return true;
    }

    long long userId = 0;
    if (!mysql_.createUser(username, hashPassword(password), userId)) {
        out.success = false;
        out.error = "failed to create user";
        return false;
    }

    out.user_id = userId;
    out.elo = 1200;
    out.token = redis_.createSessionToken(userId, 24 * 3600);
    out.success = true;
    return true;
}

bool AuthService::loginUser(const std::string& username, const std::string& password, AuthResult& out) {
    if (username.empty() || password.empty()) {
        out.success = false;
        out.error = "username or password empty";
        return false;
    }

    long long userId = 0;
    int elo = 0;
    if (!mysql_.verifyUser(username, password, userId, elo)) {
        out.success = false;
        out.error = "invalid credentials";
        return true;
    }

    out.user_id = userId;
    out.elo = elo;
    out.token = redis_.createSessionToken(userId, 24 * 3600);
    out.success = true;
    return true;
}
