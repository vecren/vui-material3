module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:chrome;
import :style;
import :icons;
import vui.host;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr PathCommand minimize_path[]{
    {PathVerb::Move, {4, 11}}, {PathVerb::Line, {20, 11}}, {PathVerb::Line, {20, 13}},
    {PathVerb::Line, {4, 13}}, {PathVerb::Close},
};
constexpr PathCommand maximize_path[]{
    {PathVerb::Move, {4, 4}},  {PathVerb::Line, {20, 4}}, {PathVerb::Line, {20, 20}}, {PathVerb::Line, {4, 20}},
    {PathVerb::Close},         {PathVerb::Move, {6, 6}},  {PathVerb::Line, {6, 18}},  {PathVerb::Line, {18, 18}},
    {PathVerb::Line, {18, 6}}, {PathVerb::Close},
};
constexpr PathCommand restore_path[]{
    {PathVerb::Move, {7, 3}},  {PathVerb::Line, {21, 3}},  {PathVerb::Line, {21, 17}}, {PathVerb::Line, {19, 17}},
    {PathVerb::Line, {19, 5}}, {PathVerb::Line, {7, 5}},   {PathVerb::Close},          {PathVerb::Move, {3, 7}},
    {PathVerb::Line, {17, 7}}, {PathVerb::Line, {17, 21}}, {PathVerb::Line, {3, 21}},  {PathVerb::Close},
    {PathVerb::Move, {5, 9}},  {PathVerb::Line, {5, 19}},  {PathVerb::Line, {15, 19}}, {PathVerb::Line, {15, 9}},
    {PathVerb::Close},
};
constexpr PathCommand close_path[]{
    {PathVerb::Move, {5, 4}},   {PathVerb::Line, {12, 11}}, {PathVerb::Line, {19, 4}},  {PathVerb::Line, {20, 5}},
    {PathVerb::Line, {13, 12}}, {PathVerb::Line, {20, 19}}, {PathVerb::Line, {19, 20}}, {PathVerb::Line, {12, 13}},
    {PathVerb::Line, {5, 20}},  {PathVerb::Line, {4, 19}},  {PathVerb::Line, {11, 12}}, {PathVerb::Line, {4, 5}},
    {PathVerb::Close},
};
constexpr PathCommand menu_path[]{
    {PathVerb::Move, {3, 5}}, {PathVerb::Line, {21, 5}}, {PathVerb::Line, {21, 7}},
    {PathVerb::Line, {3, 7}}, {PathVerb::Close},
    {PathVerb::Move, {3, 11}}, {PathVerb::Line, {21, 11}}, {PathVerb::Line, {21, 13}},
    {PathVerb::Line, {3, 13}}, {PathVerb::Close},
    {PathVerb::Move, {3, 17}}, {PathVerb::Line, {21, 17}}, {PathVerb::Line, {21, 19}},
    {PathVerb::Line, {3, 19}}, {PathVerb::Close},
};
constexpr PathCommand menu_open_path[]{
    {PathVerb::Move, {3, 6}}, {PathVerb::Line, {16, 6}}, {PathVerb::Line, {16, 8}},
    {PathVerb::Line, {3, 8}}, {PathVerb::Close},
    {PathVerb::Move, {3, 11}}, {PathVerb::Line, {13, 11}}, {PathVerb::Line, {13, 13}},
    {PathVerb::Line, {3, 13}}, {PathVerb::Close},
    {PathVerb::Move, {3, 16}}, {PathVerb::Line, {16, 16}}, {PathVerb::Line, {16, 18}},
    {PathVerb::Line, {3, 18}}, {PathVerb::Close},
    {PathVerb::Move, {19.6, 17}}, {PathVerb::Line, {14.6, 12}}, {PathVerb::Line, {19.6, 7}},
    {PathVerb::Line, {21, 8.4}}, {PathVerb::Line, {17.4, 12}}, {PathVerb::Line, {21, 15.6}}, {PathVerb::Close},
};
constexpr IconPathSegment minimize_icon[]{{0, slice<PathCommand>::from_array(minimize_path), {}}};
constexpr IconPathSegment maximize_icon[]{{0, slice<PathCommand>::from_array(maximize_path), {}}};
constexpr IconPathSegment restore_icon[]{{0, slice<PathCommand>::from_array(restore_path), {}}};
constexpr IconPathSegment close_icon[]{{0, slice<PathCommand>::from_array(close_path), {}}};
constexpr IconPathSegment menu_icon[]{{0, slice<PathCommand>::from_array(menu_path), {}}};
constexpr IconPathSegment menu_open_icon[]{{0, slice<PathCommand>::from_array(menu_open_path), {}}};
constexpr Scalar chrome_control_height = 24;

