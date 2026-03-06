#include "Matchmaker.h"

#include <sstream>

MatchResult Matchmaker::enqueuePlayer(const PendingPlayer& player) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (queue_.empty()) {
        queue_.push(player);
        return {};
    }

    PendingPlayer first = queue_.front();
    queue_.pop();

    std::ostringstream oss;
    oss << "room_" << next_room_id_++;
    MatchResult r;
    r.matched = true;
    r.room_id = oss.str();
    r.player1_id = first.user_id;
    r.player2_id = player.user_id;
    return r;
}
