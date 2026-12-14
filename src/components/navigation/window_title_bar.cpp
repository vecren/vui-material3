module;
#include <rstd/macro.hpp>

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
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
constexpr Scalar inset = 8;
constexpr Scalar button_gap = 2;
constexpr Scalar center_gap = 6;
constexpr Scalar minimum_title_width = 50;

auto scaled_button(WindowTitleBarIconButtonOptions base, Scalar height) -> WindowTitleBarIconButtonOptions {
    const auto scale = height / window_title_bar_height;
    const auto extent = [scale](Scalar value) {
        return Scalar(2 * f64(value * scale / 2).round().to_primitive());
    };
    base.container = { extent(base.container.width), extent(base.container.height) };
    base.icon_size = extent(base.icon_size);
    base.radius *= scale;
    return base;
}

struct CaptionLayout {
    Size size;
    auto operator==(const CaptionLayout &) const -> bool = default;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        return Ok(context.layout_adapter(previous, style, *this));
    }

    static auto center_left(Scalar extent, Scalar actions, Scalar center) -> Scalar {
        return max(Scalar(0), min((extent - center) / 2, extent - actions - center_gap - center));
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto extent = min(size.width, limits.max_width.unwrap_or(size.width));
        const auto height = min(size.height, limits.max_height.unwrap_or(size.height));
        const auto buttons = rstd_try(context.measure_child(usize(2), { Some(Scalar(extent)), Some(Scalar(height)) }));
        const auto available = max(Scalar(0), extent - buttons.width - center_gap);
        const auto center = rstd_try(context.measure_child(usize(1), { Some(Scalar(available)), Some(Scalar(height)) }));
        const auto title = center.width > 0 ? center_left(extent, buttons.width, center.width) - center_gap
                                           : extent - buttons.width - button_gap;
        const auto hide_title = center.width > 0 && title < minimum_title_width;
        const auto label = hide_title ? Size {} : Size { max(Scalar(0), title), height };
        rstd_try(context.measure_child(usize(0), { Some(Scalar(label.width)), Some(Scalar(label.height)) }));
        return Ok(Size { extent, height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto caption = rstd_try(context.desired_child(usize(0)));
        const auto center = rstd_try(context.desired_child(usize(1)));
        const auto buttons = rstd_try(context.desired_child(usize(2)));
        const auto place = [&](usize index, Scalar x, Size part) {
            const auto height = min(part.height, size.height);
            return context.arrange_child(index, { x, (size.height - height) / 2, part.width, height });
        };
        rstd_try(place(usize(0), 0, caption));
        rstd_try(place(usize(1), center_left(size.width, buttons.width, center.width), center));
        return place(usize(2), max(Scalar(0), size.width - buttons.width), buttons);
    }
};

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
    auto &[title, width, controls, app_actions, center, height, center_min_width] = args;
    const auto theme = current_theme();
    const auto content_width = max(Scalar(0), width - 2 * inset);
    const auto items = controls.buttons ? controls.buttons->as_slice() : slice<WindowCaptionButton> {};
    auto app_button_options = scaled_button({}, height);
    auto caption_button_options = scaled_button({ .container = { 36, 28 }, .icon_size = 16, .radius = 6 }, height);
    const auto available_width = [&] {
        const auto reserved = Scalar(items.len().to_primitive()) * (caption_button_options.container.width + button_gap) +
                              Scalar(app_actions.len().to_primitive()) * (app_button_options.container.width + button_gap);
        return max(Scalar(0), content_width - max(Scalar(0), reserved - button_gap) - center_gap);
    };
    if (center && available_width() < center_min_width) {
        app_button_options.container.width = app_button_options.container.height;
        caption_button_options.container.width = caption_button_options.container.height;
    }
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
                       .modifier(Modifier {}.clip())
                       .style(NodeStyleBuilder {}.hit_self(false).build());
    auto middle = compose::Stack { center ? center->compose(compose::Key { "center"_str }, available_width(), source) : Element {} }
                      .style(NodeStyleBuilder {}.hit_self(false).build())
                      .reference(controls.center_region);
    auto content = element(CaptionLayout { { content_width, height } },
                           elements({ rstd::move(caption), rstd::move(middle), rstd::move(actions) }),
                           source)
                       .style(NodeStyleBuilder {}
                                  .width(content_width)
                                  .height(height)
                                  .horizontal(Alignment::Center)
                                  .hit_self(false)
                                  .build());
    return compose::Stack { { rstd::move(content) }, source }
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(height)
                   .background(theme.colors.surface_container)
                   .hit_self(false)
                   .build())
        .reference(controls.drag_region);
}
} // namespace vui::material3
