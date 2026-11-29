module;
#include <rstd/macro.hpp>

export module vui.material3.showcase;
import :style;
import :home;
import :button;
import :button_groups;
import :fab_buttons;
import :icons;
import :icon_motion;
import :icon_toggle_buttons;
import :popup_pages;
import :split_segmented_buttons;
import :styles_page;
import :elevation_page;
import :typography_page;
import :shape_page;
import :motion_page;
import :indicators_page;
import :sliders_page;
import :switches_page;
import :chips_page;
import :selection_page;
import :chrome;
import vui.host;
import vui.material3.tokens.foundation;
import vectext;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace vui::material3;
using tokens::ShapeTokens::CornerMedium;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace showcase;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::ffi::CStr;
using rstd::io::eprintln;
using rstd::io::println;
using vectext::SystemTextService;

namespace {
constexpr Size initial_size{820, 760};
constexpr Scalar toolbar_height = 68;
constexpr Scalar medium_window_width = 600;

struct Destination {
    Page page;
    ref<str> label;
    VectorIcon (*icon)();
};

constexpr Destination destinations[]{
    {Page::Components, "Components"_str, symbols::home},
    {Page::Styles, "Styles"_str, symbols::settings},
};

constexpr auto is_top_level(Page page) -> bool {
    for (const auto &destination : destinations)
        if (destination.page == page) return true;
    return false;
}

constexpr auto parent_page(Page page) -> Page {
    switch (page) {
    case Page::Color:
    case Page::Elevation:
    case Page::Typography:
    case Page::Shape:
    case Page::Motion:
        return Page::Styles;
    default:
        return Page::Components;
    }
}

struct Showcase {
    Composition &composition;
    WindowBar window_bar;
    bool client_decorated;
    Page page{Page::Components};
    Size size{initial_size};
    bool dark{};
    IconModes icon_modes;
    IconToggleButtonsState icon_buttons;
    SplitButtonDemo split_buttons;
    SegmentedButtonDemo segmented_buttons;
    ButtonGroupDemo groups;
    PopupDemo popups;
    ColorDemo color_demo;
    ShapeDemo shape_demo;
    MotionDemo motion_demo;
    IndicatorsDemo indicators_demo;
    SlidersDemo sliders_demo;
    SwitchDemo switch_demo;
    ChipsDemo chips_demo;
    SelectionDemo selection_demo;
    NodeRef page_scroll;
    unsigned icon_clicks{};
    unsigned clicks{};
    ref<str> last_click{""_str};

    void navigate(Page next) {
        if (page == next) return;
        if (page == Page::Shape) shape_demo.leave();
        if (page == Page::Motion) motion_demo.leave();
        page = next;
        popups.leave();
        color_demo.leave();
        page_scroll = NodeRef{};
        composition.invalidate();
    }

    auto toggle_theme() -> ClickAction {
        return ClickAction{[this] { dark = !dark; composition.invalidate(); }};
    }

    auto bottom_bar() -> ComposeResult<Element> {
        Vec<Element> items;
        for (const auto &destination : destinations) {
            const bool selected = page == destination.page;
            auto item = rstd_try(navigation_bar_item(destination.label,
                ButtonSlot{[icon = destination.icon(), selected](const ButtonContentScope &style) {
                    return symbol(icon, style.icon_size, style.color, selected ? 1 : 0).unwrap();
                }}, selected, ClickAction{[this, next = destination.page] { navigate(next); }}));
            items.push(rstd::move(item).key(compose::Key{Serial(destination.page)}));
        }
        const auto arrangement = size.width < medium_window_width ? NavigationBarArrangement::EqualWeight
                                                                   : NavigationBarArrangement::Centered;
        return navigation_bar(rstd::move(items), {.arrangement = arrangement});
    }

