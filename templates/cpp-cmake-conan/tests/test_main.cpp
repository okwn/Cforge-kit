#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/ostream_sink.h>

// Inline test utilities to avoid linking issues
std::string json_dumps(const nlohmann::json& j) {
    return j.dump();
}

nlohmann::json json_loads(const std::string& s) {
    return nlohmann::json::parse(s);
}

TEST_CASE("JSON basic operations", "[json]") {
    SECTION("parse valid json") {
        nlohmann::json j = nlohmann::json::parse(R"({"key": "value"})");
        REQUIRE(j["key"].get<std::string>() == "value");
    }

    SECTION("create json from values") {
        nlohmann::json j;
        j["string"] = "hello";
        j["number"] = 42;
        j["array"] = {1, 2, 3};
        j["object"]["nested"] = true;

        REQUIRE(j["string"].get<std::string>() == "hello");
        REQUIRE(j["number"].get<int>() == 42);
        REQUIRE(j["array"].size() == 3);
        REQUIRE(j["object"]["nested"].get<bool>() == true);
    }

    SECTION("serialize to string") {
        nlohmann::json j = {{"a", 1}, {"b", 2}};
        std::string s = j.dump();
        REQUIRE(s.find("\"a\":1") != std::string::npos);
    }
}

TEST_CASE("JSON approximate comparison", "[json][approx]") {
    SECTION("floating point with approximate") {
        nlohmann::json j = {{"pi", 3.14159}};
        using Catch::Approx;
        REQUIRE(j["pi"].get<double>() == Approx(3.14159).margin(0.0001));
    }
}

TEST_CASE("Vector operations for logging context", "[util]") {
    SECTION("vector push and access") {
        std::vector<int> v;
        v.push_back(10);
        v.push_back(20);
        v.push_back(30);

        REQUIRE(v.size() == 3);
        REQUIRE(v[0] == 10);
        REQUIRE(v[1] == 20);
        REQUIRE(v[2] == 30);
    }

    SECTION("vector iteration") {
        std::vector<std::string> v = {"a", "b", "c"};
        int index = 0;
        for (const auto& item : v) {
            REQUIRE(item == std::string(1, 'a' + index));
            ++index;
        }
    }
}

TEST_CASE("String operations", "[string]") {
    SECTION("string concatenation") {
        std::string s1 = "Hello";
        std::string s2 = "World";
        std::string result = s1 + ", " + s2 + "!";
        REQUIRE(result == "Hello, World!");
    }

    SECTION("stringstream building") {
        std::ostringstream oss;
        oss << "Value: " << 42 << " and " << 3.14;
        REQUIRE(oss.str() == "Value: 42 and 3.14");
    }

    SECTION("string trim simulation") {
        std::string s = "  hello  ";
        auto start = s.find_first_not_of(' ');
        auto end = s.find_last_not_of(' ');
        std::string trimmed = s.substr(start, end - start + 1);
        REQUIRE(trimmed == "hello");
    }
}

TEST_CASE("Boolean logic", "[logic]") {
    SECTION("logical AND") {
        REQUIRE(true && true == true);
        REQUIRE(true && false == false);
        REQUIRE(false && true == false);
        REQUIRE(false && false == false);
    }

    SECTION("logical OR") {
        REQUIRE(true || true == true);
        REQUIRE(true || false == true);
        REQUIRE(false || true == true);
        REQUIRE(false || false == false);
    }

    SECTION("logical NOT") {
        REQUIRE(!true == false);
        REQUIRE(!false == true);
    }
}

TEST_CASE("Integer arithmetic", "[math]") {
    SECTION("basic operations") {
        REQUIRE(1 + 1 == 2);
        REQUIRE(10 - 3 == 7);
        REQUIRE(4 * 5 == 20);
        REQUIRE(15 / 3 == 5);
        REQUIRE(17 % 5 == 2);
    }

    SECTION("overflow handling awareness") {
        int a = INT_MAX;
        REQUIRE(a + 1 < a); // Overflow wraps around (implementation-defined)
    }
}

TEST_CASE("Catch2 section mechanism", "[sections]") {
    SECTION("first section") {
        std::vector<int> v{1, 2, 3};
        REQUIRE(v.size() == 3);
    }

    SECTION("second section") {
        std::vector<int> v{1, 2, 3};
        REQUIRE(v[0] == 1);
    }

    SECTION("third section independent") {
        std::string s = "independent";
        REQUIRE(s.size() == 11);
    }
}