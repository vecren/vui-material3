module;
#include <rstd/macro.hpp>

module vui.material3.showcase;
import :app;
import :shared.style;
import :pages;
import :icons;
import :app.chrome;
import vui.host;
import vui.material3.adaptive;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;
import vectext;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace vui::material3;
using adaptive::ExpandedWidthLowerBound;
using adaptive::MediumWidthLowerBound;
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
constexpr Scalar showcase_rail_width = tokens::NavigationRailCollapsedTokens::ContainerWidth;
constexpr Scalar showcase_expanded_rail_width = tokens::NavigationRailExpandedTokens::ContainerWidthMinimum;

enum class NavigationLayout { Compact, ModalRail, InlineRail };

constexpr auto navigation_layout(Scalar width) -> NavigationLayout {
    if (width < MediumWidthLowerBound)
        return NavigationLayout::Compact;
    return width < ExpandedWidthLowerBound ? NavigationLayout::ModalRail : NavigationLayout::InlineRail;
}

struct NavigationViewport {
    bool rail, bottom_bar;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto scroll = usize(rail ? 1 : 0);
        Size side, bottom;
        if (bottom_bar) {
            bottom = rstd_try(context.measure_child(scroll + usize(1), {limits.max_width, limits.max_height}));
            if (limits.max_height)
                limits.max_height = Some(max(Scalar(0), *limits.max_height - bottom.height));
        }
        if (rail)
            side = rstd_try(context.measure_child(usize(0), {limits.max_width, limits.max_height}));
        const auto remaining = limits.max_width ? Some(max(Scalar(0), *limits.max_width - side.width)) : None<Scalar>();
        const auto body = rstd_try(context.measure_child(scroll, {remaining, limits.max_height}));
        return Ok(Size{max(side.width + body.width, bottom.width), max(side.height, body.height) + bottom.height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto scroll = usize(rail ? 1 : 0);
        if (bottom_bar) {
            const auto footer = scroll + usize(1);
            const auto desired = rstd_try(context.desired_child(footer));
            const auto height = min(size.height, desired.height);
            size.height -= height;
            rstd_try(context.arrange_child(footer, {0, size.height, size.width, height}));
        }
        Scalar leading{};
        if (rail) {
            const auto desired = rstd_try(context.desired_child(usize(0)));
            leading = min(size.width, desired.width);
            rstd_try(context.arrange_child(usize(0), {0, 0, leading, size.height}));
        }
        return context.arrange_child(scroll, {leading, 0, size.width - leading, size.height});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto scrolling_title(ref<str> title, TextFormat format, Color color, Scalar opacity, Scalar offset, bool exposed)
    -> Element {
    auto title_text = text(title).format(format).color(color).style(
        NodeStyleBuilder{}.opacity(opacity).transform({1, 0, 0, 1, 0, offset}).hit_test_visible(false).build());
    if (exposed)
        return with_semantics(rstd::move(title_text), {.role = SemanticsRole::Text, .label = String::make(title)});
    return title_text;
}

struct Destination {
    Page page;
    VectorIcon (*icon)();
};

constexpr Destination destinations[]{
    {Page::Components, symbols::home},
    {Page::Styles, symbols::settings},
};

auto destination_icon(const Destination &destination, bool selected) -> ButtonSlot {
    return ButtonSlot{[icon = destination.icon(), selected](const ButtonContentScope &style) {
        return symbol(icon, style.icon_size, style.color, selected ? 1 : 0).unwrap();
    }};
}

constexpr auto is_top_level(Page page) -> bool {
    for (const auto &destination : destinations)
        if (destination.page == page)
            return true;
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
    bool dark{}, drawer_open{}, rail_expanded{};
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
    AppBarsDemo app_bars_demo;
    TopAppBarScrollState app_bar_scroll;
    NodeRef page_scroll, page_bar, window_viewport, drawer_sheet, drawer_close_button;
    FocusRequester drawer_trigger;
    unsigned icon_clicks{};
    unsigned clicks{};
    ref<str> last_click{""_str};

    void set_drawer_open(bool open) {
        if (drawer_open == open)
            return;
        if (open) {
            drawer_sheet = NodeRef{};
            drawer_close_button = NodeRef{};
        }
        drawer_open = open;
        composition.invalidate();
    }

    void set_rail_expanded(bool expanded) {
        if (rail_expanded == expanded)
            return;
        rail_expanded = expanded;
        composition.invalidate();
    }

    void resize(Size next) {
        if (navigation_layout(size.width) != navigation_layout(next.width)) {
            rail_expanded = false;
            drawer_open = false;
            if (navigation_layout(next.width) == NavigationLayout::Compact)
                page_bar = NodeRef{};
        }
        size = next;
        composition.invalidate();
    }

    void navigate(Page next) {
        if (drawer_open)
            set_drawer_open(false);
        if (page == next)
            return;
        if (page == Page::Shape)
            shape_demo.leave();
        if (page == Page::Motion)
            motion_demo.leave();
        if (page == Page::TopAppBar)
            app_bars_demo.leave();
        page = next;
        popups.leave();
        color_demo.leave();
        page_scroll = NodeRef{};
        app_bar_scroll.reset();
        composition.invalidate();
    }

    auto toggle_theme() -> ClickAction {
        return ClickAction{[this] {
            dark = !dark;
            composition.invalidate();
        }};
    }

    auto top_level_page() const -> Page { return is_top_level(page) ? page : parent_page(page); }

    auto shows_window_bar() const -> bool { return client_decorated && window_bar.visible(); }

    auto shows_app_bar() const -> bool { return navigation_layout(size.width) == NavigationLayout::Compact; }

    auto navigation_covers_caption() const -> bool { return drawer_sheet.id().is_ok(); }

    auto caption_height() const -> Scalar { return shows_window_bar() ? WindowBar::height : 0; }

    auto top_height() const -> Scalar {
        return caption_height() + (shows_app_bar() ? top_app_bar_collapsed_height() : 0);
    }

    auto select_destination(Page destination) -> ClickAction {
        return ClickAction{[this, destination] { navigate(destination); }};
    }

    auto bottom_bar() -> ComposeResult<Element> {
        Vec<Element> items;
        for (const auto &destination : destinations) {
            const bool selected = page == destination.page;
            auto item = rstd_try(short_navigation_bar_item(String::make(page_title(destination.page)),
                                                           destination_icon(destination, selected), selected,
                                                           select_destination(destination.page)));
            items.push(rstd::move(item).key(compose::Key{Serial(destination.page)}));
        }
        return short_navigation_bar(rstd::move(items));
    }

    auto navigation_button(const Theme &theme) -> ComposeResult<Element> {
        if (!is_top_level(page)) {
            const auto parent = parent_page(page);
            return back_button(theme, page_title(parent), select_destination(parent));
        }
        if (navigation_layout(size.width) == NavigationLayout::InlineRail) {
            const auto label = rail_expanded ? "Collapse navigation rail"_str : "Expand navigation rail"_str;
            return navigation_menu_button(theme, label, rail_expanded,
                                          ClickAction{[this] { set_rail_expanded(!rail_expanded); }});
        }
        auto menu = rstd_try(navigation_menu_button(theme, "Open navigation drawer"_str, false, ClickAction{[this] {
                                                        (void)drawer_trigger.request_focus();
                                                        set_drawer_open(true);
                                                    }}));
        return Ok(focus_requester(rstd::move(menu), drawer_trigger));
    }

    auto side_rail(const Theme &theme, Element control, bool expanded, bool modal, Scalar top)
        -> ComposeResult<Element> {
        Vec<Element> items;
        const auto position = expanded ? NavigationItemIconPosition::Start : NavigationItemIconPosition::Top;
        for (const auto &destination : destinations) {
            const bool selected = top_level_page() == destination.page;
            auto item = rstd_try(wide_navigation_rail_item(
                String::make(page_title(destination.page)), destination_icon(destination, selected), selected,
                select_destination(destination.page), {.icon_position = position}));
            items.push(rstd::move(item).key(compose::Key{Serial(destination.page)}));
        }
        auto header = center_navigation_control(rstd::move(control), showcase_rail_width);
        if (!modal && !shows_window_bar()) {
            auto mode = rstd_try(theme_button(theme, dark, toggle_theme()));
            header =
                column({rstd::move(header), center_navigation_control(rstd::move(mode), showcase_rail_width)}).gap(4);
        }
        return wide_navigation_rail(rstd::move(items), expanded,
                                    {.header = Some(rstd::move(header)),
                                     .expanded_width = Some(Scalar(showcase_expanded_rail_width)),
                                     .top_padding = top,
                                     .modal = modal});
    }

    auto drawer() -> ComposeResult<Element> {
        auto close = ClickAction{[this] { set_drawer_open(false); }};
        auto sheet = Content{[owner = compose::borrow(*this), close, close_button = drawer_close_button,
                              sheet_ref = drawer_sheet]() -> ComposeResult<Element> {
            const auto theme = rstd_try(current_theme());
            auto control = rstd_try(navigation_menu_button(theme, "Close navigation drawer"_str, true, close))
                               .reference(close_button);
            return Ok(rstd_try(owner->side_rail(theme, rstd::move(control), true, true,
                                                tokens::NavigationRailExpandedTokens::TopSpace))
                          .reference(sheet_ref));
        }};
        return modal_wide_navigation_rail(rstd::move(sheet), drawer_open, window_viewport, rstd::move(close),
                                          {.initial_focus = Some(NodeRef(drawer_close_button))});
    }

    auto compact_app_bar(const Theme &theme, Scalar title_progress) -> ComposeResult<Element> {
        auto navigation = rstd_try(navigation_button(theme));
        auto mode = rstd_try(theme_button(theme, dark, toggle_theme()));
        const auto title = page_title(page);
        return top_app_bar(
            {
                .title = String::make(title),
                .navigation = Some(ButtonSlot{
                    [navigation = rstd::move(navigation)](const ButtonContentScope &) { return Element(navigation); }}),
                .actions =
                    Some(ButtonSlot{[mode = rstd::move(mode)](const ButtonContentScope &) { return Element(mode); }}),
                .title_content = Some(ButtonSlot{[page = page, title_progress](const ButtonContentScope &scope) {
                    return scrolling_title(page_title(page), scope.text_style.view(), scope.color, title_progress,
                                           12 * (1 - title_progress), title_progress >= .5);
                }}),
            },
            {.overlap_fraction = title_progress});
    }

    auto caption_slots(const Theme &theme, Scalar overlap) -> ComposeResult<CaptionSlots> {
        if (shows_app_bar())
            return Ok(CaptionSlots{});
        auto format = theme.typography.get(TypographyRole::TitleSmall).format();
        format.max_lines = 1;
        format.overflow = TextOverflow::Ellipsis;
        auto title = stack({scrolling_title("Vui Material 3"_str, format, theme.colors.on_surface, 1 - overlap,
                                            -16 * overlap, overlap < .5),
                            scrolling_title(page_title(page), format, theme.colors.on_surface, overlap,
                                            16 * (1 - overlap), overlap >= .5)})
                         .style(NodeStyleBuilder{}.hit_self(false).build());
        auto mode = rstd_try(theme_button(theme, dark, toggle_theme(), true));
        return Ok(CaptionSlots{Some(rstd::move(title)), Some(rstd::move(mode))});
    }

    auto buttons(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto standard = rstd_try(button_page(theme, width, clicks, last_click, icon_modes,
                                             Action<void(ref<str>)>{[this](ref<str> name) {
                                                 last_click = name;
                                                 ++clicks;
                                                 composition.invalidate();
                                             }},
                                             ClickAction{[this] {
                                                 icon_modes.favorite = !icon_modes.favorite;
                                                 composition.invalidate();
                                             }},
                                             ClickAction{[this] {
                                                 icon_modes.alternate = !icon_modes.alternate;
                                                 composition.invalidate();
                                             }}));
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
                                                          ClickAction{[this] {
                                                              ++icon_clicks;
                                                              composition.invalidate();
                                                          }}));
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
        case Page::TopAppBar:
            return app_bars_demo.screen(theme, width, invalidate);
        case Page::Styles:
            return styles_page(
                theme, width, ClickAction{[this] { navigate(Page::Color); }},
                ClickAction{[this] { navigate(Page::Elevation); }}, ClickAction{[this] { navigate(Page::Typography); }},
                ClickAction{[this] { navigate(Page::Shape); }}, ClickAction{[this] { navigate(Page::Motion); }});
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
        const auto navigation = navigation_layout(size.width);
        const bool show_rail = navigation != NavigationLayout::Compact;
        const auto overlap = app_bar_scroll.progress().overlap_fraction;
        const auto title_progress = shows_app_bar() || shows_window_bar() ? overlap : Scalar(0);
        auto content = with_constraints(
            compose::Key{"page-width"_str},
            [owner = compose::borrow(*this), theme,
             title_progress](CompositionContext &, LayoutConstraints limits) -> ComposeResult<Element> {
                const auto viewport_width = limits.max_width.unwrap_or(Scalar(owner->size.width));
                const Scalar margin = viewport_width < 560 ? 18 : 28;
                const auto width = min(Scalar(740), max(Scalar(264), viewport_width - 2 * margin));
                auto body = rstd_try(owner->page_content(theme, width));
                const auto title_role = width >= 450 ? TypographyRole::DisplayMedium : TypographyRole::HeadlineLarge;
                auto heading = scrolling_title(page_title(owner->page), theme.typography.get(title_role).format(),
                                               theme.colors.on_surface, 1 - title_progress, 0, title_progress < .5);
                auto content = column({rstd::move(heading), rstd::move(body)}).gap(22);
                return Ok(stack({stack({rstd::move(content)})
                                     .style(NodeStyleBuilder{}
                                                .width(width)
                                                .horizontal(Alignment::Center)
                                                .hit_self(false)
                                                .build())})
                              .style(NodeStyleBuilder{}.width(viewport_width).padding(margin).hit_self(false).build()));
            });
        const auto top_level = is_top_level(page);
        const bool show_bottom_bar = top_level && !show_rail;
        const auto viewport_height = max(Scalar(0), size.height - top_height());
        auto scroll = scroll_view(rstd::move(content), {.motion = {.enabled = true}})
                          .style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build())
                          .reference(page_scroll)
                          .key(compose::Key{Serial(page)});
        auto scrolling = rstd_try(with_top_app_bar_scroll(rstd::move(scroll), page_scroll, app_bar_scroll,
                                                          ClickAction{[this] { composition.invalidate(); }}));
        Vec<Element> sections;
        if (shows_window_bar()) {
            auto caption = rstd_try(caption_slots(theme, overlap));
            sections.push(rstd_try(window_bar.view(theme, size.width, {}, overlap, 0, rstd::move(caption)))
                              .key(compose::Key{"window-bar"_str}));
        }
        if (shows_app_bar())
            sections.push(
                rstd_try(compact_app_bar(theme, overlap)).reference(page_bar).key(compose::Key{"page-app-bar"_str}));
        Vec<Element> viewport_children;
        constexpr auto rail_top = tokens::NavigationRailCollapsedTokens::TopSpace;
        const auto top_padding = max(Scalar(0), rail_top - top_height());
        if (show_rail) {
            auto control = rstd_try(navigation_button(theme));
            viewport_children.push(rstd_try(side_rail(theme, rstd::move(control), rail_expanded, false, top_padding))
                                       .key(compose::Key{"navigation-rail"_str}));
        }
        viewport_children.push(rstd::move(scrolling).key(compose::Key{"page-scroll"_str}));
        if (show_bottom_bar)
            viewport_children.push(rstd_try(bottom_bar()).key(compose::Key{"bottom-bar"_str}));
        sections.push(element(NavigationViewport{show_rail, show_bottom_bar}, rstd::move(viewport_children))
                          .style(NodeStyleBuilder{}.width(size.width).height(viewport_height).hit_self(false).build())
                          .key(compose::Key{"navigation-viewport"_str}));
        auto surface =
            column(rstd::move(sections))
                .style(
                    NodeStyleBuilder{}.width(size.width).height(size.height).background(theme.colors.surface).build())
                .reference(window_viewport);
        auto overlays =
            rstd_try(popups.overlays(theme, ClickAction{[this] { composition.invalidate(); }}, page == Page::Menu));
        if (page == Page::Color && color_demo.menu_open)
            overlays.push(rstd_try(color_demo.overlay(ClickAction{[this] {
                              composition.invalidate();
                          }})).key(compose::Key{"color-scheme"_str}));
        if (page == Page::Shape && shape_demo.menu_open())
            overlays.push(rstd_try(shape_demo.overlay(ClickAction{[this] {
                              composition.invalidate();
                          }})).key(compose::Key{"shape-selection"_str}));
        overlays.push(rstd_try(drawer()).key(compose::Key{"navigation-drawer"_str}));
        return Ok(window_popup_host(rstd::move(surface), rstd::move(overlays)));
    }