auto chrome_button_style(const Theme &theme) -> vui::material3::ButtonStyle {
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = 32;
    style.minimum_interactive_size = chrome_control_height;
    style.container_height = chrome_control_height;
    style.content_padding = {8, 2, 8, 2};
    style.radius = 8;
    return style;
}

auto window_button(const Theme &theme, ref<str> name, slice<IconPathSegment> icon, ClickAction click,
                   bool enabled = true) -> ComposeResult<Element> {
    auto style = chrome_button_style(theme);
    style.content = theme.colors.on_surface_variant;
    return button(
        ButtonSlots{
            .label = name,
            .content = Some(ButtonSlot{[icon](const ButtonContentScope &scope) {
                return symbol(VectorIcon{icon}, 16, scope.color).unwrap();
            }}),
        },
        rstd::move(click),
        {.variant = ButtonVariant::Text,
         .enabled = enabled,
         .style = Some(style),
         .indication = {.focus = ButtonFocusIndication::InsetRing}});
}

auto navigation_icon(const Theme &theme, ref<str> name, VectorIcon glyph, ClickAction click, bool compact)
    -> ComposeResult<Element> {
    ButtonSlot content{[glyph, compact](const ButtonContentScope &scope) {
        return symbol(glyph, compact ? 18 : scope.icon_size, scope.color).unwrap();
    }};
    if (!compact)
        return icon_button(name, rstd::move(content), rstd::move(click));
    auto style = chrome_button_style(theme);
    style.content = theme.colors.on_surface_variant;
    style.content_padding = {4, 0, 4, 0};
    return icon_button(name, rstd::move(content), rstd::move(click),
                       {.size = ButtonSize::ExtraSmall, .style = Some(style)});
}

auto bounds(const InputSnapshot &snapshot, const NodeRef &reference) -> Option<Rect> {
    auto id = reference.id();
    if (id.is_err())
        return None();
    const auto *visual = snapshot.get(id.unwrap());
    if (!visual)
        return None();
    auto transform = snapshot.local_to_surface(visual->id);
    if (transform.is_err())
        return None();
    const auto local = visual->layout_bounds;
    const auto origin = transform->map({local.x, local.y});
    return Some(Rect{origin.x, origin.y, local.width, local.height});
}
} // namespace
} // namespace showcase

export namespace showcase {
auto theme_button(const Theme &theme, bool dark, ClickAction toggle, bool compact = false) -> ComposeResult<Element> {
    return navigation_icon(theme, dark ? "Light mode"_str : "Dark mode"_str,
                           dark ? symbols::light_mode() : symbols::dark_mode(), rstd::move(toggle), compact);
}

auto back_button(const Theme &theme, ref<str> destination, ClickAction back, bool compact = false) -> ComposeResult<Element> {
    return navigation_icon(theme, destination, symbols::arrow_back(), rstd::move(back), compact);
}

auto drawer_button(const Theme &theme, ClickAction action, bool close = false, bool compact = false)
    -> ComposeResult<Element> {
    auto path = close ? slice<IconPathSegment>::from_array(close_icon) : slice<IconPathSegment>::from_array(menu_icon);
    return navigation_icon(theme, close ? "Close navigation drawer"_str : "Open navigation drawer"_str,
                           VectorIcon{path}, rstd::move(action), compact);
}

auto rail_menu_button(const Theme &theme, bool expanded, ClickAction action) -> ComposeResult<Element> {
    const auto path = expanded ? slice<IconPathSegment>::from_array(menu_open_icon)
                               : slice<IconPathSegment>::from_array(menu_icon);
    return navigation_icon(theme, expanded ? "Collapse navigation rail"_str : "Expand navigation rail"_str,
                           VectorIcon{path}, rstd::move(action), false);
}

class WindowBar {
    Application &app_;
    NodeRef bar_, leading_, buttons_, maximize_;
    Option<bool> maximized_;
    bool fullscreen_{};
    Serial generation_{}, layout_revision_{};

  public:
    static constexpr Scalar height = 33;
    explicit WindowBar(Application &app) : app_(app) {}

