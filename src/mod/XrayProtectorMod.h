#pragma once

#include <memory>

#include "ll/api/mod/NativeMod.h"

#include "domain/XrayService.h"
#include "entry/CommandEntry.h"
#include "entry/EventEntry.h"
#include "infra/Log.h"

namespace xray {

class XrayProtectorMod {
public:
    static XrayProtectorMod& getInstance();

    XrayProtectorMod();

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load();
    bool enable();
    bool disable();

private:
    ll::mod::NativeMod&                     mSelf;
    std::unique_ptr<infra::Log>             mLog;
    std::unique_ptr<domain::XrayService>    mService;
    std::unique_ptr<entry::CommandEntry>    mCommands;
    std::unique_ptr<entry::EventEntry>      mEvents;
};

} // namespace xray
