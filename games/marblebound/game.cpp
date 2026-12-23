#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>
#include <utility>

namespace marblebound {
namespace {
constexpr std::uint8_t bit(int index) noexcept {
    return static_cast<std::uint8_t>(1U << static_cast<unsigned>(index));
}
constexpr int kMaxHealth = 5;

bool adjacent(Position a, Position b) noexcept {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1;
}

std::uint8_t mask_for_realm(int realm) noexcept {
    if (realm == 0) return static_cast<std::uint8_t>(bit(0) | bit(1));
    return bit(realm + 1);
}

engine::sprites::Color realm_floor(int realm) noexcept {
    constexpr engine::sprites::Color colors[kRealmCount] = {
        {49, 73, 51, 255}, {88, 49, 39, 255}, {94, 129, 154, 255},
        {80, 86, 91, 255}, {126, 105, 151, 255}, {54, 91, 56, 255},
        {104, 69, 124, 255}
    };
    return colors[realm];
}
} // namespace

const std::array<Game::RealmDefinition, kRealmCount>& Game::definitions() noexcept {
    static const std::array<RealmDefinition, kRealmCount> data{{
        {"Mossbound Ruins", {{{7, 4}, {10, 10}}}, 2, {19, 7},
         {{{14, 3}, {15, 10}, {5, 11}}}, {{{6, 6}, {6, 7}, {12, 3}, {12, 4}}}},
        {"Emberstone Caverns", {{{8, 3}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {14, 10}, {5, 10}}}, {{{8, 6}, {9, 6}, {14, 4}, {14, 5}}}},
        {"Frostfall Expanse", {{{7, 10}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {15, 10}, {5, 4}}}, {{{5, 5}, {6, 5}, {13, 8}, {14, 8}}}},
        {"The Ironworks", {{{9, 3}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {15, 10}, {5, 10}}}, {{{7, 6}, {8, 6}, {14, 4}, {14, 5}}}},
        {"Ceramic Sanctuary", {{{7, 10}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {15, 10}, {5, 4}}}, {{{6, 4}, {7, 4}, {12, 9}, {13, 9}}}},
        {"Forgotten Forest", {{{9, 3}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {15, 10}, {5, 10}}}, {{{8, 6}, {9, 6}, {14, 8}, {15, 8}}}},
        {"World Heart", {{{10, 10}, {0, 0}}}, 1, {19, 7},
         {{{12, 3}, {15, 10}, {5, 4}}}, {{{6, 5}, {7, 5}, {13, 8}, {14, 8}}}}
    }};
    return data;
}

Game::Game() {
    relic_defs_ = {{
        {0, 7, 4}, {1, 10, 10}, {2, 8, 3}, {3, 7, 10},
        {4, 9, 3}, {5, 7, 10}, {6, 9, 3}, {7, 10, 10}
    }};
    player_entity_ = registry_.create();
    registry_.emplace<Position>(player_entity_, player_);
    registry_.emplace<Actor>(player_entity_, Actor{kMaxHealth, 1, false});
    build_realm();
}

void Game::build_realm() {
    map_.fill('.');
    for (int x = 0; x < kMapWidth; ++x) {
        map_[static_cast<std::size_t>(x)] = '#';
        map_[static_cast<std::size_t>((kMapHeight - 1) * kMapWidth + x)] = '#';
    }
    for (int y = 0; y < kMapHeight; ++y) {
        map_[static_cast<std::size_t>(y * kMapWidth)] = '#';
        map_[static_cast<std::size_t>(y * kMapWidth + kMapWidth - 1)] = '#';
    }
    const auto& def = definitions()[static_cast<std::size_t>(realm_)];
    for (const auto wall : def.walls) {
        map_[static_cast<std::size_t>(wall.y * kMapWidth + wall.x)] = '#';
    }
    map_[static_cast<std::size_t>(7 * kMapWidth + 22)] = '>';

    for (const auto& enemy : enemies_) {
        if (registry_.valid(enemy.entity)) registry_.destroy(enemy.entity);
    }
    enemies_.clear();

    const auto realm_relic_mask = mask_for_realm(realm_);
    for (int id = 0; id < kRelicCount; ++id) {
        if ((realm_relic_mask & bit(id)) == 0 || relics_[static_cast<std::size_t>(id)]) continue;
        const auto p = relic_defs_[static_cast<std::size_t>(id)];
        map_[static_cast<std::size_t>(p.y * kMapWidth + p.x)] = '*';
    }

    for (const auto p : def.enemy_positions) {
        Enemy enemy;
        enemy.x = p.x;
        enemy.y = p.y;
        enemy.health = 2;
        enemy.entity = registry_.create();
        registry_.emplace<Position>(enemy.entity, Position{p.x, p.y});
        registry_.emplace<Actor>(enemy.entity, Actor{enemy.health, enemy.damage, false});
        enemies_.push_back(enemy);
    }

    if ((defeated_mask_ & bit(realm_)) == 0) {
        Enemy boss;
        boss.x = def.boss_position.x;
        boss.y = def.boss_position.y;
        boss.health = 3;
        boss.damage = 2;
        boss.boss = true;
        boss.entity = registry_.create();
        registry_.emplace<Position>(boss.entity, Position{boss.x, boss.y});
        registry_.emplace<Actor>(boss.entity, Actor{boss.health, boss.damage, true});
        enemies_.push_back(boss);
    }
    sync_ecs();
}

void Game::sync_ecs() {
    if (registry_.valid(player_entity_) && registry_.has<Position>(player_entity_)) {
        registry_.get<Position>(player_entity_) = player_;
    }
    std::vector<engine::physics::SpatialItem> items;
    items.reserve(enemies_.size());
    for (const auto& enemy : enemies_) {
        items.push_back({enemy.entity.index(),
            {{static_cast<float>(enemy.x), 0.0F, static_cast<float>(enemy.y)},
             {static_cast<float>(enemy.x + 1), 1.0F, static_cast<float>(enemy.y + 1)}}});
    }
    spatial_index_.rebuild(items);
}

bool Game::walkable(int x, int y) const noexcept {
    if (x <= 0 || y <= 0 || x >= kMapWidth - 1 || y >= kMapHeight - 1) return false;
    return map_[static_cast<std::size_t>(y * kMapWidth + x)] != '#';
}

void Game::collect_relic() {
    for (int id = 0; id < kRelicCount; ++id) {
        const auto& relic = relic_defs_[static_cast<std::size_t>(id)];
        if ((mask_for_realm(realm_) & bit(id)) != 0 && !relics_[static_cast<std::size_t>(id)] &&
            player_.x == relic.x && player_.y == relic.y) {
            relics_[static_cast<std::size_t>(id)] = true;
            map_[static_cast<std::size_t>(relic.y * kMapWidth + relic.x)] = '.';
            message_ = "Relic recovered. The World Heart grows stronger.";
        }
    }
    const auto required = mask_for_realm(realm_);
    bool realm_relics_found = true;
    for (int id = 0; id < kRelicCount; ++id) {
        if ((required & bit(id)) != 0 && !relics_[static_cast<std::size_t>(id)]) {
            realm_relics_found = false;
        }
    }
    const bool boss_defeated = (defeated_mask_ & bit(realm_)) != 0;
    if (realm_relics_found && boss_defeated) {
        completed_mask_ = static_cast<std::uint8_t>(completed_mask_ | bit(realm_));
        if (realm_ + 1 < kRealmCount) {
            unlocked_mask_ = static_cast<std::uint8_t>(unlocked_mask_ | bit(realm_ + 1));
            message_ = "Guardian defeated. The next realm is unlocked.";
        } else if (collected_relics() == kRelicCount) {
            won_ = true;
            message_ = "The World Heart is restored. MARBLEBOUND is complete!";
        }
    }
}

void Game::update_enemies() {
    for (auto& enemy : enemies_) {
        if (enemy.health <= 0) continue;
        const Position current{enemy.x, enemy.y};
        if (adjacent(current, player_)) {
            health_ = std::max(0, health_ - enemy.damage);
            if (health_ == 0) {
                lost_ = true;
                message_ = "You have fallen. Start a new journey to try again.";
            } else {
                message_ = enemy.boss ? "The guardian struck you!" : "An enemy struck you.";
            }
            continue;
        }
        if (enemy.boss) continue;
        const int dx = player_.x == enemy.x ? 0 : (player_.x > enemy.x ? 1 : -1);
        const int dy = player_.y == enemy.y ? 0 : (player_.y > enemy.y ? 1 : -1);
        Position candidate{enemy.x + dx, enemy.y};
        if (!walkable(candidate.x, candidate.y) || candidate == player_) {
            candidate = {enemy.x, enemy.y + dy};
        }
        const bool occupied = std::any_of(enemies_.begin(), enemies_.end(),
            [&](const Enemy& other) {
                return other.entity != enemy.entity && other.health > 0 &&
                       other.x == candidate.x && other.y == candidate.y;
            });
        if (walkable(candidate.x, candidate.y) && !(candidate == player_) && !occupied) {
            enemy.x = candidate.x;
            enemy.y = candidate.y;
            if (registry_.valid(enemy.entity)) {
                registry_.get<Position>(enemy.entity) = candidate;
            }
        }
    }
    sync_ecs();
}

bool Game::move(int dx, int dy) {
    if (won_ || lost_ || (std::abs(dx) + std::abs(dy) != 1)) return false;
    const Position target{player_.x + dx, player_.y + dy};
    if (!walkable(target.x, target.y)) {
        message_ = "Stone blocks the way.";
        return false;
    }
    const auto occupied = std::find_if(enemies_.begin(), enemies_.end(),
        [&](const Enemy& enemy) { return enemy.x == target.x && enemy.y == target.y; });
    if (occupied != enemies_.end()) {
        message_ = "An enemy blocks the path. Press J to attack.";
        return false;
    }
    player_body_.position = {static_cast<float>(player_.x), 0.0F, static_cast<float>(player_.y)};
    player_body_.velocity = {static_cast<float>(dx), 0.0F, static_cast<float>(dy)};
    player_body_.force = {};
    engine::physics::integrate(player_body_, 1.0F);
    player_ = {static_cast<int>(std::lround(player_body_.position.x)),
               static_cast<int>(std::lround(player_body_.position.z))};
    collect_relic();
    update_enemies();
    sync_ecs();
    return true;
}

bool Game::attack() {
    if (won_ || lost_) return false;
    auto target = std::find_if(enemies_.begin(), enemies_.end(),
        [&](const Enemy& enemy) { return enemy.health > 0 && adjacent(player_, {enemy.x, enemy.y}); });
    if (target == enemies_.end()) {
        message_ = "Your strike found only air.";
        update_enemies();
        return false;
    }
    target->health -= 1;
    if (registry_.valid(target->entity)) {
        registry_.get<Actor>(target->entity).health = target->health;
    }
    if (target->health <= 0) {
        const bool boss = target->boss;
        if (boss) defeated_mask_ = static_cast<std::uint8_t>(defeated_mask_ | bit(realm_));
        if (registry_.valid(target->entity)) registry_.destroy(target->entity);
        enemies_.erase(target);
        message_ = boss ? "The realm guardian has fallen." : "Enemy defeated.";
        collect_relic();
    } else {
        message_ = target->boss ? "The guardian staggers. Keep fighting!" : "Enemy wounded.";
    }
    update_enemies();
    return true;
}

bool Game::interact() {
    if (won_ || lost_) return false;
    if (player_.x != 22 || player_.y != 7) {
        message_ = "The realm gate is east. Find the relics and defeat the guardian.";
        return false;
    }
    if ((completed_mask_ & bit(realm_)) == 0) {
        message_ = "The gate is sealed. Recover the realm relics and defeat its guardian.";
        return false;
    }
    if (realm_ + 1 == kRealmCount) {
        won_ = collected_relics() == kRelicCount;
        message_ = won_ ? "The World Heart is restored. Victory!" :
                          "The World Heart still needs every relic.";
        return won_;
    }
    ++realm_;
    player_ = {2, 7};
    build_realm();
    message_ = std::string("Entered ") + definitions()[static_cast<std::size_t>(realm_)].name + ".";
    return true;
}

int Game::collected_relics() const noexcept {
    return static_cast<int>(std::count(relics_.begin(), relics_.end(), true));
}

bool Game::realm_completed(int index) const noexcept {
    return index >= 0 && index < kRealmCount && (completed_mask_ & bit(index)) != 0;
}

bool Game::realm_unlocked(int index) const noexcept {
    return index >= 0 && index < kRealmCount && (unlocked_mask_ & bit(index)) != 0;
}

bool Game::validate_state(int realm, int health, std::uint8_t relic_mask,
                          std::uint8_t unlocked_mask, std::uint8_t completed_mask,
                          std::uint8_t defeated_mask, Position player, bool won, bool lost) const noexcept {
    constexpr std::uint8_t all = 0xFFU;
    if (realm < 0 || realm >= kRealmCount || health < 0 || health > kMaxHealth) return false;
    if ((unlocked_mask & 1U) == 0 || (unlocked_mask & bit(realm)) == 0) return false;
    if ((completed_mask & static_cast<std::uint8_t>(~unlocked_mask)) != 0 ||
        (defeated_mask & static_cast<std::uint8_t>(~unlocked_mask)) != 0) return false;
    for (int i = 1; i < kRealmCount; ++i) {
        if ((unlocked_mask & bit(i)) != 0 && (completed_mask & bit(i - 1)) == 0) return false;
    }
    if ((completed_mask & static_cast<std::uint8_t>(~defeated_mask)) != 0) return false;
    for (int i = 0; i < kRealmCount; ++i) {
        if ((completed_mask & bit(i)) != 0) {
            const std::uint8_t required_relics = i == 0 ?
                static_cast<std::uint8_t>(bit(0) | bit(1)) : bit(i + 1);
            if ((relic_mask & required_relics) != required_relics) return false;
        }
    }
    for (int i = 0; i < realm; ++i) {
        if ((defeated_mask & bit(i)) != 0 && (completed_mask & bit(i)) == 0) return false;
    }
    if (player.x <= 0 || player.x >= kMapWidth - 1 ||
        player.y <= 0 || player.y >= kMapHeight - 1) return false;
    for (const auto wall : definitions()[static_cast<std::size_t>(realm)].walls) {
        if (player == wall) return false;
    }
    if (won && (realm != kRealmCount - 1 || relic_mask != all ||
                (completed_mask & bit(realm)) == 0 || lost)) return false;
    if (lost && health != 0) return false;
    if (!lost && health == 0) return false;
    for (int id = 0; id < kRelicCount; ++id) {
        if ((relic_mask & bit(id)) != 0) {
            const int relic_realm = id < 2 ? 0 : id - 1;
            if ((completed_mask & bit(relic_realm)) == 0 && relic_realm < realm) return false;
            if (relic_realm > realm) return false;
        }
    }
    return true;
}

bool Game::save(const std::filesystem::path& path) const {
    std::uint8_t relic_mask = 0;
    for (int i = 0; i < kRelicCount; ++i) {
        if (relics_[static_cast<std::size_t>(i)]) relic_mask = static_cast<std::uint8_t>(relic_mask | bit(i));
    }
    const auto temp = path.string() + ".tmp";
    {
        std::ofstream out(temp, std::ios::trunc);
        if (!out) return false;
        out << "MBND3 " << realm_ << ' ' << health_ << ' '
            << static_cast<unsigned>(relic_mask) << ' '
            << static_cast<unsigned>(unlocked_mask_) << ' '
            << static_cast<unsigned>(completed_mask_) << ' '
            << static_cast<unsigned>(defeated_mask_) << ' '
            << player_.x << ' ' << player_.y << ' ' << won_ << ' ' << lost_ << '\n';
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    if (ec) {
        std::filesystem::remove(path, ec);
        ec.clear();
        std::filesystem::rename(temp, path, ec);
    }
    return !ec;
}

bool Game::load(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string magic;
    int realm = 0, health = 0, relic = 0, unlocked = 0, completed = 0, defeated = 0;
    int x = 0, y = 0, won = 0, lost = 0;
    std::string extra;
    if (!(in >> magic >> realm >> health >> relic >> unlocked >> completed >> defeated >>
          x >> y >> won >> lost) || (in >> extra) || magic != "MBND3" ||
        relic < 0 || relic > 255 || unlocked < 0 || unlocked > 255 ||
        completed < 0 || completed > 255 || defeated < 0 || defeated > 255 ||
        (won != 0 && won != 1) ||
        (lost != 0 && lost != 1)) return false;
    const Position position{x, y};
    if (!validate_state(realm, health, static_cast<std::uint8_t>(relic),
                        static_cast<std::uint8_t>(unlocked),
                        static_cast<std::uint8_t>(completed), static_cast<std::uint8_t>(defeated), position,
                        won != 0, lost != 0)) return false;
    realm_ = realm;
    health_ = health;
    unlocked_mask_ = static_cast<std::uint8_t>(unlocked);
    completed_mask_ = static_cast<std::uint8_t>(completed);
    defeated_mask_ = static_cast<std::uint8_t>(defeated);
    player_ = position;
    won_ = won != 0;
    lost_ = lost != 0;
    for (int i = 0; i < kRelicCount; ++i) {
        relics_[static_cast<std::size_t>(i)] = (relic & bit(i)) != 0;
    }
    build_realm();
    message_ = "Campaign save loaded.";
    return true;
}

void Game::render(std::ostream& out) const {
    const auto& def = definitions()[static_cast<std::size_t>(realm_)];
    out << "\n=== MARBLEBOUND :: " << def.name << " ===\n";
    out << "Health " << health_ << '/' << kMaxHealth << " | Relics "
        << collected_relics() << '/' << kRelicCount << " | Realm "
        << (realm_ + 1) << '/' << kRealmCount << "\n";
    out << "Progress: ";
    for (int i = 0; i < kRealmCount; ++i) out << (realm_completed(i) ? "[x]" : (realm_unlocked(i) ? "[ ]" : "[-]"));
    out << "\n";
    for (int y = 0; y < kMapHeight; ++y) {
        for (int x = 0; x < kMapWidth; ++x) {
            char cell = map_[static_cast<std::size_t>(y * kMapWidth + x)];
            for (const auto& enemy : enemies_) {
                if (enemy.x == x && enemy.y == y) cell = enemy.boss ? 'B' : 'e';
            }
            if (player_.x == x && player_.y == y) cell = '@';
            out << cell;
        }
        out << '\n';
    }
    out << message_ << "\n";
}

void Game::help(std::ostream& out) const {
    out << "W/A/S/D move | J attack | E use realm gate | K save | L load | H help | Q quit\n"
           "Collect the glowing relics (*), defeat the guardian (B), then use the east gate (>).\n";
}

bool Game::render_ppm(const std::filesystem::path& path) const {
    using namespace engine::sprites;
    constexpr std::uint32_t width = kMapWidth * kTilePixels;
    constexpr std::uint32_t height = kMapHeight * kTilePixels;
    SpriteSurface surface(width, height);
    SpriteRenderer renderer(surface);
    const Color floor = realm_floor(realm_);
    const Color wall{28, 31, 37, 255};
    const Color relic{255, 211, 73, 255};
    const Color player{87, 220, 255, 255};
    const Color enemy{220, 76, 65, 255};
    const Color boss{183, 83, 230, 255};
    const Color gate{240, 240, 240, 255};
    const std::array<Color, 7> colors{{floor, wall, relic, player, enemy, boss, gate}};
    std::array<SpriteTexture, 7> textures;
    for (std::size_t i = 0; i < colors.size(); ++i) {
        const std::array<Color, 1> pixel{{colors[i]}};
        textures[i] = SpriteTexture::rgba(1, 1, pixel);
        if (!textures[i].valid()) return false;
    }
    renderer.begin_frame();
    const RectU source{0, 0, 1, 1};
    for (int y = 0; y < kMapHeight; ++y) {
        for (int x = 0; x < kMapWidth; ++x) {
            std::size_t index = 0;
            const char cell = map_[static_cast<std::size_t>(y * kMapWidth + x)];
            if (cell == '#') index = 1;
            else if (cell == '*') index = 2;
            else if (cell == '>') index = 6;
            Sprite tile;
            tile.texture = &textures[index];
            tile.source = source;
            tile.x = static_cast<float>(x * kTilePixels);
            tile.y = static_cast<float>(y * kTilePixels);
            tile.scale_x = static_cast<float>(kTilePixels);
            tile.scale_y = static_cast<float>(kTilePixels);
            tile.layer = 0;
            if (!renderer.submit(tile)) return false;
        }
    }
    for (const auto& actor : enemies_) {
        Sprite sprite;
        sprite.texture = &textures[actor.boss ? 5U : 4U];
        sprite.source = source;
        sprite.x = static_cast<float>(actor.x * kTilePixels);
        sprite.y = static_cast<float>(actor.y * kTilePixels);
        sprite.scale_x = static_cast<float>(kTilePixels);
        sprite.scale_y = static_cast<float>(kTilePixels);
        sprite.layer = 1;
        if (!renderer.submit(sprite)) return false;
    }
    Sprite hero;
    hero.texture = &textures[3];
    hero.source = source;
    hero.x = static_cast<float>(player_.x * kTilePixels);
    hero.y = static_cast<float>(player_.y * kTilePixels);
    hero.scale_x = static_cast<float>(kTilePixels);
    hero.scale_y = static_cast<float>(kTilePixels);
    hero.layer = 2;
    if (!renderer.submit(hero) || !renderer.flush()) return false;

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (const auto pixel : surface.pixels()) {
        const char rgb[3] = {static_cast<char>(pixel.r), static_cast<char>(pixel.g),
                             static_cast<char>(pixel.b)};
        out.write(rgb, 3);
    }
    return static_cast<bool>(out);
}

} // namespace marblebound
