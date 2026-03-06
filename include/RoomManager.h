#pragma once

#include "GameRoom.h"

#include <boost/asio.hpp>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

struct RoomInfo {
    std::string room_id;
    long long player1_id{0};
    long long player2_id{0};
};

class RoomManager {
public:
    explicit RoomManager(boost::asio::io_context& ioc);

    using SendToUserFn = GameRoom::SendToUserFn;
    void setSendCallback(SendToUserFn fn) { send_to_user_ = std::move(fn); }

    void createRoom(const std::string& roomId, long long p1, long long p2);
    bool getRoom(const std::string& roomId, RoomInfo& out) const;
    void onPlayerInput(const std::string& roomId, long long userId, const std::string& direction);

private:
    boost::asio::io_context& ioc_;
    SendToUserFn send_to_user_;
    mutable std::mutex mutex_;
    std::unordered_map<std::string, RoomInfo> rooms_;
    std::unordered_map<std::string, std::shared_ptr<GameRoom>> game_rooms_;
};
