module vui.material3;
import :components.navigation.window_title_bar;
import :components.buttons.button;
import :components.popups.tooltip_host;
import :components.popups.tooltip;
import :icons.vector_icons;
import :l10n.messages;
import vui.compose.window_caption;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
constexpr Scalar button_width = 36;
constexpr Scalar button_height = 28;
constexpr Scalar inset = 8;
constexpr Scalar button_gap = 2;
constexpr WindowTitleBarIconButtonOptions caption_button_options {
    .container = { button_width, button_height }, .icon_size = 16, .radius = 6
};
constexpr WindowTitleBarIconButtonOptions app_button_options {};

constexpr PathCommand minimize_path[] {
    { PathVerb::Move, { 4, 11 } },
    { PathVerb::Line, { 20, 11 } },
    { PathVerb::Line, { 20, 13 } },
    { PathVerb::Line, { 4, 13 } },
    { PathVerb::Close },
};
constexpr PathCommand maximize_path[] {
    { PathVerb::Move, { 4, 4 } },
    { PathVerb::Line, { 20, 4 } },
    { PathVerb::Line, { 20, 20 } },
    { PathVerb::Line, { 4, 20 } },
    { PathVerb::Close },
    { PathVerb::Move, { 6, 6 } },
    { PathVerb::Line, { 6, 18 } },
    { PathVerb::Line, { 18, 18 } },
    { PathVerb::Line, { 18, 6 } },
    { PathVerb::Close },
};
constexpr PathCommand restore_path[] {
    { PathVerb::Move, { 7, 3 } },
    { PathVerb::Line, { 21, 3 } },
    { PathVerb::Line, { 21, 17 } },
    { PathVerb::Line, { 19, 17 } },
    { PathVerb::Line, { 19, 5 } },
    { PathVerb::Line, { 7, 5 } },
    { PathVerb::Close },
    { PathVerb::Move, { 3, 7 } },
    { PathVerb::Line, { 17, 7 } },
    { PathVerb::Line, { 17, 21 } },
    { PathVerb::Line, { 3, 21 } },
    { PathVerb::Close },
    { PathVerb::Move, { 5, 9 } },
    { PathVerb::Line, { 5, 19 } },
    { PathVerb::Line, { 15, 19 } },
    { PathVerb::Line, { 15, 9 } },
    { PathVerb::Close },
};
constexpr PathCommand close_path[] {
    { PathVerb::Move, { 5, 4 } },
    { PathVerb::Line, { 12, 11 } },
    { PathVerb::Line, { 19, 4 } },
    { PathVerb::Line, { 20, 5 } },
    { PathVerb::Line, { 13, 12 } },
    { PathVerb::Line, { 20, 19 } },
    { PathVerb::Line, { 19, 20 } },
    { PathVerb::Line, { 12, 13 } },
    { PathVerb::Line, { 5, 20 } },
    { PathVerb::Line, { 4, 19 } },
    { PathVerb::Line, { 11, 12 } },
    { PathVerb::Line, { 4, 5 } },
    { PathVerb::Close },
};
constexpr IconPathSegment minimize_icon[] { { 0, slice<PathCommand>::from_array(minimize_path), {} } };
constexpr IconPathSegment maximize_icon[] { { 0, slice<PathCommand>::from_array(maximize_path), {} } };
constexpr IconPathSegment restore_icon[] { { 0, slice<PathCommand>::from_array(restore_path), {} } };
constexpr IconPathSegment close_icon[] { { 0, slice<PathCommand>::from_array(close_path), {} } };

struct CaptionGlyph {
    String label;
    ref<str> key;
    VectorIcon icon;
};

[[vui::compose]]
auto glyph(WindowCaptionAction action) -> CaptionGlyph {
    switch (action) {
    case WindowCaptionAction::Minimize:
        return { l10n::window_minimize_label(), "minimize"_str, { slice<IconPathSegment>::from_array(minimize_icon) } };
    case WindowCaptionAction::Maximize:
        return { l10n::window_maximize_label(), "maximize"_str, { slice<IconPathSegment>::from_array(maximize_icon) } };
    case WindowCaptionAction::Restore:
        return { l10n::window_restore_label(), "maximize"_str, { slice<IconPathSegment>::from_array(restore_icon) } };
    case WindowCaptionAction::Close:
        return { l10n::window_close_label(), "close"_str, { slice<IconPathSegment>::from_array(close_icon) } };
    }
    rstd::unreachable();
}
} // namespace

