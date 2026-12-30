// Damage table from MaterialManager commands (bf1942/game/materialmanagerdefine.con, materialmanagersettings.con and the
// damage_system/ files it runs). Spec: docs/formats/weapons.md
#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace obf {

struct Material {
    int att = 0, def = 0;  // materialAttGroup / materialDefGroup
    float damage = 0;      // materialDamage
};

struct DamageTable {
    std::map<int, Material> materials;
    std::map<std::pair<int, int>, float> mods;  // (attGroup, defGroup) -> damageMod
    std::map<std::pair<int, int>, std::string> effects;  // (attGroup, defGroup) -> setEffectTemplate, lower case
    // materialDamage(attacker) x damageMod(attacker's attGroup, target's defGroup); 0 if either is unknown.
    float damage(int attacker, int target) const;
    // The effect (an EffectBundle template) of attacker hitting target; "" if none.
    std::string effect(int attacker, int target) const;
};

// What a vehicle loses by itself, a second at a time (the original's Armor::update); defaults: the Armor constructor's.
struct ArmorLoss {
    float critical = 0, burning = 1;  // criticalDamage: at or under it hpLostWhileCriticalDamage a second
    float upside_down = 1;            // hpLostWhileUpSideDown
    bool from_water = false;          // damageFromWater
    float water = 1;                  // hpLostWhileDamageFromWater
    // up: height of its up axis (1 upright); down: it touches something near the ground; wet: its origin is under water
    float second(float hp, float up, bool down, bool wet) const {
        return (hp <= critical ? burning : 0) + (down && up < 0.3f ? upside_down : 0) + (from_water && wet ? water : 0);
    }
};

// commands: (method, args) in order, as Con::settings["materialmanager"].
DamageTable damage_table(const std::vector<std::pair<std::string, std::vector<std::string>>>& commands);

}  // namespace obf
