module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.scaffold;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
enum Slot : Index { Body, Top, Bottom, Fab, Snackbar };

auto reduced(const Option<Scalar> &limit, Scalar inset) -> Option<Scalar> {
    return limit ? Some(max(Scalar(0), *limit - inset)) : None<Scalar>();
}

template <class Layout>
auto prepare_layout(const Layout &layout, PrepareContext &context, Option<UiId> previous, NodeStyle style)
    -> ComposeResult<UiNodeRef> {
    const auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
    context.style(node, style);
    context.edit().layout(node, layout);
    return Ok(node);
}

struct BodyPadding {
    Insets padding;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        return prepare_layout(*this, context, previous, style);
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto horizontal = padding.left + padding.right, vertical = padding.top + padding.bottom;
        const auto child = rstd_try(context.measure_child(
            usize(0), {reduced(limits.max_width, horizontal), reduced(limits.max_height, vertical),
                       max(Scalar(0), limits.min_width - horizontal), max(Scalar(0), limits.min_height - vertical)}));
        return Ok(Size{child.width + horizontal, child.height + vertical});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        return context.arrange_child(usize(0), {min(size.width, padding.left), min(size.height, padding.top),
                                                max(Scalar(0), size.width - padding.left - padding.right),
                                                max(Scalar(0), size.height - padding.top - padding.bottom)});
    }
};

struct ScaffoldLayout {
    ScaffoldOptions options;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        return prepare_layout(*this, context, previous, style);
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto top = rstd_try(context.measure_child(usize(Top), {limits.max_width, limits.max_height}));
        const auto bottom =
            rstd_try(context.measure_child(usize(Bottom), {limits.max_width, reduced(limits.max_height, top.height)}));
        if (!context.measuring_intrinsics()) {
            Vec<Size> bars;
            bars.push(Size(top));
            bars.push(Size(bottom));
            rstd_try(context.subcompose_measurements({{}, rstd::move(bars)}));
        }
        const auto &insets = options.content_insets;
        const auto safe_width = reduced(limits.max_width, insets.left + insets.right);
        const auto base =
            options.fab_position == FabPosition::EndOverlay || bottom.height == 0 ? insets.bottom : bottom.height;
        const auto fab =
            rstd_try(context.measure_child(usize(Fab), {reduced(safe_width, 2 * options.floating_margin),
                                                        reduced(limits.max_height, base + options.floating_margin)}));
        const auto snack_base =
            fab.height > 0 ? base + options.floating_margin + fab.height : max(bottom.height, insets.bottom);
        const auto snack =
            rstd_try(context.measure_child(usize(Snackbar), {safe_width, reduced(limits.max_height, snack_base)}));
        const auto body = rstd_try(context.measure_child(usize(Body), limits));
        const auto natural_width = max(max(body.width, max(top.width, bottom.width)),
                                       max(fab.width, snack.width) + insets.left + insets.right);
        return Ok(Size{limits.max_width ? *limits.max_width : max(limits.min_width, natural_width),
                       limits.max_height ? *limits.max_height
                                         : max(limits.min_height, max(body.height, snack_base + snack.height))});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto top = rstd_try(context.desired_child(usize(Top)));
        const auto bottom = rstd_try(context.desired_child(usize(Bottom)));
        const auto fab = rstd_try(context.desired_child(usize(Fab)));
        const auto snack = rstd_try(context.desired_child(usize(Snackbar)));
        rstd_try(context.arrange_child(usize(Body), {0, 0, size.width, size.height}));
        const auto top_height = min(size.height, top.height);
        const auto bottom_height = min(size.height - top_height, bottom.height);
        rstd_try(context.arrange_child(usize(Top), {0, 0, size.width, top_height}));
        rstd_try(context.arrange_child(usize(Bottom), {0, size.height - bottom_height, size.width, bottom_height}));
        const auto &insets = options.content_insets;
        const auto left = min(size.width, insets.left);
        const auto right = max(left, size.width - insets.right);
        const auto centered = [left, right](Scalar width) { return left + (right - left - width) / 2; };
        const auto base =
            options.fab_position == FabPosition::EndOverlay || bottom_height == 0 ? insets.bottom : bottom_height;
        const auto fab_bottom = base + options.floating_margin;
        const bool from_left = (options.fab_position == FabPosition::Start) != options.right_to_left;
        const auto fab_left = options.fab_position == FabPosition::Center ? centered(fab.width)
                              : from_left                                 ? left + options.floating_margin
                                                                          : right - options.floating_margin - fab.width;
        const auto fab_top = max(Scalar(0), size.height - fab_bottom - fab.height);
        rstd_try(context.arrange_child(usize(Fab), {max(left, fab_left), fab_top, fab.width, fab.height}));
        const auto snack_bottom = fab.height > 0 ? size.height - fab_top : max(insets.bottom, bottom_height);
        return context.arrange_child(usize(Snackbar),
                                     {centered(snack.width), max(Scalar(0), size.height - snack_bottom - snack.height),
                                      snack.width, snack.height});
    }
};

auto slot(Option<Element> child, ref<str> key) -> Element {
    Vec<Element> children;
    if (child)
        children.push(child.unwrap());
    return compose::Stack{rstd::move(children)}
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
        .key(compose::Key{key});
}

auto scaffold_content(CompositionContext &context, const ScaffoldSlots &slots, ScaffoldOptions options,
                      source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto color = options.container_color ? *options.container_color : theme.colors.background;
    if (!options.content_insets.valid() || !color.valid() || !finite(options.floating_margin) ||
        options.floating_margin < 0 || unsigned(options.fab_position) > unsigned(FabPosition::EndOverlay))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto feedback = require(layout_measurements(context, compose::Key{"scaffold-bars"_str}), source);
    auto padding = options.content_insets;
    if (auto &measured = feedback.measured(); measured) {
        const auto bars = measured->children();
        if (bars[usize(0)].height > 0)
            padding.top = bars[usize(0)].height;
        if (bars[usize(1)].height > 0)
            padding.bottom = bars[usize(1)].height;
    }
    Vec<Element> children;
    children.push(
        slot(Some(slots.body.compose(compose::Key{"content"_str}, ScaffoldBodyScope{padding}, source)), "body"_str));
    children.push(slot(slots.top_bar ? Some(Element(*slots.top_bar)) : None<Element>(), "top"_str));
    children.push(slot(slots.bottom_bar ? Some(Element(*slots.bottom_bar)) : None<Element>(), "bottom"_str));
    children.push(slot(slots.floating_action ? Some(Element(*slots.floating_action)) : None<Element>(), "fab"_str));
    children.push(slot(slots.snackbar ? Some(Element(*slots.snackbar)) : None<Element>(), "snackbar"_str));
    return feedback.bind(element(ScaffoldLayout{options}, rstd::move(children), source)
                             .style(NodeStyleBuilder{}.background(color).hit_self(false).build()));
}
}

auto ScaffoldBodyScope::pad(Element body, source_location source) const -> Element {
    return element(BodyPadding{padding}, elements({rstd::move(body)}), source)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build());
}

auto scaffold(ScaffoldSlots slots, ScaffoldOptions options, source_location source) -> Element {
    auto content = rstd::rc::make_rc<ScaffoldSlots>(rstd::move(slots));
    return component<ScaffoldLayout>(
        compose::Key{"scaffold"_str},
        [content, options, source](CompositionContext &context) {
            return scaffold_content(context, *content, options, source);
        },
        source);
}
}
