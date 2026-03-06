#include "GameRoom.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>

namespace {

bool opposite(const std::string& a, const std::string& b) {
    if (a == "up" && b == "down") return true;
    if (a == "down" && b == "up") return true;
    if (a == "left" && b == "right") return true;
    if (a == "right" && b == "left") return true;
    return false;
}

std::pair<int, int> nextHead(const std::pair<int, int>& head, const std::string& dir) {
    int x = head.first, y = head.second;
    if (dir == "up") --y;
    else if (dir == "down") ++y;
    else if (dir == "left") --x;
    else if (dir == "right") ++x;
    return {x, y};
}

bool inBody(const std::pair<int, int>& p, const std::vector<std::pair<int, int>>& body) {
    return std::find(body.begin(), body.end(), p) != body.end();
}

} // namespace

GameRoom::GameRoom(boost::asio::io_context& ioc,
                   std::string room_id,
                   long long player1_id,
                   long long player2_id,
                   SendToUserFn send_to_user,
                   OnGameOverFn on_game_over)
    : ioc_(ioc)
    , timer_(ioc_)
    , room_id_(std::move(room_id))
    , player1_id_(player1_id)
    , player2_id_(player2_id)
    , send_to_user_(std::move(send_to_user))
    , on_game_over_(std::move(on_game_over)) {}

void GameRoom::start() {
    snake1_.body = {{2, MAP_HEIGHT / 2}, {1, MAP_HEIGHT / 2}, {0, MAP_HEIGHT / 2}};
    snake1_.direction = "right";
    snake1_.pending_direction = "right";
    snake1_.alive = true;

    snake2_.body = {{MAP_WIDTH - 3, MAP_HEIGHT / 2}, {MAP_WIDTH - 2, MAP_HEIGHT / 2}, {MAP_WIDTH - 1, MAP_HEIGHT / 2}};
    snake2_.direction = "left";
    snake2_.pending_direction = "left";
    snake2_.alive = true;

    food_.clear();
    tick_id_ = 0;

    static std::mt19937 rng(static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<int> dx(0, MAP_WIDTH - 1), dy(0, MAP_HEIGHT - 1);
    for (;;) {
        int fx = dx(rng), fy = dy(rng);
        if (!inBody({fx, fy}, snake1_.body) && !inBody({fx, fy}, snake2_.body)) {
            food_.push_back({fx, fy});
            break;
        }
    }

    nlohmann::json startPayload;
    startPayload["room_id"] = room_id_;
    startPayload["players"] = nlohmann::json::array({
        nlohmann::json{{"user_id", player1_id_}},
        nlohmann::json{{"user_id", player2_id_}}
    });
    startPayload["map_width"] = MAP_WIDTH;
    startPayload["map_height"] = MAP_HEIGHT;

    if (send_to_user_) {
        send_to_user_(player1_id_, nlohmann::json{{"type", "GameStart"}, {"payload", startPayload}});
        send_to_user_(player2_id_, nlohmann::json{{"type", "GameStart"}, {"payload", startPayload}});
    }

    scheduleTick();
}

void GameRoom::onPlayerInput(long long user_id, const std::string& direction) {
    if (direction != "up" && direction != "down" && direction != "left" && direction != "right")
        return;
    Snake* s = (user_id == player1_id_) ? &snake1_ : (user_id == player2_id_) ? &snake2_ : nullptr;
    if (!s || !s->alive) return;
    if (!opposite(s->direction, direction))
        s->pending_direction = direction;
}

void GameRoom::scheduleTick() {
    timer_.expires_after(std::chrono::milliseconds(TICK_MS));
    timer_.async_wait([this](boost::system::error_code ec) {
        if (ec) return;
        tick();
    });
}

void GameRoom::tick() {
    ++tick_id_;

    snake1_.direction = snake1_.pending_direction;
    snake2_.direction = snake2_.pending_direction;

    auto moveSnake = [this](Snake& s) {
        if (!s.alive) return;
        auto head = s.body.front();
        auto next = nextHead(head, s.direction);
        int nx = next.first, ny = next.second;

        if (nx < 0 || nx >= MAP_WIDTH || ny < 0 || ny >= MAP_HEIGHT) {
            s.alive = false;
            return;
        }
        if (inBody(next, s.body)) {
            s.alive = false;
            return;
        }
        Snake* other = (&s == &snake1_) ? &snake2_ : &snake1_;
        if (inBody(next, other->body)) {
            s.alive = false;
            return;
        }

        s.body.insert(s.body.begin(), next);
        auto itFood = std::find(food_.begin(), food_.end(), next);
        if (itFood != food_.end()) {
            food_.erase(itFood);
            static std::mt19937 rng(static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
            std::uniform_int_distribution<int> dx(0, MAP_WIDTH - 1), dy(0, MAP_HEIGHT - 1);
            for (int try_ = 0; try_ < 50; ++try_) {
                int fx = dx(rng), fy = dy(rng);
                if (!inBody({fx, fy}, snake1_.body) && !inBody({fx, fy}, snake2_.body)) {
                    food_.push_back({fx, fy});
                    break;
                }
            }
        } else {
            s.body.pop_back();
        }
    };

    moveSnake(snake1_);
    moveSnake(snake2_);

    nlohmann::json payload;
    payload["room_id"] = room_id_;
    payload["tick_id"] = tick_id_;
    nlohmann::json arr;
    for (const auto& p : snake1_.body) arr.push_back(nlohmann::json::array({p.first, p.second}));
    nlohmann::json arr2;
    for (const auto& p : snake2_.body) arr2.push_back(nlohmann::json::array({p.first, p.second}));
    payload["players"] = nlohmann::json::array({
        nlohmann::json{{"user_id", player1_id_}, {"snake", arr}, {"direction", snake1_.direction}, {"alive", snake1_.alive}},
        nlohmann::json{{"user_id", player2_id_}, {"snake", arr2}, {"direction", snake2_.direction}, {"alive", snake2_.alive}}
    });
    payload["food"] = nlohmann::json::array();
    for (const auto& f : food_)
        payload["food"].push_back(nlohmann::json::array({f.first, f.second}));

    if (send_to_user_) {
        send_to_user_(player1_id_, nlohmann::json{{"type", "GameStateUpdate"}, {"payload", payload}});
        send_to_user_(player2_id_, nlohmann::json{{"type", "GameStateUpdate"}, {"payload", payload}});
    }

    bool gameOver = !snake1_.alive || !snake2_.alive;
    if (gameOver) {
        long long winner = 0;
        if (snake1_.alive && !snake2_.alive) winner = player1_id_;
        else if (!snake1_.alive && snake2_.alive) winner = player2_id_;

        nlohmann::json goPayload;
        goPayload["room_id"] = room_id_;
        goPayload["winner_user_id"] = winner;
        goPayload["reason"] = "collision";

        if (send_to_user_) {
            send_to_user_(player1_id_, nlohmann::json{{"type", "GameOver"}, {"payload", goPayload}});
            send_to_user_(player2_id_, nlohmann::json{{"type", "GameOver"}, {"payload", goPayload}});
        }
        if (on_game_over_) on_game_over_(room_id_);
        return;
    }

    scheduleTick();
}
