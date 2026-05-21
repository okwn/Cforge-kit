/**
 * @file test_mylib.cpp
 * @brief Tests for mylib public API
 */

#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_message.hpp>
#include <catch2/catch_approx.hpp>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "mylib/mylib.hpp"

TEST_CASE("process_string basic transformation", "[mylib][process]") {
    SECTION("lowercase to uppercase") {
        const auto result = mylib::process_string("hello world");
        CHECK(result == "HELLO WORLD");
    }

    SECTION("mixed case") {
        const auto result = mylib::process_string("HeLLo WoRLd");
        CHECK(result == "HELLO WORLD");
    }

    SECTION("empty string") {
        const auto result = mylib::process_string("");
        CHECK(result.empty());
    }

    SECTION("with numbers") {
        const auto result = mylib::process_string("test123");
        CHECK(result == "TEST123");
    }

    SECTION("with special characters") {
        const auto result = mylib::process_string("!@#$%^&*()");
        CHECK(result == "!@#$%^&*()");
    }
}

TEST_CASE("process_batch multiple strings", "[mylib][batch]") {
    SECTION("multiple inputs") {
        std::vector<std::string> inputs = {"hello", "world", "test"};
        const auto results = mylib::process_batch(inputs);

        REQUIRE(results.size() == 3);
        CHECK(results[0] == "HELLO");
        CHECK(results[1] == "WORLD");
        CHECK(results[2] == "TEST");
    }

    SECTION("empty input vector") {
        std::vector<std::string> inputs = {};
        const auto results = mylib::process_batch(inputs);

        CHECK(results.empty());
    }

    SECTION("single input") {
        std::vector<std::string> inputs = {"single"};
        const auto results = mylib::process_batch(inputs);

        REQUIRE(results.size() == 1);
        CHECK(results[0] == "SINGLE");
    }

    SECTION("preserves input order") {
        std::vector<std::string> inputs = {"a", "b", "c"};
        const auto results = mylib::process_batch(inputs);

        CHECK(results[0] == "A");
        CHECK(results[1] == "B");
        CHECK(results[2] == "C");
    }
}

TEST_CASE("process_with_result error handling", "[mylib][result]") {
    SECTION("successful processing") {
        const auto result = mylib::process_with_result("hello");

        CHECK(result.success == true);
        CHECK(result.error_message.empty());
        CHECK(result.value == "HELLO");
    }

    SECTION("empty input returns success with empty value") {
        const auto result = mylib::process_with_result("");

        CHECK(result.success == true);
        CHECK(result.value.empty());
    }

    SECTION("input within limits") {
        mylib::Config config;
        config.max_items = 100;
        const auto result = mylib::process_with_result("test", config);

        CHECK(result.success == true);
        CHECK(result.value == "TEST");
    }
}

TEST_CASE("version information", "[mylib][version]") {
    SECTION("version string format") {
        const auto version = mylib::version();
        CHECK(version == "1.0.0");
    }

    SECTION("major version") {
        CHECK(mylib::major_version() == 1);
    }

    SECTION("minor version") {
        CHECK(mylib::minor_version() == 0);
    }

    SECTION("patch version") {
        CHECK(mylib::patch_version() == 0);
    }
}

TEST_CASE("Context lifecycle", "[mylib][context]") {
    SECTION("create context") {
        auto ctx = mylib::create_context();
        REQUIRE(ctx != nullptr);
        CHECK(ctx->is_valid() == true);
    }

    SECTION("context has valid id") {
        auto ctx = mylib::create_context();
        REQUIRE(ctx != nullptr);
        CHECK(ctx->id() > 0);
    }

    SECTION("context initialize") {
        auto ctx = mylib::create_context();
        REQUIRE(ctx != nullptr);

        const auto result = ctx->initialize();
        CHECK(result == true);
        CHECK(ctx->is_valid() == true);
    }

    SECTION("multiple contexts have unique ids") {
        auto ctx1 = mylib::create_context();
        auto ctx2 = mylib::create_context();

        REQUIRE(ctx1 != nullptr);
        REQUIRE(ctx2 != nullptr);
        CHECK(ctx1->id() != ctx2->id());
    }
}

TEST_CASE("Config options", "[mylib][config]") {
    SECTION("default config values") {
        mylib::Config config;
        CHECK(config.max_items == 1000);
        CHECK(config.verbose == false);
        CHECK(config.name.empty());
    }

    SECTION("custom config values") {
        mylib::Config config;
        config.max_items = 500;
        config.verbose = true;
        config.name = "test_instance";

        CHECK(config.max_items == 500);
        CHECK(config.verbose == true);
        CHECK(config.name == "test_instance");
    }

    SECTION("config passed to process_string") {
        mylib::Config config;
        config.verbose = true;
        config.max_items = 10;

        const auto result = mylib::process_string("hello", config);
        CHECK(result == "HELLO");
    }
}

TEST_CASE("Configuration with max_items limit", "[mylib][config][limit]") {
    SECTION("input below limit succeeds") {
        mylib::Config config;
        config.max_items = 5;
        const auto result = mylib::process_with_result("abc", config);

        CHECK(result.success == true);
        CHECK(result.value == "ABC");
    }

    SECTION("zero max_items means no limit") {
        mylib::Config config;
        config.max_items = 0;
        const auto result = mylib::process_with_result("this is a longer string", config);

        CHECK(result.success == true);
    }
}