module;
#include <rstd/macro.hpp>

module vui.material3:components.popups.platform_back;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::rc::Weak;

namespace vui::material3 {
using PlatformBackHandler = compose::Action<bool(const PlatformBackGesture &)>;

struct AttachPlatformBack {
    struct Node {
        PlatformBackHandler handler;

        auto attach(BehaviorContext &context, Weak<Node> receiver) -> ComposeResult<EffectLease> {
            auto binding = rstd_try(context.session().input().on_platform_back(
                                        context.target(),
                                        [receiver = rstd::move(receiver)](const PlatformBackGesture &gesture) {
                                            auto node = receiver.upgrade();
                                            return node && node->get()->handler(gesture);
                                        }),
                                    [&] {
                                        auto error = ComposeError(ComposeStage::Input);
                                        error.input = Some(_e);
                                        return Err(rstd::move(error));
                                    }());
            return Ok(EffectLease([binding = rstd::move(binding)]() mutable {
                binding.disconnect();
            }));
        }
    };
    PlatformBackHandler handler;

    auto create() const -> ComposeResult<Node> { return Ok(Node { handler }); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        node.handler = handler;
        return Ok(ModifierChange::None);
    }
};

inline auto with_platform_back(compose::Element pane, PlatformBackHandler handler) -> compose::Element {
    return rstd::move(pane).behavior(compose::Key { "material3.platform-back"_str },
                                     AttachPlatformBack { rstd::move(handler) });
}
}
