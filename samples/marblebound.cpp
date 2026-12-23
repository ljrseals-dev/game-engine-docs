#include "game.hpp"

#include <cctype>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    marblebound::Game game;
    if (argc == 3 && std::string(argv[1]) == "--render") {
        if (!game.render_ppm(argv[2])) {
            std::cerr << "Could not write the CPU-rendered PPM frame.\n";
            return 2;
        }
        std::cout << "Wrote " << argv[2] << " using engine-sprites CPU compositing.\n";
        return 0;
    }

    constexpr const char* save_path = "marblebound.sav";
    std::cout << "MARBLEBOUND — native C++ campaign for Engine Workspace\n";
    game.help(std::cout);
    game.render(std::cout);

    std::string line;
    while (!game.won() && !game.lost() && std::cout << "> " && std::getline(std::cin, line)) {
        for (const char raw : line) {
            const char command = static_cast<char>(std::tolower(static_cast<unsigned char>(raw)));
            if (command == 'q') return 0;
            if (command == 'h') game.help(std::cout);
            else if (command == 'w') static_cast<void>(game.move(0, -1));
            else if (command == 's') static_cast<void>(game.move(0, 1));
            else if (command == 'a') static_cast<void>(game.move(-1, 0));
            else if (command == 'd') static_cast<void>(game.move(1, 0));
            else if (command == 'j') static_cast<void>(game.attack());
            else if (command == 'e') static_cast<void>(game.interact());
            else if (command == 'k') {
                std::cout << (game.save(save_path) ? "Campaign saved.\n" : "Save failed.\n");
            } else if (command == 'l') {
                std::cout << (game.load(save_path) ? "Campaign loaded.\n" : "No valid campaign save.\n");
            }
            if (game.won() || game.lost()) break;
        }
        game.render(std::cout);
    }
    if (game.won()) {
        std::cout << "\n*** THE WORLD HEART IS RESTORED — YOU WIN! ***\n";
        return 0;
    }
    if (game.lost()) {
        std::cout << "\nCampaign ended. Run again to start a new journey.\n";
        return 1;
    }
    return 0;
}
