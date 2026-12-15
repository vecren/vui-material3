module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.top_app_bar;
import :components.navigation.toolbar;
import :styles.surface_context;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::MeasurementTokens;
namespace Bar = tokens::AppBarTokens;
namespace Small = tokens::AppBarSmallTokens;
namespace Medium = tokens::AppBarMediumTokens;
namespace Large = tokens::AppBarLargeTokens;
namespace MediumFlexible = tokens::AppBarMediumFlexibleTokens;
namespace LargeFlexible = tokens::AppBarLargeFlexibleTokens;

constexpr Scalar small_height = Small::ContainerHeight;
constexpr Scalar default_search_height = Small::SearchContainerHeight;
constexpr Scalar search_max_width = 720;
constexpr Scalar side_padding = Space50, title_inset = Space200, search_inset = Space100;
constexpr Scalar icon_size = Space300;
constexpr CubicBezier top_title_easing { .8, 0, .8, .15 };
constexpr CubicBezier color_easing { .4, 0, 1, 1 };

struct VariantMetrics {
    Scalar expanded_height, subtitle_height, bottom_padding;
    TypographyRole title_style, subtitle_style;
    bool two_rows, flexible;
};

auto variant_metrics(TopAppBarVariant variant) -> VariantMetrics {
    switch (variant) {
    case TopAppBarVariant::Medium:
        return {
            Medium::ContainerHeight,
            Medium::ContainerHeight,
            24,
            Medium::TitleFont,
            Small::SubtitleFont,
            true,
            false
        };
    case TopAppBarVariant::Large:
        return { Large::ContainerHeight, Large::ContainerHeight, 28, Large::TitleFont, Small::SubtitleFont, true, false };
    case TopAppBarVariant::MediumFlexible:
        return { MediumFlexible::ContainerHeight,
                 MediumFlexible::LargeContainerHeight,
                 24,
                 MediumFlexible::TitleFont,
                 MediumFlexible::SubtitleFont,
                 true,
                 true };
    case TopAppBarVariant::LargeFlexible:
        return { LargeFlexible::ContainerHeight,
                 LargeFlexible::LargeContainerHeight,
                 28,
                 LargeFlexible::TitleFont,
                 LargeFlexible::SubtitleFont,
                 true,
                 true };
    case TopAppBarVariant::Search:
    case TopAppBarVariant::Small:
        break;
    }
    return { small_height, small_height, 0, Small::TitleFont, Small::SubtitleFont, false, false };
}

struct Heights {
    Scalar collapsed, expanded;
};

template <class T>
auto value_or(const Option<T> &value, T fallback) -> T { return value ? *value : fallback; }

auto bar_heights(const TopAppBarOptions &options, bool has_subtitle) -> Heights {
    const auto metrics = variant_metrics(options.variant);
    if (!metrics.two_rows) {
        const auto preferred = options.variant == TopAppBarVariant::Search
                                   ? max(small_height, value_or(options.search_height, default_search_height) + 2 * side_padding)
                                   : small_height;
        const auto height = value_or(options.collapsed_height, value_or(options.expanded_height, preferred));
        return { height, value_or(options.expanded_height, height) };
    }
    const auto collapsed = value_or(options.collapsed_height, small_height);
    const auto expanded = has_subtitle ? metrics.subtitle_height : metrics.expanded_height;
    return { collapsed, value_or(options.expanded_height, max(collapsed, expanded)) };
}

template <class Layout>
struct BarNode {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

auto reduce(Option<Scalar> limit, Scalar occupied) -> Option<Scalar> {
    return limit ? Some(max(Scalar(0), *limit - occupied)) : None<Scalar>();
}

struct TitleLayout {
    TopAppBarAlignment alignment;
    bool right_to_left, expanded, hug_content;
    Scalar expanded_height, bottom_padding, collapse;
    bool aligned_text[2] {};

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        auto max_height = limits.max_height;
        if (expanded)
            max_height = hug_content ? None<Scalar>() : Some(Scalar(expanded_height));
        Size content;
        for (usize index {}; index < context.child_count(); ++index) {
            auto max_width = limits.max_width;
            if (max_width && aligned_text[index.to_primitive()]) {
                // An explicitly aligned paragraph otherwise takes the full offered width.
                const auto natural = rstd_try(context.measure_intrinsic_child(index));
                max_width = Some(min(*max_width, natural.width));
            }
            const auto child = rstd_try(context.measure_child(index, { max_width, reduce(max_height, content.height) }));
            content.width = max(content.width, child.width);
            content.height += child.height;
        }
        if (expanded)
            content.height = full_height(content.height) * (1 - collapse);
        return Ok(content);
    }

