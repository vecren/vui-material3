module;
#include <rstd/macro.hpp>

module vui.material3;
import :styles.surface_context;
import :components.navigation.scaffold;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
enum Slot : Index { Body,
                    Top,
                    Bottom,
                    Fab,
                    Snackbar };

auto reduced(const Option<Scalar> &limit, Scalar inset) -> Option<Scalar> {
    return limit ? Some(max(Scalar(0), *limit - inset)) : None<Scalar>();
}

struct ScaffoldLayout {
    ScaffoldOptions options;
    PaddingValues content_padding;
    Insets floating_insets {};
    Scalar snackbar_base {};

    auto operator==(const ScaffoldLayout &other) const -> bool {
        return options == other.options && content_padding == other.content_padding;
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        return Ok(context.layout_adapter(previous, style, *this));
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto top = rstd_try(context.measure_child(usize(Top), { limits.max_width, limits.max_height }));
        const auto bottom =
            rstd_try(context.measure_child(usize(Bottom), { limits.max_width, reduced(limits.max_height, top.height) }));
        const auto window = options.content_insets.exclude(context.consumed_window_insets());
        const auto overlay = rstd_try(context.resolve_padding(options.overlay_padding));
        auto padding = window;
        if (top.height > 0)
            padding.top = top.height;
        if (bottom.height > 0)
            padding.bottom = bottom.height;
        padding = padding + overlay;
        auto insets = window + overlay;
        if (!padding.valid_padding() || !insets.valid_padding())
            return Err(UiError::InvalidValue);
        const auto safe_width = reduced(limits.max_width, insets.left + insets.right);
        const auto snack_edge = max(bottom.height, window.bottom) + overlay.bottom;
        if (options.fab_position != FabPosition::EndOverlay)
            insets.bottom = padding.bottom;
        const auto base = insets.bottom;
        const auto fab =
            rstd_try(context.measure_child(usize(Fab), { reduced(safe_width, 2 * options.floating_margin), reduced(limits.max_height, base + options.floating_margin) }));
        const auto snack_base =
            fab.height > 0 ? base + options.floating_margin + fab.height : snack_edge;
        const auto snack =
            rstd_try(context.measure_child(usize(Snackbar), { safe_width, reduced(limits.max_height, snack_base) }));
        const auto body = rstd_try(context.measure_child_with_padding(usize(Body), limits, content_padding, padding));
        if (!context.measuring_intrinsics()) {
            floating_insets = insets;
            snackbar_base = snack_edge;
        }
        const auto natural_width = max(max(body.width, max(top.width, bottom.width)),
                                       max(fab.width, snack.width) + insets.left + insets.right);
        return Ok(Size { limits.max_width ? *limits.max_width : max(limits.min_width, natural_width),
                         limits.max_height ? *limits.max_height
                                           : max(limits.min_height, max(body.height, snack_base + snack.height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto top = rstd_try(context.desired_child(usize(Top)));
        const auto bottom = rstd_try(context.desired_child(usize(Bottom)));
        const auto fab = rstd_try(context.desired_child(usize(Fab)));
        const auto snack = rstd_try(context.desired_child(usize(Snackbar)));
        rstd_try(context.arrange_child(usize(Body), { 0, 0, size.width, size.height }));
        const auto top_height = min(size.height, top.height);
        const auto bottom_height = min(size.height - top_height, bottom.height);
        rstd_try(context.arrange_child(usize(Top), { 0, 0, size.width, top_height }));
        rstd_try(context.arrange_child(usize(Bottom), { 0, size.height - bottom_height, size.width, bottom_height }));
        const auto &insets = floating_insets;
        const auto left = min(size.width, insets.left);
        const auto right = max(left, size.width - insets.right);
        const auto centered = [left, right](Scalar width) {
            return left + (right - left - width) / 2;
        };
        const auto fab_bottom = insets.bottom + options.floating_margin;
        const bool from_left = (options.fab_position == FabPosition::Start) != options.right_to_left;
        const auto fab_left = options.fab_position == FabPosition::Center ? centered(fab.width)
                              : from_left                                 ? left + options.floating_margin
                                                                          : right - options.floating_margin - fab.width;
        const auto fab_top = max(Scalar(0), size.height - fab_bottom - fab.height);
        rstd_try(context.arrange_child(usize(Fab), { max(left, fab_left), fab_top, fab.width, fab.height }));
        const auto snack_bottom = fab.height > 0 ? size.height - fab_top : snackbar_base;
        return context.arrange_child(usize(Snackbar),
                                     { centered(snack.width), max(Scalar(0), size.height - snack_bottom - snack.height), snack.width, snack.height });
    }
};

auto slot(Option<Element> child, ref<str> key) -> Element {
    Vec<Element> children;
    if (child)
        children.push(child.unwrap());
    return compose::Stack { rstd::move(children) }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
        .key(compose::Key { key });
}

}

auto ScaffoldScope::pad(Element body, source_location source) const -> Element {
    return stack({ rstd::move(body) }, source)
        .modifier(Modifier {}.padding(content_padding).consume_window_insets(content_padding))
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build());
}

auto scaffold(ScaffoldArgs slots) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto &options = slots.options;
    const auto theme = current_theme();
    const auto color = options.container_color ? *options.container_color : theme.colors.background;
    if (!options.content_insets.valid_padding() || !color.valid() || !finite(options.floating_margin) ||
        options.floating_margin < 0 || unsigned(options.fab_position) > unsigned(FabPosition::EndOverlay))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto padding = compose::remember([] {
        return PaddingValues::measured();
    });
    const auto section = [source](const compose::OptionalContent &body, ref<str> key) {
        return slot(body ? Some(body->compose(compose::Key { key }, source)) : None<Element>(), key);
    };
    Vec<Element> children;
    children.push(
        slot(Some(slots.content.compose(compose::Key { "content"_str }, ScaffoldScope { padding }, source)), "body"_str));
    children.push(section(slots.top_bar, "top"_str));
    children.push(section(slots.bottom_bar, "bottom"_str));
    children.push(section(slots.floating_action, "fab"_str));
    children.push(section(slots.snackbar, "snackbar"_str));
    const auto colors = detail::resolve_surface(context, theme.colors, color, 0);
    auto layout = element(ScaffoldLayout { options, padding }, rstd::move(children), source)
                      .style(NodeStyleBuilder {}.background(colors.background).hit_self(false).build());
    return colors.provide(rstd::move(layout));
}
}