    auto toolbar(const Theme &theme, Scalar width, Option<ClickAction> back, ref<str> back_label)
        -> ComposeResult<Element> {
        Vec<Element> children;
        if (back)
            children.push(center_in_row(rstd_try(back_button(theme, back_label, rstd::move(back).unwrap()))));
        else if (!client_decorated)
            children.push(center_in_row(label("Material 3"_str, theme, TypographyRole::TitleMedium)));
        auto mode = rstd_try(theme_button(theme, dark, toggle_theme()));
        children.push(stack({rstd::move(mode)}).style(NodeStyleBuilder{}.horizontal(Alignment::End)
            .vertical(Alignment::Center).hit_self(false).build()));
        return Ok(stack(rstd::move(children)).style(NodeStyleBuilder{}.width(width).height(toolbar_height)
            .horizontal(Alignment::Center).hit_self(false).build()));
    }

    auto buttons(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto standard = rstd_try(button_page(theme, width, clicks, last_click, icon_modes,
            Action<void(ref<str>)>{[this](ref<str> name) {
                last_click = name;
                ++clicks;
                composition.invalidate();
            }},
            ClickAction{[this] { icon_modes.favorite = !icon_modes.favorite; composition.invalidate(); }},
            ClickAction{[this] { icon_modes.alternate = !icon_modes.alternate; composition.invalidate(); }}));
        auto icons = rstd_try(icon_toggle_button_examples(theme, width, icon_buttons,
            Action<void(Index, bool)>{[this](Index item, bool checked) {
                const auto mask = 1u << item;
                auto &bits = icon_buttons.icon_checked;
                bits = checked ? bits | mask : bits & ~mask;
                composition.invalidate();
            }},
            Action<void(Index, bool)>{[this](Index item, bool checked) {
                const auto mask = 1u << item;
                auto &bits = icon_buttons.checked;
                bits = checked ? bits | mask : bits & ~mask;
                composition.invalidate();
            }},
            ClickAction{[this] { ++icon_clicks; composition.invalidate(); }}));
        auto grouped = rstd_try(button_group_examples(theme, width, groups, rstd::move(invalidate)));
        return Ok(column({rstd::move(standard), rstd::move(icons), rstd::move(grouped)}).gap(22));
    }

    auto page_content(const Theme &theme, Scalar width) -> ComposeResult<Element> {
        auto invalidate = ClickAction{[this] { composition.invalidate(); }};
        switch (page) {
        case Page::Components:
            return home(theme, width, Action<void(Page)>{[this](Page next) { navigate(next); }});
        case Page::Button:
            return buttons(theme, width, invalidate);
        case Page::SplitButtons:
            return split_buttons_page(theme, width, split_buttons, invalidate);
        case Page::SegmentedButtons:
            return segmented_buttons_page(theme, width, segmented_buttons, invalidate);
        case Page::FloatingActionButtons:
            return fab_buttons_page(theme, width);
        case Page::Dialog:
            return popups.dialog_page(theme, width, invalidate);
        case Page::Menu:
            return popups.menu_page(theme, width, invalidate);
        case Page::Indicators:
            return indicators_demo.screen(theme, width, invalidate);
        case Page::Slider:
            return sliders_demo.screen(theme, width, invalidate);
        case Page::Switch:
            return switch_demo.screen(theme, width, invalidate);
        case Page::Chips:
            return chips_demo.screen(theme, width, invalidate);
        case Page::Checkbox:
            return selection_demo.checkbox_page(theme, width, invalidate);
        case Page::RadioButton:
            return selection_demo.radio_page(theme, width, invalidate);
        case Page::Styles:
            return styles_page(theme, width, ClickAction{[this] { navigate(Page::Color); }},
                ClickAction{[this] { navigate(Page::Elevation); }},
                ClickAction{[this] { navigate(Page::Typography); }},
                ClickAction{[this] { navigate(Page::Shape); }},
                ClickAction{[this] { navigate(Page::Motion); }});
        case Page::Color:
            return color_demo.screen(theme, width, dark, invalidate);
        case Page::Elevation:
            return Ok(elevation_page(theme, width));
        case Page::Typography:
            return Ok(typography_page(theme, width));
        case Page::Shape:
            return shape_demo.screen(theme, width, invalidate);
        case Page::Motion:
            return motion_demo.screen(theme, width, invalidate);
        }
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    }

