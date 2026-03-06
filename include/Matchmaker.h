#pragma once

#include <memory>
#include <mutex>
#include <queue>
#include <string>

struct PendingPlayer {
    long long user_id;
};

struct MatchResult {
    bool matched{false};
    std::string room_id;
    long long player1_id{0};
    long long player2_id{0};
};

class Matchmaker {
public:
    Matchmaker() = default;

    MatchResult enqueuePlayer(const PendingPlayer& player);

private:
    std::mutex mutex_;
    std::queue<PendingPlayer> queue_;
    long long next_room_id_{1};
};