    auto full_height(Scalar content_height) const -> Scalar { return max(expanded_height, content_height); }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Scalar content_height {};
        const auto count = context.child_count();
        for (usize index {}; index < count; ++index)
            content_height += rstd_try(context.desired_child(index)).height;

        auto y = (size.height - content_height) / 2;
        if (expanded) {
            Scalar last_baseline {};
            if (count != usize()) {
                const auto last = count - usize(1);
                const auto text = context.child_text(last);
                if (text.is_ok() && !text->layout.lines().is_empty()) {
                    const auto last_size = rstd_try(context.desired_child(last));
                    const auto lines = text->layout.lines();
                    const auto baseline = lines[lines.len() - usize(1)].baseline;
                    last_baseline =
                        content_height - last_size.height + text->local_to_node.map({ 0, baseline + text->origin.y }).y;
                }
            }
            const auto descent = content_height - last_baseline;
            const auto padding =
                max(Scalar(0), min(bottom_padding - descent, full_height(content_height) - content_height));
            y = size.height - content_height - padding;
        }

        for (usize index {}; index < count; ++index) {
            const auto child = rstd_try(context.desired_child(index));
            const auto width = min(size.width, child.width);
            const auto space = size.width - width;
            const auto x = alignment == TopAppBarAlignment::Center ? space / 2 : right_to_left ? space
                                                                                               : 0;
            rstd_try(context.arrange_child(index, { x, y, width, child.height }));
            y += child.height;
        }
        return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
    }
};

struct SearchPillLayout {
    ShapeSpec shape;
    bool custom, right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (custom)
            return context.measure_child(usize(), limits);
        const auto width = reduce(limits.max_width, 2 * title_inset);
        const auto content = rstd_try(context.measure_child(usize(), { width, limits.max_height }));
        return Ok(Size { content.width + 2 * title_inset, content.height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const Rect bounds { 0, 0, size.width, size.height };
        rstd_try(context.set_clip({ true, shape.resolve(bounds, right_to_left) }));
        if (custom)
            return context.arrange_child(usize(), bounds);

        const auto desired = rstd_try(context.desired_child(usize()));
        const auto inset = min(title_inset, size.width / 2);
        const auto width = min(desired.width, size.width - 2 * inset);
        const auto height = min(desired.height, size.height);
        const auto x = right_to_left ? size.width - inset - width : inset;
        return context.arrange_child(usize(), { x, (size.height - height) / 2, width, height });
    }
};

struct RowSpace {
    Scalar start, end;
};

auto row_space(Scalar width, Scalar navigation, Scalar actions, bool search) -> RowSpace {
    const auto edge = min(side_padding, width / 2);
    if (search) {
        const auto start = min(width, search_inset + (navigation ? edge + navigation : 0));
        return { start, max(start, width - search_inset - (actions ? edge + actions : 0)) };
    }
    const auto start = min(width, max(title_inset, edge + navigation + side_padding));
    return { start, max(start, width - actions - edge - side_padding) };
}

struct AppBarLayout {
    Insets insets;
    TopAppBarAlignment alignment;
    Scalar row_height;
    bool right_to_left, search, expanded;
    Scalar minimum_title_width {}, search_height {};

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto vertical_insets = insets.top + insets.bottom;
        const auto horizontal_insets = insets.left + insets.right;
        const auto max_height = reduce(limits.max_height, vertical_insets);
        const auto height = min(row_height, value_or(max_height, row_height));
        const auto max_width = reduce(limits.max_width, horizontal_insets);
        const auto sides_max_width = reduce(max_width, 2 * side_padding);
        const auto navigation = rstd_try(context.measure_child(usize(0), { sides_max_width, Some<Scalar>(height) }));
        const auto available = reduce(sides_max_width, navigation.width);
        const auto reserved = available
                                  ? min(minimum_title_width, max(Scalar(0), *available - Space600))
                                  : minimum_title_width;
        const auto actions_max_width = reduce(available, reserved);
        const auto actions = rstd_try(context.measure_child(usize(1), { actions_max_width, Some<Scalar>(height) }));

