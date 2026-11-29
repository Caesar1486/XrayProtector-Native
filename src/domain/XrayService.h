#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>

#include "core/Rules.h"
#include "infra/ConfigFile.h"
#include "infra/Log.h"

class Player;
class BlockPos;

namespace xray::domain {

// 矿透保护：玩家挖到受保护矿石时，把附近未被玩家自己放置的同类矿石挪到别的承载方块上，
// 并在原位置回填石头。玩家自己放的方块有台账，不会被误判。
class XrayService {
public:
    XrayService(std::filesystem::path root, infra::Log* log);

    void load();

    void onDestroy(::Player& player, ::BlockPos const& pos);
    void onPlace(::Player& player, ::BlockPos const& pos);

    [[nodiscard]] core::RelocateConfig const& config() const { return mConfig; }

private:
    void rememberPlacement(int dimension, core::Pos const& p);
    [[nodiscard]] bool wasSelfPlaced(int dimension, core::Pos const& p);
    void               relocate(::Player& player, ::BlockPos const& origin, std::string const& oreType);

    std::filesystem::path    mRoot;
    infra::Log*              mLog;
    infra::ConfigFile        mConfigFile;
    core::RelocateConfig     mConfig;
    std::unordered_set<std::string> mSelfPlaced;
    long long                mRelocated{0};
};

} // namespace xray::domain
