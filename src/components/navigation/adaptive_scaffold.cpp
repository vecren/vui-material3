module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.adaptive_scaffold;
import :components.navigation.navigation_rail;

using namespace rstd::literals;
using namespace rstd::prelude;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::make_rc;

namespace vui::material3 {
namespace {
struct SuiteContent {
    Vec<NavigationDestination> destinations;
    Option<compose::Key> selected;
    Action<void(compose::Key)> select;
    NavigationSuiteBody body;
    NavigationSuiteOptions options;
};

auto destination_items(const SuiteContent &suite, NavigationSuiteType type) -> Vec<Element> {
    Vec<Element> items;
    for (const auto &destination : suite.destinations) {
        const auto selected = suite.selected == Some(compose::Key(destination.id));
        auto activated = ClickAction { [id = destination.id, select = suite.select] {
            select(id);
        } };
        auto item = type == NavigationSuiteType::Bar
                        ? navigation_bar_item(destination.label.clone(), destination.icon, selected, activated, { .enabled = destination.enabled })
                        : navigation_rail_item(destination.label.clone(), destination.icon, selected, activated, { .enabled = destination.enabled });
        items.push(rstd::move(item).key(destination.id));
    }
    return items;
}

struct SideNavigationLayout {
    bool right_to_left;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto rail = rstd_try(context.measure_child(usize(0), { limits.max_width, limits.max_height }));
        const auto width = limits.max_width ? Some(max(Scalar(0), *limits.max_width - rail.width)) : None<Scalar>();
        const auto main = rstd_try(context.measure_child(usize(1), { width, limits.max_height }));
        return Ok(Size { rail.width + main.width, max(rail.height, main.height) });
    }
    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto rail = rstd_try(context.desired_child(usize(0)));
        const auto extent = min(rail.width, size.width);
        const auto rest = size.width - extent;
        rstd_try(context.arrange_child(usize(0), { right_to_left ? rest : 0, 0, extent, size.height }));
        return context.arrange_child(usize(1), { right_to_left ? 0 : extent, 0, rest, size.height });
    }
};

auto pane_split(Element leading, Element trailing, bool show_leading, bool show_trailing, SplitAxis axis,
                const Option<SpringSpec> &motion, source_location source) -> Element {
    axis.divider = SplitDividerExtent;
    if (!show_leading || !show_trailing) {
        axis.leading.minimum = 0;
        axis.trailing.minimum = 0;
    }
    return split_view(rstd::move(leading), rstd::move(trailing),
                      { .control = { .layout = { axis },
                                     .leading_expanded = show_leading,
                                     .trailing_expanded = show_trailing,
                                     .transition = motion } },
                      {}, source);
}

auto panes(compose::Key key, AdaptivePaneSlots slots, AdaptivePane narrow_pane, AdaptivePaneOptions options,
           SplitSide fill, source_location source) -> Element {
    const auto minima = options.minimum_widths;
    const auto min_divider = minima.primary > 0 || minima.secondary > 0 || minima.extra > 0 ? SplitDividerExtent : 0;
    const auto two_pane_minimum = minima.primary + min_divider + minima.secondary;
    const auto three_pane_minimum = two_pane_minimum + min_divider + minima.extra;
    if (!finite(options.two_pane_threshold) || options.two_pane_threshold < 0 ||
        !finite(options.three_pane_threshold) || options.three_pane_threshold < options.two_pane_threshold ||
        !finite(options.list_width) || options.list_width <= 0 || !finite(options.supporting_width) ||
        options.supporting_width <= 0 || minima.primary < 0 || minima.secondary < 0 || minima.extra < 0 ||
        !finite(three_pane_minimum) || unsigned(narrow_pane) > unsigned(AdaptivePane::Extra) ||
        (narrow_pane == AdaptivePane::Extra && !slots.extra))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto two_pane_width = max(options.two_pane_threshold, two_pane_minimum);
    const auto three_pane_width = max(options.three_pane_threshold, three_pane_minimum);
    return with_constraints(
        rstd::move(key),
        [slots = rstd::move(slots), narrow_pane, options, fill, source, min_divider, two_pane_width, three_pane_width](
            CompositionContext &, LayoutConstraints limits) {
            const auto width = limits.max_width ? *limits.max_width : limits.min_width;
            const auto theme = require(current_theme(), source);
            const auto motion = options.animate ? Some(SpringSpec(theme.motion.fast_spatial)) : None<SpringSpec>();
            const auto minima = options.minimum_widths;
            const bool two = width >= two_pane_width;
            const bool show_primary = two || narrow_pane == AdaptivePane::Primary;
            const bool show_secondary = two || narrow_pane == AdaptivePane::Secondary;
            const bool show_extra =
                slots.extra && (width >= three_pane_width || (!two && narrow_pane == AdaptivePane::Extra));
            auto primary = slots.primary.compose(compose::Key { "primary"_str }, source);
            auto secondary = slots.secondary.compose(compose::Key { "secondary"_str }, source);
            if (slots.extra) {
                secondary = pane_split(rstd::move(secondary), slots.extra->compose(compose::Key { "extra"_str }, source),
                                       show_secondary, show_extra,
                                       { .leading = { .minimum = minima.secondary, .preferred = options.supporting_width },
                                         .trailing = { .minimum = minima.extra, .preferred = options.supporting_width },
                                         .fill = SplitSide::Leading },
                                       motion, source);
            }
            const auto fixed = fill == SplitSide::Leading ? options.supporting_width : options.list_width;
            const auto detail_minimum = minima.secondary + (show_extra ? min_divider + minima.extra : 0);
            return pane_split(rstd::move(primary), rstd::move(secondary), show_primary, show_secondary || show_extra,
                              { .leading = { .minimum = minima.primary, .preferred = fixed },
                                .trailing = { .minimum = detail_minimum, .preferred = fixed },
                                .fill = fill },
                              motion, source);
        },
        source);
}
}

