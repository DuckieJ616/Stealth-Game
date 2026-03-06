#include "MySqlClient.h"

#include <iostream>

MySqlClient::MySqlClient(const ServerConfig& cfg)
    : url_(cfg.mysql_url) {
    if (url_.empty()) {
        std::cerr << "[MySqlClient] MYSQL_URL is empty, MySQL disabled for now.\n";
    }
}

bool MySqlClient::userExists(const std::string& username) {
    (void)username;
    return false;
}

bool MySqlClient::createUser(const std::string& username, const std::string& passwordHash, long long& outUserId) {
    (void)username;
    (void)passwordHash;
    outUserId = 1;
    return true;
}

bool MySqlClient::verifyUser(const std::string& username, const std::string& password, long long& outUserId, int& outElo) {
    (void)username;
    (void)password;
    outUserId = 1;
    outElo = 1200;
    return true;
}
