/**
 * @file handlers.hpp
 * @brief HTTP request handlers.
 */

#ifndef HANDLERS_HPP
#define HANDLERS_HPP

#include <string>
#include <string_view>

#include "server.hpp"

/**
 * @brief Register all HTTP handlers with the server.
 * @param srv Server instance to register handlers on.
 */
void register_handlers(server::Server& srv);

/**
 * @brief Handler namespace for individual endpoint handlers.
 */
namespace handlers {

/**
 * @brief GET /health - Health check endpoint.
 */
server::Response health_check(const server::Request& req);

/**
 * @brief GET /api/info - Service information endpoint.
 */
server::Response get_info(const server::Request& req);

/**
 * @brief POST /api/echo - Echo back the request body.
 */
server::Response echo(const server::Request& req);

}  // namespace handlers

#endif  // HANDLERS_HPP