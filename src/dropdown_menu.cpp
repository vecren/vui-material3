module;
#include <rstd/macro.hpp>

module vui.material3;
import :dropdown_menu;
import :button_surface;
import :popup_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens;
constexpr Scalar menu_min_width = 112;
constexpr Scalar menu_max_width = 280;
constexpr Scalar menu_vertical_margin = 48;
constexpr Scalar menu_vertical_padding = 8;
constexpr Scalar item_height = 48;
constexpr Scalar item_padding = 12;

auto menu_coordinate(slice<Scalar> candidates, Scalar start, Scalar extent, Scalar size, Scalar margin, Scalar offset)
    -> Scalar {
    const auto space = extent - size;
    if (space < 2 * margin)
        return start + space / 2;
    const auto low = start + margin;
    const auto high = start + space - margin;
    for (auto candidate : candidates)
        if (const auto origin = candidate + offset; origin >= low && origin <= high)
            return origin;
    return min(high, max(low, candidates[candidates.len() - usize(1)] + offset));
}

auto menu_position(Rect anchor, Rect area, Size content, Point offset, bool rtl, bool align_end) -> Point {
    const auto left = anchor.x;
    const auto right = anchor.x + anchor.width - content.width;
    const auto prefer_right = rtl != align_end;
    const auto near_left = anchor.x + anchor.width / 2 < area.x + area.width / 2;
    const Scalar horizontal[]{prefer_right ? right : left, prefer_right ? left : right,
        near_left ? area.x : area.x + area.width - content.width};
    const auto near_top = anchor.y + anchor.height / 2 < area.y + area.height / 2;
    const Scalar vertical[]{anchor.y + anchor.height, anchor.y - content.height, anchor.y - content.height / 2,
        near_top ? area.y : area.y + area.height - content.height};
    return {menu_coordinate(slice<Scalar>::from_array(horizontal), area.x, area.width, content.width, 0,
                rtl ? -offset.x : offset.x),
            menu_coordinate(slice<Scalar>::from_array(vertical), area.y, area.height, content.height,
                menu_vertical_margin, offset.y)};
}

struct MenuRowLayout {
    bool leading, trailing, rtl;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints remaining{limits.max_width, limits.max_height};
        Size total;
        for (usize i(1); i < context.child_count(); ++i) {
            const auto icon = rstd_try(context.measure_child(i, remaining));
            const auto width = icon.width + item_padding;
            const auto used = remaining.max_width ? min(*remaining.max_width, width) : width;
            if (remaining.max_width)
                remaining.max_width = Some(Scalar(*remaining.max_width - used));
            total.width += used;
            total.height = max(total.height, icon.height);
        }
        const auto label = rstd_try(context.measure_child(usize(), remaining));
        return Ok(Size{total.width + label.width, max(total.height, label.height)});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Scalar start{}, end = size.width;
        auto place = [&](usize index, Scalar x, Scalar width) -> Result<empty, UiError> {
            return context.arrange_child(index, {rtl ? size.width - x - width : x, 0, width, size.height});
        };
        usize index(1);
        if (leading) {
            const auto icon = rstd_try(context.desired_child(index));
            const auto width = min(end, icon.width);
            rstd_try(place(index, 0, width));
            start = min(end, width + item_padding);
            ++index;
        }
        if (trailing) {
            const auto icon = rstd_try(context.desired_child(index));
            const auto width = min(end - start, icon.width);
            rstd_try(place(index, end - width, width));
            end = max(start, end - width - item_padding);
        }
        return place(usize(), start, end - start);
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node = previous ? context.edit().existing(*previous)
                                   : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto opacity(Color color, float value) -> Color {
    return color.modulate({value, value, value, value});
}

auto menu_icon(const ButtonSlot &slot, ButtonContentScope scope, Color color, Scalar size) -> Element {
    scope.color = color;
    scope.icon_size = size;
    return stack({slot(scope)}).style(NodeStyleBuilder{}.min_width(size).min_height(size)
        .vertical(Alignment::Center).hit_test_visible(false).build());
}
} // namespace

