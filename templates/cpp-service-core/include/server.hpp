/**
 * @file server.hpp
 * @brief HTTP server module interface.
 */

#ifndef SERVER_HPP
#define SERVER_HPP

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "config.hpp"

namespace server {

/**
 * @brief HTTP method enumeration.
 */
enum class HttpMethod {
    Get,
    Post,
    Put,
    Patch,
    Delete,
    Options,
    Head
};

/**
 * @brief HTTP request structure.
 */
struct Request {
    HttpMethod method;
    std::string path;
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers;
};

/**
 * @brief HTTP response structure.
 */
struct Response {
    int status_code;
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers;

    static Response ok(std::string body = {}) {
        return {200, std::move(body), {{"Content-Type", "application/json"}}};
    }

    static Response created(std::string body = {}) {
        return {201, std::move(body), {{"Content-Type", "application/json"}}};
    }

    static Response bad_request(std::string body = {}) {
        return {400, std::move(body), {{"Content-Type", "application/json"}}};
    }

    static Response not_found(std::string body = {}) {
        return {404, std::move(body), {{"Content-Type", "application/json"}}};
    }

    static Response internal_error(std::string body = {}) {
        return {500, std::move(body), {{"Content-Type", "application/json"}}};
    }
};

/**
 * @brief Request handler function type.
 */
using Handler = std::function<Response(const Request&)>;

/**
 * @brief Route registration.
 */
struct Route {
    HttpMethod method;
    std::string path;
    Handler handler;
};

/**
 * @brief HTTP server class.
 *
 * A simple embedded HTTP server using select-based multiplexing.
 * For production use, consider replacing with libhv, httplib, or similar.
 */
class Server {
public:
    /**
     * @brief Construct server with configuration.
     * @param config Server configuration.
     */
    explicit Server(const config::Config& config);

    // Non-copyable
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    // Movable
    Server(Server&&) = default;
    Server& operator=(Server&&) = default;

    ~Server() = default;

    /**
     * @brief Start the server.
     * @return true if server started successfully.
     */
    [[nodiscard]] bool start();

    /**
     * @brief Stop the server.
     */
    void stop();

    /**
     * @brief Register a route handler.
     * @param method HTTP method.
     * @param path URL path (supports glob patterns like /api/*).
     * @param handler Handler function.
     */
    void register_handler(HttpMethod method, std::string path, Handler handler);

    /**
     * @brief Check if server is running.
     */
    [[nodiscard]] bool is_running() const;

private:
    // Internal implementation
    class Impl;
    std::unique_ptr<Impl> impl_;

    config::Config config_;
    std::atomic<bool> running_;
    std::vector<Route> routes_;
    std::thread accept_thread_;
};

}  // namespace server

#endif  // SERVER_HPP