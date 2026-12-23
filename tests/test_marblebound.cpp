#include "game.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    using marblebound::Game;
    const auto root = std::filesystem::temp_directory_path();
    const auto save_path = root / "marblebound-native-test.sav";
    const auto bad_path = root / "marblebound-native-corrupt.sav";
    const auto image_path = root / "marblebound-native-test.ppm";

    Game game;
    assert(game.realm() == 0);
    assert(game.health() == 5);
    assert(game.collected_relics() == 0);
    assert(game.realm_unlocked(0));
    assert(!game.realm_unlocked(1));
    const auto start = game.player_position();
    assert(game.move(-1, 0));
    assert(game.player_position().x == start.x - 1);
    assert(!game.move(-1, 0));
    assert(game.player_position().x == start.x - 1);
    assert(game.move(1, 0));
    assert(game.player_position() == start);

    assert(game.save(save_path));
    Game restored;
    assert(restored.load(save_path));
    assert(restored.realm() == game.realm());
    assert(restored.health() == game.health());
    assert(restored.player_position() == game.player_position());

    {
        std::ofstream corrupt(bad_path, std::ios::trunc);
        corrupt << "MBND3 99 5 0 1 0 0 2 7 0 0\n";
    }
    const auto restored_position = restored.player_position();
    assert(!restored.load(bad_path));
    assert(restored.player_position() == restored_position);

    assert(game.render_ppm(image_path));
    {
        std::ifstream image(image_path, std::ios::binary);
        std::string magic;
        std::getline(image, magic);
        assert(magic == "P6");
    }

    std::filesystem::remove(save_path);
    std::filesystem::remove(bad_path);
    std::filesystem::remove(image_path);
    std::cout << "MARBLEBOUND_NATIVE_TEST_PASS\n";
    return 0;
}
