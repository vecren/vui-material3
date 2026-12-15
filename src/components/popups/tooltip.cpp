module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.tooltip;
import :components.popups.popup_surface;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
namespace Plain = tokens::PlainTooltipTokens;
namespace Rich = tokens::RichTooltipTokens;

constexpr Scalar plain_max_width = 200;
constexpr Scalar rich_max_width = 320;
constexpr Scalar rich_horizontal_padding = 16;
constexpr Scalar title_top = 12, supporting_top = 8, supporting_bottom = 16;
constexpr Scalar action_row_min_height = 36, action_bottom = 8;

struct TooltipLayout {
    Scalar horizontal_padding;
    bool right_to_left {}, has_title {}, has_action {};

    auto before(usize index) const -> Scalar {
        if (has_title && index == usize())
            return title_top;
        if (index == usize(has_title ? 1 : 0))
            return has_title || has_action ? supporting_top : Plain::PaddingVertical;
        return 0;
    }

    auto after(usize index) const -> Scalar {
        if (index == usize(has_title ? 1 : 0))
            return has_title || has_action ? supporting_bottom : Plain::PaddingVertical;
        return action_at(index) ? action_bottom : 0;
    }

    auto action_at(usize index) const -> bool { return has_action && index == usize(has_title ? 2 : 1); }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto inner_width =
            limits.max_width ? Some(max(Scalar(0), *limits.max_width - 2 * horizontal_padding)) : None<Scalar>();
        const auto count = context.child_count();
        Scalar padding_height {};
        for (usize index {}; index < count; ++index)
            padding_height += before(index) + after(index);

