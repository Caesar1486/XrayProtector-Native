#pragma once

#include "domain/XrayService.h"
#include "infra/Log.h"

namespace xray::entry {

class CommandEntry {
public:
    CommandEntry(domain::XrayService& service, infra::Log& log) : mService(service), mLog(log) {}

    bool registerAll();

private:
    domain::XrayService& mService;
    infra::Log&          mLog;
    bool                 mRegistered{false};
};

} // namespace xray::entry
