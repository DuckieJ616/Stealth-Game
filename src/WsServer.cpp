#include "WsServer.h"

#include <boost/beast/websocket.hpp>
#include <boost/beast/core.hpp>
#include <nlohmann/json.hpp>
#include <iostream>

using tcp = boost::asio::ip::tcp;
namespace websocket = boost::beast::websocket;
using json = nlohmann::json;

namespace {

class WsSession : public std::enable_shared_from_this<WsSession> {
public:
    WsSession(tcp::socket&& socket,
              RedisClient& redis,
              Matchmaker& matchmaker,
              RoomManager& roomManager,
              WsServer* server)
        : ws_(std::move(socket))
        , redis_(redis)
        , matchmaker_(matchmaker)
        , roomManager_(roomManager)
        , server_(server) {}

    void run() {
        auto self = shared_from_this();
        ws_.async_accept([self](boost::system::error_code ec) {
            if (!ec) {
                self->onAccept();
            }
        });
    }

private:
    void onAccept() {
        doRead();
    }

    void doRead() {
        auto self = shared_from_this();
        ws_.async_read(buffer_, [self](boost::system::error_code ec, std::size_t) {
            if (ec) {
                if (ec != websocket::error::closed) {
                    std::cerr << "WebSocket read error: " << ec.message() << std::endl;
                }
                if (self->user_id_ != 0 && self->server_)
                    self->server_->unregisterUser(self->user_id_);
                return;
            }
            self->onMessage();
            self->buffer_.consume(self->buffer_.size());
            self->doRead();
        });
    }

    void send(const json& msg) {
        auto text = msg.dump();
        ws_.text(true);
        auto self = shared_from_this();
        ws_.async_write(boost::asio::buffer(text),
                        [self](boost::system::error_code ec, std::size_t) {
                            if (ec) {
                                std::cerr << "WebSocket write error: " << ec.message() << std::endl;
                            }
                        });
    }

    void onMessage() {
        auto text = boost::beast::buffers_to_string(buffer_.data());
        json msg = json::parse(text, nullptr, false);
        if (msg.is_discarded()) {
            send({{"type", "Error"}, {"payload", {{"message", "invalid json"}}}});
            return;
        }

        std::string type = msg.value("type", "");
        json payload = msg.value("payload", json::object());

        if (type == "AuthRequest") {
            handleAuth(payload);
        } else if (type == "Heartbeat") {
            send({{"type", "HeartbeatAck"}, {"payload", {}}});
        } else if (type == "MatchRequest") {
            handleMatchRequest(payload);
        } else if (type == "PlayerInput") {
            handlePlayerInput(payload);
        } else if (type == "LeaveRoomRequest") {
            send({{"type", "LeaveRoomAck"}, {"payload", {}}});
        } else {
            send({{"type", "Error"}, {"payload", {{"message", "unknown message type"}}}});
        }
    }

    void handleAuth(const json& payload) {
        std::string token = payload.value("token", "");
        if (token.empty()) {
            send({{"type", "AuthResult"}, {"payload", {{"success", false}, {"error", "token missing"}}}});
            return;
        }

        long long userId = 0;
        if (!redis_.getUserIdByToken(token, userId) || userId <= 0) {
            send({{"type", "AuthResult"}, {"payload", {{"success", false}, {"error", "invalid token"}}}});
            return;
        }

        user_id_ = userId;
        if (server_) {
            auto weak = std::weak_ptr<WsSession>(shared_from_this());
            server_->registerUser(user_id_, [weak](const json& j) {
                auto s = weak.lock();
                if (s) s->send(j);
            });
        }
        send({{"type", "AuthResult"}, {"payload", {{"success", true}, {"user_id", user_id_}}}});
    }

    void handleMatchRequest(const json& payload) {
        if (user_id_ <= 0) {
            send({{"type", "MatchError"}, {"payload", {{"error", "not authenticated"}}}});
            return;
        }

        std::string mode = payload.value("mode", "1v1");
        if (mode != "1v1") {
            send({{"type", "MatchError"}, {"payload", {{"error", "unsupported mode"}}}});
            return;
        }

        MatchResult result = matchmaker_.enqueuePlayer(PendingPlayer{user_id_});
        if (!result.matched) {
            send({{"type", "MatchQueued"}, {"payload", {{"mode", "1v1"}}}});
            return;
        }

        json payloadOut{
            {"room_id", result.room_id},
            {"players", json::array({
                           json{{"user_id", result.player1_id}},
                           json{{"user_id", result.player2_id}},
                       })},
            {"start_timestamp", 0},
            {"tick_rate", 20},
        };
        json msg = {{"type", "MatchFound"}, {"payload", payloadOut}};
        if (server_) {
            server_->sendToUser(result.player1_id, msg);
            server_->sendToUser(result.player2_id, msg);
        }

        roomManager_.createRoom(result.room_id, result.player1_id, result.player2_id);
    }

    void handlePlayerInput(const json& payload) {
        if (user_id_ <= 0) return;
        std::string room_id = payload.value("room_id", "");
        std::string direction = payload.value("direction", "");
        if (room_id.empty() || direction.empty()) return;
        roomManager_.onPlayerInput(room_id, user_id_, direction);
    }

    websocket::stream<tcp::socket> ws_;
    boost::beast::flat_buffer buffer_;
    RedisClient& redis_;
    Matchmaker& matchmaker_;
    RoomManager& roomManager_;
    WsServer* server_{nullptr};
    long long user_id_{0};
};

} // namespace

WsServer::WsServer(boost::asio::io_context& ioc,
                   const ServerConfig& cfg,
                   RedisClient& redis,
                   Matchmaker& matchmaker,
                   RoomManager& roomManager)
    : acceptor_(ioc, tcp::endpoint{tcp::v4(), static_cast<unsigned short>(cfg.ws_port)})
    , redis_(redis)
    , matchmaker_(matchmaker)
    , roomManager_(roomManager) {}

void WsServer::run() {
    doAccept();
}

void WsServer::doAccept() {
    acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket socket) {
        if (!ec) {
            std::make_shared<WsSession>(std::move(socket), redis_, matchmaker_, roomManager_, this)->run();
        }
        doAccept();
    });
}

void WsServer::registerUser(long long user_id, SendCallback cb) {
    user_senders_[user_id] = std::move(cb);
}

void WsServer::unregisterUser(long long user_id) {
    user_senders_.erase(user_id);
}

void WsServer::sendToUser(long long user_id, const json& msg) {
    auto it = user_senders_.find(user_id);
    if (it != user_senders_.end() && it->second)
        it->second(msg);
}