auto dropdown_menu_content(Vec<Element> items, DropdownMenuOptions options, source_location source)
    -> ComposeResult<Element> {
    const auto theme = rstd_try(current_theme());
    const auto color = options.container_color.unwrap_or(theme.colors.get(MenuTokens::ContainerColor));
    const auto shape = options.shape.unwrap_or(theme.shapes.get(MenuTokens::ContainerShape));
    const auto elevation = options.shadow_elevation.unwrap_or(MenuTokens::ContainerElevation);
    if (!color.valid() || !finite(elevation) || elevation < 0 ||
        (options.border && (!options.border->color.valid() || !finite(options.border->width) || options.border->width < 0)) ||
        (options.max_height && (!finite(*options.max_height) || *options.max_height <= 0)))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    auto padding = native(LayoutKind::Leaf).style(NodeStyleBuilder{}.height(menu_vertical_padding)
        .hit_test_visible(false).build());
    const auto fill = NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build();
    auto entries = column(rstd::move(items)).style(fill);
    auto content = column({padding, rstd::move(entries), rstd::move(padding)}).style(fill);
    auto scroll = scroll_view(rstd::move(content),
        {.motion = {.enabled = true}, .viewport_layout = {.fit_width = true, .fit_height = true}}, source)
        .style(NodeStyleBuilder{}.min_width(menu_min_width).max_width(menu_max_width)
            .max_height(options.max_height).build());
    return Ok(popup_surface(rstd::move(scroll), shape, color, elevation, rstd::move(options.border)));
}

auto dropdown_menu(NodeRef anchor, Vec<Element> items, Action<void(PopupCloseReason)> on_dismiss_request,
                   DropdownMenuOptions options, source_location source) -> ComposeResult<Element> {
    if (!finite(options.offset.x) || !finite(options.offset.y))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    compose::PopupOptions popup_options;
    popup_options.backdrop = {0, 0, 0, 0};
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    popup_options.placement = Some(PopupPlacement{rstd::move(anchor),
        Action<Point(Rect, Rect, Size)>{[offset = options.offset, rtl = options.right_to_left, end = options.align_end]
            (Rect bounds, Rect area, Size size) { return menu_position(bounds, area, size, offset, rtl, end); }}});
    auto menu = rstd_try(dropdown_menu_content(rstd::move(items), rstd::move(options), source));
    return Ok(popup(rstd::move(menu), rstd::move(on_dismiss_request), rstd::move(popup_options), source));
}

auto dropdown_menu_item(ButtonSlots slots, ClickAction clicked, DropdownMenuItemOptions options, source_location source)
    -> ComposeResult<Element> {
    using namespace ListTokens;
    const auto theme = rstd_try(current_theme());
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = theme.colors.get(ItemLabelTextColor);
    style.disabled_content = opacity(theme.colors.get(ItemDisabledLabelTextColor), ItemDisabledLabelTextOpacity);
    style.content_padding = {item_padding, 0, item_padding, 0};
    style.container_height = item_height;
    style.minimum_width = menu_min_width;

    const auto label_align = options.right_to_left ? Alignment::End : Alignment::Start;
    const ButtonContentScope scope{options.enabled ? style.content : style.disabled_content,
        theme.typography.get(TypographyRole::LabelLarge).format(), ItemLeadingIconSize, item_padding};
    auto label = slots.content ? (*slots.content)(scope)
        : text(slots.label).format(scope.text_style).color(scope.color)
              .style(NodeStyleBuilder{}.horizontal(label_align).vertical(Alignment::Center)
                  .hit_test_visible(false).build());
    Vec<Element> parts;
    parts.push(rstd::move(label).key(compose::Key{"label"_str}));
    if (slots.leading) {
        const auto color = options.enabled ? theme.colors.get(ItemLeadingIconColor)
            : opacity(theme.colors.get(ItemDisabledLeadingIconColor), ItemDisabledLeadingIconOpacity);
        parts.push(menu_icon(*slots.leading, scope, color, ItemLeadingIconSize).key(compose::Key{"leading"_str}));
    }
    if (slots.trailing) {
        const auto color = options.enabled ? theme.colors.get(ItemTrailingIconColor)
            : opacity(theme.colors.get(ItemDisabledTrailingIconColor), ItemDisabledTrailingIconOpacity);
        parts.push(menu_icon(*slots.trailing, scope, color, ItemTrailingIconSize).key(compose::Key{"trailing"_str}));
    }
    auto content = element(MenuRowLayout{bool(slots.leading), bool(slots.trailing), options.right_to_left},
        rstd::move(parts), source)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Center).hit_self(false).build());
    auto semantics = Button::default_semantics();
    semantics.label = String::make(slots.label);
    if (options.checked) {
        semantics.role = SemanticsRole::Checkbox;
        semantics.checked = options.checked;
    }
    const auto shape = ButtonShape::rounded(0);
    auto item = button_surface(rstd::move(content), rstd::move(clicked), style, {shape, shape}, theme.motion,
        {.enabled = options.enabled, .right_to_left = options.right_to_left}, source, false, {}, {}, Alignment::Stretch)
        .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).enabled(options.enabled).build());
    return Ok(with_semantics(rstd::move(item), rstd::move(semantics)));
}
} // namespace vui::material3