    auto screen() -> ComposeResult<Element> {
        auto theme = rstd_try(current_theme());
        const Scalar margin = size.width < 560 ? 18 : 28;
        const auto width = min(Scalar(740), max(Scalar(264), size.width - 2 * margin));
        auto body = rstd_try(page_content(theme, width));
        auto content = stack({stack({rstd::move(body)})
            .style(NodeStyleBuilder{}.width(width).horizontal(Alignment::Center).hit_self(false).build())})
            .style(NodeStyleBuilder{}.width(size.width).padding(margin).hit_self(false).build());
        const bool show_window_bar = client_decorated && window_bar.visible();
        const auto top_level = is_top_level(page);
        const auto top_height = show_window_bar ? WindowBar::height : toolbar_height;
        const auto bottom_height = top_level ? navigation_bar_height() : Scalar(0);
        auto scroll = scroll_view(rstd::move(content), {.motion = {.enabled = true}})
            .style(NodeStyleBuilder{}.width(size.width).height(max(Scalar(0), size.height - top_height - bottom_height))
                .build())
            .reference(page_scroll)
            .key(compose::Key{Serial(page)});
        Vec<Element> sections;
        const auto parent = parent_page(page);
        const auto back_label = parent == Page::Styles ? "Styles"_str : "Components"_str;
        auto back = top_level ? None<ClickAction>()
            : Some(ClickAction{[this, parent] { navigate(parent); }});
        if (show_window_bar)
            sections.push(rstd_try(window_bar.view(theme, size.width, dark, toggle_theme(), rstd::move(back), back_label))
                .key(compose::Key{"window-bar"_str}));
        else
            sections.push(rstd_try(toolbar(theme, width, rstd::move(back), back_label)).key(compose::Key{"navigation"_str}));
        sections.push(rstd::move(scroll));
        if (top_level)
            sections.push(rstd_try(bottom_bar()).key(compose::Key{"bottom-bar"_str}));
        auto surface = column(rstd::move(sections)).style(NodeStyleBuilder{}.width(size.width).height(size.height)
            .background(theme.colors.surface).build());
        auto overlays = rstd_try(popups.overlays(theme, ClickAction{[this] { composition.invalidate(); }},
            page == Page::Menu));
        if (page == Page::Color && color_demo.menu_open)
            overlays.push(rstd_try(color_demo.overlay(ClickAction{[this] { composition.invalidate(); }}))
                .key(compose::Key{"color-scheme"_str}));
        if (page == Page::Shape && shape_demo.menu_open())
            overlays.push(rstd_try(shape_demo.overlay(ClickAction{[this] { composition.invalidate(); }}))
                .key(compose::Key{"shape-selection"_str}));
        return Ok(window_popup_host(rstd::move(surface), rstd::move(overlays)));
    }

    auto content() -> Element {
        return with_theme(dark ? dark_theme() : light_theme(),
            component<Showcase>(compose::Key{"showcase"_str}, [this](CompositionContext &) { return screen(); }));
    }
};

auto find_button(UiSession &session, ref<str> label, bool enabled = true, Option<bool> checked = {},
                 Option<SemanticsRole> role = {})
    -> Option<SemanticsId> {
    auto snapshot = session.semantics().snapshot();
    for (const auto &node : snapshot.nodes()) {
        const auto &properties = node.properties;
        const auto button = properties.role == SemanticsRole::Button || properties.role == SemanticsRole::RadioButton ||
                            properties.role == SemanticsRole::Checkbox || properties.role == SemanticsRole::Switch;
        if (button && (!role || properties.role == *role) && properties.label.as_str() == label &&
            node.enabled == enabled && (!checked || properties.checked == checked))
            return Some(SemanticsId(node.id));
    }
    return None();
}

auto expect_button(UiSession &session, ref<str> label, bool enabled, Option<bool> checked = {},
                   Option<SemanticsRole> role = {})
    -> Result<empty, UiError> {
    if (find_button(session, label, enabled, checked, role)) return Ok(empty{});
    eprintln("showcase did not find expected button semantics for {}", label);
    return Err(UiError::InvalidValue);
}

struct IconFrames {
    struct IconDraw {
        RenderId node;
        Transform box;
        float opacity;
    };

