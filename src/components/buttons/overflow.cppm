module vui.material3:components.buttons.overflow;
import :components.buttons.icon_button;

using namespace rstd::prelude;

namespace vui::material3::detail {
struct OverflowMenu {
    bool expanded;
    ClickAction show, dismiss;
};

auto overflow_menu(compose::CompositionContext &context, bool has_overflow) -> OverflowMenu;
auto overflow_item(compose::Element content, const compose::Key &key, bool visible) -> compose::Element;
auto overflow_button(IconButtonVariant variant, String label, ClickAction on_click,
                     Option<TooltipOptions> tooltip = {}) -> compose::Element;
}