    auto content() -> Element {
        return with_theme(dark ? dark_theme() : light_theme(),
                          Content{[owner = compose::borrow(*this)] { return owner->screen(); }});
    }
};

auto find_button(UiSession &session, ref<str> label, bool enabled = true, Option<bool> checked = {},
                 Option<SemanticsRole> role = {}) -> Option<SemanticsId> {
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
                   Option<SemanticsRole> role = {}) -> Result<empty, UiError> {
    if (find_button(session, label, enabled, checked, role))
        return Ok(empty{});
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
                if (!draw.is_Path())
                    continue;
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
                    for (const auto &previous : fill_paths)
                        known |= previous.commands() == commands;
                    if (!known)
                        fill_paths.push(Path(path.path));
                } else if (commands == home_path.commands())
                    homes.push(IconDraw(icon));
                else if (commands == settings_path.commands())
                    settings.push(IconDraw(icon));
                else if (commands == search_path.commands())
                    search = true;
            }
        }
        for (const auto &gear : settings) {
            bool has_home{};
            for (const auto &home : homes) {
                if (home.node != gear.node)
                    continue;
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
    if (draw_symbol(canvas, symbols::search(), {4, 4}, 24, white).is_err())
        return false;
    const auto heart = symbols::favorite();
    for (Index i{}; i < 3; ++i)
        if (draw_symbol(canvas, heart, {Scalar(36 + 32 * i), 4}, 24, white, Scalar(i) / 2).is_err())
            return false;
    auto content = rstd::move(canvas).finish();
    if (content.is_err())
        return false;
    RenderScene scene(1);
    TransactionBuilder edit({1, 0, 1, 1});
    const RenderId root{1, 0, 1};
    edit.create(root, {}, rstd::move(content).unwrap());
    edit.root(Some(RenderId(root)));
    if (scene.apply(rstd::move(edit).finish()).is_err())
        return false;
    auto plan = FramePlanner{}.build(scene, surface, 1);
    gpu::Renderer renderer;
    if (plan.is_err() || renderer.initialize().is_err() || renderer.prepare(rstd::move(plan).unwrap()).is_err() ||
        renderer.submit().is_err() || renderer.wait().is_err())
        return false;
    auto pixels = renderer.readback();
    if (pixels.is_err() || pixels->width != 128 || pixels->height != 32)
        return false;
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
    println("Showcase path pixels search hole={} rim={} heart={}/{}/{} aa={}", hole, rim, coverage[0], coverage[1],
            coverage[2], antialias);
    return hole == 0 && rim == 255 && coverage[0] > 0 && coverage[0] < coverage[1] && coverage[1] < coverage[2] &&
           antialias;
}
} // namespace

