#include "core/Rules.h"

#include <algorithm>

namespace xray::core {

namespace {

template <typename T>
T clampVal(T value, T low, T high) {
    return std::min(std::max(value, low), high);
}

} // namespace

NormalizedConfig normalize(RelocateConfig const& raw) {
    NormalizedConfig out;
    RelocateConfig&  c = out.config;

    c.enabled  = raw.enabled;
    c.fakeFill = raw.fakeFill;
    c.radius   = clampVal(raw.radius, 1, 8);
    c.maxShift = clampVal(raw.maxShift, 0, 8);

    if (c.radius != raw.radius) out.warnings.push_back("radius 超出 1..8，已钳制为 " + std::to_string(c.radius));
    if (c.maxShift != raw.maxShift) out.warnings.push_back("maxShift 超出 0..8，已钳制为 " + std::to_string(c.maxShift));

    c.watched.clear();
    for (auto const& item : raw.watched) {
        if (item.find(':') == std::string::npos) {
            out.warnings.push_back("矿石类型缺少命名空间，已忽略：" + item);
            continue;
        }
        if (std::find(c.watched.begin(), c.watched.end(), item) == c.watched.end()) c.watched.push_back(item);
    }
    if (c.watched.empty()) {
        c.watched = {
            "minecraft:diamond_ore",
            "minecraft:deepslate_diamond_ore",
            "minecraft:emerald_ore",
            "minecraft:deepslate_emerald_ore",
            "minecraft:gold_ore",
            "minecraft:deepslate_gold_ore",
            "minecraft:ancient_debris",
        };
        out.warnings.push_back("watched 为空，已回退内置矿石清单");
    }

    c.fillers.clear();
    for (auto const& item : raw.fillers) {
        if (item.find(':') == std::string::npos) {
            out.warnings.push_back("填充类型缺少命名空间，已忽略：" + item);
            continue;
        }
        if (std::find(c.fillers.begin(), c.fillers.end(), item) == c.fillers.end()) c.fillers.push_back(item);
    }
    if (c.fillers.empty()) {
        c.fillers = {"minecraft:stone", "minecraft:deepslate"};
        out.warnings.push_back("fillers 为空，已回退 stone / deepslate");
    }

    return out;
}

std::string posKey(int dimension, Pos const& p) {
    return std::to_string(dimension) + ":" + std::to_string(p.x) + ":" + std::to_string(p.y) + ":" +
           std::to_string(p.z);
}

bool isWatched(std::vector<std::string> const& watched, std::string const& type) {
    return std::find(watched.begin(), watched.end(), type) != watched.end();
}

bool isFiller(std::vector<std::string> const& fillers, std::string const& type) {
    return std::find(fillers.begin(), fillers.end(), type) != fillers.end();
}

std::vector<Pos> pickTargets(std::vector<Pos> const& stones, int n) {
    if (n <= 0) return {};
    std::size_t take = std::min(static_cast<std::size_t>(n), stones.size());
    return std::vector<Pos>(stones.begin(), stones.begin() + static_cast<std::ptrdiff_t>(take));
}

bool inCube(Pos const& center, Pos const& p, int radius) {
    if (p.x == center.x && p.y == center.y && p.z == center.z) return false;
    int dx = p.x - center.x;
    int dy = p.y - center.y;
    int dz = p.z - center.z;
    if (dx < -radius || dx > radius) return false;
    if (dy < -radius || dy > radius) return false;
    if (dz < -radius || dz > radius) return false;
    return true;
}

} // namespace xray::core
