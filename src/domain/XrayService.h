#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>

#include "core/Rules.h"
#include "infra/ConfigFile.h"
#include "infra/Log.h"

class Player;
class BlockPos;
class Block;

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
    // 注册表里的方块实例是单例：load 时把名字解析成指针，扫描时用指针比较，省掉每格一次字符串比较。
    struct CachedBlock {
        std::string name;
        ::Block const* block{nullptr};
    };

    [[nodiscard]] bool matches(std::vector<CachedBlock> const& cache, std::string const& name, ::Block const& block) const;

    void rememberPlacement(int dimension, core::Pos const& p);
    [[nodiscard]] bool wasSelfPlaced(int dimension, core::Pos const& p);
    void               relocate(::Player& player, ::BlockPos const& origin, std::string const& oreType);

    std::filesystem::path    mRoot;
    infra::Log*              mLog;
    infra::ConfigFile        mConfigFile;
    core::RelocateConfig     mConfig;
    std::unordered_set<std::string> mSelfPlaced;
    std::vector<CachedBlock>  mWatchedBlocks;
    std::vector<CachedBlock>  mFillerBlocks;
    long long                mRelocated{0};
};

} // namespace xray::domain
