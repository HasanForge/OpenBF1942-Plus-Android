// The scoreboard, and the spawn screen: the original's kit panel and buttons (menu/InGame) over the large map that hud.cpp draws, and what
// clicks on them choose (Game::spawn). No GL. Spec: docs/formats/hud.md (Spawn screen)
#pragma once
#include <map>
#include <string>
#include <vector>

#include "game.h"
#include "menu.h"

namespace obf {

class SpawnScreen {
public:
    // Without menu/InGame, or its panel, only the map answers.
    SpawnScreen(const Vfs& vfs, std::map<std::string, DifFont> fonts, const std::map<std::string, std::string>& words);
    // One frame while Game::spawn is open: the mouse in the 800 x 600 layout, `click` when its left button went down.
    // The panel's quads, to be drawn after the HUD's.
    std::vector<HudQuad> frame(Game& game, float x, float y, bool click, float now, int w, int h);

    // The scoreboard, over the HUD: the game's level, the server's name and address ("" without one).
    struct Place { std::string level, server, address; };
    std::vector<HudQuad> scores(const Game& game, const Place& at, float x, float y, bool click, float now, int w, int h);
    bool board = false;  // the spawn screen's button asked for it: it takes that screen's place until DONE

private:
    void set(const std::string& name, double v);
    void set(const std::string& name, const std::string& v);
    const Vfs& vfs_;
    Meme meme_;
    MemeObject *root_ = nullptr, *board_ = nullptr;
    MenuInput in_;
};

}  // namespace obf
