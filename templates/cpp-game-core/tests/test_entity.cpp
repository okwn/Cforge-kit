/**
 * @file test_entity.cpp
 * @brief Tests for entity system.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <entity.hpp>

using namespace game;

TEST_CASE("Vec2 operations") {
    SUBCASE("constructor") {
        Vec2 v;
        CHECK(v.x == 0.0f);
        CHECK(v.y == 0.0f);
    }

    SUBCASE("constructor with values") {
        Vec2 v(3.0f, 4.0f);
        CHECK(v.x == 3.0f);
        CHECK(v.y == 4.0f);
    }

    SUBCASE("addition") {
        Vec2 a(1.0f, 2.0f);
        Vec2 b(3.0f, 4.0f);
        Vec2 c = a + b;
        CHECK(c.x == 4.0f);
        CHECK(c.y == 6.0f);
    }

    SUBCASE("subtraction") {
        Vec2 a(5.0f, 7.0f);
        Vec2 b(2.0f, 3.0f);
        Vec2 c = a - b;
        CHECK(c.x == 3.0f);
        CHECK(c.y == 4.0f);
    }

    SUBCASE("scalar multiplication") {
        Vec2 v(2.0f, 3.0f);
        Vec2 c = v * 2.0f;
        CHECK(c.x == 4.0f);
        CHECK(c.y == 6.0f);
    }

    SUBCASE("compound assignment") {
        Vec2 v(1.0f, 2.0f);
        v += Vec2(3.0f, 4.0f);
        CHECK(v.x == 4.0f);
        CHECK(v.y == 6.0f);
    }

    SUBCASE("length") {
        Vec2 v(3.0f, 4.0f);
        CHECK(v.length() == 5.0f);
    }

    SUBCASE("normalized") {
        Vec2 v(3.0f, 4.0f);
        Vec2 n = v.normalized();
        CHECK(n.length() == doctest::Approx(1.0f));
    }
}

TEST_CASE("Entity construction") {
    Entity e;
    CHECK(e.id == 0);
    CHECK(e.type == EntityType::Other);
    CHECK(e.health == 100);
    CHECK(e.max_health == 100);
    CHECK(e.alive == true);
    CHECK(e.visible == true);
    CHECK(e.collidable == true);
}

TEST_CASE("Entity is_alive") {
    Entity e;
    CHECK(e.is_alive() == true);

    e.alive = false;
    CHECK(e.is_alive() == false);

    e.alive = true;
    e.health = 0;
    CHECK(e.is_alive() == false);
}

TEST_CASE("Entity apply_damage") {
    Entity e;
    CHECK(e.health == 100);
    CHECK(e.alive == true);

    SUBCASE("damage without killing") {
        bool died = e.apply_damage(50);
        CHECK(died == false);
        CHECK(e.health == 50);
        CHECK(e.alive == true);
    }

    SUBCASE("damage that kills") {
        bool died = e.apply_damage(100);
        CHECK(died == true);
        CHECK(e.health == 0);
        CHECK(e.alive == false);
    }

    SUBCASE("overkill damage") {
        e.apply_damage(200);
        CHECK(e.health == 0);
        CHECK(e.alive == false);
    }
}

TEST_CASE("Entity heal") {
    Entity e;
    e.health = 50;

    e.heal(30);
    CHECK(e.health == 80);

    e.heal(50);
    CHECK(e.health == 100);  // capped at max_health

    e.max_health = 200;
    e.health = 150;
    e.heal(100);
    CHECK(e.health == 200);  // capped at new max_health
}

TEST_CASE("Entity bounding box") {
    Entity e;
    e.position = {100.0f, 100.0f};
    e.size = {32.0f, 32.0f};

    auto min = e.get_min();
    auto max = e.get_max();

    CHECK(min.x == 84.0f);   // 100 - 16
    CHECK(min.y == 84.0f);
    CHECK(max.x == 116.0f);  // 100 + 16
    CHECK(max.y == 116.0f);
}

TEST_CASE("Entity overlaps (AABB collision)") {
    Entity a;
    a.position = {100.0f, 100.0f};
    a.size = {32.0f, 32.0f};

    SUBCASE("no collision") {
        Entity b;
        b.position = {200.0f, 200.0f};
        b.size = {32.0f, 32.0f};
        CHECK(a.overlaps(b) == false);
    }

    SUBCASE("overlapping") {
        Entity b;
        b.position = {110.0f, 110.0f};
        b.size = {32.0f, 32.0f};
        CHECK(a.overlaps(b) == true);
    }

    SUBCASE("edge touching") {
        Entity b;
        b.position = {132.0f, 100.0f};  // Edge of a's right side
        b.size = {32.0f, 32.0f};
        CHECK(a.overlaps(b) == false);  // Just touching, not overlapping
    }
}

TEST_CASE("Entity distance and direction") {
    Entity a;
    a.position = {0.0f, 0.0f};

    Entity b;
    b.position = {3.0f, 4.0f};

    CHECK(a.distance_to(b) == 5.0f);

    Vec2 dir = a.direction_to(b);
    CHECK(dir.length() == doctest::Approx(1.0f));
}

TEST_CASE("Entity type assignment") {
    Entity player;
    player.type = EntityType::Player;
    CHECK(player.type == EntityType::Player);

    Entity enemy;
    enemy.type = EntityType::Enemy;
    CHECK(enemy.type == EntityType::Enemy);
}

TEST_CASE("Entity velocity") {
    Entity e;
    e.velocity = {10.0f, 20.0f};
    e.position = {0.0f, 0.0f};

    // Simulate 1 second of movement
    e.position += e.velocity * 1.0f;
    CHECK(e.position.x == 10.0f);
    CHECK(e.position.y == 20.0f);
}

TEST_CASE("Entity mass") {
    Entity e;
    CHECK(e.mass == 1.0f);

    e.mass = 5.0f;
    CHECK(e.mass == 5.0f);
}