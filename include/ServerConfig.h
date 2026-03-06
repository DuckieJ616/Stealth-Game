#pragma once

#include <string>

struct ServerConfig {
    int http_port{8080};
    int ws_port{9000};

    std::string mysql_url;
    std::string redis_url;
    std::string token_secret;

    static ServerConfig fromEnv();
};
