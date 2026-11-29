#include "mod/XrayProtectorMod.h"

#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/service/Bedrock.h"

namespace xray {

XrayProtectorMod& XrayProtectorMod::getInstance() {
    static XrayProtectorMod instance;
    return instance;
}

XrayProtectorMod::XrayProtectorMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool XrayProtectorMod::load() {
    mLog = std::make_unique<infra::Log>(getSelf().getLogger());

    mService  = std::make_unique<domain::XrayService>(getSelf().getConfigDir().parent_path(), mLog.get());
    mCommands = std::make_unique<entry::CommandEntry>(*mService, *mLog);
    mEvents   = std::make_unique<entry::EventEntry>(*mService, *mLog);

    mService->load();
    return true;
}

bool XrayProtectorMod::enable() {
    if (!ll::service::getLevel()) {
        mLog->error("未检测到服务器世界，拒绝启用 XrayProtector");
        return false;
    }
    if (!mCommands->registerAll()) {
        mLog->error("命令注册失败，模组停止启用");
        return false;
    }
    if (!mEvents->subscribe()) {
        mLog->error("事件订阅失败，模组停止启用");
        return false;
    }
    mLog->info("XrayProtector 已启用");
    return true;
}

bool XrayProtectorMod::disable() {
    if (mEvents) mEvents->unsubscribe();
    mLog->info("XrayProtector 已停用");
    return true;
}

} // namespace xray

LL_REGISTER_MOD(xray::XrayProtectorMod, xray::XrayProtectorMod::getInstance());
