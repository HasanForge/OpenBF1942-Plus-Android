#include "spawnscreen.h"

#include <cstdio>
#include <set>

namespace obf {

SpawnScreen::SpawnScreen(const Vfs& vfs, std::map<std::string, DifFont> fonts, const std::map<std::string, std::string>& words)
    : vfs_(vfs), meme_([&vfs](const std::string& name) { return vfs.read("menu/" + name); }) {
    in_.fonts = std::move(fonts), in_.words = &words;
    try {
        // of the whole in-game HUD, the panel: the transform around what is shown while Kit/ShowKit (a side) is not 0
        std::vector<MemeObject*> todo = {meme_.file("InGame")};
        std::set<const MemeObject*> seen;
        const MemeObject* shown = meme_.named("Kit/ShowKit");
        while (!todo.empty() && !root_) {
            MemeObject* o = todo.back();
            todo.pop_back();
            if (!o || !seen.insert(o).second) continue;
            const MemeObject* in = o->cls == "TransformNode" ? o->obj("transformed_node") : nullptr;
            if (in && shown && in->cls == "CullNode" && in->obj("data") == shown) root_ = o;
            for (auto& [field, v] : o->fields) {
                todo.push_back(v.obj);
                todo.insert(todo.end(), v.list.begin(), v.list.end());
            }
        }
        if (root_) root_->fields["next_node"].obj = nullptr;  // the rest of the HUD
    } catch (const std::exception& e) {
        std::printf("spawn screen: %s\n", e.what());
    }
    set("ChangeTeam/ShowChangeTeam", 0);  // shortcut: nobody changes sides (Game::human_spawn)
}

void SpawnScreen::set(const std::string& name, double v) {
    if (MemeObject* o = meme_.named(name)) o->fields["value"].num = v;
}

void SpawnScreen::set(const std::string& name, const std::string& v) {
    if (MemeObject* o = meme_.named(name); o && !v.empty()) o->fields["value"].str = v;
}

std::vector<HudQuad> SpawnScreen::frame(Game& game, float x, float y, bool click, float now, int w, int h) {
    const HudInfo hud = game.hud_info();
    if (click)
        if (const HudInfo::SpawnMark* s = spawn_at(hud, x, y)) game.spawn.group = s->group, game.spawn.chosen = true, game.spawn.lost = false;
    if (!root_) return {};
    set("Kit/ShowKit", hud.team), set("Kit/IsAlive", !game.dead()), set("Kit/SelectedKit", game.spawn.kit);
    const auto counts = game.kit_counts();
    const char* const classes[5] = {"Scout", "Assault", "AT", "Medic", "Engineer"};
    for (int k = 0; k < 5; ++k) {
        const std::string n = std::to_string(k + 1);
        set("Kit/Icons/KitIcon" + n, game.kit_word(k, "setkiticon"));
        set("Kit/Strings/KitName" + n, game.kit_word(k, "setkitname"));
        set("Kit/Strings/ActiveKitName" + n, game.kit_word(k, "setkitactivename"));
        set(std::string("Kit/NrOf") + classes[k], counts[static_cast<size_t>(k)]);
    }
    for (int t = 0; t < 2; ++t)  // menu/texture/flag_us: its large picture is icon_flag_us, where there is one
        if (const std::string& flag = hud.flag_tex[t]; flag.rfind("menu/texture/", 0) == 0) {
            const std::string name = flag.substr(13), large = "icon_" + name;
            set(t ? "ChangeTeam/AlliedTeamFlag" : "ChangeTeam/AxisTeamFlag", (vfs_.has("menu/texture/" + large + ".dds") ? large : name) + ".tga");
        }
    in_.mouse_x = x, in_.mouse_y = y, in_.click = click, in_.now = now;
    MenuFrame f = menu_layout(root_, in_, w, h);
    for (const std::string& c : f.calls)
        if (c == "Kit/OnKitSelect") {
            const int kit = static_cast<int>(meme_.named("Kit/SelectedKit")->num("value"));
            if (kit >= 0 && kit < 5) game.spawn.kit = kit;
        } else if (c == "Kit/DoneSpawnInterface" || c == "Kit/CloseSpawnInterface") game.spawn.open = false;
        else if (c == "Suicide/Suicide") game.give_up();
    return std::move(f.quads);  // the scoreboard button does nothing: we have none
}

}  // namespace obf