        Size desired { 0, padding_height };
        for (usize index {}; index < count; ++index) {
            const auto inner_height =
                limits.max_height ? Some(max(Scalar(0), *limits.max_height - desired.height)) : None<Scalar>();
            const auto child = rstd_try(context.measure_child(index, { inner_width, inner_height }));
            desired.width = max(desired.width, child.width);
            desired.height +=
                action_at(index) ? max(child.height, action_row_min_height - action_bottom) : child.height;
        }
        desired.width += 2 * horizontal_padding;
        return Ok(Size { min(desired.width, limits.max_width.unwrap_or(desired.width)),
                         min(desired.height, limits.max_height.unwrap_or(desired.height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto inset = min(horizontal_padding, size.width / 2);
        const auto width = size.width - 2 * inset;
        Scalar y {};
        for (usize index {}; index < context.child_count(); ++index) {
            const auto desired = rstd_try(context.desired_child(index));
            const auto child_width = min(width, desired.width);
            y = min(size.height, y + before(index));
            const auto child_height = min(size.height - y, desired.height);
            const auto x = right_to_left ? size.width - inset - child_width : inset;
            rstd_try(context.arrange_child(index, { x, y, child_width, child_height }));
            y = min(size.height, y + child_height + after(index));
        }
        return Ok(empty {});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto tooltip_text(Element content, const Typography &typography, TypographyRole role, Color color, bool right_to_left)
    -> Element {
    if (content.data().text.is_none())
        return content;
    auto format = typography.get(role).format();
    if (right_to_left)
        format.direction = TextDirection::RightToLeft;
    return rstd::move(content).format(format).color(color);
}

auto surface(Element content, const Theme &theme, TooltipStyle style, ShapeRole shape_role, ColorRole container_role,
             Scalar max_width, Scalar shadow_elevation, source_location source) -> Element {
    const auto color = style.container_color.unwrap_or(theme.colors.get(container_role));
    const auto shape = style.shape.unwrap_or(theme.shapes.get(shape_role));
    const auto elevation = style.shadow_elevation.unwrap_or(shadow_elevation);
    if (!color.valid() || !shape.resolve({ 0, 0, max_width, Plain::MinHeight }, style.right_to_left).valid() ||
        !finite(elevation) || elevation < 0)
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    return popup_surface(rstd::move(content), shape, color, elevation, {}, style.right_to_left)
        .style(NodeStyleBuilder {}.min_width(Plain::MinWidth).min_height(Plain::MinHeight).max_width(max_width).build());
}
} // namespace

auto tooltip_position(Rect anchor, Rect available, Size content, TooltipOptions options) -> Point {
    auto placement = options.placement;
    if (placement == TooltipPlacement::Start)
        placement = options.right_to_left ? TooltipPlacement::Right : TooltipPlacement::Left;
    if (placement == TooltipPlacement::End)
        placement = options.right_to_left ? TooltipPlacement::Left : TooltipPlacement::Right;

    const auto left = anchor.x - content.width - options.gap;
    const auto right = anchor.x + anchor.width + options.gap;
    const auto above = anchor.y - content.height - options.gap;
    const auto below = anchor.y + anchor.height + options.gap;
    const auto max_x = available.x + max(Scalar(0), available.width - content.width);
    const auto max_y = available.y + max(Scalar(0), available.height - content.height);
    auto x = anchor.x + (anchor.width - content.width) / 2;
    auto y = anchor.y + (anchor.height - content.height) / 2;

    switch (placement) {
    case TooltipPlacement::Left:
        x = left >= available.x ? left : right;
        break;
    case TooltipPlacement::Right:
        x = right <= max_x ? right : left;
        break;
    case TooltipPlacement::Below:
        y = below <= max_y ? below : above;
        break;
    default:
        y = above >= available.y ? above : below;
        break;
    }
    return { min(max(x, available.x), max_x), min(max(y, available.y), max_y) };
}

auto plain_tooltip(PlainTooltipArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &[label, style] = args;
    const auto theme = current_theme();
    const auto text_color = style.content_color.unwrap_or(theme.colors.get(Plain::SupportingTextColor));
    if (!text_color.valid())
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    auto text = tooltip_text(compose::text(label.as_str(), source), theme.typography, Plain::SupportingTextType, text_color, style.right_to_left);
    auto content = element(TooltipLayout { Plain::PaddingHorizontal, style.right_to_left }, elements({ text }), source)
                       .style(NodeStyleBuilder {}.hit_self(false).build());
    return surface(rstd::move(content), theme, style, Plain::ContainerShape, Plain::ContainerColor, plain_max_width, 0, source);
}

auto rich_tooltip(RichTooltipArgs slots) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &style = slots.style;
    const auto theme = current_theme();
    const auto content_color = style.content_color.unwrap_or(theme.colors.get(Rich::SupportingTextColor));
    const auto title_color = style.title_color.unwrap_or(theme.colors.get(Rich::SubheadColor));
    if (!content_color.valid() || !title_color.valid())
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto rtl = style.right_to_left;
    const auto has_title = slots.title.is_some();
    const auto has_action = slots.action.is_some();
    Vec<Element> children;
    if (has_title)
        children.push(tooltip_text(slots.title->compose(compose::Key { "title"_str }, source),
                                   theme.typography,
                                   Rich::SubheadFont,
                                   title_color,
                                   rtl));
    children.push(tooltip_text(slots.content.compose(compose::Key { "content"_str }, source),
                               theme.typography,
                               Rich::SupportingTextFont,
                               content_color,
                               rtl));
    if (has_action)
        children.push(tooltip_text(slots.action->compose(compose::Key { "action"_str }, source),
                                   theme.typography,
                                   Rich::ActionLabelTextFont,
                                   theme.colors.get(Rich::ActionLabelTextColor),
                                   rtl));
    auto content =
        element(TooltipLayout { rich_horizontal_padding, rtl, has_title, has_action }, rstd::move(children), source)
            .style(NodeStyleBuilder {}.hit_self(false).build());
    return surface(rstd::move(content), theme, style, Rich::ContainerShape, Rich::ContainerColor, rich_max_width, Rich::ContainerElevation, source);
}
} // namespace vui::material3

template struct vui::compose::compiler::NamedCall<&vui::material3::plain_tooltip>;
