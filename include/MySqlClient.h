#pragma once

#include "ServerConfig.h"

#include <memory>
#include <string>

class MySqlClient {
public:
    explicit MySqlClient(const ServerConfig& cfg);

    bool isEnabled() const { return !url_.empty(); }

    bool userExists(const std::string& username);
    bool createUser(const std::string& username, const std::string& passwordHash, long long& outUserId);
    bool verifyUser(const std::string& username, const std::string& password, long long& outUserId, int& outElo);

private:
    std::string url_;
};
