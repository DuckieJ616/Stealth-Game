#include <iostream>

#include <boost/asio.hpp>

#include "ServerConfig.h"
#include "MySqlClient.h"
#include "RedisClient.h"
#include "AuthService.h"
#include "HttpServer.h"
#include "WsServer.h"
#include "Matchmaker.h"
#include "RoomManager.h"
#include <nlohmann/json.hpp>

int main() {
    try {
        ServerConfig cfg = ServerConfig::fromEnv();

        std::cout << "SnakeArena server starting..." << std::endl;
        std::cout << "HTTP port: " << cfg.http_port << ", WS port: " << cfg.ws_port << std::endl;

        boost::asio::io_context ioc;

        MySqlClient mysql{cfg};
        RedisClient redis{cfg};
        AuthService auth{mysql, redis};
        Matchmaker matchmaker;
        RoomManager roomManager{ioc};

        HttpServer httpServer{ioc, cfg, auth};
        WsServer wsServer{ioc, cfg, redis, matchmaker, roomManager};
        roomManager.setSendCallback([&wsServer](long long uid, const nlohmann::json& j) {
            wsServer.sendToUser(uid, j);
        });

        httpServer.run();
        wsServer.run();

        ioc.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
