module;
#include <rstd/macro.hpp>

module vui.material3;
import :navigation_bar;
import :button_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::NavigationBarTokens;
using namespace tokens::NavigationBarVerticalItemTokens;
constexpr Scalar item_gap = 8;
constexpr Scalar label_gap = 4;
constexpr float disabled_opacity = .38f;

struct BarGeometry {
    Scalar start, top, width, height, gap, min_item_width, max_item_width;
};

struct NavigationBarLayout {
    Insets insets;
    bool right_to_left;
    NavigationBarArrangement arrangement;

    auto geometry(Size size, Scalar count) const -> BarGeometry {
        const auto start = min(insets.left, size.width);
        const auto end = min(insets.right, size.width - start);
        const auto top = min(insets.top, size.height);
        const auto bottom = min(insets.bottom, size.height - top);
        const auto width = size.width - start - end;
        const auto gap = count > 1 ? min(item_gap, width / count) : Scalar(0);
        const auto spacing = gap * (count - 1);
        const auto fraction = arrangement == NavigationBarArrangement::Centered ? min(Scalar(1), (count + 3) / 10) : 1;
        return {start, top, width, size.height - top - bottom, gap,
                max(Scalar(0), (width * fraction - spacing) / count), (width - spacing) / count};
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto preferred_height = navigation_bar_height(insets);
        const auto height = min(preferred_height, limits.max_height.unwrap_or(preferred_height));
        const auto count = context.child_count();
        if (count == usize())
            return Ok(Size{limits.max_width.unwrap_or(limits.min_width), height});
        const auto columns = Scalar(count.to_primitive());
        const auto bounds = geometry({limits.max_width.unwrap_or(0), height}, columns);
        const auto max_width = limits.max_width ? Some(Scalar(bounds.max_item_width)) : None<Scalar>();
        LayoutConstraints child{max_width, Some(Scalar(bounds.height)), max_width ? bounds.min_item_width : Scalar(0),
                                bounds.height};
        Scalar largest{};
        for (usize index{}; index < count; ++index) {
            const auto desired = rstd_try(context.measure_child(index, child));
            largest = max(largest, desired.width);
        }
        const auto natural = insets.left + insets.right + largest * columns + item_gap * (columns - 1);
        return Ok(Size{limits.max_width.unwrap_or(max(limits.min_width, natural)), height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto count = context.child_count();
        if (count == usize()) return Ok(empty{});
        const auto bounds = geometry(size, Scalar(count.to_primitive()));
        auto item_width = [&](usize index) -> Result<Scalar, UiError> {
            if (bounds.min_item_width == bounds.max_item_width) return Ok(Scalar(bounds.max_item_width));
            const auto desired = rstd_try(context.desired_child(index));
            return Ok(min(bounds.max_item_width, max(bounds.min_item_width, desired.width)));
        };
        Scalar occupied = bounds.gap * Scalar((count - usize(1)).to_primitive());
        for (usize index{}; index < count; ++index) {
            occupied += rstd_try(item_width(index));
        }
        auto edge = bounds.start + (bounds.width + (right_to_left ? occupied : -occupied)) / 2;
        for (usize index{}; index < count; ++index) {
            const auto width = rstd_try(item_width(index));
            if (right_to_left) edge -= width;
            const Rect slot{edge, bounds.top, width, bounds.height};
            rstd_try(context.place_child(index, {slot, {width, bounds.height}, {}}));
            edge += right_to_left ? -bounds.gap : width + bounds.gap;
        }
        return Ok(empty{});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node = previous ? context.edit().existing(*previous)
                                   : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto disabled(Color color) -> Color {
    return color.modulate({disabled_opacity, disabled_opacity, disabled_opacity, disabled_opacity});
}
} // namespace

auto navigation_bar_height(Insets insets) -> Scalar {
    return TallContainerHeight + insets.top + insets.bottom;
}

auto navigation_bar(Vec<Element> items, NavigationBarOptions options, source_location source)
    -> ComposeResult<Element> {
    const auto elevation = options.tonal_elevation.unwrap_or(ContainerElevation);
    if (!options.insets.valid() || !finite(options.insets.left + options.insets.right) ||
        !finite(navigation_bar_height(options.insets)) || !finite(elevation) || elevation < 0 ||
        (options.container_color && !options.container_color->valid()) || items.len() > usize(~Index{}) ||
        unsigned(options.arrangement) > unsigned(NavigationBarArrangement::Centered))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = rstd_try(current_theme());
    const auto color = options.container_color.unwrap_or(theme.colors.get(ContainerColor));
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection{Some(Index(1)), Some(Index(items.len().to_primitive())), true});
    auto bar = element(NavigationBarLayout{options.insets, options.right_to_left, options.arrangement},
        rstd::move(items), source)
        .style(NodeStyleBuilder{}.background(color == theme.colors.surface
                   ? surface_color_at_elevation(theme.colors, elevation) : color)
            .horizontal(Alignment::Stretch).hit_self(false).build());
    return Ok(with_semantics(rstd::move(bar), rstd::move(semantics)));
}

auto navigation_bar_item(ref<str> label, ButtonSlot icon, bool selected, ClickAction activated,
                         NavigationBarItemOptions options, source_location source) -> ComposeResult<Element> {
    const auto theme = rstd_try(current_theme());
    const auto &colors = theme.colors;
    const auto icon_color = colors.get(selected ? ItemActiveIconColor : ItemInactiveIconColor);
    const auto label_color = colors.get(selected ? ItemActiveLabelTextColor : ItemInactiveLabelTextColor);
    auto format = theme.typography.get(LabelTextFont).format();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    const auto indicator = selected ? colors.get(ItemActiveIndicatorColor) : Color{0, 0, 0, 0};
    const auto centered = NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center)
        .hit_test_visible(false).build();
    const ButtonContentScope icon_scope{options.enabled ? icon_color : disabled(colors.get(ItemInactiveIconColor)),
                                       format, ItemIconSize, label_gap};
    auto glyph = stack({icon(icon_scope)}).style(NodeStyleBuilder{}.width(ItemIconSize).height(ItemIconSize)
        .horizontal(Alignment::Center).vertical(Alignment::Center).hit_test_visible(false).build());
    Vec<Element> content;
    content.push(stack({rstd::move(glyph)})
        .style(NodeStyleBuilder{}.width(ActiveIndicatorWidth).height(ActiveIndicatorHeight)
            .horizontal(Alignment::Center).hit_test_visible(false).build()));
    if (!label.is_empty() && (options.always_show_label || selected)) {
        const auto color = options.enabled ? label_color : disabled(colors.get(ItemInactiveLabelTextColor));
        auto caption = options.label_content ? (*options.label_content)({color, format, ItemIconSize, label_gap})
                                             : text(label).format(format).color(color);
        content.push(stack({rstd::move(caption)}).style(centered));
    }
    auto face = with_semantics(column(rstd::move(content)).style(centered).gap(label_gap), {.exclude_subtree = true});
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = ActiveIndicatorWidth;
    style.container_height = TallContainerHeight;
    style.content_padding = {0, 0, 0, 0};
    style.content = colors.get(ItemInactiveIconColor);
    style.container = indicator;
    style.disabled_container = indicator;
    const auto shape = ButtonShape::rounded(ActiveIndicatorHeight / 2);
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, {shape, shape}, theme.motion,
        {.enabled = options.enabled, .indication = {.focus = ButtonFocusIndication::InsetRing}}, source, true,
        {}, {}, Alignment::Center, Some(Size{ActiveIndicatorWidth, ActiveIndicatorHeight}));
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::RadioButton;
    semantics.label = String::make(label);
    semantics.checked = Some(bool(selected));
    return Ok(with_semantics(rstd::move(item), rstd::move(semantics)));
}
}
