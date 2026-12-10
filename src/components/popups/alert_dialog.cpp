module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.alert_dialog;
import :components.popups.dialog_motion;
import :components.popups.popup_surface;
import :components.options;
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
struct NamedAlertDialog {};

constexpr Scalar min_width = 280, max_width = 560, window_inset = 16;
constexpr Scalar action_spacing = 8;

template <class Layout>
struct DialogElement {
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
    bool fit_width;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto preferred_max = width.unwrap_or(max_width);
        auto maximum = max(limits.min_width, min(preferred_max, limits.max_width.unwrap_or(preferred_max)));
        const auto minimum = min(maximum, max(limits.min_width, width.unwrap_or(min_width)));
        if (fit_width && !width) {
            Scalar preferred {};
            for (usize index {}; index < context.child_count(); ++index) {
                const auto natural = rstd_try(context.measure_child(index, { {}, limits.max_height }));
                preferred = max(preferred, natural.width);
            }
            maximum = max(minimum, min(maximum, preferred));
        }
        const LayoutConstraints child { Some(Scalar(maximum)), limits.max_height, minimum, limits.min_height };
        Size desired { minimum, limits.min_height };
        for (usize index {}; index < context.child_count(); ++index) {
            const auto part = rstd_try(context.measure_child(index, child));
            desired = { max(part.width, desired.width), max(part.height, desired.height) };
        }
        return Ok(desired);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        for (usize index {}; index < context.child_count(); ++index)
            rstd_try(context.arrange_child(index, { 0, 0, size.width, size.height }));
        return Ok(empty {});
    }
};

struct AlertContentLayout {
    usize header_count;
    bool center_header, right_to_left;
    Scalar header_spacing, body_spacing;

