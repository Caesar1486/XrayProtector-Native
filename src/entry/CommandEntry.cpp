#include "entry/CommandEntry.h"

#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"

#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"

namespace xray::entry {

struct EmptyParams {};

bool CommandEntry::registerAll() {
    if (mRegistered) return true;

    auto& command = ll::command::CommandRegistrar::getInstance(false).getOrCreateCommand(
        "xray",
        "矿透保护：状态与重载",
        CommandPermissionLevel::GameDirectors
    );

    command.overload<EmptyParams>().text("status").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            auto const& c = mService.config();
            output.success(
                "矿透保护：{} · 半径 {} · 单次上限 {} · 保护 {} 种矿石",
                c.enabled ? "启用" : "关闭",
                c.radius,
                c.maxShift,
                c.watched.size()
            );
        }
    );

    command.overload<EmptyParams>().text("reload").execute(
        [this](CommandOrigin const&, CommandOutput& output, EmptyParams const&) {
            mService.load();
            output.success("矿透保护配置已重新加载");
        }
    );

    mRegistered = true;
    mLog.info("命令 /xray 已注册");
    return true;
}

} // namespace xray::entry
