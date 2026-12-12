module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.toolbar;
import :components.buttons.icon_button;
import :components.popups.dropdown_menu;
import :components.popups.popup_surface;
import :styles.surface_context;
import vui.material3.tokens.components;

using namespace rstd::literals;
using namespace rstd::prelude;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens;
using namespace tokens::DockedToolbarTokens;

struct ToolbarLayout {
    Insets insets;
    Scalar minimum_cross {}, gap {};
    bool horizontal {}, reverse {}, fill {};
    Option<usize> flexible;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }

    auto size(Scalar main, Scalar cross) const -> Size { return horizontal ? Size { main, cross } : Size { cross, main }; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto outer_main = horizontal ? limits.max_width : limits.max_height;
        const auto outer_cross = horizontal ? limits.max_height : limits.max_width;
        const auto padding_main = horizontal ? insets.left + insets.right : insets.top + insets.bottom;
        const auto padding_cross = horizontal ? insets.top + insets.bottom : insets.left + insets.right;
        const auto limit = [](Option<Scalar> outer, Scalar used) -> Option<Scalar> {
            return outer ? Some(max(Scalar(0), *outer - used)) : None<Scalar>();
        };
        const auto cross_limit = limit(outer_cross, padding_cross);
        const auto count = context.child_count();
        const auto total_spacing = count > usize(1) ? Scalar((count - usize(1)).to_primitive()) * gap : 0;
        Scalar used {}, cross {};
        auto measure_part = [&](usize i) -> Result<empty, UiError> {
            const auto main_limit = limit(outer_main, padding_main + total_spacing + used);
            const auto child =
                rstd_try(context.measure_child(i, horizontal ? LayoutConstraints { main_limit, cross_limit } : LayoutConstraints { cross_limit, main_limit }));
            used += horizontal ? child.width : child.height;
            cross = max(cross, horizontal ? child.height : child.width);
            return Ok(empty {});
        };
        for (usize i {}; i < count; ++i)
            if (flexible != Some(usize(i)))
                rstd_try(measure_part(i));
        if (flexible)
            rstd_try(measure_part(*flexible));
        const auto main = fill && outer_main ? *outer_main : used + padding_main + total_spacing;
        return Ok(size(main, max(minimum_cross, cross + padding_cross)));
    }

    auto arrange(LayoutArrangeContext &context, Size extent) -> Result<empty, UiError> {
        const auto cross_start = horizontal ? insets.top : insets.left;
        const auto cross_size =
            horizontal ? extent.height - insets.top - insets.bottom : extent.width - insets.left - insets.right;
        Scalar start = horizontal ? (reverse ? extent.width - insets.right : insets.left) : insets.top;
        for (usize i {}; i < context.child_count(); ++i) {
            const auto desired = rstd_try(context.desired_child(i));
            const auto main = horizontal ? desired.width : desired.height;
            const auto cross = min(max(Scalar(0), cross_size), horizontal ? desired.height : desired.width);
            const auto centered = cross_start + max(Scalar(0), cross_size - cross) / 2;
            if (reverse)
                start -= main;
            rstd_try(context.arrange_child(i, horizontal ? Rect { start, centered, main, cross } : Rect { centered, start, cross, main }));
            start += reverse ? -gap : main + gap;
        }
        return Ok(empty {});
    }
};

auto colors(const Theme &theme, ToolbarColor mode) -> ToolbarScope {
    const auto &scheme = theme.colors;
    if (mode == ToolbarColor::Vibrant)
        return { scheme.get(VibrantToolbarTokens::ContainerColor), scheme.get(VibrantToolbarTokens::IconColor), scheme.get(FloatingToolbarFabTokens::VibrantContainerColor), scheme.get(FloatingToolbarFabTokens::VibrantIconColor) };
    return { scheme.get(StandardToolbarTokens::ContainerColor), scheme.get(StandardToolbarTokens::IconColor), scheme.get(FloatingToolbarFabTokens::StandardContainerColor), scheme.get(FloatingToolbarFabTokens::StandardIconColor) };
}

