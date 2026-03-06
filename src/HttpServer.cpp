#include "HttpServer.h"

#include <boost/beast/http.hpp>
#include <boost/beast/core.hpp>
#include <nlohmann/json.hpp>
#include <iostream>

using tcp = boost::asio::ip::tcp;
namespace http = boost::beast::http;
using json = nlohmann::json;

namespace {

class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    HttpSession(tcp::socket&& socket, AuthService& auth)
        : socket_(std::move(socket)), auth_(auth) {}

    void run() { doRead(); }

private:
    void doRead() {
        auto self = shared_from_this();
        http::async_read(socket_, buffer_, request_,
                         [self](boost::system::error_code ec, std::size_t) {
                             if (!ec) {
                                 self->handleRequest();
                             }
                         });
    }

    void sendJson(http::status status, const json& body) {
        auto res = std::make_shared<http::response<http::string_body>>(status, request_.version());
        res->set(http::field::server, "SnakeArena-HTTP");
        res->set(http::field::content_type, "application/json; charset=utf-8");
        res->keep_alive(false);
        res->body() = body.dump();
        res->prepare_payload();

        auto self = shared_from_this();
        http::async_write(socket_, *res,
                          [self, res](boost::system::error_code ec, std::size_t) {
                              boost::system::error_code ignored;
                              self->socket_.shutdown(tcp::socket::shutdown_send, ignored);
                              if (ec) {
                                  std::cerr << "HTTP write error: " << ec.message() << std::endl;
                              }
                          });
    }

    void handleRegister() {
        auto body = std::string(request_.body());
        json req = json::parse(body, nullptr, false);
        if (req.is_discarded()) {
            sendJson(http::status::bad_request, {{"success", false}, {"error", "invalid json"}});
            return;
        }

        std::string username = req.value("username", "");
        std::string password = req.value("password", "");

        AuthResult result;
        auth_.registerUser(username, password, result);

        json res{
            {"success", result.success},
            {"error", result.error},
        };
        if (result.success) {
            res["user_id"] = result.user_id;
            res["elo"] = result.elo;
            res["token"] = result.token;
        }
        sendJson(http::status::ok, res);
    }

    void handleLogin() {
        auto body = std::string(request_.body());
        json req = json::parse(body, nullptr, false);
        if (req.is_discarded()) {
            sendJson(http::status::bad_request, {{"success", false}, {"error", "invalid json"}});
            return;
        }

        std::string username = req.value("username", "");
        std::string password = req.value("password", "");

        AuthResult result;
        auth_.loginUser(username, password, result);

        json res{
            {"success", result.success},
            {"error", result.error},
        };
        if (result.success) {
            res["user_id"] = result.user_id;
            res["elo"] = result.elo;
            res["token"] = result.token;
        }
        sendJson(http::status::ok, res);
    }

    void handleRequest() {
        if (request_.method() == http::verb::post && request_.target() == "/api/register") {
            handleRegister();
            return;
        }
        if (request_.method() == http::verb::post && request_.target() == "/api/login") {
            handleLogin();
            return;
        }

        json res{
            {"status", "ok"},
            {"message", "SnakeArena HTTP server is running"},
        };
        sendJson(http::status::ok, res);
    }

    tcp::socket socket_;
    boost::beast::flat_buffer buffer_;
    http::request<http::string_body> request_;
    AuthService& auth_;
};

} // namespace

HttpServer::HttpServer(boost::asio::io_context& ioc, const ServerConfig& cfg, AuthService& auth)
    : acceptor_(ioc, tcp::endpoint{tcp::v4(), static_cast<unsigned short>(cfg.http_port)})
    , auth_(auth) {}

void HttpServer::run() {
    doAccept();
}

void HttpServer::doAccept() {
    acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket socket) {
        if (!ec) {
            std::make_shared<HttpSession>(std::move(socket), auth_)->run();
        }
        doAccept();
    });
}