auto window_title_bar_icon_button(WindowTitleBarIconButtonArgs args) -> Element {
    auto &[action, options] = args;
    const auto theme = current_theme();
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = options.container.width;
    style.minimum_interactive_size = options.container.height;
    style.container_height = options.container.height;
    style.content_padding = {};
    style.radius = options.radius;
    style.content = theme.colors.on_surface_variant;
    return button({
        .label = rstd::move(action.label),
        .on_click = rstd::move(action.activate),
        .enabled = options.enabled,
        .variant = ButtonVariant::Text,
        .style = Some(style),
        .indication = { .focus = ButtonFocusIndication::InsetRing },
        .content = button_icon_slot(action.icon, { .size = Some(Scalar(options.icon_size)) }),
    });
}

auto window_title_bar(WindowTitleBarArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &[title, width, controls, app_actions] = args;
    const auto theme = current_theme();
    const auto content_width = rstd::cmp::max(Scalar(0), width - 2 * inset);
    const auto items = controls.buttons ? controls.buttons->as_slice() : slice<WindowCaptionButton> {};
    const auto reserved = Scalar(items.len().to_primitive()) * (caption_button_options.container.width + button_gap) +
                          Scalar(app_actions.len().to_primitive()) * (app_button_options.container.width + button_gap);
    auto format = theme.typography.get(TypographyRole::TitleSmall).format();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    Vec<Element> buttons;
    for (const auto &action : app_actions.as_slice()) {
        auto key = compose::Key { action.label.as_str() };
        auto group = compose::group(key);
        auto button =
            window_title_bar_icon_button({
                .action = { action.label.clone(), action.icon, action.activate },
                .options = app_button_options,
            });
        auto tooltip = tooltip_box({
            .anchor = rstd::move(button),
            .options = { .placement = TooltipPlacement::Below },
            .content = [label = action.label.clone()](const TooltipScope &) {
                return plain_tooltip({ .label = label.clone() });
            },
        });
        buttons.push(rstd::move(tooltip).key(key));
    }
    for (const auto &control : items) {
        auto [label, key, icon] = glyph(control.action);
        auto options = caption_button_options;
        options.enabled = control.enabled;
        auto button = window_title_bar_icon_button({
            .action = { rstd::move(label), icon, control.activate },
            .options = options,
        });
        button = rstd::move(button).key(compose::Key { key });
        if (control.reference)
            button = rstd::move(button).reference(*control.reference);
        buttons.push(rstd::move(button));
    }
    auto actions = compose::Row { rstd::move(buttons) }
                       .style(NodeStyleBuilder {}
                                  .horizontal(Alignment::End)
                                  .vertical(Alignment::Center)
                                  .gap(button_gap)
                                  .hit_self(false)
                                  .build())
                       .linear_layout({ .cross_axis_alignment = Some(Alignment::Center) })
                       .reference(controls.buttons_region);
    auto caption = compose::text(title.as_str())
                       .format(format)
                       .color(theme.colors.on_surface)
                       .style(NodeStyleBuilder {}
                                  .width(rstd::cmp::max(Scalar(0), content_width - reserved))
                                  .horizontal(Alignment::Start)
                                  .vertical(Alignment::Center)
                                  .hit_self(false)
                                  .build());
    auto content = compose::Stack { rstd::move(caption), rstd::move(actions) }.style(NodeStyleBuilder {}
                                                                                         .width(content_width)
                                                                                         .height(window_title_bar_height)
                                                                                         .horizontal(Alignment::Center)
                                                                                         .hit_self(false)
                                                                                         .build());
    return compose::Stack { { rstd::move(content) }, source }
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(window_title_bar_height)
                   .background(theme.colors.surface_container)
                   .hit_self(false)
                   .build())
        .reference(controls.drag_region);
}
} // namespace vui::material3