auto toolbar(ToolbarArgs slots, const Theme &theme, bool floating, source_location source) -> Element {
    const auto &options = slots.options;
    if (!options.insets.valid())
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto palette = colors(theme, options.color);
    const bool horizontal = !floating || options.orientation == ToolbarOrientation::Horizontal;
    const bool rtl = horizontal && options.right_to_left;
    const bool expanded = !floating || options.expanded;
    const auto append = [&](Vec<Element> &items, const ToolbarContent &content, ref<str> name) {
        const auto key = compose::Key { name };
        items.push(content.compose(key, palette, source).key(key));
    };
    Vec<Element> contents;
    if (expanded && slots.leading)
        append(contents, *slots.leading, "leading"_str);
    Option<usize> main;
    if (expanded || !slots.floating_action) {
        main = Some(contents.len());
        append(contents, slots.content, "content"_str);
    }
    if (expanded && slots.trailing)
        append(contents, *slots.trailing, "trailing"_str);
    const auto spacer = floating ? FloatingToolbarTokens::ContainerLeadingSpace : ContainerLeadingSpace;
    const auto gap = floating ? FloatingToolbarTokens::ContainerBetweenSpace : ContainerMinSpacing;
    const auto shape = theme.shapes.get(floating ? FloatingToolbarTokens::ContainerShape : ContainerShape);
    const auto cross = !floating    ? ContainerHeight
                       : horizontal ? FloatingToolbarTokens::HorizontalContainerHeight
                                    : FloatingToolbarTokens::VerticalContainerWidth;
    const auto inner = horizontal ? Insets { spacer, 0, spacer, 0 } : Insets { 0, spacer, 0, spacer };
    Vec<Element> parts;
    if (slots.floating_action && options.action_position == ToolbarActionPosition::Start)
        append(parts, *slots.floating_action, "floating-action"_str);
    Option<usize> surface;
    if (!contents.is_empty()) {
        surface = Some(parts.len());
        auto content =
            element(ToolbarLayout { inner, cross, gap, horizontal, rtl, !floating, main }, rstd::move(contents), source)
                .hit_self(false);
        const auto depth = floating ? FloatingToolbarTokens::ContainerElevation : 0;
        auto body = provide({ detail::content_color_binding(palette.content) }, rstd::move(content));
        auto container = popup_surface(rstd::move(body), shape, palette.container, depth, {}, options.right_to_left)
                             .key(compose::Key { "surface"_str });
        if (!floating)
            container =
                rstd::move(container).style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
        parts.push(rstd::move(container));
    }
    if (slots.floating_action && options.action_position == ToolbarActionPosition::End)
        append(parts, *slots.floating_action, "floating-action"_str);
    return element(ToolbarLayout { options.insets, 0, FloatingToolbarFabTokens::BetweenSpace, horizontal, rtl, !floating, surface },
                   rstd::move(parts),
                   source)
        .hit_self(false);
}
}

auto toolbar_host(ToolbarHostArgs args) -> Element {
    return dropdown_menu_host({ .content = rstd::move(args.content) });
}

auto toolbar_actions(ToolbarActionsArgs args) -> Element {
    const auto right_to_left = args.right_to_left;
    auto indicator = args.overflow_indicator
                         ? *args.overflow_indicator
                         : detail::overflow_indicator(IconButtonVariant::Standard, rstd::move(args.overflow_label));
    Option<ButtonGroupOverflowPresentation> popup;
    if (has_dropdown_menu_host())
        popup = Some(ButtonGroupOverflowPresentation {
            [right_to_left] [[vui::compose]] (Element row, NodeRef anchor, Content entries, ClickAction dismiss, bool open)
                -> Element {
                return hosted_dropdown_menu({
                    .expanded = open,
                    .anchor = rstd::move(anchor),
                    .on_dismiss_request = rstd::move(dismiss),
                    .options = { .offset = { 0, 4 },
                                 .right_to_left = right_to_left,
                                 .max_height = Some(Scalar(320)),
                                 .min_width = Some(Scalar(144)),
                                 .max_width = Some(Scalar(280)) },
                    .body = rstd::move(row),
                    .content = Content { [entries = rstd::move(entries)] [[vui::compose]] {
                        return dropdown_menu_group({ .items = elements({ entries.compose(compose::Key { "actions"_str }) }) });
                    } },
                });
            } });
    return button_group({
        .key = rstd::move(args.key),
        .items = rstd::move(args.actions),
        .right_to_left = right_to_left,
        .gap = Some(Scalar(DockedToolbarTokens::ContainerMinSpacing)),
        .expanded_ratio = 0,
        .overflow_indicator = Some(rstd::move(indicator)),
        .overflow_presentation = rstd::move(popup),
    });
}

auto docked_toolbar(ToolbarArgs slots) -> Element {
    const auto source = compose::compiler::context()->source();
    return toolbar(rstd::move(slots), current_theme(), false, source);
}

auto floating_toolbar(ToolbarArgs slots) -> Element {
    const auto source = compose::compiler::context()->source();
    return toolbar(rstd::move(slots), current_theme(), true, source);
}

auto with_floating_toolbar_scroll(FloatingToolbarScrollArgs args) -> Element {
    auto changed = ClickAction { [scroll = args.scroll, expanded = rstd::move(args.on_expanded_change)] {
        expanded(scroll.progress().collapsed_fraction < .5);
    } };
    return with_top_app_bar_scroll({
        .scroll_view = rstd::move(args.scrolling),
        .state = rstd::move(args.scroll),
        .on_change = rstd::move(changed),
        .options = { .behavior = TopAppBarScrollBehavior::EnterAlways,
                     .collapse_distance = args.collapse_distance,
                     .overlap_distance = args.collapse_distance },
        .content = rstd::move(args.content),
    });
}
}
