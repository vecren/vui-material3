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
constexpr PathCommand diagnostics_path[] {
    { PathVerb::Move, { 3, 4 } },
    { PathVerb::Line, { 5, 4 } },
    { PathVerb::Line, { 5, 19 } },
    { PathVerb::Line, { 21, 19 } },
    { PathVerb::Line, { 21, 21 } },
    { PathVerb::Line, { 3, 21 } },
    { PathVerb::Close },
    { PathVerb::Move, { 7, 14 } },
    { PathVerb::Line, { 11.5, 9.5 } },
    { PathVerb::Line, { 15, 13 } },
    { PathVerb::Line, { 19.5, 6.5 } },
    { PathVerb::Line, { 21, 7.5 } },
    { PathVerb::Line, { 15.3, 16 } },
    { PathVerb::Line, { 11.5, 12.2 } },
    { PathVerb::Line, { 8.4, 15.4 } },
    { PathVerb::Close },
};
constexpr PathCommand menu_path[] {
    { PathVerb::Move, { 3, 5 } },
    { PathVerb::Line, { 21, 5 } },
    { PathVerb::Line, { 21, 7 } },
    { PathVerb::Line, { 3, 7 } },
    { PathVerb::Close },
    { PathVerb::Move, { 3, 11 } },
    { PathVerb::Line, { 21, 11 } },
    { PathVerb::Line, { 21, 13 } },
    { PathVerb::Line, { 3, 13 } },
    { PathVerb::Close },
    { PathVerb::Move, { 3, 17 } },
    { PathVerb::Line, { 21, 17 } },
    { PathVerb::Line, { 21, 19 } },
    { PathVerb::Line, { 3, 19 } },
    { PathVerb::Close },
};
constexpr PathCommand menu_open_path[] {
    { PathVerb::Move, { 3, 6 } },
    { PathVerb::Line, { 16, 6 } },
    { PathVerb::Line, { 16, 8 } },
    { PathVerb::Line, { 3, 8 } },
    { PathVerb::Close },
    { PathVerb::Move, { 3, 11 } },
    { PathVerb::Line, { 13, 11 } },
    { PathVerb::Line, { 13, 13 } },
    { PathVerb::Line, { 3, 13 } },
    { PathVerb::Close },
    { PathVerb::Move, { 3, 16 } },
    { PathVerb::Line, { 16, 16 } },
    { PathVerb::Line, { 16, 18 } },
    { PathVerb::Line, { 3, 18 } },
    { PathVerb::Close },
    { PathVerb::Move, { 19.6, 17 } },
    { PathVerb::Line, { 14.6, 12 } },
    { PathVerb::Line, { 19.6, 7 } },
    { PathVerb::Line, { 21, 8.4 } },
    { PathVerb::Line, { 17.4, 12 } },
    { PathVerb::Line, { 21, 15.6 } },
    { PathVerb::Close },
};
constexpr IconPathSegment minimize_icon[] { { 0, slice<PathCommand>::from_array(minimize_path), {} } };
constexpr IconPathSegment maximize_icon[] { { 0, slice<PathCommand>::from_array(maximize_path), {} } };
constexpr IconPathSegment restore_icon[] { { 0, slice<PathCommand>::from_array(restore_path), {} } };
constexpr IconPathSegment close_icon[] { { 0, slice<PathCommand>::from_array(close_path), {} } };
constexpr IconPathSegment diagnostics_icon[] { { 0, slice<PathCommand>::from_array(diagnostics_path), {} } };
constexpr IconPathSegment menu_icon[] { { 0, slice<PathCommand>::from_array(menu_path), {} } };
constexpr IconPathSegment menu_open_icon[] { { 0, slice<PathCommand>::from_array(menu_open_path), {} } };
constexpr WindowTitleBarIconButtonOptions window_control_options {
    .container = { 32, 24 }, .icon_size = 16, .radius = 8
};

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
    const auto origin = transform->map({ local.x, local.y });
    return Some(Rect { origin.x, origin.y, local.width, local.height });
}
} // namespace
} // namespace showcase