        Option<Scalar> center_max_width;
        if (max_width) {
            const auto space = row_space(*max_width, navigation.width, actions.width, search);
            center_max_width = Some(space.end - space.start);
        }
        LayoutConstraints center_limits { center_max_width, Some<Scalar>(height) };
        if (search) {
            const auto pill_width = min(search_max_width, center_max_width.unwrap_or(search_max_width));
            const auto pill_height = min(search_height, max(Scalar(0), height - 2 * side_padding));
            center_limits = { Some<Scalar>(pill_width), Some<Scalar>(pill_height), max_width ? pill_width : Scalar(0), pill_height };
        }
        const auto center = rstd_try(context.measure_child(usize(2), center_limits));
        const auto accessory_width = actions.width + navigation.width;
        Scalar width = search ? accessory_width + center.width + 2 * search_inset +
                                    side_padding * (Scalar(navigation.width != 0) + Scalar(actions.width != 0))
                              : max(title_inset, navigation.width + 2 * side_padding) + center.width + actions.width +
                                    2 * side_padding;
        Scalar extra_height {};
        if (expanded) {
            const auto bottom = rstd_try(
                context.measure_child(usize(3), { reduce(max_width, 2 * title_inset), reduce(max_height, height) }));
            width = max(width, bottom.width + 2 * title_inset);
            extra_height = bottom.height;
        }
        return Ok(Size { limits.max_width.unwrap_or(width + horizontal_insets), vertical_insets + height + extra_height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto left = min(insets.left, size.width);
        const auto top = min(insets.top, size.height);
        const auto width = max(Scalar(0), size.width - left - insets.right);
        const auto height = max(Scalar(0), size.height - top - insets.bottom);
        const auto upper = expanded ? min(height, row_height) : height;
        const auto edge = min(side_padding, width / 2);

        auto navigation = rstd_try(context.desired_child(usize(0)));
        auto actions = rstd_try(context.desired_child(usize(1)));
        auto center = rstd_try(context.desired_child(usize(2)));
        navigation.width = min(navigation.width, width - 2 * edge);
        actions.width = min(actions.width, width - 2 * edge - navigation.width);

        const auto place = [&](usize index, Scalar start, Scalar y, Scalar w, Scalar h) {
            const auto x = right_to_left ? width - start - w : start;
            return context.arrange_child(index, { left + x, top + y, w, h });
        };
        const auto place_side = [&](usize index, Scalar start, Size part) {
            const auto h = min(part.height, upper);
            return place(index, start, (upper - h) / 2, part.width, h);
        };
        rstd_try(place_side(usize(0), edge, navigation));
        rstd_try(place_side(usize(1), width - edge - actions.width, actions));

        const auto range = row_space(width, navigation.width, actions.width, search);
        if (search) {
            center.width = min(search_max_width, range.end - range.start);
            center.height = min(search_height, max(Scalar(0), upper - 2 * side_padding));
            const auto start = (range.start + range.end - center.width) / 2;
            rstd_try(place(usize(2), start, (upper - center.height) / 2, center.width, center.height));
        } else {
            center.width = min(center.width, range.end - range.start);
            center.height = min(center.height, upper);
            const auto ideal = (width - center.width) / 2;
            const auto start = alignment == TopAppBarAlignment::Center
                                   ? min(range.end - center.width, max(range.start, ideal))
                                   : range.start;
            rstd_try(place(usize(2), start, (upper - center.height) / 2, center.width, center.height));
        }
        if (expanded) {
            const auto bottom = rstd_try(context.desired_child(usize(3)));
            const auto inset = min(title_inset, width / 2);
            const auto bottom_width = min(width - 2 * inset, bottom.width);
            const auto start = alignment == TopAppBarAlignment::Center ? (width - bottom_width) / 2 : inset;
            rstd_try(place(usize(3), start, upper, bottom_width, min(height - upper, bottom.height)));
        }
        return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
    }
};

auto label_style(const Theme &theme, TypographyRole role, bool wrap = false) -> TextFormat {
    auto format = theme.typography.get(role).format();
    format.max_lines = wrap ? 0 : 1;
    format.overflow = TextOverflow::Ellipsis;
    return format;
}

auto slot_box(Element content) -> Element {
    return compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}.hit_self(false).build());
}

auto bar_label(ref<str> label, TextFormat format, Color color) -> Element {
    return with_semantics(
        compose::text(label).format(format).color(color).style(NodeStyleBuilder {}.hit_test_visible(false).build()),
        { .role = SemanticsRole::Text, .label = String::make(label) });
}