    auto update() -> bool {
        const auto maximized = app_.window().maximized();
        const auto fullscreen = app_.window().mode() == Some(WindowMode::Fullscreen);
        const bool changed = maximized_ != maximized || fullscreen_ != fullscreen;
        if (fullscreen_ && !fullscreen) {
            bar_ = NodeRef{};
            leading_ = NodeRef{};
            buttons_ = NodeRef{};
            maximize_ = NodeRef{};
        }
        maximized_ = maximized;
        fullscreen_ = fullscreen;
        return changed;
    }

    auto visible() const -> bool { return !fullscreen_; }

    auto view(const Theme &theme, Scalar width, bool dark, ClickAction toggle_theme, Option<ClickAction> open_drawer,
              Option<ClickAction> back, ref<str> back_label)
        -> ComposeResult<Element> {
        auto mode = rstd_try(theme_button(theme, dark, rstd::move(toggle_theme), true));
        auto minimize =
            rstd_try(window_button(theme, "Minimize window"_str, slice<IconPathSegment>::from_array(minimize_icon),
                                   ClickAction{[this] { (void)app_.window().minimize(); }}));
        const bool maximized = maximized_.unwrap_or(false);
        auto maximize = rstd_try(window_button(
            theme, maximized ? "Restore window"_str : "Maximize window"_str,
            maximized ? slice<IconPathSegment>::from_array(restore_icon)
                      : slice<IconPathSegment>::from_array(maximize_icon),
            ClickAction{[this] { (void)app_.window().set_maximized(!app_.window().maximized().unwrap_or(false)); }},
            maximized_.is_some()));
        auto close = rstd_try(window_button(theme, "Close window"_str, slice<IconPathSegment>::from_array(close_icon),
                                            ClickAction{[this] { app_.request_close(); }}));
        auto actions = row({rstd::move(mode), rstd::move(minimize), rstd::move(maximize).reference(maximize_),
                            rstd::move(close)})
                           .gap(3)
                           .reference(buttons_);
        Vec<Element> leading;
        if (back)
            leading.push(rstd_try(back_button(theme, back_label, rstd::move(back).unwrap(), true)));
        if (open_drawer)
            leading.push(rstd_try(drawer_button(theme, rstd::move(open_drawer).unwrap(), false, true)));
        auto leading_region = row(rstd::move(leading)).gap(3)
            .style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_self(false).build())
            .reference(leading_);
        auto title = row({rstd::move(leading_region), center_in_row(label("Vui Material 3"_str, theme,
                                                                      TypographyRole::TitleSmall))})
            .gap(4);
        auto content = stack({
            stack({rstd::move(title)})
                .style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_self(false).build()),
            stack({rstd::move(actions)})
                .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build()),
        }).style(NodeStyleBuilder{}
                     .width(width - 24)
                     .height(chrome_control_height + 1)
                     .horizontal(Alignment::Center)
                     .vertical(Alignment::End)
                     .hit_self(false)
                     .build());
        return Ok(stack({rstd::move(content)})
                      .style(NodeStyleBuilder{}.width(width).height(height).hit_self(false).build())
                      .reference(bar_));
    }

    auto publish(Serial generation) -> Result<empty, UiError> {
        auto snapshot = app_.session().input().snapshot();
        if (!snapshot || !app_.window().configured())
            return Ok(empty{});
        if (generation_ == generation && layout_revision_ == snapshot->layout_revision())
            return Ok(empty{});
        Vec<WindowChromeRegion> regions;
        if (visible()) {
            auto title = bounds(*snapshot, bar_);
            auto leading = bounds(*snapshot, leading_);
            auto buttons = bounds(*snapshot, buttons_);
            auto max_button = bounds(*snapshot, maximize_);
            if (!title || !leading || !buttons || !max_button)
                return Err(UiError::InvalidId);
            regions.push({*title, WindowChromeRole::Drag});
            if (leading->width > 0 && leading->height > 0)
                regions.push({*leading, WindowChromeRole::Client});
            regions.push({*buttons, WindowChromeRole::Client});
            if (maximized_)
                regions.push({*max_button, WindowChromeRole::Maximize});
        }
        auto published = app_.window().set_chrome_regions(regions.as_slice(), generation);
        if (published.is_err())
            return Err(UiError::InvalidValue);
        generation_ = generation;
        layout_revision_ = snapshot->layout_revision();
        return Ok(empty{});
    }
};
} // namespace showcase
