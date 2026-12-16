module vui.material3;
import :components.buttons.overflow;
import :components.buttons.icon_button;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3::detail {
namespace {
constexpr auto overflow_icon = [](const ButtonContentScope &scope) -> Element {
    const auto diameter = scope.icon_size / 6;
    const auto dot = native(LayoutKind::Leaf)
                         .style(NodeStyleBuilder {}
                                    .width(diameter)
                                    .height(diameter)
                                    .radius(diameter / 2)
                                    .background(scope.color)
                                    .hit_test_visible(false)
                                    .build());
    return compose::Column { dot, dot, dot }.style(NodeStyleBuilder {}
                                                       .gap(scope.icon_size / 8)
                                                       .horizontal(Alignment::Center)
                                                       .vertical(Alignment::Center)
                                                       .hit_test_visible(false)
                                                       .build());
};

struct OverflowItemLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        return context.measure_child(usize(), constraints);
    }
    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        return context.arrange_child(usize(), { 0, 0, size.width, size.height });
    }
};

struct OverflowItemElement {
    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, OverflowItemLayout {});
        return Ok(node);
    }
};
}

auto overflow_item(Element content, const compose::Key &key, bool visible) -> Element {
    return element(OverflowItemElement {}, elements({ rstd::move(content) }))
        .style(NodeStyleBuilder {}.visible(visible).hit_self(false).build())
        .key(key);
}

auto overflow_menu(CompositionContext &context, bool has_overflow) -> OverflowMenu {
    auto menu_state = vui::compose::require(context.state<bool>(compose::Key { "menu"_str }, false));
    const auto open = vui::compose::require(context.read(menu_state.value())).value();
    if (open && !has_overflow)
        context.on_commit([menu_state](CommittedContext &) {
            return menu_state.set(false);
        });
    auto dismiss = ClickAction { [menu_state] {
        (void)menu_state.set(false);
    } };
    auto reveal = ClickAction { [menu_state] {
        (void)menu_state.set(true);
    } };
    return { has_overflow && open, rstd::move(reveal), rstd::move(dismiss) };
}

auto overflow_button(IconButtonVariant variant, String label, ClickAction on_click, Option<TooltipOptions> tooltip)
    -> Element {
    return icon_button({ .label = rstd::move(label),
                         .on_click = rstd::move(on_click),
                         .variant = variant,
                         .tooltip = rstd::move(tooltip),
                         .content = overflow_icon });
}
}
