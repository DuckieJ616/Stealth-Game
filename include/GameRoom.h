#pragma once

#include <boost/asio.hpp>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>

class GameRoom {
public:
    using SendToUserFn = std::function<void(long long user_id, const nlohmann::json&)>;
    using OnGameOverFn = std::function<void(const std::string& room_id)>;

    GameRoom(boost::asio::io_context& ioc,
             std::string room_id,
             long long player1_id,
             long long player2_id,
             SendToUserFn send_to_user,
             OnGameOverFn on_game_over);

    void start();
    void onPlayerInput(long long user_id, const std::string& direction);

private:
    void scheduleTick();
    void tick();

    boost::asio::io_context& ioc_;
    boost::asio::steady_timer timer_;
    std::string room_id_;
    long long player1_id_;
    long long player2_id_;
    SendToUserFn send_to_user_;
    OnGameOverFn on_game_over_;

    enum { MAP_WIDTH = 30, MAP_HEIGHT = 20, TICK_MS = 50 };

    struct Snake {
        std::vector<std::pair<int, int>> body;
        std::string direction;
        std::string pending_direction;
        bool alive{true};
    };
    Snake snake1_;
    Snake snake2_;
    std::vector<std::pair<int, int>> food_;
    int tick_id_{0};
};
