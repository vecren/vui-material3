module vui.material3;
import :components.navigation.window_title_bar;
import :components.buttons.button;
import :icons.vector_icons;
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

constexpr PathCommand minimize_path[]{
    {PathVerb::Move, {4, 16}}, {PathVerb::Line, {20, 16}}, {PathVerb::Line, {20, 18}},
    {PathVerb::Line, {4, 18}}, {PathVerb::Close},
};
constexpr PathCommand maximize_path[]{
    {PathVerb::Move, {4, 4}},  {PathVerb::Line, {20, 4}},  {PathVerb::Line, {20, 20}}, {PathVerb::Line, {4, 20}},
    {PathVerb::Close},        {PathVerb::Move, {6, 6}},   {PathVerb::Line, {6, 18}},   {PathVerb::Line, {18, 18}},
    {PathVerb::Line, {18, 6}}, {PathVerb::Close},
};
constexpr PathCommand restore_path[]{
    {PathVerb::Move, {7, 3}},  {PathVerb::Line, {21, 3}}, {PathVerb::Line, {21, 17}}, {PathVerb::Line, {19, 17}},
    {PathVerb::Line, {19, 5}}, {PathVerb::Line, {7, 5}},  {PathVerb::Close},          {PathVerb::Move, {3, 7}},
    {PathVerb::Line, {17, 7}}, {PathVerb::Line, {17, 21}}, {PathVerb::Line, {3, 21}}, {PathVerb::Close},
    {PathVerb::Move, {5, 9}},  {PathVerb::Line, {5, 19}}, {PathVerb::Line, {15, 19}}, {PathVerb::Line, {15, 9}},
    {PathVerb::Close},
};
constexpr PathCommand close_path[]{
    {PathVerb::Move, {5, 4}},   {PathVerb::Line, {12, 11}}, {PathVerb::Line, {19, 4}},  {PathVerb::Line, {20, 5}},
    {PathVerb::Line, {13, 12}}, {PathVerb::Line, {20, 19}}, {PathVerb::Line, {19, 20}}, {PathVerb::Line, {12, 13}},
    {PathVerb::Line, {5, 20}},  {PathVerb::Line, {4, 19}},  {PathVerb::Line, {11, 12}}, {PathVerb::Line, {4, 5}},
    {PathVerb::Close},
};
constexpr IconPathSegment minimize_icon[]{{0, slice<PathCommand>::from_array(minimize_path), {}}};
constexpr IconPathSegment maximize_icon[]{{0, slice<PathCommand>::from_array(maximize_path), {}}};
constexpr IconPathSegment restore_icon[]{{0, slice<PathCommand>::from_array(restore_path), {}}};
constexpr IconPathSegment close_icon[]{{0, slice<PathCommand>::from_array(close_path), {}}};

struct CaptionGlyph {
    ref<str> label, key;
    VectorIcon icon;
};

auto glyph(WindowCaptionAction action) -> CaptionGlyph {
    switch (action) {
    case WindowCaptionAction::Minimize:
        return {"Minimize window"_str, "minimize"_str, {slice<IconPathSegment>::from_array(minimize_icon)}};
    case WindowCaptionAction::Maximize:
        return {"Maximize window"_str, "maximize"_str, {slice<IconPathSegment>::from_array(maximize_icon)}};
    case WindowCaptionAction::Restore:
        return {"Restore window"_str, "maximize"_str, {slice<IconPathSegment>::from_array(restore_icon)}};
    case WindowCaptionAction::Close:
        return {"Close window"_str, "close"_str, {slice<IconPathSegment>::from_array(close_icon)}};
    }
    rstd::unreachable();
}

auto caption_button(const WindowCaptionButton &control, const Theme &theme) -> Element {
    const auto [label, key, icon] = glyph(control.action);
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = button_width;
    style.minimum_interactive_size = button_height;
    style.container_height = button_height;
    style.content_padding = {8, 0, 8, 0};
    style.radius = 6;
    style.content = theme.colors.on_surface_variant;
    auto result = button({.label = String::make(label),
                          .content = Some(ButtonSlot{[icon](const ButtonContentScope &scope) {
                              return symbol(icon, 16, scope.color).unwrap();
                          }})},
                         ClickAction(control.activate),
                         {.variant = ButtonVariant::Text,
                          .enabled = control.enabled,
                          .style = Some(style),
                          .indication = {.focus = ButtonFocusIndication::InsetRing}})
                      .key(compose::Key{key});
    if (control.reference)
        return rstd::move(result).reference(*control.reference);
    return result;
}
} // namespace

auto window_title_bar(String title, Scalar width, const WindowCaptionControls &controls, source_location source)
    -> Element {
    const auto theme = require(current_theme());
    const auto content_width = rstd::cmp::max(Scalar(0), width - 2 * inset);
    const auto items = controls.buttons ? controls.buttons->as_slice() : slice<WindowCaptionButton>{};
    const auto reserved = Scalar(items.len().to_primitive()) * (button_width + button_gap);
    auto format = theme.typography.get(TypographyRole::TitleSmall).format();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    Vec<Element> buttons;
    for (const auto &control : items)
        buttons.push(caption_button(control, theme));
    auto actions = row(rstd::move(buttons))
                       .style(NodeStyleBuilder{}
                                  .horizontal(Alignment::End)
                                  .vertical(Alignment::Center)
                                  .gap(button_gap)
                                  .hit_self(false)
                                  .build())
                       .reference(controls.buttons_region);
    auto caption = text(title.as_str())
                       .format(format)
                       .color(theme.colors.on_surface)
                       .style(NodeStyleBuilder{}
                                  .width(rstd::cmp::max(Scalar(0), content_width - reserved))
                                  .horizontal(Alignment::Start)
                                  .vertical(Alignment::Center)
                                  .hit_self(false)
                                  .build());
    auto content = stack({rstd::move(caption), rstd::move(actions)})
                       .style(NodeStyleBuilder{}
                                  .width(content_width)
                                  .height(window_title_bar_height)
                                  .horizontal(Alignment::Center)
                                  .hit_self(false)
                                  .build());
    return stack({rstd::move(content)}, source)
        .style(NodeStyleBuilder{}
                   .width(width)
                   .height(window_title_bar_height)
                   .background(theme.colors.surface_container)
                   .hit_self(false)
                   .build())
        .reference(controls.drag_region);
}
} // namespace vui::material3
