#include "domain/XrayService.h"

#include "mc/deps/core/string/HashedString.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/level/block/Block.h"

#include <algorithm>

namespace xray::domain {

namespace {

constexpr std::size_t kMaxSelfPlaced = 8192;

::BlockPos toBlockPos(core::Pos const& p) { return ::BlockPos{p.x, p.y, p.z}; }

core::Pos toCorePos(::BlockPos const& p) { return core::Pos{p.x, p.y, p.z}; }

} // namespace

XrayService::XrayService(std::filesystem::path root, infra::Log* log)
: mRoot(std::move(root)),
  mLog(log),
  mConfigFile(mRoot / "config.json", log) {}

bool XrayService::matches(std::vector<CachedBlock> const& cache, std::string const& name, ::Block const& block) const {
    for (auto const& entry : cache) {
        if (entry.block != nullptr) {
            if (&block == entry.block) return true; // 注册表单例：同种方块必是同一个对象
        } else if (entry.name == name) {
            return true;
        }
    }
    return false;
}

void XrayService::load() {
    auto normalized = mConfigFile.load();
    mConfig        = normalized.config;

    mWatchedBlocks.clear();
    for (auto const& name : mConfig.watched) {
        auto block = ::Block::tryGetFromRegistry(::HashedString(name));
        mWatchedBlocks.push_back({name, block.has_value() ? &*block : nullptr});
    }
    mFillerBlocks.clear();
    for (auto const& name : mConfig.fillers) {
        auto block = ::Block::tryGetFromRegistry(::HashedString(name));
        mFillerBlocks.push_back({name, block.has_value() ? &*block : nullptr});
    }

    if (mLog) {
        mLog->info("矿透保护配置：开关 " + std::string(mConfig.enabled ? "开" : "关") + "，半径 " +
                   std::to_string(mConfig.radius) + "，单次最多挪 " + std::to_string(mConfig.maxShift) +
                   " 块，保护 " + std::to_string(mConfig.watched.size()) + " 种矿石");
    }
}

void XrayService::rememberPlacement(int dimension, core::Pos const& p) {
    if (mSelfPlaced.size() >= kMaxSelfPlaced) mSelfPlaced.clear();
    mSelfPlaced.insert(core::posKey(dimension, p));
}

bool XrayService::wasSelfPlaced(int dimension, core::Pos const& p) {
    return mSelfPlaced.find(core::posKey(dimension, p)) != mSelfPlaced.end();
}

void XrayService::onPlace(::Player& player, ::BlockPos const& pos) {
    if (!mConfig.enabled) return;
    rememberPlacement(static_cast<int>(player.getDimensionId()), toCorePos(pos));
}

void XrayService::onDestroy(::Player& player, ::BlockPos const& pos) {
    if (!mConfig.enabled || mConfig.maxShift <= 0) return;

    int const dimension = static_cast<int>(player.getDimensionId());
    auto      here      = toCorePos(pos);

    if (wasSelfPlaced(dimension, here)) {
        mSelfPlaced.erase(core::posKey(dimension, here));
        return;
    }

    auto const& blockSource = player.getDimensionBlockSource();
    auto const& broken      = blockSource.getBlock(pos);
    std::string oreType     = broken.getTypeName();
    if (!matches(mWatchedBlocks, oreType, broken)) return;

    relocate(player, pos, oreType);
}

void XrayService::relocate(::Player& player, ::BlockPos const& origin, std::string const& oreType) {
    int const dimension = static_cast<int>(player.getDimensionId());
    auto      center    = toCorePos(origin);
    auto&     blockSource = player.getDimensionBlockSource();

    std::vector<core::Pos> stones;
    std::vector<std::pair<core::Pos, std::string>> ores;

    // 半径 4 → 728 格，逐格一次 getBlock + 一次类型名取值；方块类型用指针比较，不再做字符串查找。
    int const side = mConfig.radius * 2 + 1;
    stones.reserve(static_cast<std::size_t>(side * side));
    ores.reserve(8);

    for (int dx = -mConfig.radius; dx <= mConfig.radius; ++dx) {
        for (int dy = -mConfig.radius; dy <= mConfig.radius; ++dy) {
            for (int dz = -mConfig.radius; dz <= mConfig.radius; ++dz) {
                if (dx == 0 && dy == 0 && dz == 0) continue;
                core::Pos probe{center.x + dx, center.y + dy, center.z + dz};
                if (wasSelfPlaced(dimension, probe)) continue;

                auto const& block = blockSource.getBlock(toBlockPos(probe));
                std::string type  = block.getTypeName();
                if (matches(mFillerBlocks, type, block)) {
                    stones.push_back(probe);
                } else if (type == oreType && matches(mWatchedBlocks, type, block)) {
                    ores.emplace_back(probe, type);
                }
            }
        }
    }

    // 落点只要“埋在实心层里的”石头：六面中至少五面是实心，挪过去才不会在洞口一眼看见。
    std::vector<core::Pos> hidden;
    hidden.reserve(stones.size());
    for (auto const& stone : stones) {
        int solid = 0;
        for (int face = 0; face < 6; ++face) {
            core::Pos n = stone;
            if (face == 0) ++n.x;
            else if (face == 1) --n.x;
            else if (face == 2) ++n.y;
            else if (face == 3) --n.y;
            else if (face == 4) ++n.z;
            else --n.z;
            if (blockSource.getBlock(toBlockPos(n)).getTypeName() != "minecraft:air") ++solid;
        }
        if (solid >= 5) hidden.push_back(stone);
    }
    if (hidden.empty()) hidden = stones;

    auto targets = core::pickTargets(hidden, std::min<int>(mConfig.maxShift, static_cast<int>(ores.size())));
    if (targets.empty()) return;

    auto oreBlock = ::Block::tryGetFromRegistry(::HashedString(oreType));
    if (!oreBlock.has_value()) return;

    std::size_t moved = 0;
    for (auto const& ore : ores) {
        if (moved >= targets.size()) break;
        auto const target = targets[moved];

        // 用落点原本的方块回填矿石原来的格子：深板岩层不会突然出现一块石头，痕迹更少。
        std::string const fillType = blockSource.getBlock(toBlockPos(target)).getTypeName();
        if (!core::isFiller(mConfig.fillers, fillType)) continue;

        blockSource.setBlockAndRetainCompatibleBlockActor(toBlockPos(target), *oreBlock, 1);
        if (mConfig.fakeFill) {
            // 原格子用落点同款填充物回填：玩家只看到“矿石没了”，不是多了一个洞。
            if (auto fillBlock = ::Block::tryGetFromRegistry(::HashedString(fillType)); fillBlock.has_value()) {
                blockSource.setBlockAndRetainCompatibleBlockActor(toBlockPos(ore.first), *fillBlock, 1);
            }
        }
        ++moved;
    }

    mRelocated += static_cast<long long>(moved);
    if (mLog && moved > 0) {
        mLog->debug("挪走 " + std::to_string(moved) + " 块 " + oreType + "，累计 " + std::to_string(mRelocated));
    }
}

} // namespace xray::domain