auto showcase::run(int argc, char **argv) -> int {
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
    auto opened = app.open({.title = "Vui Material 3 Showcase",
                            .width = Index(initial_size.width),
                            .height = Index(initial_size.height),
                            .validation = false,
                            .decoration = frameless ? WindowDecoration::Frameless : WindowDecoration::Client,
                            .client_shadow = shadow,
                            .client_corner_radius = CornerMedium.radii.top_left,
                            .transparency = transparency});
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
    if (smoke)
        showcase.indicators_demo.animate = false;
    composition.set_content([&](CompositionContext &) -> ComposeResult<Element> { return Ok(showcase.content()); })
        .unwrap();
    session.input().set_navigation([&](EventRouter &router, const InputEvent &event) {
        if (event.type == EventType::KeyDown && event.key == vui::Key::Escape && !event.repeat) {
            if (showcase.drawer_open)
                showcase.set_drawer_open(false);
            else if (showcase.rail_expanded)
                showcase.set_rail_expanded(false);
            else if (showcase.page != Page::Components)
                showcase.navigate(parent_page(showcase.page));
            else
                app.request_close();
        } else {
            TabNavigation{}(router, event);
        }
    });

    const ref<str> smoke_actions[]{
        "Open navigation drawer"_str,
        "Styles"_str,
        "Open navigation drawer"_str,
        "Close navigation drawer"_str,
        "Components"_str,
        "Button"_str,
        "Favorite"_str,
        "Switch icon"_str,
        "Filled"_str,
        "Dark mode"_str,
        "Search icons"_str,
        "Toggle favorites"_str,
        "Large, disabled"_str,
        "Toggle filter"_str,
        "List"_str,
        "More actions"_str,
        "Download"_str,
        "Components"_str,
        "Split button"_str,
        "Open export options"_str,
        "Export as PDF"_str,
        "Components"_str,
        "Segmented buttons"_str,
        "Week"_str,
        "Include archived"_str,
        "Components"_str,
        "FAB"_str,
        "Create note"_str,
        "Collapse extended FAB"_str,
        "Expand extended FAB"_str,
        "FAB menu"_str,
        "New document"_str,
        "Components"_str,
        "Dialog"_str,
        "Remove favorite"_str,
        "Remove from favorites"_str,
        "Keyboard shortcuts"_str,
        "Done"_str,
        "Components"_str,
        "Menu"_str,
        "View options"_str,
        "Compact"_str,
        "Show status bar"_str,
        "Apply view"_str,
        "Edit menu"_str,
        "Find in document"_str,
        "Document actions"_str,
        "Duplicate"_str,
        "Sort files"_str,
        "Last edited"_str,
        "Components"_str,
        "Loading & Progress"_str,
        "Components"_str,
        "Slider"_str,
        "Components"_str,
        "Switch"_str,
        "Wi-Fi"_str,
        "Bluetooth"_str,
        "Notifications"_str,
        "Disabled on"_str,
        "Data saver"_str,
        "Right-to-left"_str,
        "Components"_str,
        "Chips"_str,
        "Open calendar"_str,
        "Outdoor"_str,
        "Remove Lin"_str,
        "Near me"_str,
        "Components"_str,
        "Checkbox"_str,
        "Remember device"_str,
        "Select all"_str,
        "Photos"_str,
        "Include metadata"_str,
        "Unavailable option"_str,
        "Components"_str,
        "Radio button"_str,
        "Balanced"_str,
        "Unavailable mode"_str,
        "Components"_str,
        "Top app bar"_str,
        "Save reading queue"_str,
        "Show favorites"_str,
        "Search books"_str,
        "Close search"_str,
        "Components"_str,
        "Styles"_str,
        "Color"_str,
        "Blue"_str,
        "Tonal Spot"_str,
        "Vibrant"_str,
        "Light mode"_str,
        "Dark mode"_str,
        "Styles"_str,
        "Elevation"_str,
        "Styles"_str,
        "Typography"_str,
        "Styles"_str,
        "Shape"_str,
        "Styles"_str,
        "Motion"_str,
        "Emphasized decelerate"_str,
        "Extra long 4"_str,
        "Play preview"_str,
        "Move springs"_str,
        "Reverse springs"_str,
        "Swap content"_str,
        "Fade through"_str,
        "Swap content"_str,
        "Shared axis"_str,
        "Y axis"_str,
        "Swap content"_str,
        "Styles"_str,
        "Components"_str,
        "Expand navigation rail"_str,
        "Styles"_str,
        "Collapse navigation rail"_str,
        "Components"_str,
        "Light mode"_str,
        "Dark mode"_str,
        "Top app bar"_str,
        "Components"_str,
        "Open navigation drawer"_str,
        "Styles"_str,
        "Open navigation drawer"_str,
        "Close navigation drawer"_str,
        "Components"_str,
        "Light mode"_str,
        "Dark mode"_str,
        "Top app bar"_str,
        "Components"_str,
        "Switch"_str,
        "Components"_str,
    };
    constexpr unsigned smoke_action_count = sizeof(smoke_actions) / sizeof(smoke_actions[0]);
    constexpr unsigned compact_navigation_start = smoke_action_count - 11;
    constexpr unsigned inline_navigation_start = compact_navigation_start - 8;
    unsigned smoke_step{};
    bool smoke_passed{}, animating{}, smoke_scroll_wrapped{}, observe_icon_frames{true};
    Option<UiId> resize_scroll, drawer_return_focus;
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
                showcase.resize(size);
            }
            return ui.set_layout(root, LayoutStyleBuilder{}.width(size.width).height(size.height).build());
        },
        [&](const AdvanceResult &advanced) -> Result<empty, UiError> {
            animating = advanced.animations_active || advanced.state_pending;
            auto result = composition.last_result();
            if (result)
                rstd_try(rstd::move(*result), [&](ComposeError error) {
                    eprintln("composition failed page={} stage={} ui={} operation={} path={} line={}",
                             unsigned(showcase.page), unsigned(error.stage),
                             unsigned(error.ui.unwrap_or(UiError::InvalidValue)), error.operation.as_str(),
                             error.path.as_str(), error.source.line());
                    return Err(error.ui.unwrap_or(UiError::InvalidValue));
                });
            if (!frameless)
                rstd_try(showcase.window_bar.publish(surface_generation, showcase.navigation_covers_caption()));
            (void)session.motion().poll_events();
            return Ok(empty{});
        },
        [&](const FrameEvent &event) -> Result<empty, UiError> {
            if (!smoke || event.type != FrameEventType::GpuComplete)
                return Ok(empty{});
            auto view = event.completed_view();
            if (!view || view->identity().surface_generation != surface_generation)
                return Ok(empty{});
            if (observe_icon_frames)
                icon_frames.observe(*view);
            const bool reverse_springs = showcase.page == Page::Motion && smoke_step < smoke_action_count &&
                                         smoke_actions[smoke_step] == "Reverse springs"_str &&
                                         showcase.motion_demo.spring_in_flight();
            if (animating && !reverse_springs) {
                app.request_redraw();
                return Ok(empty{});
            }
            if (view->identity().ui_revision <= last_action_revision)
                return Ok(empty{});
            if (smoke_step < smoke_action_count) {
                const auto mode = navigation_layout(showcase.size.width);
                const bool resize_inline =
                    smoke_step == inline_navigation_start && mode != NavigationLayout::InlineRail;
                const bool resize_compact = smoke_step == compact_navigation_start && mode != NavigationLayout::Compact;
                if (resize_inline || resize_compact) {
                    if (!resize_scroll) {
                        resize_scroll = Some(rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId)));
                        rstd_try(app.resize(resize_inline ? 1000 : 520, Index(initial_size.height)),
                                 Err(UiError::InvalidValue));
                    } else if (action_started.elapsed().as_millis().to_primitive() >= 2000) {
                        eprintln("Showcase did not resize for navigation action {}", smoke_step + 1);
                        return Err(UiError::InvalidValue);
                    }
                    app.request_redraw();
                    return Ok(empty{});
                }
                if (resize_scroll) {
                    const auto scroll = rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId));
                    if (scroll != *resize_scroll) {
                        eprintln("Showcase replaced the scroll node during navigation resize");
                        return Err(UiError::InvalidId);
                    }
                    resize_scroll = None();
                }
                if (smoke_step == 0 || smoke_step == inline_navigation_start ||
                    smoke_step == compact_navigation_start) {
                    const auto selected =
                        find_button(session, "Components"_str, true, Some(true), Some(SemanticsRole::RadioButton));
                    const auto tree = session.semantics().snapshot();
                    const auto *destination = selected ? tree.get(*selected) : nullptr;
                    const auto scroll = rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId));
                    const auto metrics = rstd_try(ScrollView::metrics(ui, scroll));
                    const auto snapshot = session.input().snapshot();
                    if (!snapshot)
                        return Err(UiError::InvalidId);
                    const auto viewport = rstd_try(snapshot->local_to_surface(scroll), Err(UiError::InvalidId));
                    const auto scroll_origin = viewport.map({0, 0});
                    const auto rail_width = mode == NavigationLayout::Compact ? Scalar(0) : showcase_rail_width;
                    const auto bar = showcase.page_bar.id();
                    if (bar.is_ok() != (mode == NavigationLayout::Compact) ||
                        __builtin_fabs(scroll_origin.y - showcase.top_height()) > .01 ||
                        __builtin_fabs(scroll_origin.x - rail_width) > .01) {
                        eprintln("Showcase navigation and app bar overlap at width {}", showcase.size.width);
                        return Err(UiError::InvalidValue);
                    }
                    println("Showcase navigation at width {} rail={} app_bar={} content_y={}", showcase.size.width,
                            rail_width > 0, bar.is_ok(), scroll_origin.y);
                    const auto positioned =
                        destination &&
                        (mode != NavigationLayout::Compact
                             ? destination->bounds.x + destination->bounds.width <= showcase_rail_width &&
                                   destination->bounds.y >= showcase.top_height()
                             : destination->bounds.y >= showcase.top_height() + metrics.viewport.height - .01);
                    if (!positioned) {
                        eprintln("Showcase navigation destination is outside its rail or bottom bar");
                        return Err(UiError::InvalidValue);
                    }
                    if (rail_width > 0) {
                        const auto toggle =
                            find_button(session, mode == NavigationLayout::InlineRail ? "Expand navigation rail"_str
                                                                                      : "Open navigation drawer"_str);
                        const auto *menu = toggle ? tree.get(*toggle) : nullptr;
                        if (!menu || __builtin_fabs(menu->bounds.x + menu->bounds.width / 2 - rail_width / 2) > .01 ||
                            menu->bounds.y < showcase.top_height()) {
                            eprintln("Showcase menu button is outside the rail");
                            return Err(UiError::InvalidValue);
                        }
                    }
                }
                const auto action = smoke_actions[smoke_step];
                if (action == "Save reading queue"_str || action == "Show favorites"_str ||
                    action == "Search books"_str)
                    rstd_try(expect_button(session, "Save reading queue"_str, true,
                                           Some(action != "Save reading queue"_str), Some(SemanticsRole::Checkbox)));
                if (action == "Components"_str && showcase.page == Page::TopAppBar &&
                    mode != NavigationLayout::ModalRail)
                    rstd_try(expect_button(session, "Save reading queue"_str, true, Some(false),
                                           Some(SemanticsRole::Checkbox)));
                const bool has_title_bar = showcase.shows_app_bar() || showcase.shows_window_bar();
                const bool scrolling_heading = has_title_bar && showcase.page == Page::TopAppBar &&
                                               (action == "Search books"_str ||
                                                (action == "Components"_str && mode != NavigationLayout::ModalRail));
                const auto heading_progress = has_title_bar ? showcase.app_bar_scroll.progress().overlap_fraction : 0;
                if (scrolling_heading && heading_progress == 0) {
                    const auto scroll = rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId));
                    rstd_try(ScrollView::set_offset(ui, scroll, {0, 40}));
                    app.request_redraw();
                    return Ok(empty{});
                }
                if (scrolling_heading || action == "Show favorites"_str || smoke_step == compact_navigation_start) {
                    const auto title = page_title(showcase.page);
                    const auto tree = session.semantics().snapshot();
                    unsigned title_count{};
                    bool title_in_bar{};
                    Scalar title_opacity{};
                    const auto snapshot = session.input().snapshot();
                    for (const auto &node : tree.nodes()) {
                        if (node.properties.role != SemanticsRole::Text || node.properties.label.as_str() != title)
                            continue;
                        ++title_count;
                        title_in_bar |= node.bounds.y < showcase.top_height();
                        if (snapshot)
                            if (const auto *visual = snapshot->get(node.id.node))
                                title_opacity = visual->properties.opacity;
                    }
                    if (title_count != 1 || title_in_bar != (heading_progress >= .5) ||
                        (scrolling_heading && heading_progress < 1 &&
                         !(title_in_bar && title_opacity > 0 && title_opacity < 1))) {
                        eprintln("Showcase page title {} transition is invalid at {}", title, heading_progress);
                        return Err(UiError::InvalidValue);
                    }
                }
                if (!is_top_level(showcase.page) && (find_button(session, "Open navigation drawer"_str) ||
                                                     find_button(session, "Expand navigation rail"_str) ||
                                                     find_button(session, "Collapse navigation rail"_str)))
                    return Err(UiError::InvalidValue);
                if (action == "Close search"_str) {
                    bool editor_focused{};
                    const auto tree = session.semantics().snapshot();
                    for (const auto &node : tree.nodes())
                        editor_focused |= node.focused && node.properties.role == SemanticsRole::TextField &&
                                          node.properties.label.as_str() == "Search the library"_str;
                    if (!editor_focused)
                        return Err(UiError::InvalidValue);
                }
                if (action == "Components"_str && showcase.page == Page::TopAppBar &&
                    showcase.app_bars_demo.scroll_progress().collapsed_fraction < 1) {
                    if (action_started.elapsed().as_millis().to_primitive() >= 2000)
                        return Err(UiError::InvalidValue);
                    const auto viewport =
                        rstd_try(showcase.app_bars_demo.scroll_viewport().id(), Err(UiError::InvalidId));
                    rstd_try(ScrollView::set_offset(ui, viewport, {0, 100}));
                    app.request_redraw();
                    return Ok(empty{});
                }
                if (action == "Styles"_str && showcase.rail_expanded && mode == NavigationLayout::InlineRail) {
                    const auto scroll = rstd_try(showcase.page_scroll.id(), Err(UiError::InvalidId));
                    const auto metrics = rstd_try(ScrollView::metrics(ui, scroll));
                    if (__builtin_fabs(metrics.viewport.width - (showcase.size.width - showcase_expanded_rail_width)) >
                        1)
                        return Err(UiError::InvalidValue);
                }
                if (showcase.drawer_open) {
                    const auto rail = rstd_try(showcase.drawer_sheet.id(), Err(UiError::InvalidId));
                    const auto snapshot = session.input().snapshot();
                    const auto *sheet = snapshot ? snapshot->get(rail) : nullptr;
                    if (!sheet)
                        return Err(UiError::InvalidId);
                    const auto transform = rstd_try(snapshot->local_to_surface(rail));
                    const auto &bounds = sheet->layout_bounds;
                    if (__builtin_fabs(transform.map({bounds.x, bounds.y}).y) > .01 ||
                        __builtin_fabs(bounds.height - showcase.size.height) > .01 ||
                        find_button(session, "Close window"_str)) {
                        eprintln("Showcase drawer does not cover the window");
                        return Err(UiError::InvalidValue);
                    }
                    const auto close = find_button(session, "Close navigation drawer"_str);
                    if (!close || session.input().focused() != Some(UiId(close->node))) {
                        eprintln("Showcase drawer did not focus its close button");
                        return Err(UiError::InvalidValue);
                    }
                    if (action == "Close navigation drawer"_str) {
                        const auto first =
                            find_button(session, "Components"_str, true, {}, Some(SemanticsRole::RadioButton));
                        if (!first)
                            return Err(UiError::InvalidId);
                        rstd_try(session.input().move_focus(FocusDirection::Next), Err(UiError::InvalidValue));
                        if (session.input().focused() != Some(UiId(first->node)))
                            return Err(UiError::InvalidValue);
                        rstd_try(session.input().move_focus(FocusDirection::Previous), Err(UiError::InvalidValue));
                        if (session.input().focused() != Some(UiId(close->node)))
                            return Err(UiError::InvalidValue);
                    }
                } else if (drawer_return_focus) {
                    if (session.input().focused() != drawer_return_focus) {
                        eprintln("Showcase drawer did not restore its trigger focus");
                        return Err(UiError::InvalidValue);
                    }
                    drawer_return_focus = None();
                }
                if (action == "Search icons"_str)
                    observe_icon_frames = false;
                const bool disabled_sample = action == "Large, disabled"_str || action == "Disabled on"_str ||
                                             action == "Unavailable option"_str || action == "Unavailable mode"_str;
                const auto back = !is_top_level(showcase.page) && !showcase.drawer_open &&
                                  ((action == "Components"_str && parent_page(showcase.page) == Page::Components) ||
                                   (action == "Styles"_str && parent_page(showcase.page) == Page::Styles));
                const auto target = find_button(session, action, !disabled_sample, {},
                                                back ? Some(SemanticsRole::Button) : None<SemanticsRole>());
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
                    rstd_try(
                        expect_button(session, "Comfortable"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::RadioButton)));
                }
                if (action == "Show status bar"_str) {
                    rstd_try(expect_button(session, "Compact"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                    rstd_try(expect_button(session, action, true, Some(false), Some(SemanticsRole::Checkbox)));
                }
                if (action == "Apply view"_str)
                    rstd_try(
                        expect_button(session, "Show status bar"_str, true, Some(true), Some(SemanticsRole::Checkbox)));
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
                    rstd_try(
                        expect_button(session, "Components"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                if (showcase.page == Page::Styles)
                    rstd_try(expect_button(session, "Styles"_str, true, Some(true), Some(SemanticsRole::RadioButton)));
                auto performed = session.semantics().perform(*target, SemanticsAction::Activate);
                if (performed.is_err()) {
                    const auto error = performed.unwrap_err();
                    eprintln("showcase activation failed for {} on page {} with input error {}", action,
                             unsigned(showcase.page), unsigned(error));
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
                if (action == "Open navigation drawer"_str)
                    drawer_return_focus = Some(UiId(target->node));
                if (!disabled_sample)
                    last_action_revision = view->identity().ui_revision;
                action_started = rstd::time::Instant::now();
                smoke_scroll_wrapped = false;
                ++smoke_step;
                println("Showcase action {}/{} {}", smoke_step, smoke_action_count, action);
                app.request_redraw();
            } else {
                smoke_passed = showcase.page == Page::Components && !showcase.drawer_open && !showcase.rail_expanded &&
                               showcase.dark && showcase.clicks == 1 && showcase.icon_modes.favorite &&
                               showcase.icon_modes.alternate && icon_frames.passed() && showcase.icon_clicks == 1 &&
                               showcase.icon_buttons.icon_checked == 1 && showcase.icon_buttons.checked == 1 &&
                               showcase.split_buttons.exported_pdf && !showcase.split_buttons.export_expanded &&
                               showcase.segmented_buttons.selected == 1 && showcase.segmented_buttons.archived &&
                               showcase.groups.selected == 1 && showcase.groups.last_action == "Download"_str &&
                               showcase.popups.favorite_removed && showcase.popups.shortcuts_closed &&
                               showcase.popups.edit_action == "Find in document"_str &&
                               showcase.popups.applied_layout == Some(Index(1)) && showcase.popups.show_status_bar &&
                               showcase.popups.command_action == "Document duplicated"_str &&
                               showcase.popups.sort_order == 1 && !showcase.switch_demo.wifi &&
                               showcase.switch_demo.bluetooth && !showcase.switch_demo.notifications &&
                               !showcase.switch_demo.data_saver && showcase.switch_demo.mirrored &&
                               showcase.chips_demo.passed() && showcase.selection_demo.passed() &&
                               showcase.app_bars_demo.passed() && showcase.color_demo.seed == usize(1) &&
                               showcase.color_demo.variant == usize(2) && showcase.motion_demo.passed();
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
