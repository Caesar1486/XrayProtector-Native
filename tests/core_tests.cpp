#include "core/Rules.h"

#include <cstdio>

namespace {
int failed = 0;
void check(bool ok, const char* name) {
    std::printf("%s %s\n", ok ? "[ok]  " : "[fail]", name);
    if (!ok) ++failed;
}
} // namespace

int main() {
    using namespace xray::core;

    RelocateConfig raw;
    raw.radius   = 99;
    raw.maxShift = -3;
    raw.watched  = {"minecraft:diamond_ore", "diamond_ore", "minecraft:diamond_ore"};
    raw.fillers  = {"minecraft:stone", "stone"};
    auto cfg     = normalize(raw);
    check(cfg.config.radius == 8, "radius clamp high");
    check(cfg.config.maxShift == 0, "maxShift clamp low");
    check(cfg.config.watched.size() == 1, "watched dedup + namespace filter");
    check(cfg.config.fillers.size() == 1, "fillers dedup");

    RelocateConfig emptyWatch;
    emptyWatch.watched.clear();
    auto fallback = normalize(emptyWatch);
    check(!fallback.config.watched.empty(), "empty watched falls back");

    check(posKey(0, {1, 2, 3}) == "0:1:2:3", "posKey format");
    check(isWatched({"minecraft:gold_ore"}, "minecraft:gold_ore"), "isWatched hit");
    check(!isWatched({"minecraft:gold_ore"}, "minecraft:iron_ore"), "isWatched miss");

    std::vector<Pos> stones{{0, 0, 0}, {1, 1, 1}, {2, 2, 2}};
    check(pickTargets(stones, 2).size() == 2, "pickTargets n=2");
    check(pickTargets(stones, 9).size() == 3, "pickTargets overflow returns all");
    check(pickTargets(stones, 0).empty(), "pickTargets n=0");

    check(inCube({0, 0, 0}, {3, 0, 0}, 3), "inCube edge");
    check(!inCube({0, 0, 0}, {4, 0, 0}, 3), "inCube outside");
    check(!inCube({0, 0, 0}, {0, 0, 0}, 3), "inCube center excluded");

    std::printf("%d failure(s)\n", failed);
    return failed == 0 ? 0 : 1;
}