auto make_title(const Theme &theme, const TopAppBarArgs &slots, const TopAppBarOptions &options,
                VariantMetrics metrics, TitleLayout layout, Scalar opacity, bool active) -> Element {
    const auto wrap = layout.expanded && metrics.flexible;
    const auto add = [&](Vec<Element> &children,
                         ref<str>
                             key,
                         ref<str>
                             label,
                         const OptionalButtonSlot &content,
                         TypographyRole role,
                         Color color) {
        auto format = label_style(theme, role, wrap);
        if (content) {
            children.push(slot_box(content->compose(compose::Key { key }, { color, format, icon_size, side_padding }))
                              .key(compose::Key { key }));
        } else if (!label.is_empty()) {
            if (wrap && options.alignment == TopAppBarAlignment::Center)
                format.alignment = TextAlignment::Center;
            else if (wrap && options.right_to_left)
                format.alignment = TextAlignment::Right;
            layout.aligned_text[children.len().to_primitive()] = format.alignment != TextAlignment::Natural;
            children.push(bar_label(label, format, color).key(compose::Key { key }));
        }
    };
    Vec<Element> children;
    add(children, "title"_str, slots.title, slots.title_content, metrics.title_style, value_or(options.title_color, theme.colors.get(Bar::TitleColor)));
    add(children, "subtitle"_str, slots.subtitle, slots.subtitle_content, metrics.subtitle_style, value_or(options.subtitle_color, theme.colors.get(Bar::SubtitleColor)));

    auto result =
        element(BarNode { layout }, rstd::move(children))
            .style(
                NodeStyleBuilder {}.opacity(opacity).hit_self(false).hit_test_visible(active).enabled(active).build());
    if (!active) {
        SemanticsProperties semantics;
        semantics.exclude_subtree = true;
        result = with_semantics(rstd::move(result), rstd::move(semantics));
    }
    return result;
}

auto make_side(const OptionalButtonSlot &slot, ref<str> key, ButtonContentScope scope) -> Element {
    if (slot)
        return slot_box(provide({ detail::content_color_binding(scope.color) }, slot->compose(compose::Key { key }, scope)));
    return compose::Stack {}.style(NodeStyleBuilder {}.hit_self(false).build());
}

auto mix_color(Color from, Color to, Scalar fraction) -> Color {
    if (fraction == 0)
        return from;
    if (fraction == 1)
        return to;
    const auto channel = [fraction](float a, float b) -> float {
        return float(a + (b - a) * fraction);
    };
    return { channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b), channel(from.a, to.a) };
}

auto make_search(const Theme &theme, const TopAppBarArgs &slots, const TopAppBarOptions &options,
                 Scalar color_fraction) -> Element {
    const auto &colors = theme.colors;
    const auto format = label_style(theme, Small::SearchLabelTextFont);
    const auto color = value_or(options.search_content_color, colors.get(Bar::SearchLabelColor));
    const auto container =
        mix_color(value_or(options.search_container_color, colors.get(Bar::SearchContainerColor)),
                  value_or(options.scrolled_search_container_color, colors.get(Bar::SearchOnScrollContainerColor)),
                  color_fraction);
    const auto custom = slots.search_content.is_some();
    auto content = custom                   ? slot_box(slots.search_content->compose(compose::Key { "search"_str },
                                                                                     { color, format, icon_size, title_inset }))
                   : slots.title.is_empty() ? compose::Stack {}.style(NodeStyleBuilder {}.hit_self(false).build())
                                            : bar_label(slots.title, format, color);
    return element(
               BarNode { SearchPillLayout { theme.shapes.get(Small::SearchContainerShape), custom, options.right_to_left } },
               elements({ rstd::move(content) }))
        .style(NodeStyleBuilder {}
                   .background(container)
                   .horizontal(Alignment::Stretch)
                   .vertical(Alignment::Stretch)
                   .hit_self(false)
                   .build());
}

auto valid_colors(const TopAppBarOptions &options) -> bool {
    for (const auto &color :
         { options.container_color, options.scrolled_container_color, options.navigation_color, options.action_color, options.title_color, options.subtitle_color, options.search_container_color, options.scrolled_search_container_color, options.search_content_color })
        if (color && !color->valid())
            return false;
    return true;
}
} // namespace

auto top_app_bar_collapsed_height(TopAppBarOptions options) -> Scalar {
    return bar_heights(options, false).collapsed + options.insets.top + options.insets.bottom;
}

auto top_app_bar_expanded_height(TopAppBarOptions options, bool has_subtitle) -> Scalar {
    return bar_heights(options, has_subtitle).expanded + options.insets.top + options.insets.bottom;
}

