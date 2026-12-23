#pragma once

#include "engine/ecs/registry.hpp"
#include "engine/physics/physics.hpp"
#include "engine/sprites/sprite.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace marblebound {

inline constexpr int kMapWidth = 24;
inline constexpr int kMapHeight = 14;
inline constexpr int kTilePixels = 16;
inline constexpr int kRealmCount = 7;
inline constexpr int kRelicCount = 8;

struct Position {
    int x = 0;
    int y = 0;
    friend bool operator==(const Position&, const Position&) = default;
};

struct Actor {
    int health = 1;
    int damage = 1;
    bool boss = false;
};

struct Relic {
    int id = -1;
    int x = 0;
    int y = 0;
};

struct Enemy {
    engine::ecs::Entity entity{};
    int x = 0;
    int y = 0;
    int health = 2;
    int damage = 1;
    bool boss = false;
};

class Game {
public:
    Game();

    [[nodiscard]] bool move(int dx, int dy);
    [[nodiscard]] bool attack();
    [[nodiscard]] bool interact();
    [[nodiscard]] bool save(const std::filesystem::path& path) const;
    [[nodiscard]] bool load(const std::filesystem::path& path);
    [[nodiscard]] bool render_ppm(const std::filesystem::path& path) const;
    void render(std::ostream& out) const;
    void help(std::ostream& out) const;

    [[nodiscard]] int realm() const noexcept { return realm_; }
    [[nodiscard]] int health() const noexcept { return health_; }
    [[nodiscard]] int collected_relics() const noexcept;
    [[nodiscard]] bool won() const noexcept { return won_; }
    [[nodiscard]] bool lost() const noexcept { return lost_; }
    [[nodiscard]] bool realm_completed(int index) const noexcept;
    [[nodiscard]] bool realm_unlocked(int index) const noexcept;
    [[nodiscard]] Position player_position() const noexcept { return player_; }
    [[nodiscard]] const std::vector<Enemy>& enemies() const noexcept { return enemies_; }
    [[nodiscard]] const std::array<bool, kRelicCount>& relics() const noexcept { return relics_; }
    [[nodiscard]] const std::string& message() const noexcept { return message_; }

private:
    struct RealmDefinition {
        const char* name;
        std::array<Position, 2> relic_positions;
        int relic_count;
        Position boss_position;
        std::array<Position, 3> enemy_positions;
        std::array<Position, 4> walls;
    };

    static const std::array<RealmDefinition, kRealmCount>& definitions() noexcept;
    void build_realm();
    [[nodiscard]] bool walkable(int x, int y) const noexcept;
    void collect_relic();
    void update_enemies();
    void sync_ecs();
    [[nodiscard]] bool validate_state(int realm, int health, std::uint8_t relic_mask,
                                      std::uint8_t unlocked_mask, std::uint8_t completed_mask,
                                      std::uint8_t defeated_mask, Position player, bool won, bool lost) const noexcept;

    engine::ecs::Registry registry_;
    engine::ecs::Entity player_entity_{};
    engine::physics::RigidBody player_body_{};
    engine::physics::SpatialIndex spatial_index_;
    std::vector<Enemy> enemies_;
    std::array<char, kMapWidth * kMapHeight> map_{};
    std::array<Relic, kRelicCount> relic_defs_{};
    std::array<bool, kRelicCount> relics_{};
    Position player_{2, 7};
    int realm_ = 0;
    int health_ = 5;
    std::uint8_t unlocked_mask_ = 1;
    std::uint8_t completed_mask_ = 0;
    std::uint8_t defeated_mask_ = 0;
    bool won_ = false;
    bool lost_ = false;
    std::string message_ = "Find the relics and defeat the guardian.";
};

} // namespace marblebound