auto navigation_suite_scaffold(compose::Key key, Vec<NavigationDestination> destinations, Option<compose::Key> selected,
                               Action<void(compose::Key)> on_select, NavigationSuiteBody body,
                               NavigationSuiteOptions options, source_location source) -> Element {
    if (!options.content_insets.valid() || !finite(options.rail_threshold) || options.rail_threshold < 0 ||
        (options.type && unsigned(*options.type) > unsigned(NavigationSuiteType::Hidden)))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    auto suite = make_rc<SuiteContent>(
        SuiteContent { rstd::move(destinations), rstd::move(selected), rstd::move(on_select), rstd::move(body), options });
    return with_constraints(
        rstd::move(key),
        [suite, source](CompositionContext &, LayoutConstraints limits) {
            const auto &options = suite->options;
            const auto width = limits.max_width ? *limits.max_width : limits.min_width;
            const auto type = options.type                      ? *options.type
                              : width >= options.rail_threshold ? NavigationSuiteType::Rail
                                                                : NavigationSuiteType::Bar;
            Option<Element> footer;
            Element rail = compose::Stack {};
            if (type == NavigationSuiteType::Bar)
                footer = Some(navigation_bar(
                    destination_items(*suite, type),
                    { .insets = { .bottom = options.content_insets.bottom }, .right_to_left = options.right_to_left },
                    source));
            if (type == NavigationSuiteType::Rail)
                rail = navigation_rail(destination_items(*suite, type), {}, source);
            return scaffold({ .body = ContentFor<const ScaffoldBodyScope &> { [suite, rail, type, source](const ScaffoldBodyScope &scope) {
                                  auto main = suite->body.compose(compose::Key { "destinations"_str },
                                                                  NavigationSuiteScope { type, scope },
                                                                  source);
                                  return scope.pad(element(SideNavigationLayout { suite->options.right_to_left },
                                                           elements({ rail, rstd::move(main) }),
                                                           source));
                              } },
                              .bottom_bar = rstd::move(footer) },
                            { .content_insets = options.content_insets, .right_to_left = options.right_to_left },
                            source);
        },
        source);
}

auto list_detail_pane_scaffold(compose::Key key, AdaptivePaneSlots slots, AdaptivePane narrow_pane,
                               AdaptivePaneOptions options, source_location source) -> Element {
    return panes(rstd::move(key), rstd::move(slots), narrow_pane, options, SplitSide::Trailing, source);
}

auto supporting_pane_scaffold(compose::Key key, AdaptivePaneSlots slots, AdaptivePane narrow_pane,
                              AdaptivePaneOptions options, source_location source) -> Element {
    return panes(rstd::move(key), rstd::move(slots), narrow_pane, options, SplitSide::Leading, source);
}
}