    Path favorite_outline = symbols::favorite().path().unwrap();
    Path favorite_filled = symbols::favorite().path(1).unwrap();
    Path search_path = symbols::search().path().unwrap();
    Path home_path = symbols::home().path().unwrap();
    Path settings_path = symbols::settings().path().unwrap();
    Vec<Path> fill_paths;
    Option<IconDraw> favorite;
    Option<Color> favorite_color;
    Option<RenderId> switching_icon;
    bool fixed_fill_box{true}, crossfade{}, switched{}, filled{}, search{}, recolored{};

    void observe(const UiFrame &view) {
        Vec<IconDraw> homes, settings;
        auto plan = view.plan();
        for (Index pass{}; usize(pass) < plan.pass_count(); ++pass) {
            for (const auto &draw : plan.draws(pass)) {
                if (!draw.is_Path()) continue;
                const auto &path = draw.as_Path();
                const auto commands = path.path.commands();
                const IconDraw icon{path.node, path.transform, path.color.a};
                if (!favorite && commands == favorite_outline.commands()) {
                    favorite = Some(IconDraw(icon));
                    favorite_color = Some(Color(path.color));
                }
                if (favorite && favorite->node == icon.node) {
                    fixed_fill_box &= favorite->box == icon.box;
                    recolored |= path.color != *favorite_color;
                    filled |= commands == favorite_filled.commands();
                    bool known{};
                    for (const auto &previous : fill_paths) known |= previous.commands() == commands;
                    if (!known) fill_paths.push(Path(path.path));
                } else if (commands == home_path.commands()) homes.push(IconDraw(icon));
                else if (commands == settings_path.commands()) settings.push(IconDraw(icon));
                else if (commands == search_path.commands()) search = true;
            }
        }
        for (const auto &gear : settings) {
            bool has_home{};
            for (const auto &home : homes) {
                if (home.node != gear.node) continue;
                has_home = true;
                if (home.box == gear.box && home.opacity > 0 && gear.opacity > 0 &&
                    __builtin_fabsf(home.opacity + gear.opacity - 1) < .001f) {
                    switching_icon = Some(RenderId(gear.node));
                    crossfade = true;
                }
            }
            switched |= switching_icon == Some(RenderId(gear.node)) && !has_home && gear.opacity == 1;
        }
    }

    auto passed() const -> bool {
        return fixed_fill_box && fill_paths.len() >= usize(3) && crossfade && switched && filled && search && recolored;
    }
};

auto verify_icon_pixels() -> bool {
    constexpr SurfaceInfo surface{{128, 32}, 1, 1};
    constexpr Color white{1, 1, 1, 1};
    DisplayListRecorder canvas;
    if (draw_symbol(canvas, symbols::search(), {4, 4}, 24, white).is_err()) return false;
    const auto heart = symbols::favorite();
    for (Index i{}; i < 3; ++i)
        if (draw_symbol(canvas, heart, {Scalar(36 + 32 * i), 4}, 24, white, Scalar(i) / 2).is_err())
            return false;
    auto content = rstd::move(canvas).finish();
    if (content.is_err()) return false;
    RenderScene scene(1);
    TransactionBuilder edit({1, 0, 1, 1});
    const RenderId root{1, 0, 1};
    edit.create(root, {}, rstd::move(content).unwrap());
    edit.root(Some(RenderId(root)));
    if (scene.apply(rstd::move(edit).finish()).is_err()) return false;
    auto plan = FramePlanner{}.build(scene, surface, 1);
    gpu::Renderer renderer;
    if (plan.is_err() || renderer.initialize().is_err() ||
        renderer.prepare(rstd::move(plan).unwrap()).is_err() || renderer.submit().is_err() || renderer.wait().is_err())
        return false;
    auto pixels = renderer.readback();
    if (pixels.is_err() || pixels->width != 128 || pixels->height != 32) return false;
    auto alpha = [&](Index x, Index y) { return unsigned(pixels->rgba[usize((y * pixels->width + x) * 4 + 3)]); };
    unsigned coverage[3]{};
    bool antialias{};
    for (Index i{}; i < 3; ++i) {
        for (Index y = 4; y < 28; ++y) {
            for (Index x = 36 + 32 * i; x < 60 + 32 * i; ++x) {
                const auto value = alpha(x, y);
                coverage[i] += value;
                antialias |= value > 0 && value < 255;
            }
        }
    }
    const auto hole = alpha(13, 13), rim = alpha(13, 8);
    println("Showcase path pixels search hole={} rim={} heart={}/{}/{} aa={}",
        hole, rim, coverage[0], coverage[1], coverage[2], antialias);
    return hole == 0 && rim == 255 && coverage[0] > 0 &&
        coverage[0] < coverage[1] && coverage[1] < coverage[2] && antialias;
}
} // namespace

