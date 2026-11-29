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

void XrayService::load() {
    auto normalized = mConfigFile.load();
    mConfig        = normalized.config;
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
    if (!core::isWatched(mConfig.watched, oreType)) return;

    relocate(player, pos, oreType);
}

void XrayService::relocate(::Player& player, ::BlockPos const& origin, std::string const& oreType) {
    int const dimension = static_cast<int>(player.getDimensionId());
    auto      center    = toCorePos(origin);
    auto&     blockSource = player.getDimensionBlockSource();

    std::vector<core::Pos> stones;
    std::vector<std::pair<core::Pos, std::string>> ores;

    for (int dx = -mConfig.radius; dx <= mConfig.radius; ++dx) {
        for (int dy = -mConfig.radius; dy <= mConfig.radius; ++dy) {
            for (int dz = -mConfig.radius; dz <= mConfig.radius; ++dz) {
                core::Pos probe{center.x + dx, center.y + dy, center.z + dz};
                if (!core::inCube(center, probe, mConfig.radius)) continue;
                if (wasSelfPlaced(dimension, probe)) continue;

                auto const& block = blockSource.getBlock(toBlockPos(probe));
                std::string type  = block.getTypeName();
                if (core::isFiller(mConfig.fillers, type)) {
                    stones.push_back(probe);
                } else if (core::isWatched(mConfig.watched, type) && type == oreType) {
                    ores.emplace_back(probe, type);
                }
            }
        }
    }

    auto targets = core::pickTargets(stones, std::min<int>(mConfig.maxShift, static_cast<int>(ores.size())));
    if (targets.empty()) return;

    auto fillerBlock = ::Block::tryGetFromRegistry(::HashedString("minecraft:stone"));
    auto oreBlock    = ::Block::tryGetFromRegistry(::HashedString(oreType));

    std::size_t moved = 0;
    for (auto const& ore : ores) {
        if (moved >= targets.size()) break;
        auto target = targets[moved];
        if (!fillerBlock.has_value() || !oreBlock.has_value()) break;
        blockSource.setBlockAndRetainCompatibleBlockActor(toBlockPos(ore.first), *fillerBlock, 1);
        blockSource.setBlockAndRetainCompatibleBlockActor(toBlockPos(target), *oreBlock, 1);
        ++moved;
    }

    mRelocated += static_cast<long long>(moved);
    if (mLog && moved > 0) {
        mLog->debug("挪走 " + std::to_string(moved) + " 块 " + oreType + "，累计 " + std::to_string(mRelocated));
    }
}

} // namespace xray::domain
