module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.snackbar;
import :components.popups.popup_surface;
import :components.popups.tooltip_host;
import :components.buttons.icon_button;
import :icons.vector_icons;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::SnackbarTokens;

constexpr Scalar max_width = 600;
constexpr Scalar content_inset = 16, action_end_inset = 8, text_gap = 8;
constexpr Scalar text_padding = 14, action_bottom_inset = 4;

struct SnackbarLayout {
    bool has_action, has_dismiss, action_on_new_line, right_to_left;

    auto action_start(Scalar width) const -> Scalar { return min(width, content_inset); }
    auto action_end(Scalar width) const -> Scalar {
        return width - min(width - action_start(width), has_dismiss ? Scalar(0) : action_end_inset);
    }
    auto text_width(Scalar width, Scalar actions_start) const -> Scalar {
        const auto end = action_on_new_line ? width : actions_start;
        const auto gap = action_on_new_line ? content_inset : has_dismiss ? Scalar(0) : text_gap;
        return max(Scalar(0), end - action_start(width) - gap);
    }
    auto dismiss_index() const -> usize { return has_action ? usize(2) : usize(1); }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width = max(limits.min_width, min(max_width, limits.max_width.unwrap_or(max_width)));
        auto end = action_end(width);
        const auto start = action_start(width);
        const auto button_limit = [&](Scalar available) -> LayoutConstraints {
            return {Some(Scalar(available)), limits.max_height};
        };
        Size dismiss, action;
        if (has_dismiss) {
            dismiss = rstd_try(context.measure_child(dismiss_index(), button_limit(end - start)));
            end -= dismiss.width;
        }
        if (has_action) {
            action = rstd_try(context.measure_child(usize(1), button_limit(end - start)));
            end -= action.width;
        }
        const auto controls_height = max(action.height, dismiss.height);
        const auto control_row = action_on_new_line ? controls_height + action_bottom_inset : 0;
        const auto text_height = limits.max_height
                                     ? Some(max(Scalar(0), *limits.max_height - 2 * text_padding - control_row))
                                     : None<Scalar>();
        const auto message = rstd_try(context.measure_child(usize(), {Some(text_width(width, end)), text_height}));
        const auto height = max(ContainerHeight, max(controls_height, message.height + 2 * text_padding + control_row));
        return Ok(Size{width, max(limits.min_height, min(height, limits.max_height.unwrap_or(height)))});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto place = [&](usize index, Scalar x, Scalar y, Size extent) {
            return context.arrange_child(
                index, {right_to_left ? size.width - x - extent.width : x, y, extent.width, extent.height});
        };
        auto end = action_end(size.width);
        const auto start = action_start(size.width);
        Size dismiss, action;
        if (has_dismiss)
            dismiss = rstd_try(context.desired_child(dismiss_index()));
        if (has_action)
            action = rstd_try(context.desired_child(usize(1)));
        const auto bottom = action_on_new_line ? size.height - min(size.height, action_bottom_inset) : size.height;
        const auto row_height = action_on_new_line ? min(bottom, max(action.height, dismiss.height)) : bottom;
        const auto row_top = bottom - row_height;
        const auto place_control = [&](usize index, Size extent) {
            extent = {min(extent.width, end - start), min(extent.height, row_height)};
            end -= extent.width;
            return place(index, end, row_top + (row_height - extent.height) / 2, extent);
        };
        if (has_dismiss)
            rstd_try(place_control(dismiss_index(), dismiss));
        if (has_action)
            rstd_try(place_control(usize(1), action));