extern "C++" int main(int argc, char **argv) {
    bool smoke{}, frameless{};
    auto shadow = ClientShadow::Default;
    auto transparency = WindowTransparency::Default;
    for (int i = 1; i < argc; ++i) {
        const auto argument = CStr::from_ptr(argv[i]).to_str().ok();
        if (argument && *argument == "--smoke"_str)
            smoke = true;
        else if (argument && *argument == "--frameless"_str)
            frameless = true;
        else if (argument && *argument == "--transparent"_str)
            transparency = WindowTransparency::Transparent;
        else if (argument && *argument == "--opaque"_str)
            transparency = WindowTransparency::Opaque;
        else if (argument && *argument == "--shadow=default"_str)
            shadow = ClientShadow::Default;
        else if (argument && *argument == "--shadow=subtle"_str)
            shadow = ClientShadow::Subtle;
        else if (argument && *argument == "--shadow=none"_str)
            shadow = ClientShadow::None;
        else {
            eprintln("usage: showcase [--smoke] [--frameless] [--transparent|--opaque] "
                     "[--shadow=default|subtle|none]");
            return 2;
        }
    }
    if (smoke && !verify_icon_pixels()) {
        eprintln("Showcase vector icon pixels failed validation");
        return 1;
    }

    Application app;
    auto opened = app.open({.title = "Vui Material 3 Showcase", .width = Index(initial_size.width),
        .height = Index(initial_size.height), .validation = false,
        .decoration = frameless ? WindowDecoration::Frameless : WindowDecoration::Client, .client_shadow = shadow,
        .client_corner_radius = CornerMedium.radii.top_left, .transparency = transparency});
    if (opened.is_err()) {
        auto error = opened.unwrap_err();
        eprintln("open failed stage={} vk={}", unsigned(error.stage), int(error.result));
        return 1;
    }
    if (transparency != WindowTransparency::Default) {
        auto applied = app.window().actual_transparency();
        if (applied)
            println("Window transparency {}",
                *applied == WindowTransparency::Transparent ? "transparent"_str : "opaque"_str);
    }
    app.window().set_minimum_size(320, 320).unwrap();
    auto &session = app.session();
    auto &ui = session.document();
    auto fonts = Box<SystemTextService>::make();
    ui.set_text_service(Box<TextService>::from_raw(rstd::move(fonts).into_raw().template cast<TextService>())).unwrap();
    auto root = ui.create<Stack>().unwrap();
    ui.mount(root).unwrap();
    auto composition = Composition::create(session, root).unwrap();
    Showcase showcase{composition, WindowBar{app}, !frameless};
    if (smoke) showcase.indicators_demo.animate = false;
    composition.set_content([&](CompositionContext &) -> ComposeResult<Element> {
        return Ok(showcase.content());
    }).unwrap();
    session.input().set_navigation([&](EventRouter &router, const InputEvent &event) {
        if (event.type == EventType::KeyDown && event.key == vui::Key::Escape && !event.repeat) {
            if (showcase.page != Page::Components) showcase.navigate(parent_page(showcase.page));
            else app.request_close();
        } else {
            TabNavigation{}(router, event);
        }
    });

    const ref<str> smoke_actions[]{
        "Button"_str, "Favorite"_str, "Switch icon"_str, "Filled"_str, "Dark mode"_str,
        "Search icons"_str, "Toggle favorites"_str, "Large, disabled"_str, "Toggle filter"_str,
        "List"_str, "More actions"_str, "Download"_str, "Components"_str,
        "Split button"_str, "Open export options"_str, "Export as PDF"_str, "Components"_str,
        "Segmented buttons"_str, "Week"_str, "Include archived"_str, "Components"_str,
        "FAB"_str, "Create note"_str, "Collapse extended FAB"_str, "Expand extended FAB"_str,
        "FAB menu"_str, "New document"_str, "Components"_str,
        "Dialog"_str, "Remove favorite"_str, "Remove from favorites"_str, "Keyboard shortcuts"_str, "Done"_str,
        "Components"_str, "Menu"_str, "View options"_str, "Compact"_str, "Show status bar"_str, "Apply view"_str,
        "Edit menu"_str, "Find in document"_str, "Document actions"_str, "Duplicate"_str,
        "Sort files"_str, "Last edited"_str, "Components"_str,
        "Loading & Progress"_str, "Components"_str,
        "Slider"_str, "Components"_str,
        "Switch"_str, "Wi-Fi"_str, "Bluetooth"_str, "Notifications"_str, "Disabled on"_str,
        "Data saver"_str, "Right-to-left"_str, "Components"_str,
        "Chips"_str, "Open calendar"_str, "Outdoor"_str, "Remove Lin"_str, "Near me"_str, "Components"_str,
        "Checkbox"_str, "Remember device"_str, "Select all"_str, "Photos"_str, "Include metadata"_str,
        "Unavailable option"_str, "Components"_str,
        "Radio button"_str, "Balanced"_str, "Unavailable mode"_str, "Components"_str,
        "Styles"_str, "Color"_str, "Blue"_str, "Tonal Spot"_str, "Vibrant"_str,
        "Light mode"_str, "Dark mode"_str, "Styles"_str, "Elevation"_str, "Styles"_str,
        "Typography"_str, "Styles"_str, "Shape"_str, "Styles"_str, "Motion"_str, "Emphasized decelerate"_str,
        "Extra long 4"_str, "Play preview"_str, "Move springs"_str,
        "Reverse springs"_str, "Swap content"_str, "Fade through"_str, "Swap content"_str,
        "Shared axis"_str, "Y axis"_str, "Swap content"_str, "Styles"_str, "Components"_str,
    };
    constexpr unsigned smoke_action_count = sizeof(smoke_actions) / sizeof(smoke_actions[0]);
    unsigned smoke_step{};
    bool smoke_passed{}, animating{}, smoke_scroll_wrapped{}, observe_icon_frames{true};
    Serial surface_generation{}, last_action_revision{};
    auto action_started = rstd::time::Instant::now();
    IconFrames icon_frames;
    auto hooks = callback_hooks(
        [&](const HostEvents &events) -> Result<empty, UiError> {
            const auto size = events.surface.logical_size;
            surface_generation = events.surface.generation;
            if (!frameless && showcase.window_bar.update())
                composition.invalidate();
            if (size.width > 0 && size.height > 0 && size != showcase.size) {
                showcase.size = size;
                composition.invalidate();
            }
            return ui.set_layout(root, LayoutStyleBuilder{}.width(size.width).height(size.height).build());
        },
        [&](const AdvanceResult &advanced) -> Result<empty, UiError> {
            animating = advanced.animations_active || advanced.state_pending;
            auto result = composition.last_result();
            if (result) rstd_try(rstd::move(*result), [&](ComposeError error) {
                eprintln("composition failed page={} stage={} ui={} operation={} path={} line={}",
                    unsigned(showcase.page), unsigned(error.stage), unsigned(error.ui.unwrap_or(UiError::InvalidValue)),
                    error.operation.as_str(), error.path.as_str(), error.source.line());
                return Err(error.ui.unwrap_or(UiError::InvalidValue));
            });
            if (!frameless)
                rstd_try(showcase.window_bar.publish(surface_generation));
            (void)session.motion().poll_events();
            return Ok(empty{});
        },
        [&](const FrameEvent &event) -> Result<empty, UiError> {
            if (!smoke || event.type != FrameEventType::GpuComplete) return Ok(empty{});
            auto view = event.completed_view();
            if (!view || view->identity().surface_generation != surface_generation)
                return Ok(empty{});
            if (observe_icon_frames)
                icon_frames.observe(*view);
            const bool reverse_springs = showcase.page == Page::Motion && smoke_step < smoke_action_count &&
                smoke_actions[smoke_step] == "Reverse springs"_str && showcase.motion_demo.spring_in_flight();
            if (animating && !reverse_springs) {
                app.request_redraw();
                return Ok(empty{});
            }
            if (view->identity().ui_revision <= last_action_revision)
                return Ok(empty{});
            if (smoke_step < smoke_action_count) {
                const auto action = smoke_actions[smoke_step];
                if (action == "Search icons"_str)
                    observe_icon_frames = false;
                const bool disabled_sample = action == "Large, disabled"_str || action == "Disabled on"_str ||
                    action == "Unavailable option"_str || action == "Unavailable mode"_str;
                const auto target = find_button(session, action, !disabled_sample);
                if (!target) {
                    if (action_started.elapsed().as_millis().to_primitive() < 2000) {
                        const auto viewport = rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId));
                        const auto metrics = rstd_try(ScrollView::metrics(ui, viewport));
                        if (metrics.offset.y < metrics.maximum.y) {
                            const auto next = min(metrics.maximum.y, metrics.offset.y + metrics.viewport.height / 2);
                            rstd_try(ScrollView::set_offset(ui, viewport, {0, next}));
                        } else if (!smoke_scroll_wrapped && metrics.offset.y > 0) {
                            smoke_scroll_wrapped = true;
                            rstd_try(ScrollView::set_offset(ui, viewport, {0, 0}));
                        }
                        app.request_redraw();
                        return Ok(empty{});
                    }
                    eprintln("showcase could not find {} on page {}", action, unsigned(showcase.page));
                    return Err(UiError::InvalidValue);
                }
                if (action == "Export as PDF"_str)
                    rstd_try(expect_button(session, "Open export options"_str, true, Some(true)));
                if (action == "Toggle favorites"_str || action == "Toggle filter"_str)
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::Checkbox)));
                if (action == "Include archived"_str) {
                    rstd_try(expect_button(session, "Week"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, "Month"_str, false, Some(false), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::Checkbox)));
                }
                if (action == "New document"_str)
                    rstd_try(expect_button(session, "FAB menu"_str, true, Some(true)));
                if (showcase.page == Page::Menu && action == "Compact"_str) {
                    rstd_try(expect_button(session, "Comfortable"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::RadioButton)));
                }
                if (action == "Show status bar"_str) {
                    rstd_try(expect_button(session, "Compact"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::Checkbox)));
                }
                if (action == "Apply view"_str)
                    rstd_try(expect_button(session, "Show status bar"_str, true, Some(true), Some(SemanticsRole::Checkbox)));
                if (action == "Find in document"_str)
                    rstd_try(expect_button(session, "Undo"_str, false));
                if (showcase.page == Page::Switch && action == "Wi-Fi"_str) {
                    rstd_try(expect_button(session, "Wi-Fi"_str, true, Some(true), Some(SemanticsRole::Switch)));
                    rstd_try(expect_button(session, "Bluetooth"_str, true, Some(false), Some(SemanticsRole::Switch)));
                }
                if (showcase.page == Page::Checkbox && action == "Select all"_str) {
                    const auto semantics = session.semantics().snapshot();
                    const auto *node = semantics.get(*target);
                    if (!node || !node->properties.indeterminate || node->properties.checked)
                        return Err(UiError::InvalidValue);
                }
                if (showcase.page == Page::RadioButton && action == "Balanced"_str)
                    rstd_try(expect_button(session, "Fast"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                if (showcase.page == Page::Menu && action == "Duplicate"_str)
                    rstd_try(expect_button(session, "Delete"_str, false));
                if (showcase.page == Page::Menu && action == "Last edited"_str) {
                    rstd_try(expect_button(session, "Name"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::RadioButton)));
                }
                if (action == "Styles"_str && showcase.page == Page::Components)
                    rstd_try(expect_button(session, "Components"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                if (showcase.page == Page::Styles)
                    rstd_try(expect_button(session, "Styles"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                auto performed = session.semantics().perform(*target, SemanticsAction::Activate);
                if (performed.is_err()) {
                    const auto error = performed.unwrap_err();
                    eprintln("showcase activation failed for {} on page {} with input error {}",
                        action, unsigned(showcase.page), unsigned(error));
                    return Err(UiError::InvalidValue);
                }
                if (performed.unwrap() == disabled_sample) {
                    if (action_started.elapsed().as_millis().to_primitive() < 2000) {
                        app.request_redraw();
                        return Ok(empty{});
                    }
                    eprintln("showcase activation rejected for {} on page {}", action, unsigned(showcase.page));
                    return Err(UiError::InvalidValue);
                }
                if (!disabled_sample)
                    last_action_revision = view->identity().ui_revision;
                action_started = rstd::time::Instant::now();
                smoke_scroll_wrapped = false;
                ++smoke_step;
                println("Showcase action {}/{} {}", smoke_step, smoke_action_count, action);
                app.request_redraw();
            } else {
                smoke_passed = showcase.page == Page::Components && showcase.dark && showcase.clicks == 1 &&
                    showcase.icon_modes.favorite && showcase.icon_modes.alternate && icon_frames.passed() &&
                    showcase.icon_clicks == 1 && showcase.icon_buttons.icon_checked == 1 && showcase.icon_buttons.checked == 1 &&
                    showcase.split_buttons.exported_pdf && !showcase.split_buttons.export_expanded &&
                    showcase.segmented_buttons.selected == 1 && showcase.segmented_buttons.archived &&
                    showcase.groups.selected == 1 && showcase.groups.last_action == "Download"_str &&
                    showcase.popups.favorite_removed && showcase.popups.shortcuts_closed &&
                    showcase.popups.edit_action == "Find in document"_str &&
                    showcase.popups.applied_layout == Some(Index(1)) && showcase.popups.show_status_bar &&
                    showcase.popups.command_action == "Document duplicated"_str && showcase.popups.sort_order == 1 &&
                    !showcase.switch_demo.wifi && showcase.switch_demo.bluetooth && !showcase.switch_demo.notifications &&
                    !showcase.switch_demo.data_saver && showcase.switch_demo.mirrored &&
                    showcase.chips_demo.passed() &&
                    showcase.selection_demo.passed() &&
                    showcase.color_demo.seed == usize(1) && showcase.color_demo.variant == usize(2) &&
                    showcase.motion_demo.passed();
                app.request_close();
            }
            return Ok(empty{});
        },
        [] { return true; });
    auto run = app.run(hooks);
    if (run.is_err()) {
        eprintln("run failed stage={}", unsigned(run.unwrap_err().stage));
        return 1;
    }
    if (smoke) {
        println("Showcase fill paths={} fixed box={} crossfade={} final icon={} filled={} search={} recolored={}",
            icon_frames.fill_paths.len(), icon_frames.fixed_fill_box, icon_frames.crossfade, icon_frames.switched,
            icon_frames.filled, icon_frames.search, icon_frames.recolored);
    }
    return smoke && !smoke_passed ? 1 : 0;
}