auto top_app_bar_container_color(const ColorScheme &scheme, Scalar scroll_fraction, Option<Color> flat,
                                 Option<Color> scrolled) -> Color {
    const auto progress = min(Scalar(1), max(Scalar(0), scroll_fraction));
    return mix_color(value_or(flat, scheme.get(Bar::ContainerColor)),
                     value_or(scrolled, scheme.get(Bar::OnScrollContainerColor)),
                     color_easing.sample(progress));
}

auto top_app_bar_actions(compose::Key key, Vec<ButtonGroupItem> actions, bool right_to_left)
    -> ButtonSlot {
    auto items = rstd::rc::make_rc<Vec<ButtonGroupItem>>(rstd::move(actions));
    return ButtonSlot {
        [key = rstd::move(key), items, right_to_left] [[vui::compose]] (const ButtonContentScope &) -> Element {
            Vec<ButtonGroupItem> current;
            for (const auto &item : *items)
                current.push(ButtonGroupItem(item));
            return toolbar_actions({
                .key = compose::Key(key),
                .actions = rstd::move(current),
                .right_to_left = right_to_left,
            });
        }
    };
}

auto top_app_bar(TopAppBarArgs slots) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto &options = slots.options;
    const auto has_subtitle = slots.subtitle_content.is_some() || !slots.subtitle.is_empty();
    const auto heights = bar_heights(options, has_subtitle);
    const auto search_height = value_or(options.search_height, default_search_height);
    if (unsigned(options.variant) > unsigned(TopAppBarVariant::Search) ||
        unsigned(options.alignment) > unsigned(TopAppBarAlignment::Center) || !options.insets.valid() ||
        !finite(options.insets.left + options.insets.right) || !finite(heights.collapsed) ||
        !finite(heights.expanded + options.insets.top + options.insets.bottom) || heights.collapsed < 0 ||
        heights.expanded < heights.collapsed || !finite(options.collapse_fraction) ||
        !finite(options.overlap_fraction) || !finite(options.minimum_title_width) || options.minimum_title_width < 0 ||
        !finite(search_height) || search_height < 0 || !valid_colors(options))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = current_theme();
    const auto &colors = theme.colors;
    const auto metrics = variant_metrics(options.variant);
    const auto small_metrics = variant_metrics(TopAppBarVariant::Small);
    const auto two_rows = metrics.two_rows && heights.expanded > heights.collapsed;
    const auto search = options.variant == TopAppBarVariant::Search;
    const auto collapse = min(Scalar(1), max(Scalar(0), options.collapse_fraction));
    const auto overlap = min(Scalar(1), max(Scalar(0), options.overlap_fraction));
    const auto container = top_app_bar_container_color(colors, two_rows ? max(collapse, overlap) : overlap, options.container_color, options.scrolled_container_color);
    const auto side_style = label_style(theme, TypographyRole::LabelLarge);
    const auto navigation_color = colors.get(search ? Bar::SearchLabelColor : Bar::LeadingIconColor);
    auto children = elements({
        make_side(slots.navigation, "navigation"_str, { value_or(options.navigation_color, navigation_color), side_style, icon_size, side_padding }),
        make_side(
            slots.actions,
            "actions"_str,
            { value_or(options.action_color, colors.get(Bar::TrailingIconColor)), side_style, icon_size, side_padding }),
    });

    auto row_height = heights.collapsed;
    if (two_rows) {
        const auto top_active = collapse >= .5;
        children.push(make_title(theme, slots, options, small_metrics, { options.alignment, options.right_to_left, false, false, 0, 0, collapse }, top_title_easing.sample(collapse), top_active));
        children.push(
            make_title(theme, slots, options, metrics, { options.alignment, options.right_to_left, true, metrics.flexible && !options.expanded_height, heights.expanded - heights.collapsed, metrics.bottom_padding, collapse }, 1 - collapse, !top_active));
    } else {
        row_height = heights.expanded - (heights.expanded - heights.collapsed) * collapse;
        if (search)
            children.push(make_search(theme, slots, options, color_easing.sample(overlap)));
        else
            children.push(make_title(theme, slots, options, small_metrics, { options.alignment, options.right_to_left, false, false, 0, 0, collapse }, 1, true));
    }

    return element(BarNode { AppBarLayout { options.insets, options.alignment, row_height, options.right_to_left, search, two_rows, options.minimum_title_width, search_height } },
                   rstd::move(children),
                   source)
        .style(NodeStyleBuilder {}.background(container).horizontal(Alignment::Stretch).hit_self(false).build());
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::top_app_bar>;