        auto message = rstd_try(context.desired_child(usize()));
        const auto message_space = action_on_new_line ? row_top : size.height;
        message = {min(message.width, text_width(size.width, end)), min(message.height, message_space)};
        const auto y = action_on_new_line ? min(text_padding, message_space - message.height)
                                          : (message_space - message.height) / 2;
        return place(usize(), start, y, message);
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

constexpr PathCommand close_path[]{
    {PathVerb::Move, {19, 6.41}},
    {PathVerb::Line, {17.59, 5}},
    {PathVerb::Line, {12, 10.59}},
    {PathVerb::Line, {6.41, 5}},
    {PathVerb::Line, {5, 6.41}},
    {PathVerb::Line, {10.59, 12}},
    {PathVerb::Line, {5, 17.59}},
    {PathVerb::Line, {6.41, 19}},
    {PathVerb::Line, {12, 13.41}},
    {PathVerb::Line, {17.59, 19}},
    {PathVerb::Line, {19, 17.59}},
    {PathVerb::Line, {13.41, 12}},
    {PathVerb::Close},
};
constexpr IconPathSegment close_icon[]{{0, slice<PathCommand>::from_array(close_path), {}}};

auto slot(Element content, ref<str> key) -> Element {
    return compose::Stack{rstd::move(content)}.style(NodeStyleBuilder{}.hit_self(false).build()).key(compose::Key{key});
}

auto snackbar_face(SnackbarSlots slots, SnackbarOptions options, const Theme &theme, source_location source)
    -> Element {
    const auto color = options.container_color.unwrap_or(theme.colors.get(ContainerColor));
    const auto shape = options.shape.unwrap_or(theme.shapes.get(ContainerShape));
    if (!color.valid() || !shape.resolve({0, 0, max_width, ContainerHeight}, options.right_to_left).valid())
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto has_action = slots.action.is_some(), has_dismiss = slots.dismiss.is_some();
    Vec<Element> children;
    children.push(slot(rstd::move(slots.content), "message"_str));
    if (has_action)
        children.push(slot(slots.action.unwrap(), "action"_str));
    if (has_dismiss)
        children.push(slot(slots.dismiss.unwrap(), "dismiss"_str));
    auto content = element(SnackbarLayout{has_action, has_dismiss, options.action_on_new_line && has_action,
                                          options.right_to_left},
                           rstd::move(children), source)
                       .style(NodeStyleBuilder{}.hit_self(false).build());
    return popup_surface(rstd::move(content), shape, color, ContainerElevation, {}, options.right_to_left)
        .style(NodeStyleBuilder{}.max_width(max_width).horizontal(Alignment::Center).hit_self(false).build());
}
} // namespace

auto snackbar(SnackbarSlots slots, SnackbarOptions options, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    return snackbar_face(rstd::move(slots), options, theme, source);
}

auto snackbar(const SnackbarData &data, SnackbarOptions options, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto color = options.content_color.unwrap_or(theme.colors.get(SupportingTextColor));
    const auto action_color = options.action_color.unwrap_or(theme.colors.get(ActionLabelTextColor));
    const auto dismiss_color = options.dismiss_color.unwrap_or(theme.colors.get(IconColor));
    if (!color.valid() || !action_color.valid() || !dismiss_color.valid())
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    auto format = theme.typography.get(SupportingTextFont).format();
    if (options.right_to_left)
        format.direction = TextDirection::RightToLeft;
    format.alignment = TextAlignment::Start;
    const auto message = data.request.message_content ? Some((*data.request.message_content)()) : None<String>();
    SnackbarSlots slots{text(message ? message->as_str() : data.request.message.as_str())
                            .format(format)
                            .color(color)
                            .style(NodeStyleBuilder{}.hit_test_visible(false).build())};
    if (data.request.action_label) {
        auto style = button_style(theme, ButtonVariant::Text);
        style.content = action_color;
        auto label_format = theme.typography.get(ActionLabelTextFont).format();
        label_format.max_lines = 1;
        label_format.overflow = TextOverflow::Ellipsis;
        slots.action = Some(button(data.request.action_label->clone(), data.perform_action,
                                   {.variant = ButtonVariant::Text,
                                    .style = Some(style),
                                    .label_format = Some(TextFormatValue(label_format)),
                                    .right_to_left = options.right_to_left}));
    }
    if (data.request.with_dismiss_action) {
        auto style = icon_button_style(theme);
        style.content = dismiss_color;
        auto close = icon_button(
            l10n::snackbar_dismiss_label(), ButtonSlot{[](const ButtonContentScope &scope) {
                return vui::compose::require(
                    symbol(VectorIcon{slice<IconPathSegment>::from_array(close_icon)}, IconSize, scope.color),
                    [](UiError error) { return ComposeError(ComposeStage::Evaluation, Some(error)); });
            }},
            data.dismiss, {.style = Some(style), .right_to_left = options.right_to_left});
        auto described = tooltip_box(
            rstd::move(close),
            TooltipContent{[rtl = options.right_to_left] [[vui::compose]] (const TooltipScope &) -> Element {
                return plain_tooltip(l10n::snackbar_dismiss_label(), {.right_to_left = rtl});
            }},
            {.right_to_left = options.right_to_left});
        slots.dismiss = Some(rstd::move(described));
    }
    options.action_on_new_line |= data.request.action_on_new_line;
    return snackbar_face(rstd::move(slots), options, theme, source);
}
} // namespace vui::material3
