#pragma once

#include <string>
#include <vector>

namespace xray::core {

// 一个方块坐标。domain 层用 BlockPos 换算过来，core 层不认识 MC 类型。
struct Pos {
    int x{0};
    int y{0};
    int z{0};
};

struct RelocateConfig {
    bool               enabled{true};
    int                radius{4};      // 扫描半径（钳制 1..8）
    int                maxShift{2};    // 单次最多挪几块（钳制 0..8）
    bool               fakeFill{false}; // 挪走矿石后，是否用落点同款填充物回填原格子（关掉会留一个洞）
    std::vector<std::string> watched;   // 需要保护的矿石类型
    std::vector<std::string> fillers;   // 允许落点的承载方块类型
};

struct NormalizedConfig {
    RelocateConfig           config;
    std::vector<std::string> warnings;
};

// 钳制越界值，剔除非法条目，把警告用可读中文攒起来。
[[nodiscard]] NormalizedConfig normalize(RelocateConfig const& raw);

// 坐标 → 台账键，格式 "dim:x:y:z"。
[[nodiscard]] std::string posKey(int dimension, Pos const& p);

[[nodiscard]] bool isWatched(std::vector<std::string> const& watched, std::string const& type);

[[nodiscard]] bool isFiller(std::vector<std::string> const& fillers, std::string const& type);

// 从候选落点里挑前 n 个（保持稳定顺序，便于单测）。候选不足时返回全部。
[[nodiscard]] std::vector<Pos> pickTargets(std::vector<Pos> const& stones, int n);

// 方形半径内的坐标是否在范围内（含边界，不含中心点）。
[[nodiscard]] bool inCube(Pos const& center, Pos const& p, int radius);

} // namespace xray::core
