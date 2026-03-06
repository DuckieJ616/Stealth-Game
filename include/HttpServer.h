#pragma once

#include "ServerConfig.h"
#include "AuthService.h"

#include <boost/asio.hpp>
#include <boost/beast/http.hpp>
#include <memory>

class HttpServer {
public:
    HttpServer(boost::asio::io_context& ioc, const ServerConfig& cfg, AuthService& auth);

    void run();

private:
    void doAccept();

    boost::asio::ip::tcp::acceptor acceptor_;
    AuthService& auth_;
};
