#pragma once

#include "ServerConfig.h"
#include "RedisClient.h"
#include "Matchmaker.h"
#include "RoomManager.h"

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <functional>
#include <memory>
#include <nlohmann/json.hpp>
#include <unordered_map>

class WsServer {
public:
    WsServer(boost::asio::io_context& ioc,
             const ServerConfig& cfg,
             RedisClient& redis,
             Matchmaker& matchmaker,
             RoomManager& roomManager);

    void run();

    using SendCallback = std::function<void(const nlohmann::json&)>;
    void sendToUser(long long user_id, const nlohmann::json& msg);
    void registerUser(long long user_id, SendCallback cb);
    void unregisterUser(long long user_id);

private:
    void doAccept();

    boost::asio::ip::tcp::acceptor acceptor_;
    RedisClient& redis_;
    Matchmaker& matchmaker_;
    RoomManager& roomManager_;
    std::unordered_map<long long, SendCallback> user_senders_;
};