export namespace showcase {
auto theme_action(bool dark, vui::material3::ClickAction toggle) -> WindowTitleBarAction {
    return { String::make(dark ? "Light mode"_str : "Dark mode"_str),
             dark ? symbols::light_mode() : symbols::dark_mode(),
             rstd::move(toggle) };
}

auto theme_button(bool dark, vui::material3::ClickAction toggle) -> Element {
    auto action = theme_action(dark, rstd::move(toggle));
    return icon_button({ .label = rstd::move(action.label),
                         .on_click = rstd::move(action.activate),
                         .content = button_icon_slot(action.icon) });
}

auto back_button(ref<str> destination, vui::material3::ClickAction back) -> Element {
    return icon_button({ .label = String::make(destination),
                         .on_click = rstd::move(back),
                         .content = button_icon_slot(symbols::arrow_back()) });
}

auto navigation_menu_button(ref<str> label, bool expanded, vui::material3::ClickAction action) -> Element {
    const auto path =
        expanded ? slice<IconPathSegment>::from_array(menu_open_icon) : slice<IconPathSegment>::from_array(menu_icon);
    return icon_button({ .label = String::make(label),
                         .on_click = rstd::move(action),
                         .content = button_icon_slot(VectorIcon { path }) });
}

auto center_navigation_control(Element control, Scalar width) -> Element {
    auto centered = compose::Stack { rstd::move(control) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
    return compose::Stack { rstd::move(centered) }.style(NodeStyleBuilder {}.width(width).hit_self(false).build());
}

struct CaptionSlots {
    Option<Element> title, actions;
};

class WindowBar {
    Application &app_;
    NodeRef bar_, leading_, buttons_, maximize_;
    Option<bool> maximized_;
    bool fullscreen_ {}, client_ { true }, merged_ {}, chrome_enabled_ {};
    Serial generation_ {}, layout_revision_ {};

    void reset_references() {
        bar_ = NodeRef {};
        leading_ = NodeRef {};
        buttons_ = NodeRef {};
        maximize_ = NodeRef {};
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

    auto diagnostics_action(State<bool> diagnostics, bool enabled) -> WindowTitleBarAction {
        return { String::make(enabled ? "Hide diagnostics"_str : "Show diagnostics"_str),
                 { slice<IconPathSegment>::from_array(diagnostics_icon) },
                 vui::material3::ClickAction { [this, diagnostics] {
                     const auto next = !vui::state::read(diagnostics.value()).unwrap().value();
                     diagnostics.set(next).unwrap();
                     app_.set_diagnostics_enabled(next);
                 } } };
    }

    auto view(const Theme &theme, Scalar width, Option<TopAppBarArgs> app_bar = {}, Scalar overlap = 0,
              Scalar navigation_width = 0, CaptionSlots caption = {}) -> Element {
        if (merged_ != bool(app_bar)) {
            reset_references();
            merged_ = bool(app_bar);
        }
        auto minimize = window_title_bar_icon_button(
            { .action = { "Minimize window"_Str,
                          { slice<IconPathSegment>::from_array(minimize_icon) },
                          vui::material3::ClickAction { [this] {
                              (void)app_.window().minimize();
                          } } },
              .options = window_control_options });
        const bool maximized = maximized_.unwrap_or(false);
        auto maximize_options = window_control_options;
        maximize_options.enabled = maximized_.is_some();
        auto maximize = window_title_bar_icon_button(
            { .action = { String::make(maximized ? "Restore window"_str : "Maximize window"_str),
                          { maximized ? slice<IconPathSegment>::from_array(restore_icon)
                                      : slice<IconPathSegment>::from_array(maximize_icon) },
                          vui::material3::ClickAction { [this] {
                              (void)app_.window().set_maximized(!app_.window().maximized().unwrap_or(false));
                          } } },
              .options = maximize_options });
        auto close = window_title_bar_icon_button(
            { .action = { "Close window"_Str,
                          { slice<IconPathSegment>::from_array(close_icon) },
                          vui::material3::ClickAction { [this] {
                              app_.request_close();
                          } } },
              .options = window_control_options });
        auto actions =
            compose::Row { rstd::move(minimize), rstd::move(maximize).reference(maximize_), rstd::move(close) }.gap(3);
        if (app_bar) {
            auto slots = rstd::move(app_bar).unwrap();
            if (slots.navigation) {
                auto leading = *slots.navigation;
                slots.navigation = Some(ButtonSlot { [control = rstd::move(leading), region = leading_, navigation_width](const ButtonContentScope &scope) {
                    auto button = compose::Stack { control.compose(compose::Key { "caption-leading"_str }, scope) }
                                      .style(NodeStyleBuilder {}.hit_self(false).build())
                                      .reference(region);
                    return navigation_width > 0 ? center_navigation_control(rstd::move(button), navigation_width)
                                                : rstd::move(button);
                } });
            }
            auto client_actions = rstd::move(slots.actions);
            slots.actions = Some(ButtonSlot { [client_actions = rstd::move(client_actions), actions = rstd::move(actions), region = buttons_](const ButtonContentScope &scope) {
                Vec<Element> controls;
                if (client_actions)
                    controls.push(client_actions->compose(compose::Key { "caption-actions"_str }, scope));
                controls.push(Element(actions));
                return compose::Row { rstd::move(controls) }.gap(3).reference(region);
            } });
            slots.options = { .insets = { app_bar_inset, 0, app_bar_inset, 0 },
                              .collapsed_height = Some(Scalar(height)),
                              .overlap_fraction = overlap };
            auto bar = top_app_bar(rstd::move(slots));
            return compose::Stack { rstd::move(bar) }
                .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).height(height).hit_self(false).build())
                .reference(bar_);
        }
        auto title = caption.title ? rstd::move(caption.title).unwrap()
                                   : label("Vui Material 3"_str, theme, TypographyRole::TitleSmall);
        Vec<Element> controls;
        if (caption.actions)
            controls.push(rstd::move(caption.actions).unwrap());
        controls.push(rstd::move(actions).key(compose::Key { "native-window-actions"_str }));
        auto content =
            compose::Stack {
                center_in_row(rstd::move(title)),
                compose::Stack { compose::Row { rstd::move(controls) }.gap(3).reference(buttons_) }.style(
                    NodeStyleBuilder {}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build()),
            }
                .style(NodeStyleBuilder {}
                           .width(width - 24)
                           .height(height)
                           .horizontal(Alignment::Center)
                           .hit_self(false)
                           .build());
        return compose::Stack { rstd::move(content) }
            .style(NodeStyleBuilder {}
                       .width(width)
                       .height(height)
                       .background(top_app_bar_container_color(theme.colors, overlap))
                       .clip({ true, { 0, 0, width, height }, 0 })
                       .hit_self(false)
                       .build())
            .reference(bar_);
    }

    auto publish(Serial generation, bool covered = false) -> Result<empty, UiError> {
        auto snapshot = app_.session().input().snapshot();
        if (!snapshot || !app_.window().configured())
            return Ok(empty {});
        const bool chrome_enabled = visible() && !covered;
        if (generation_ == generation && layout_revision_ == snapshot->layout_revision() &&
            chrome_enabled_ == chrome_enabled)
            return Ok(empty {});
        Vec<WindowChromeRegion> regions;
        if (chrome_enabled) {
            auto title = bounds(*snapshot, bar_);
            auto leading = bounds(*snapshot, leading_);
            auto buttons = bounds(*snapshot, buttons_);
            auto max_button = bounds(*snapshot, maximize_);
            if (!title || !buttons || !max_button)
                return Err(UiError::InvalidId);
            regions.push({ *title, WindowChromeRole::Drag });
            if (leading && leading->width > 0 && leading->height > 0)
                regions.push({ *leading, WindowChromeRole::Client });
            regions.push({ *buttons, WindowChromeRole::Client });
            if (maximized_)
                regions.push({ *max_button, WindowChromeRole::Maximize });
        }
        auto published = app_.window().set_chrome_regions(regions.as_slice(), generation);
        if (published.is_err())
            return Err(UiError::InvalidValue);
        generation_ = generation;
        layout_revision_ = snapshot->layout_revision();
        chrome_enabled_ = chrome_enabled;
        return Ok(empty {});
    }
};
} // namespace showcase
