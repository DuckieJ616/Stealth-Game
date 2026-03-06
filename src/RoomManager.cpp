#include "RoomManager.h"

RoomManager::RoomManager(boost::asio::io_context& ioc) : ioc_(ioc) {}

void RoomManager::createRoom(const std::string& roomId, long long p1, long long p2) {
    std::lock_guard<std::mutex> lock(mutex_);
    rooms_[roomId] = RoomInfo{roomId, p1, p2};
    if (!send_to_user_) return;
    auto onGameOver = [this](const std::string& rid) {
        std::lock_guard<std::mutex> lk(mutex_);
        game_rooms_.erase(rid);
        rooms_.erase(rid);
    };
    auto room = std::make_shared<GameRoom>(ioc_, roomId, p1, p2, send_to_user_, std::move(onGameOver));
    game_rooms_[roomId] = room;
    room->start();
}

bool RoomManager::getRoom(const std::string& roomId, RoomInfo& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = rooms_.find(roomId);
    if (it == rooms_.end()) return false;
    out = it->second;
    return true;
}

void RoomManager::onPlayerInput(const std::string& roomId, long long userId, const std::string& direction) {
    std::shared_ptr<GameRoom> room;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = game_rooms_.find(roomId);
        if (it == game_rooms_.end()) return;
        room = it->second;
    }
    if (room) room->onPlayerInput(userId, direction);
}
