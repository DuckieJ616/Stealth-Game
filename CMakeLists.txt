cmake_minimum_required(VERSION 3.14)
project(SnakeArenaServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(BUILD_TESTS "Build tests" OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

# Linux (Docker/CI): use find_package; macOS (Homebrew): optional fallback
if(UNIX AND NOT APPLE)
  find_package(Boost REQUIRED COMPONENTS system thread)
  find_package(nlohmann_json 3.2 REQUIRED)
endif()

add_executable(snake_arena
  src/main.cpp
  src/ServerConfig.cpp
  src/HttpServer.cpp
  src/WsServer.cpp
  src/MySqlClient.cpp
  src/RedisClient.cpp
  src/AuthService.cpp
  src/Matchmaker.cpp
  src/RoomManager.cpp
  src/GameRoom.cpp
)

target_include_directories(snake_arena PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(UNIX AND NOT APPLE)
  target_link_libraries(snake_arena PRIVATE Boost::system Boost::thread nlohmann_json::nlohmann_json)
else()
  # macOS: header-only Boost + Homebrew include
  target_include_directories(snake_arena PRIVATE /opt/homebrew/include)
endif()
