module;
#include <rstd/macro.hpp>

module vui.material3:components.popups.platform_back;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace vui::material3 {
using PlatformBackHandler = compose::Action<bool(const PlatformBackGesture &)>;

struct AttachPlatformBack {
    using State = PlatformBackHandler;
    PlatformBackHandler handler;

    auto create() const -> State { return handler; }
    void update(State &state, compose::BehaviorContext &) const { state = handler; }
    auto attach(State &, compose::BehaviorContext &context, rstd::rc::Weak<State> receiver) const
        -> compose::ComposeResult<compose::EffectLease> {
        auto binding = rstd_try(context.session().input().on_platform_back(
                                    context.target(),
                                    [receiver = rstd::move(receiver)](const PlatformBackGesture &gesture) {
                                        auto callback = receiver.upgrade();
                                        return callback && (*callback->get())(gesture);
                                    }),
                                [&] {
                                    auto error = compose::ComposeError(compose::ComposeStage::Input);
                                    error.input = Some(_e);
                                    return Err(rstd::move(error));
                                }());
        return Ok(compose::EffectLease([binding = rstd::move(binding)]() mutable {
            binding.disconnect();
        }));
    }
};

inline auto with_platform_back(compose::Element pane, PlatformBackHandler handler) -> compose::Element {
    return rstd::move(pane).behavior(compose::Key { "material3.platform-back"_str },
                                     AttachPlatformBack { rstd::move(handler) });
}
}
