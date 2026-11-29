module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:app.chrome;
import :shared.style;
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
    {PathVerb::Move, {3, 5}},   {PathVerb::Line, {21, 5}}, {PathVerb::Line, {21, 7}},  {PathVerb::Line, {3, 7}},
    {PathVerb::Close},          {PathVerb::Move, {3, 11}}, {PathVerb::Line, {21, 11}}, {PathVerb::Line, {21, 13}},
    {PathVerb::Line, {3, 13}},  {PathVerb::Close},         {PathVerb::Move, {3, 17}},  {PathVerb::Line, {21, 17}},
    {PathVerb::Line, {21, 19}}, {PathVerb::Line, {3, 19}}, {PathVerb::Close},
};
constexpr PathCommand menu_open_path[]{
    {PathVerb::Move, {3, 6}},
    {PathVerb::Line, {16, 6}},
    {PathVerb::Line, {16, 8}},
    {PathVerb::Line, {3, 8}},
    {PathVerb::Close},
    {PathVerb::Move, {3, 11}},
    {PathVerb::Line, {13, 11}},
    {PathVerb::Line, {13, 13}},
    {PathVerb::Line, {3, 13}},
    {PathVerb::Close},
    {PathVerb::Move, {3, 16}},
    {PathVerb::Line, {16, 16}},
    {PathVerb::Line, {16, 18}},
    {PathVerb::Line, {3, 18}},
    {PathVerb::Close},
    {PathVerb::Move, {19.6, 17}},
    {PathVerb::Line, {14.6, 12}},
    {PathVerb::Line, {19.6, 7}},
    {PathVerb::Line, {21, 8.4}},
    {PathVerb::Line, {17.4, 12}},
    {PathVerb::Line, {21, 15.6}},
    {PathVerb::Close},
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

auto window_button(const Theme &theme, ref<str> name, VectorIcon icon, ClickAction click, bool enabled = true)
    -> ComposeResult<Element> {
    auto style = chrome_button_style(theme);
    style.content = theme.colors.on_surface_variant;
    return button(
        ButtonSlots{
            .label = String::make(name),
            .content = Some(
                ButtonSlot{[icon](const ButtonContentScope &scope) { return symbol(icon, 16, scope.color).unwrap(); }}),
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
        return icon_button(String::make(name), rstd::move(content), rstd::move(click));
    auto style = chrome_button_style(theme);
    style.content = theme.colors.on_surface_variant;
    style.content_padding = {4, 0, 4, 0};
    return icon_button(String::make(name), rstd::move(content), rstd::move(click),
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

auto back_button(const Theme &theme, ref<str> destination, ClickAction back, bool compact = false)
    -> ComposeResult<Element> {
    return navigation_icon(theme, destination, symbols::arrow_back(), rstd::move(back), compact);
}

auto navigation_menu_button(const Theme &theme, ref<str> label, bool expanded, ClickAction action)
    -> ComposeResult<Element> {
    const auto path =
        expanded ? slice<IconPathSegment>::from_array(menu_open_icon) : slice<IconPathSegment>::from_array(menu_icon);
    return navigation_icon(theme, label, VectorIcon{path}, rstd::move(action), false);
}

auto center_navigation_control(Element control, Scalar width) -> Element {
    auto centered =
        stack({rstd::move(control)})
            .style(
                NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
    return stack({rstd::move(centered)}).style(NodeStyleBuilder{}.width(width).hit_self(false).build());
}

struct CaptionSlots {
    Option<Element> title, actions;
};

class WindowBar {
    Application &app_;
    NodeRef bar_, leading_, buttons_, maximize_;
    Option<bool> maximized_;
    bool fullscreen_{}, client_{true}, merged_{}, chrome_enabled_{};
    Serial generation_{}, layout_revision_{};

    void reset_references() {
        bar_ = NodeRef{};
        leading_ = NodeRef{};
        buttons_ = NodeRef{};
        maximize_ = NodeRef{};
    }

  public:
    static constexpr Scalar height = 33;
    static constexpr Scalar app_bar_inset = 8;
    explicit WindowBar(Application &app) : app_(app) {}

    auto update() -> bool {
        const auto maximized = app_.window().maximized();
        const auto fullscreen = app_.window().mode() == Some(WindowMode::Fullscreen);
        const auto client = app_.window().decoration().unwrap_or(WindowDecoration::Client) == WindowDecoration::Client;
        const bool changed = maximized_ != maximized || fullscreen_ != fullscreen || client_ != client;
        if (!visible() && client && !fullscreen)
            reset_references();
        maximized_ = maximized;
        fullscreen_ = fullscreen;
        client_ = client;
        return changed;
    }

    auto visible() const -> bool { return client_ && !fullscreen_; }

    auto view(const Theme &theme, Scalar width, Option<TopAppBarSlots> app_bar = {}, Scalar overlap = 0,
              Scalar navigation_width = 0, CaptionSlots caption = {}) -> ComposeResult<Element> {
        if (merged_ != bool(app_bar)) {
            reset_references();
            merged_ = bool(app_bar);
        }
        auto minimize =
            rstd_try(window_button(theme, "Minimize window"_str, {slice<IconPathSegment>::from_array(minimize_icon)},
                                   ClickAction{[this] { (void)app_.window().minimize(); }}));
        const bool maximized = maximized_.unwrap_or(false);
        auto maximize = rstd_try(window_button(
            theme, maximized ? "Restore window"_str : "Maximize window"_str,
            {maximized ? slice<IconPathSegment>::from_array(restore_icon)
                       : slice<IconPathSegment>::from_array(maximize_icon)},
            ClickAction{[this] { (void)app_.window().set_maximized(!app_.window().maximized().unwrap_or(false)); }},
            maximized_.is_some()));
        auto close = rstd_try(window_button(theme, "Close window"_str, {slice<IconPathSegment>::from_array(close_icon)},
                                            ClickAction{[this] { app_.request_close(); }}));
        auto actions = row({rstd::move(minimize), rstd::move(maximize).reference(maximize_), rstd::move(close)}).gap(3);
        if (app_bar) {
            auto slots = rstd::move(app_bar).unwrap();
            if (slots.navigation) {
                auto leading = rstd::move(slots.navigation).unwrap();
                slots.navigation = Some(ButtonSlot{[control = rstd::move(leading), region = leading_,
                                                    navigation_width](const ButtonContentScope &scope) {
                    auto button = stack({control.compose(compose::Key{"caption-leading"_str}, scope)})
                                      .style(NodeStyleBuilder{}.hit_self(false).build())
                                      .reference(region);
                    return navigation_width > 0 ? center_navigation_control(rstd::move(button), navigation_width)
                                                : rstd::move(button);
                }});
            }
            auto client_actions = rstd::move(slots.actions);
            slots.actions = Some(ButtonSlot{[client_actions = rstd::move(client_actions), actions = rstd::move(actions),
                                             region = buttons_](const ButtonContentScope &scope) {
                Vec<Element> controls;
                if (client_actions)
                    controls.push(client_actions->compose(compose::Key{"caption-actions"_str}, scope));
                controls.push(Element(actions));
                return row(rstd::move(controls)).gap(3).reference(region);
            }});
            auto bar = rstd_try(top_app_bar(rstd::move(slots), {.insets = {app_bar_inset, 0, app_bar_inset, 0},
                                                                .collapsed_height = Some(Scalar(height)),
                                                                .overlap_fraction = overlap}));
            return Ok(
                stack({rstd::move(bar)})
                    .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).height(height).hit_self(false).build())
                    .reference(bar_));
        }
        auto title = caption.title ? rstd::move(caption.title).unwrap()
                                   : label("Vui Material 3"_str, theme, TypographyRole::TitleSmall);
        Vec<Element> controls;
        if (caption.actions)
            controls.push(rstd::move(caption.actions).unwrap());
        controls.push(rstd::move(actions).key(compose::Key{"native-window-actions"_str}));
        auto content = stack({
                                 center_in_row(rstd::move(title)),
                                 stack({row(rstd::move(controls)).gap(3).reference(buttons_)})
                                     .style(NodeStyleBuilder{}
                                                .horizontal(Alignment::End)
                                                .vertical(Alignment::Center)
                                                .hit_self(false)
                                                .build()),
                             })
                           .style(NodeStyleBuilder{}
                                      .width(width - 24)
                                      .height(height)
                                      .horizontal(Alignment::Center)
                                      .hit_self(false)
                                      .build());
        return Ok(stack({rstd::move(content)})
                      .style(NodeStyleBuilder{}
                                 .width(width)
                                 .height(height)
                                 .background(top_app_bar_container_color(theme.colors, overlap))
                                 .clip({true, {0, 0, width, height}, 0})
                                 .hit_self(false)
                                 .build())
                      .reference(bar_));
    }

    auto publish(Serial generation, bool covered = false) -> Result<empty, UiError> {
        auto snapshot = app_.session().input().snapshot();
        if (!snapshot || !app_.window().configured())
            return Ok(empty{});
        const bool chrome_enabled = visible() && !covered;
        if (generation_ == generation && layout_revision_ == snapshot->layout_revision() &&
            chrome_enabled_ == chrome_enabled)
            return Ok(empty{});
        Vec<WindowChromeRegion> regions;
        if (chrome_enabled) {
            auto title = bounds(*snapshot, bar_);
            auto leading = bounds(*snapshot, leading_);
            auto buttons = bounds(*snapshot, buttons_);
            auto max_button = bounds(*snapshot, maximize_);
            if (!title || !buttons || !max_button)
                return Err(UiError::InvalidId);
            regions.push({*title, WindowChromeRole::Drag});
            if (leading && leading->width > 0 && leading->height > 0)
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
        chrome_enabled_ = chrome_enabled;
        return Ok(empty{});
    }
};
} // namespace showcase
