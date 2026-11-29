#include "entry/EventEntry.h"

#include "ll/api/event/EventBus.h"
#include "ll/api/event/player/PlayerDestroyBlockEvent.h"
#include "ll/api/event/player/PlayerPlaceBlockEvent.h"

namespace xray::entry {

bool EventEntry::subscribe() {
    if (mDestroy) return true;

    mDestroy = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerDestroyBlockEvent>(
        [this](ll::event::PlayerDestroyBlockEvent& event) noexcept {
            auto& player = event.self();
            if (player.isSimulatedPlayer()) return;
            mService.onDestroy(player, event.pos());
        }
    );
    if (!mDestroy) {
        mLog.error("PlayerDestroyBlockEvent 订阅失败");
        return false;
    }

    mPlace = ll::event::EventBus::getInstance().emplaceListener<ll::event::PlayerPlacedBlockEvent>(
        [this](ll::event::PlayerPlacedBlockEvent& event) noexcept {
            auto& player = event.self();
            if (player.isSimulatedPlayer()) return;
            mService.onPlace(player, event.pos());
        }
    );
    if (!mPlace) mLog.warn("PlayerPlacedBlockEvent 订阅失败：玩家自放方块会退化为按类型判断");

    mLog.info("方块破坏/放置事件已订阅");
    return true;
}

void EventEntry::unsubscribe() {
    auto& bus = ll::event::EventBus::getInstance();
    if (mDestroy) {
        (void)bus.removeListener(mDestroy);
        mDestroy.reset();
    }
    if (mPlace) {
        (void)bus.removeListener(mPlace);
        mPlace.reset();
    }
}

} // namespace xray::entry
