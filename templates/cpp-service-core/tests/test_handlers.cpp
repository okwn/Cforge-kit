/**
 * @file test_handlers.cpp
 * @brief Tests for HTTP handlers.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <handlers.hpp>

TEST_CASE("health_check returns healthy status") {
    server::Request req;
    auto resp = handlers::health_check(req);

    CHECK(resp.status_code == 200);
    CHECK(resp.body.find("healthy") != std::string::npos);
}

TEST_CASE("get_info returns service information") {
    server::Request req;
    auto resp = handlers::get_info(req);

    CHECK(resp.status_code == 200);
    CHECK(resp.body.find("myService") != std::string::npos);
    CHECK(resp.body.find("1.0.0") != std::string::npos);
}

TEST_CASE("echo returns body with 200") {
    server::Request req;
    req.body = R"({"test":"data"})";
    auto resp = handlers::echo(req);

    CHECK(resp.status_code == 200);
    CHECK(resp.body == R"({"test":"data"})");
}

TEST_CASE("echo returns bad request for empty body") {
    server::Request req;
    req.body = "";
    auto resp = handlers::echo(req);

    CHECK(resp.status_code == 400);
    CHECK(resp.body.find("error") != std::string::npos);
}

TEST_CASE("Response::ok creates correct response") {
    auto resp = server::Response::ok();

    CHECK(resp.status_code == 200);
    CHECK(resp.body.empty());
}

TEST_CASE("Response::created creates correct response") {
    auto resp = server::Response::created(R"({"id":1})");

    CHECK(resp.status_code == 201);
    CHECK(resp.body == R"({"id":1})");
}

TEST_CASE("Response::bad_request creates correct response") {
    auto resp = server::Response::bad_request(R"({"error":"bad"})");

    CHECK(resp.status_code == 400);
    CHECK(resp.body == R"({"error":"bad"})");
}

TEST_CASE("Response::not_found creates correct response") {
    auto resp = server::Response::not_found();

    CHECK(resp.status_code == 404);
}

TEST_CASE("Response::internal_error creates correct response") {
    auto resp = server::Response::internal_error();

    CHECK(resp.status_code == 500);
}