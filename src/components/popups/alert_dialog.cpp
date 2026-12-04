module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.alert_dialog;
import :components.popups.popup_surface;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::DialogTokens;

constexpr Scalar min_width = 280, max_width = 560, window_inset = 16;
constexpr Scalar pane_padding = 24, header_spacing = 16, text_spacing = 24, action_spacing = 8;

template <class Layout> struct DialogElement {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

struct DialogPane {
    Option<Scalar> width;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto preferred_max = width.unwrap_or(max_width);
        const auto maximum = max(limits.min_width, min(preferred_max, limits.max_width.unwrap_or(preferred_max)));
        const auto minimum = min(maximum, max(limits.min_width, width.unwrap_or(min_width)));
        const LayoutConstraints child{Some(Scalar(maximum)), limits.max_height, minimum, limits.min_height};
        Size desired{minimum, limits.min_height};
        for (usize index{}; index < context.child_count(); ++index) {
            const auto part = rstd_try(context.measure_child(index, child));
            desired = {max(part.width, desired.width), max(part.height, desired.height)};
        }
        return Ok(desired);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        for (usize index{}; index < context.child_count(); ++index)
            rstd_try(context.arrange_child(index, {0, 0, size.width, size.height}));
        return Ok(empty{});
    }
};

struct DialogActions {
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const usize confirm_index{}, dismiss_index{1};
        LayoutConstraints child{limits.max_width, limits.max_height};
        const auto confirm = rstd_try(context.measure_child(confirm_index, child));
        if (context.child_count() == usize(1))
            return Ok(confirm);
        auto dismiss = rstd_try(context.measure_child(dismiss_index, child));
        const auto width = confirm.width + action_spacing + dismiss.width;
        if (width <= limits.max_width.unwrap_or(width))
            return Ok(Size{width, max(confirm.height, dismiss.height)});

        auto gap = action_spacing;
        if (limits.max_height) {
            const auto space = max(Scalar(0), *limits.max_height - confirm.height);
            gap = min(gap, space);
            child.max_height = Some(space - gap);
            dismiss = rstd_try(context.measure_child(dismiss_index, child));
        }
        return Ok(Size{max(confirm.width, dismiss.width), confirm.height + gap + dismiss.height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const usize confirm_index{}, dismiss_index{1};
        const auto confirm = rstd_try(context.desired_child(confirm_index));
        const auto confirm_width = min(size.width, confirm.width);
        const auto confirm_height = min(size.height, confirm.height);
        const auto confirm_x = right_to_left ? Scalar(0) : size.width - confirm_width;
        rstd_try(context.arrange_child(confirm_index, {confirm_x, 0, confirm_width, confirm_height}));
        if (context.child_count() == usize(1))
            return Ok(empty{});

        const auto dismiss = rstd_try(context.desired_child(dismiss_index));
        const auto dismiss_width = min(size.width, dismiss.width);
        if (confirm_width + action_spacing + dismiss_width <= size.width) {
            const auto dismiss_x =
                right_to_left ? confirm_width + action_spacing : confirm_x - action_spacing - dismiss_width;
            return context.arrange_child(dismiss_index,
                                         {dismiss_x, 0, dismiss_width, min(size.height, dismiss.height)});
        }
        const auto y = min(size.height, confirm_height + action_spacing);
        const auto x = right_to_left ? Scalar(0) : size.width - dismiss_width;
        return context.arrange_child(dismiss_index, {x, y, dismiss_width, min(size.height - y, dismiss.height)});
    }
};

struct AlertContentLayout {
    usize header_count;
    bool has_icon, right_to_left;

    auto spacing(usize index) const -> Scalar { return index < header_count ? header_spacing : text_spacing; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints child{limits.max_width, limits.max_height};
        const auto actions = context.child_count() - usize(1);
        auto desired = rstd_try(context.measure_child(actions, child));
        for (usize index{}; index < actions; ++index) {
            auto gap = spacing(index);
            if (limits.max_height) {
                const auto space = max(Scalar(0), *limits.max_height - desired.height);
                gap = min(gap, space);
                child.max_height = Some(space - gap);
            }
            const auto part = rstd_try(context.measure_child(index, child));
            desired.width = max(desired.width, part.width);
            desired.height += part.height + gap;
        }
        return Ok(desired);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto actions = context.child_count() - usize(1);
        const auto action_size = rstd_try(context.desired_child(actions));
        const auto bottom = size.height - min(size.height, action_size.height);
        Scalar y{};
        for (usize index{}; index < actions; ++index) {
            const auto part = rstd_try(context.desired_child(index));
            const auto width = min(size.width, part.width);
            const auto space = max(Scalar(0), bottom - y);
            const auto gap = min(spacing(index), space);
            const auto height = min(part.height, space - gap);
            const auto x = has_icon && index < header_count ? (size.width - width) / 2
                           : right_to_left                  ? size.width - width
                                                            : Scalar(0);
            rstd_try(context.arrange_child(index, {x, y, width, height}));
            y += height + gap;
        }
        const auto width = min(size.width, action_size.width);
        return context.arrange_child(actions,
                                     {right_to_left ? 0 : size.width - width, bottom, width, size.height - bottom});
    }
};

auto valid_color(const Option<Color> &color) -> bool { return !color || color->valid(); }

auto slot_box(Element content, ref<str> key) -> Element {
    return compose::Stack{rstd::move(content)}.style(NodeStyleBuilder{}.hit_self(false).build()).key(compose::Key{key});
}
} // namespace

