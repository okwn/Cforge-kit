/**
 * @file server.cpp
 * @brief HTTP server implementation.
 */

#include "server.hpp"

#include <arpa/inet.h>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "logger.hpp"

namespace server {

namespace {

// Timeout for select() in seconds
constexpr int SELECT_TIMEOUT_SEC = 1;

// Maximum concurrent connections
constexpr int MAX_CONNECTIONS = 256;

// Buffer size for reading requests
constexpr std::size_t BUFFER_SIZE = 8192;

// Error response body
const std::string ERR_RESPONSE = R"({"error":"internal server error"})";
const std::string NOT_FOUND_RESPONSE = R"({"error":"not found"})";

// Convert string to HttpMethod
HttpMethod parse_method(const std::string& method) {
    if (method == "GET") return HttpMethod::Get;
    if (method == "POST") return HttpMethod::Post;
    if (method == "PUT") return HttpMethod::Put;
    if (method == "PATCH") return HttpMethod::Patch;
    if (method == "DELETE") return HttpMethod::Delete;
    if (method == "OPTIONS") return HttpMethod::Options;
    if (method == "HEAD") return HttpMethod::Head;
    return HttpMethod::Get;
}

// Set socket to non-blocking mode
int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

// Match path against pattern (supports * wildcard)
bool match_path(const std::string& path, const std::string& pattern) {
    if (pattern == "*") return true;
    if (pattern == path) return true;

    // Simple glob matching
    std::size_t star_pos = pattern.find('*');
    if (star_pos != std::string::npos) {
        std::string prefix = pattern.substr(0, star_pos);
        std::string suffix = pattern.substr(star_pos + 1);
        return path.compare(0, prefix.size(), prefix) == 0 &&
               (suffix.empty() || path.size() >= suffix.size() &&
                path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0);
    }
    return false;
}

// Send response to client
void send_response(int client_fd, const Response& resp) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << resp.status_code << " ";
    switch (resp.status_code) {
        case 200: oss << "OK"; break;
        case 201: oss << "Created"; break;
        case 400: oss << "Bad Request"; break;
        case 404: oss << "Not Found"; break;
        case 500: oss << "Internal Server Error"; break;
        default: oss << "Unknown"; break;
    }
    oss << "\r\n";

    for (const auto& header : resp.headers) {
        oss << header.first << ": " << header.second << "\r\n";
    }
    oss << "Content-Length: " << resp.body.size() << "\r\n";
    oss << "Connection: close\r\n";
    oss << "\r\n";
    oss << resp.body;

    std::string response_str = oss.str();
    send(client_fd, response_str.c_str(), response_str.size(), 0);
}

}  // namespace

class Server::Impl {
public:
    Impl(uint16_t port) : port_(port), server_fd_(-1) {}

    ~Impl() {
        stop_listening();
    }

    bool start_listening() {
        // Create socket
        server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd_ == -1) {
            logger::error("Failed to create socket: {}", strerror(errno));
            return false;
        }

        // Set SO_REUSEADDR
        int opt = 1;
        setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        // Bind to address
        struct sockaddr_in addr;
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port_);
        addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(server_fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {
            logger::error("Failed to bind to port {}: {}", port_, strerror(errno));
            close(server_fd_);
            server_fd_ = -1;
            return false;
        }

        // Listen
        if (listen(server_fd_, MAX_CONNECTIONS) == -1) {
            logger::error("Failed to listen on socket: {}", strerror(errno));
            close(server_fd_);
            server_fd_ = -1;
            return false;
        }

        // Set non-blocking
        if (set_nonblocking(server_fd_) == -1) {
            logger::warn("Failed to set non-blocking mode");
        }

        logger::info("Server listening on port {}", port_);
        return true;
    }

    void stop_listening() {
        if (server_fd_ != -1) {
            close(server_fd_);
            server_fd_ = -1;
        }
    }

    int accept_client() {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd_, reinterpret_cast<struct sockaddr*>(&client_addr), &client_len);
        return client_fd;
    }

    void handle_client(int client_fd, const std::vector<Route>& routes) {
        char buffer[BUFFER_SIZE];
        std::memset(buffer, 0, BUFFER_SIZE);

        ssize_t bytes_read = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_read <= 0) {
            if (bytes_read < 0) {
                logger::warn("Error reading from client: {}", strerror(errno));
            }
            close(client_fd);
            return;
        }

        // Parse request line
        std::string request(buffer, bytes_read);
        std::istringstream iss(request);
        std::string method_str, path, http_ver;
        if (!(iss >> method_str >> path >> http_ver)) {
            send_response(client_fd, Response::bad_request());
            close(client_fd);
            return;
        }

        HttpMethod method = parse_method(method_str);
        logger::debug("{} {} {}", method_str, path, http_ver);

        // Find matching route
        Handler handler;
        for (const auto& route : routes) {
            if (route.method == method && match_path(path, route.path)) {
                handler = route.handler;
                break;
            }
        }

        Response resp;
        if (handler) {
            try {
                Request req;
                req.method = method;
                req.path = path;
                // Extract body (everything after the double CRLF)
                std::size_t body_start = request.find("\r\n\r\n");
                if (body_start != std::string::npos) {
                    req.body = request.substr(body_start + 4);
                }
                resp = handler(req);
            } catch (const std::exception& e) {
                logger::error("Handler exception: {}", e.what());
                resp = Response::internal_error(ERR_RESPONSE);
            }
        } else {
            resp = Response::not_found(NOT_FOUND_RESPONSE);
        }

        send_response(client_fd, resp);
        close(client_fd);
    }

    int server_fd_;
    uint16_t port_;
    bool running_;
};

Server::Server(const config::Config& config)
    : impl_(std::make_unique<Impl>(config.port))
    , config_(config)
    , running_(false) {
}

bool Server::start() {
    if (!impl_->start_listening()) {
        return false;
    }

    running_ = true;
    return true;
}

void Server::stop() {
    running_ = false;
    impl_->stop_listening();
}

void Server::register_handler(HttpMethod method, std::string path, Handler handler) {
    routes_.push_back({method, std::move(path), std::move(handler)});
}

bool Server::is_running() const {
    return running_.load();
}

}  // namespace server