    auto spacing(usize index) const -> Scalar { return index < header_count ? header_spacing : body_spacing; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints child { limits.max_width, limits.max_height };
        const auto actions = context.child_count() - usize(1);
        auto desired = rstd_try(context.measure_child(actions, child));
        for (usize index {}; index < actions; ++index) {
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
        Scalar y {};
        for (usize index {}; index < actions; ++index) {
            const auto part = rstd_try(context.desired_child(index));
            const auto width = min(size.width, part.width);
            const auto space = max(Scalar(0), bottom - y);
            const auto gap = min(spacing(index), space);
            const auto height = min(part.height, space - gap);
            const auto x = center_header && index < header_count ? (size.width - width) / 2
                           : right_to_left                       ? size.width - width
                                                                 : Scalar(0);
            rstd_try(context.arrange_child(index, { x, y, width, height }));
            y += height + gap;
        }
        const auto width = min(size.width, action_size.width);
        return context.arrange_child(actions,
                                     { right_to_left ? 0 : size.width - width, bottom, width, size.height - bottom });
    }
};

auto valid_color(const Option<Color> &color) -> bool { return !color || color->valid(); }

struct SectionInsets {
    Insets insets;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width = insets.left + insets.right, height = insets.top + insets.bottom;
        const auto trim = [](Scalar value, Scalar padding) {
            return max(Scalar(0), value - padding);
        };
        LayoutConstraints child {
            limits.max_width ? Some(trim(*limits.max_width, width)) : None<Scalar>(),
            limits.max_height ? Some(trim(*limits.max_height, height)) : None<Scalar>(),
            trim(limits.min_width, width),
            trim(limits.min_height, height)
        };
        const auto desired = rstd_try(context.measure_child(usize {}, child));
        return Ok(Size { min(desired.width + width, limits.max_width.unwrap_or(desired.width + width)),
                         min(desired.height + height, limits.max_height.unwrap_or(desired.height + height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto x = min(insets.left, size.width), y = min(insets.top, size.height);
        return context.arrange_child(usize {}, { x, y, max(Scalar(0), size.width - x - insets.right), max(Scalar(0), size.height - y - insets.bottom) });
    }
};

auto section_inset(Element child, Insets insets) -> Element {
    if (insets == Insets {})
        return child;
    return element(DialogElement { SectionInsets { insets } }, elements({ rstd::move(child) }))
        .style(NodeStyleBuilder {}.hit_self(false).build());
}

auto slot_box(Element content, ref<str> key, Insets padding = {}) -> Element {
    return section_inset(compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}.hit_self(false).build()), padding)
        .key(compose::Key { key });
}
auto alert_dialog_pane(Element content, const DialogOptions &options, source_location source) -> Element {
    if ((options.width && (!finite(*options.width) || *options.width <= 0)) || !valid_color(options.scrim))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    auto pane = element(DialogElement { DialogPane { options.width, options.fit_width } }, elements({ rstd::move(content) }), source);
    return with_semantics(rstd::move(pane), { .role = SemanticsRole::Dialog, .label = l10n::dialog_label() });
}

auto alert_popup_options(const DialogOptions &options) -> compose::PopupOptions {
    compose::PopupOptions popup_options;
    if (options.initial_focus)
        popup_options.initial_focus = Some(NodeRef(*options.initial_focus));
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    popup_options.backdrop = options.scrim ? *options.scrim : Color { 0, 0, 0, .32f };
    popup_options.content_insets = { window_inset, window_inset, window_inset, window_inset };
    return popup_options;
}
} // namespace

auto basic_alert_dialog(Element content, Action<void(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options, source_location source) -> Element {
    return basic_alert_dialog(rstd::move(content),
                              Action<ComposeResult<empty>(PopupCloseReason)> { [dismiss = rstd::move(on_dismiss_request)](PopupCloseReason reason) -> ComposeResult<empty> {
                                  dismiss(reason);
                                  return Ok(empty {});
                              } },
                              options,
                              source);
}

auto basic_alert_dialog(Element content, Action<ComposeResult<empty>(PopupCloseReason)> on_dismiss_request,
                        const DialogOptions &options, source_location source) -> Element {
    return animate_dialog(options.open, true, alert_dialog_pane(rstd::move(content), options, source), {}, rstd::move(on_dismiss_request), alert_popup_options(options), source);
}

auto alert_dialog(AlertDialogRequired required, rstd::initializer_list<AlertDialogArg> arguments,
                  source_location source) -> Element {
    AlertDialogSlots slots { .confirm = rstd::move(required.confirm) };
    DialogOptions options;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate AlertDialog option"_str, source);
        switch (tag) {
        case AlertDialogArg::Tag::Dismiss:
            slots.dismiss = Some(Element(argument.as_Dismiss().value));
            break;
        case AlertDialogArg::Tag::Icon:
            slots.icon = Some(DialogSlot(argument.as_Icon().value));
            break;
        case AlertDialogArg::Tag::Title:
            slots.title = Some(DialogSlot(argument.as_Title().value));
            break;
        case AlertDialogArg::Tag::Text:
            slots.text = Some(DialogSlot(argument.as_Text().value));
            break;
        case AlertDialogArg::Tag::Body:
            slots.body = Some(DialogSlot(argument.as_Body().value));
            break;
        case AlertDialogArg::Tag::AuxiliaryAction:
            slots.auxiliary_action = Some(Element(argument.as_AuxiliaryAction().value));
            break;
        case AlertDialogArg::Tag::Overlays:
            slots.overlays = argument.as_Overlays().value.clone();
            break;
        case AlertDialogArg::Tag::Width:
            options.width = Some(Scalar(argument.as_Width().value));
            break;
        case AlertDialogArg::Tag::InitialFocus:
            options.initial_focus = Some(NodeRef(argument.as_InitialFocus().value));
            break;
        case AlertDialogArg::Tag::FitWidth:
            options.fit_width = argument.as_FitWidth().value;
            break;
        case AlertDialogArg::Tag::RightToLeft:
            options.right_to_left = argument.as_RightToLeft().value;
            break;
        case AlertDialogArg::Tag::Open:
            options.open = argument.as_Open().value;
            break;
        }
    }
    return component<NamedAlertDialog>(
        detail::named_call_identity(source),
        [slots = rstd::move(slots), options = rstd::move(options), dismiss = rstd::move(required.on_dismiss_request), source](CompositionContext &) {
            return alert_dialog(rstd::as<rstd::clone::Clone>(slots).clone(), dismiss, options, source);
        },
        source);
}

auto alert_dialog(AlertDialogSlots slots, Action<void(PopupCloseReason)> on_dismiss_request,
                  const DialogOptions &options, source_location source) -> Element {
    vui::compose::require(!(slots.text && slots.body), "alert dialog text and body are mutually exclusive"_str, source);
    const auto &layout = options.layout;
    if (!finite(options.tonal_elevation) || options.tonal_elevation < 0 || !valid_color(options.container_color) ||
        !finite(options.shadow_elevation) || options.shadow_elevation < 0 ||
        !layout.padding.valid() || !layout.header_padding.valid() || !layout.body_padding.valid() ||
        !layout.actions_padding.valid() || !finite(layout.header_spacing) || layout.header_spacing < 0 ||
        !finite(layout.body_spacing) || layout.body_spacing < 0 ||
        !valid_color(options.icon_color) || !valid_color(options.title_color) || !valid_color(options.text_color))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const auto foreground = [&](Option<Color> color, ColorRole default_color, TypographyRole typography) {
        return DialogContentStyle { color.unwrap_or(theme.colors.get(default_color)),
                                    theme.typography.get(typography).format(),
                                    IconSize };
    };
    Vec<Element> children;
    if (slots.icon)
        children.push(slot_box(
            slots.icon->compose(compose::Key { "icon"_str }, foreground(options.icon_color, IconColor, HeadlineFont)),
            "icon"_str,
            layout.header_padding));
    if (slots.title)
        children.push(slot_box(slots.title->compose(compose::Key { "title"_str },
                                                    foreground(options.title_color, HeadlineColor, HeadlineFont)),
                               "title"_str,
                               layout.header_padding));
    const auto header_count = children.len();
    if (slots.text || slots.body) {
        const auto style = foreground(options.text_color, SupportingTextColor, SupportingTextFont);
        if (slots.text) {
            auto content = slots.text->compose(compose::Key { "text"_str }, style);
            auto scroll = scroll_view(slot_box(rstd::move(content), "text-content"_str),
                                      { .motion = { .enabled = true }, .viewport_layout = { .fit_width = true, .fit_height = true } });
            children.push(layout.body_padding == Insets {} ? rstd::move(scroll).key(compose::Key { "text"_str })
                                                           : slot_box(rstd::move(scroll), "text"_str, layout.body_padding));
        } else {
            auto body = slots.body->compose(compose::Key { "body"_str }, style);
            children.push(layout.body_padding == Insets {} ? rstd::move(body)
                                                           : slot_box(rstd::move(body), "body"_str, layout.body_padding));
        }
    }

    Vec<Element> actions;
    actions.push(slot_box(rstd::move(slots.confirm), "confirm"_str));
    if (slots.dismiss)
        actions.push(slot_box(rstd::move(*slots.dismiss), "dismiss"_str));
    if (slots.auxiliary_action)
        actions.push(slot_box(rstd::move(*slots.auxiliary_action), "auxiliary-action"_str));
    auto action_row = flow_row(rstd::move(actions), { .column_spacing = action_spacing, .row_spacing = action_spacing, .right_to_left = options.right_to_left, .row_alignment = Alignment::End, .reverse_items_in_row = true }, source);
    children.push(section_inset(rstd::move(action_row), layout.actions_padding).key(compose::Key { "actions"_str }));
    auto content = section_inset(element(DialogElement { AlertContentLayout { header_count,
                                                                              bool(slots.icon) || layout.center_title,
                                                                              options.right_to_left,
                                                                              layout.header_spacing,
                                                                              layout.body_spacing } },
                                         rstd::move(children)),
                                 layout.padding)
                       .style(NodeStyleBuilder {}.width(options.width).horizontal(Alignment::Stretch).build());
    auto color = options.container_color ? *options.container_color : theme.colors.get(ContainerColor);
    if (color == theme.colors.surface)
        color = surface_color_at_elevation(theme.colors, options.tonal_elevation);
    const auto shape = options.shape ? *options.shape : theme.shapes.get(ContainerShape);
    auto surface = popup_surface(rstd::move(content), shape, color, options.shadow_elevation);
    if (options.width)
        surface = rstd::move(surface).style(NodeStyleBuilder {}.width(*options.width).horizontal(Alignment::Stretch).build());
    auto dismiss = Action<ComposeResult<empty>(PopupCloseReason)> {
        [callback = rstd::move(on_dismiss_request)](PopupCloseReason reason) -> ComposeResult<empty> {
            callback(reason);
            return Ok(empty {});
        }
    };
    return animate_dialog(options.open, true, alert_dialog_pane(rstd::move(surface), options, source), rstd::move(slots.overlays), rstd::move(dismiss), alert_popup_options(options), source);
}
} // namespace vui::material3