auto basic_alert_dialog(Element content, Action<void(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options, source_location source) -> Element {
    if ((options.width && (!finite(*options.width) || *options.width <= 0)) || !valid_color(options.scrim))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    auto pane = element(DialogElement{DialogPane{options.width}}, elements({rstd::move(content)}), source);
    pane = with_semantics(rstd::move(pane), {.role = SemanticsRole::Dialog, .label = l10n::dialog_label()});
    compose::PopupOptions popup_options;
    if (options.initial_focus)
        popup_options.initial_focus = Some(NodeRef(*options.initial_focus));
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    popup_options.backdrop = options.scrim ? *options.scrim : Color{0, 0, 0, .32f};
    popup_options.content_insets = {window_inset, window_inset, window_inset, window_inset};
    return dialog(
        rstd::move(pane), [on_dismiss_request](PopupCloseReason reason) { on_dismiss_request(reason); },
        rstd::move(popup_options), source);
}

auto alert_dialog(AlertDialogSlots slots, Action<void(PopupCloseReason)> on_dismiss_request,
                  const DialogOptions &options, source_location source) -> Element {
    vui::compose::require(!(slots.text && slots.body), "alert dialog text and body are mutually exclusive"_str, source);
    if (!finite(options.tonal_elevation) || options.tonal_elevation < 0 || !valid_color(options.container_color) ||
        !valid_color(options.icon_color) || !valid_color(options.title_color) || !valid_color(options.text_color))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const auto foreground = [&](Option<Color> color, ColorRole default_color, TypographyRole typography) {
        return DialogContentStyle{color.unwrap_or(theme.colors.get(default_color)),
                                  theme.typography.get(typography).format(), IconSize};
    };
    Vec<Element> children;
    if (slots.icon)
        children.push(slot_box(
            slots.icon->compose(compose::Key{"icon"_str}, foreground(options.icon_color, IconColor, HeadlineFont)),
            "icon"_str));
    if (slots.title)
        children.push(slot_box(slots.title->compose(compose::Key{"title"_str},
                                                    foreground(options.title_color, HeadlineColor, HeadlineFont)),
                               "title"_str));
    const auto header_count = children.len();
    if (slots.text || slots.body) {
        const auto style = foreground(options.text_color, SupportingTextColor, SupportingTextFont);
        if (slots.text) {
            auto content = slots.text->compose(compose::Key{"text"_str}, style);
            children.push(
                scroll_view(slot_box(rstd::move(content), "text-content"_str),
                            {.motion = {.enabled = true}, .viewport_layout = {.fit_width = true, .fit_height = true}})
                    .key(compose::Key{"text"_str}));
        } else {
            children.push(slots.body->compose(compose::Key{"body"_str}, style));
        }
    }

    Vec<Element> actions;
    actions.push(slot_box(rstd::move(slots.confirm), "confirm"_str));
    if (slots.dismiss)
        actions.push(slot_box(rstd::move(*slots.dismiss), "dismiss"_str));
    children.push(element(DialogElement{DialogActions{options.right_to_left}}, rstd::move(actions))
                      .key(compose::Key{"actions"_str}));
    auto content = element(DialogElement{AlertContentLayout{header_count, bool(slots.icon), options.right_to_left}},
                           rstd::move(children))
                       .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).padding(pane_padding).build());
    auto color = options.container_color ? *options.container_color : theme.colors.get(ContainerColor);
    if (color == theme.colors.surface)
        color = surface_color_at_elevation(theme.colors, options.tonal_elevation);
    const auto shape = options.shape ? *options.shape : theme.shapes.get(ContainerShape);
    return basic_alert_dialog(popup_surface(rstd::move(content), shape, color, 0), rstd::move(on_dismiss_request),
                              options, source);
}
} // namespace vui::material3
