#pragma once

#include <memory>

#include "ll/api/event/ListenerBase.h"

#include "domain/XrayService.h"
#include "infra/Log.h"

namespace xray::entry {

class EventEntry {
public:
    EventEntry(domain::XrayService& service, infra::Log& log) : mService(service), mLog(log) {}

    bool subscribe();
    void unsubscribe();

private:
    domain::XrayService& mService;
    infra::Log&          mLog;
    std::shared_ptr<ll::event::ListenerBase> mDestroy;
    std::shared_ptr<ll::event::ListenerBase> mPlace;
};

} // namespace xray::entry
