module;
#include <rstd/macro.hpp>

module vui.material3.showcase;
import :app;
import :shared.style;
import :pages;
import :icons;
import :app.chrome;
import :app.smoke;
import vui.host;
import vui.material3.adaptive;
import vui.material3.tokens.components;
import vui.material3;
import vectext;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace vui::material3;
using adaptive::ExpandedWidthLowerBound;
using adaptive::MediumWidthLowerBound;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace showcase;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::ffi::CStr;
using rstd::io::eprintln;
using rstd::io::println;
using rstd::rc::Rc;
using vectext::SystemTextService;

namespace {
constexpr Size initial_size { 820, 760 };
constexpr Scalar showcase_rail_width = tokens::NavigationRailCollapsedTokens::ContainerWidth;
constexpr Scalar showcase_expanded_rail_width = tokens::NavigationRailExpandedTokens::ContainerWidthMinimum;

enum class NavigationLayout { Compact,
                              ModalRail,
                              InlineRail };

constexpr auto navigation_layout(Scalar width) -> NavigationLayout {
    if (width < MediumWidthLowerBound)
        return NavigationLayout::Compact;
    return width < ExpandedWidthLowerBound ? NavigationLayout::ModalRail : NavigationLayout::InlineRail;
}

struct NavigationViewport {
    bool rail;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto scroll = usize(rail ? 1 : 0);
        Size side;
        if (rail)
            side = rstd_try(context.measure_child(usize(0), { limits.max_width, limits.max_height }));
        const auto remaining = limits.max_width ? Some(max(Scalar(0), *limits.max_width - side.width)) : None<Scalar>();
        const auto body = rstd_try(context.measure_child(scroll, { remaining, limits.max_height }));
        return Ok(Size { side.width + body.width, max(side.height, body.height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto scroll = usize(rail ? 1 : 0);
        Scalar leading {};
        if (rail) {
            const auto desired = rstd_try(context.desired_child(usize(0)));
            leading = min(size.width, desired.width);
            rstd_try(context.arrange_child(usize(0), { 0, 0, leading, size.height }));
        }
        return context.arrange_child(scroll, { leading, 0, size.width - leading, size.height });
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
    auto title_text = compose::text(title).format(format).color(color).style(
        NodeStyleBuilder {}.opacity(opacity).transform({ 1, 0, 0, 1, 0, offset }).hit_test_visible(false).build());
    if (exposed)
        return with_semantics(rstd::move(title_text), { .role = SemanticsRole::Text, .label = String::make(title) });
    return title_text;
}

struct Destination {
    Page page;
    VectorIcon (*icon)();
};

constexpr Destination destinations[] {
    { Page::Components, symbols::home },
    { Page::Styles, symbols::settings },
};

auto destination_icon(const Destination &destination, bool selected) -> ButtonSlot {
    return ButtonSlot { [icon = destination.icon(), selected](const ButtonContentScope &style) {
        return symbol(icon, style.icon_size, style.color, selected ? 1 : 0).unwrap();
    } };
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

struct ShowcaseStates {
    State<ButtonDemo> buttons;
    State<SplitButtonDemo> split_buttons;
    State<SegmentedButtonDemo> segmented_buttons;
    State<PopupState> popups;
    ColorState color;
    State<ShapeState> shapes;
    State<IndicatorsDemo> indicators;
    State<SlidersDemo> sliders;
    State<SwitchDemo> switches;
    State<ChipsDemo> chips;
    State<SelectionDemo> selection;
    State<AppBarsState> app_bars;
    State<Scalar> title_overlap;
    State<bool> diagnostics;
    SnackbarHostState snackbar;
    State<SheetShowcaseState> sheets;
    SearchShowcaseState search;
    State<PickerDemoState> pickers;
    TimePickerState inline_time;
};

struct Showcase {
    Composition &composition;
    WindowBar window_bar;
    bool client_decorated;
    Page page { Page::Components };
    Size size { initial_size };
    bool dark {}, drawer_open {}, rail_expanded {};
    Option<ShowcaseStates> states;
    PopupDemo popups;
    ColorDemo color_demo;
    ShapeDemo shape_demo;
    MotionDemo motion_demo;
    AppBarsDemo app_bars_demo;
    TopAppBarScrollState app_bar_scroll;
    NodeRef page_scroll, page_bar, window_viewport, drawer_sheet, date_anchor;
    NodeRef color_wheel_sample;

    void set_drawer_open(bool open) {
        if (drawer_open == open)
            return;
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
                page_bar = NodeRef {};
        }
        size = next;
        composition.invalidate();
    }

    void navigate(Page next) {
        if (drawer_open)
            set_drawer_open(false);
        if (page == next)
            return;
        if (page == Page::Motion)
            motion_demo.leave();
        if (states) {
            if (page == Page::Shape)
                shape_demo.leave(states->shapes);
            if (page == Page::TopAppBar)
                app_bars_demo.leave(states->app_bars);
            if (page == Page::Sheets)
                states->sheets.set(SheetShowcaseState {}).unwrap();
            if (page == Page::Search)
                states->search.active.set(SearchExample::Closed).unwrap();
            if (page == Page::DatePickers || page == Page::TimePickers)
                states->pickers.update([](PickerDemoState current) {
                                   current.dialog = PickerDialog::None;
                                   return current;
                               })
                    .unwrap();
            popups.leave(states->popups);
            color_demo.leave(states->color);
            states->title_overlap.set(Scalar(0)).unwrap();
        }
        page = next;
        page_scroll = NodeRef {};
        if (page == Page::DatePickers)
            date_anchor = NodeRef {};
        if (page == Page::ColorPicker)
            color_wheel_sample = NodeRef {};
        app_bar_scroll.reset();
        composition.invalidate();
    }

    auto toggle_theme() -> vui::material3::ClickAction {
        return vui::material3::ClickAction { [this] {
            dark = !dark;
            composition.invalidate();
        } };
    }

    auto top_level_page() const -> Page { return is_top_level(page) ? page : parent_page(page); }

    auto shows_window_bar() const -> bool { return client_decorated && window_bar.visible(); }

    auto shows_app_bar() const -> bool { return navigation_layout(size.width) == NavigationLayout::Compact; }

    auto navigation_covers_caption(UiSession &session) const -> bool {
        const auto id = drawer_sheet.id();
        const auto snapshot = session.input().snapshot();
        if (!id || !snapshot)
            return false;
        const auto *sheet = snapshot->get(*id);
        if (!sheet)
            return false;
        const auto visible = visible_surface_bounds(*snapshot, *id, sheet->layout_bounds);
        return visible && visible->y < caption_height();
    }

    auto caption_height() const -> Scalar { return shows_window_bar() ? WindowBar::height : 0; }

    auto top_height() const -> Scalar {
        return caption_height() + (shows_app_bar() ? top_app_bar_collapsed_height() : 0);
    }

    auto select_destination(Page destination) -> vui::material3::ClickAction {
        return vui::material3::ClickAction { [this, destination] {
            navigate(destination);
        } };
    }

    auto bottom_bar() -> Element {
        Vec<Element> items;
        for (const auto &destination : destinations) {
            const bool selected = page == destination.page;
            auto item = short_navigation_bar_item({ .label = String::make(page_title(destination.page)),
                                                    .selected = selected,
                                                    .on_click = select_destination(destination.page),
                                                    .icon = destination_icon(destination, selected) });
            items.push(rstd::move(item).key(compose::Key { Serial(destination.page) }));
        }
        return short_navigation_bar({ .items = rstd::move(items) });
    }

    auto navigation_button() -> Element {
        if (!is_top_level(page)) {
            const auto parent = parent_page(page);
            return back_button(page_title(parent), select_destination(parent));
        }
        if (navigation_layout(size.width) == NavigationLayout::InlineRail) {
            const auto label = rail_expanded ? "Collapse navigation rail"_str : "Expand navigation rail"_str;
            return navigation_menu_button(label, rail_expanded, vui::material3::ClickAction { [this] {
                                              set_rail_expanded(!rail_expanded);
                                          } });
        }
        return navigation_menu_button("Open navigation drawer"_str, false, vui::material3::ClickAction { [this] {
                                          set_drawer_open(true);
                                      } });
    }

    auto side_rail(Element control, bool expanded, bool modal, Scalar top) -> Element {
        Vec<Element> items;
        const auto position = expanded ? NavigationItemIconPosition::Start : NavigationItemIconPosition::Top;
        for (const auto &destination : destinations) {
            const bool selected = top_level_page() == destination.page;
            auto item = wide_navigation_rail_item({ .label = String::make(page_title(destination.page)),
                                                    .selected = selected,
                                                    .on_click = select_destination(destination.page),
                                                    .options = { .icon_position = position },
                                                    .icon = destination_icon(destination, selected) });
            items.push(rstd::move(item).key(compose::Key { Serial(destination.page) }));
        }
        auto header = center_navigation_control(rstd::move(control), showcase_rail_width);
        if (!modal && !shows_window_bar()) {
            auto mode = theme_button(dark, toggle_theme());
            header =
                compose::Column { rstd::move(header), center_navigation_control(rstd::move(mode), showcase_rail_width) }
                    .gap(4);
        }
        return wide_navigation_rail({ .items = rstd::move(items),
                                      .expanded = expanded,
                                      .options = { .header = Some(rstd::move(header)),
                                                   .expanded_width = Some(Scalar(showcase_expanded_rail_width)),
                                                   .top_padding = top,
                                                   .modal = modal,
                                                   .header_spacing = modal ? Some(Scalar(24)) : None<Scalar>() } });
    }

    auto drawer() -> Element {
        auto close = vui::material3::ClickAction { [this] {
            set_drawer_open(false);
        } };
        auto sheet = Content { [owner = compose::borrow(*this), close] [[vui::compose]] () -> Element {
            auto sheet_ref = compose::node();
            compose::on_commit([owner, sheet_ref](CommittedContext &) -> ComposeResult<empty> {
                owner->drawer_sheet = sheet_ref;
                return Ok(empty {});
            });
            auto control = navigation_menu_button("Close navigation drawer"_str, true, close);
            return owner->side_rail(rstd::move(control), true, true, tokens::NavigationRailExpandedTokens::TopSpace)
                .reference(sheet_ref);
        } };
        ModalNavigationDrawerOptions options;
        if (navigation_layout(size.width) != NavigationLayout::InlineRail)
            options.swipe = Some(
                ModalNavigationDrawerSwipe { vui::material3::ClickAction { [this] {
                    set_drawer_open(true);
                } } });
        return modal_wide_navigation_rail({ .expanded = drawer_open,
                                            .viewport = window_viewport,
                                            .on_dismiss_request = rstd::move(close),
                                            .options = rstd::move(options),
                                            .sheet = rstd::move(sheet) });
    }

    auto compact_app_bar(Scalar title_progress) -> Element {
        auto navigation = navigation_button();
        auto mode = theme_button(dark, toggle_theme());
        const auto title = page_title(page);
        return top_app_bar(
            { .title = String::make(title),
              .options = { .overlap_fraction = title_progress },
              .navigation = Some(ButtonSlot { [navigation = rstd::move(navigation)](const ButtonContentScope &) {
                  return Element(navigation);
              } }),
              .actions = Some(
                  ButtonSlot { [mode = rstd::move(mode)](const ButtonContentScope &) {
                      return Element(mode);
                  } }),
              .title_content = Some(ButtonSlot { [page = page, title_progress](const ButtonContentScope &scope) {
                  return scrolling_title(page_title(page),
                                         scope.text_style.view(),
                                         scope.color,
                                         title_progress,
                                         12 * (1 - title_progress),
                                         title_progress >= .5);
              } }) });
    }

    auto caption_slots(const Theme &theme, Scalar overlap, State<bool> diagnostics, bool diagnostics_enabled)
        -> CaptionSlots {
        if (shows_app_bar())
            return {};
        auto format = theme.typography.get(TypographyRole::TitleSmall).format();
        format.max_lines = 1;
        format.overflow = TextOverflow::Ellipsis;
        auto title = compose::Stack { scrolling_title("Vui Material 3"_str, format, theme.colors.on_surface, 1 - overlap, -16 * overlap, overlap < .5),
                                      scrolling_title(page_title(page), format, theme.colors.on_surface, overlap, 16 * (1 - overlap), overlap >= .5) }
                         .style(NodeStyleBuilder {}.hit_self(false).build());
        auto mode = window_title_bar_icon_button({ .action = theme_action(dark, toggle_theme()) });
        auto panel = window_title_bar_icon_button(
            { .action = window_bar.diagnostics_action(diagnostics, diagnostics_enabled) });
        auto actions = compose::Row { rstd::move(panel), rstd::move(mode) }.gap(3);
        return { Some(rstd::move(title)), Some(rstd::move(actions)) };
    }

    auto page_content(const Theme &theme, Scalar width, const ShowcaseStates &state, const ColorScheme &preview)
        -> Element {
        switch (page) {
        case Page::Components:
            return home(theme, width, Action<void(Page)> { [this](Page next) {
                            navigate(next);
                        } });
        case Page::Button:
            return buttons_page(theme, width, state.buttons);
        case Page::SplitButtons:
            return split_buttons_page(theme, width, state.split_buttons);
        case Page::SplitView:
            return split_view_page(theme, width);
        case Page::Toolbars:
            return toolbars_page(theme, width);
        case Page::Gestures:
            return gestures_page(theme, width);
        case Page::DatePickers:
            return date_pickers_page(theme, width, state.pickers, date_anchor);
        case Page::TimePickers:
            return time_pickers_page(theme, width, state.pickers, state.inline_time);
        case Page::ColorPicker:
            return color_picker_page(theme, width, color_wheel_sample);
        case Page::SegmentedButtons:
            return segmented_buttons_page(theme, width, state.segmented_buttons);
        case Page::FloatingActionButtons:
            return fab_buttons_page(theme, width);
        case Page::Dialog:
            return dialog_page(theme, width, state.popups);
        case Page::Menu:
            return menu_page(theme, width, state.popups, compose::borrow(popups));
        case Page::Snackbar:
            return snackbar_page(theme, width, state.snackbar);
        case Page::Tooltip:
            return tooltip_page(theme, width);
        case Page::Indicators:
            return indicators_page(theme, width, state.indicators);
        case Page::Slider:
            return sliders_page(theme, width, state.sliders);
        case Page::Scrollbar:
            return scrollbars_page(theme, width);
        case Page::Switch:
            return switches_page(theme, width, state.switches);
        case Page::Chips:
            return chips_page(theme, width, state.chips);
        case Page::Checkbox:
            return checkbox_page(theme, width, state.selection);
        case Page::RadioButton:
            return radio_page(theme, width, state.selection);
        case Page::TopAppBar:
            return app_bars_page(theme, width, state.app_bars, compose::borrow(app_bars_demo));
        case Page::Tabs:
            return tabs_page(theme, width);
        case Page::Lists:
            return list_items_page(theme, width);
        case Page::Cards:
            return cards_page(theme, width);
        case Page::TextFields:
            return text_fields_page(theme, width);
        case Page::Search:
            return search_page(theme, width, state.search);
        case Page::Sheets:
            return sheets_page(theme, width, state.sheets);
        case Page::ScrollFields:
            return scroll_fields_page(theme, width);
        case Page::Carousel:
            return carousel_page(theme, width);
        case Page::Styles:
            return styles_page(theme,
                               width,
                               vui::material3::ClickAction { [this] {
                                   navigate(Page::Color);
                               } },
                               vui::material3::ClickAction { [this] {
                                   navigate(Page::Elevation);
                               } },
                               vui::material3::ClickAction { [this] {
                                   navigate(Page::Typography);
                               } },
                               vui::material3::ClickAction { [this] {
                                   navigate(Page::Shape);
                               } },
                               vui::material3::ClickAction { [this] {
                                   navigate(Page::Motion);
                               } });
        case Page::Color:
            return color_page(theme, width, preview, state.color, compose::borrow(color_demo));
        case Page::Elevation:
            return elevation_page(theme, width);
        case Page::Typography:
            return typography_page(theme, width);
        case Page::Shape:
            return shape_page(theme, width, state.shapes, compose::borrow(shape_demo));
        case Page::Motion:
            return motion_page(theme, width, compose::borrow(motion_demo));
        }
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    }

    auto screen_body(const ShowcaseStates &state, const ColorScheme &preview, const Theme &theme) -> Element {
        const auto navigation = navigation_layout(size.width);
        const bool show_rail = navigation != NavigationLayout::Compact;
        const bool fade_title = shows_app_bar() || shows_window_bar();
        auto content = with_constraints(
            compose::Key { "page-width"_str },
            [owner = compose::borrow(*this), theme, state, preview, fade_title](CompositionContext &,
                                                                                LayoutConstraints limits) -> Element {
                const auto viewport_width = limits.max_width.unwrap_or(Scalar(owner->size.width));
                const Scalar margin = viewport_width < 560 ? 18 : 28;
                const auto width = min(Scalar(740), max(Scalar(264), viewport_width - 2 * margin));
                auto body = owner->page_content(theme, width, state, preview);
                const auto title_role = width >= 450 ? TypographyRole::DisplayMedium : TypographyRole::HeadlineLarge;
                auto heading = Content { [title = page_title(owner->page),
                                          format = theme.typography.get(title_role).format(),
                                          color = theme.colors.on_surface,
                                          overlap = state.title_overlap,
                                          fade_title] [[vui::compose]] () -> Element {
                                   const auto progress = fade_title ? compose::read(overlap.value()) : Scalar(0);
                                   return scrolling_title(title, format, color, 1 - progress, 0, progress < .5);
                               } }.compose(compose::Key { "page-heading"_str });
                auto content = compose::Column { rstd::move(heading), rstd::move(body) }.gap(22);
                return compose::Stack {
                    compose::Stack { rstd::move(content) }.style(
                        NodeStyleBuilder {}.width(width).horizontal(Alignment::Center).hit_self(false).build())
                }
                    .style(NodeStyleBuilder {}.width(viewport_width).padding(margin).hit_self(false).build());
            });
        const auto top_level = is_top_level(page);
        const bool show_bottom_bar = top_level && !show_rail;
        auto scroll = scroll_view(rstd::move(content), { .motion = { .enabled = true } })
                          .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build())
                          .reference(page_scroll)
                          .key(compose::Key { Serial(page) });
        auto scrolling = with_top_app_bar_scroll({ .scroll_view = page_scroll,
                                                   .state = app_bar_scroll,
                                                   .on_change =
                                                       [scroll = app_bar_scroll, overlap = state.title_overlap] {
                                                           overlap.set(scroll.progress().overlap_fraction).unwrap();
                                                       },
                                                   .content = rstd::move(scroll) });
        Option<Element> notice;
        if (page == Page::Snackbar)
            notice =
                Some(compose::Stack { snackbar_host({ .state = state.snackbar }) }.padding(12).hit_self(false));
        Vec<Element> sections;
        if (shows_window_bar()) {
            sections.push(Content { [owner = compose::borrow(*this),
                                     theme,
                                     overlap = state.title_overlap,
                                     diagnostics = state.diagnostics] [[vui::compose]] () -> Element {
                              const auto progress = compose::read(overlap.value());
                              const auto diagnostics_enabled = compose::read(diagnostics);
                              auto caption = owner->caption_slots(theme, progress, diagnostics, diagnostics_enabled);
                              return owner->window_bar.view(theme, owner->size.width, {}, progress, 0, rstd::move(caption));
                          } }.compose(compose::Key { "window-bar"_str }));
        }
        if (shows_app_bar()) {
            sections.push(Content {
                [owner = compose::borrow(*this), overlap = state.title_overlap] [[vui::compose]] () -> Element {
                    const auto progress = compose::read(overlap.value());
                    return owner->compact_app_bar(progress).reference(owner->page_bar);
                } }.compose(compose::Key { "page-app-bar"_str }));
        }
        Vec<Element> viewport_children;
        constexpr auto rail_top = tokens::NavigationRailCollapsedTokens::TopSpace;
        const auto top_padding = max(Scalar(0), rail_top - top_height());
        if (show_rail) {
            auto control = navigation_button();
            viewport_children.push(side_rail(rstd::move(control), rail_expanded, false, top_padding)
                                       .key(compose::Key { "navigation-rail"_str }));
        }
        viewport_children.push(rstd::move(scrolling).key(compose::Key { "page-scroll"_str }));
        auto viewport = element(NavigationViewport { show_rail }, rstd::move(viewport_children))
                            .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
                            .key(compose::Key { "navigation-viewport"_str });
        Option<Element> top;
        if (!sections.is_empty())
            top = Some(compose::Column { rstd::move(sections) }.hit_self(false));
        auto optional_bar = [](Option<Element> bar) -> compose::OptionalContent {
            if (!bar)
                return {};
            return [bar = rstd::move(bar).unwrap()] {
                return bar;
            };
        };
        return scaffold({
                            .options = { .container_color = Some(Color(theme.colors.surface)) },
                            .top_bar = optional_bar(rstd::move(top)),
                            .bottom_bar = show_bottom_bar
                                              ? compose::OptionalContent { [this] {
                                                    return bottom_bar();
                                                } }
                                              : compose::OptionalContent {},
                            .snackbar = optional_bar(rstd::move(notice)),
                            .content = [viewport](const ScaffoldScope &scope) {
                                return scope.pad(viewport);
                            },
                        })
            .layout(LayoutStyleBuilder {}.width(size.width).height(size.height).build())
            .reference(window_viewport);
    }

    auto screen_with_overlays(Element body, Vec<Element> overlays, const ShowcaseStates &state, const Theme &theme)
        -> Element {
        overlays.push(popup_overlays(theme, state.popups, compose::borrow(popups), page == Page::Dialog, page == Page::Menu));
        if (page == Page::Sheets)
            overlays.push(sheet_overlays(theme, state.sheets).key(compose::Key { "sheet-examples"_str }));
        if (page == Page::Search)
            overlays.push(search_overlays(theme, state.search).key(compose::Key { "search-examples"_str }));
        if (page == Page::DatePickers || page == Page::TimePickers)
            overlays.push(picker_overlays(state.pickers, date_anchor).key(compose::Key { "picker-examples"_str }));
        if (page == Page::Color)
            overlays.push(
                color_overlay(state.color, compose::borrow(color_demo)).key(compose::Key { "color-scheme"_str }));
        if (page == Page::Shape)
            overlays.push(
                shape_overlay(state.shapes, compose::borrow(shape_demo)).key(compose::Key { "shape-selection"_str }));
        overlays.push(drawer().key(compose::Key { "navigation-drawer"_str }));
        return window_popup_host(rstd::move(body), rstd::move(overlays));
    }
};

[[vui::compose]]
auto showcase_content(Borrowed<Showcase> owner, bool initial_diagnostics) -> Element {
    auto host = compose::remember({ owner->page == Page::Snackbar }, [] {
        return SnackbarHostState {};
    });
    auto make_search_query = [] {
        return rstd::rc::make_rc<TextEdit>(TextEdit::create(""_str).unwrap());
    };
    auto full_screen_query = compose::remember(make_search_query);
    auto docked_query = compose::remember(make_search_query);
    struct SearchPageResources {
        NodeRef full_screen, docked;
        Rc<TextEdit> inline_query;
    };
    auto search_page =
        compose::remember_ref<SearchPageResources>({ owner->page == Page::Search }, [make_search_query] {
            return SearchPageResources { .inline_query = make_search_query() };
        });
    const auto *search_resources = vui::compose::require(search_page.get());
    auto search = SearchShowcaseState {
        compose::state(SearchExample::Closed),
        { full_screen_query, search_resources->full_screen, compose::state(String {}) },
        { docked_query, search_resources->docked, compose::state(String {}) },
        search_resources->inline_query.clone(),
    };
    ShowcaseStates state {
        compose::state(ButtonDemo {}),
        compose::state(SplitButtonDemo {}),
        compose::state(SegmentedButtonDemo {}),
        compose::state(PopupState {}),
        { compose::state(ColorSettings {}), compose::state(false) },
        compose::state(ShapeState {}),
        compose::state(IndicatorsDemo {}),
        compose::state(SlidersDemo {}),
        compose::state(SwitchDemo {}),
        compose::state(ChipsDemo {}),
        compose::state(SelectionDemo {}),
        compose::state(AppBarsState {}),
        compose::state(Scalar(0)),
        compose::state(initial_diagnostics),
        host,
        compose::state(SheetShowcaseState {}),
        rstd::move(search),
        compose::state(PickerDemoState {}),
        remember_time_picker_state(PickerDemoState {}.time, TimePickerMode::Scroll),
    };
    compose::on_commit([owner, state](CommittedContext &) -> ComposeResult<empty> {
        owner->states = Some(ShowcaseStates(state));
        return Ok(empty {});
    });
    const auto settings = compose::read(state.color.settings.value());
    const auto dark = owner->dark;
    auto theme = dark ? dark_theme() : light_theme();
    auto preview = theme.colors;
    if (settings.apply_to_showcase || owner->page == Page::Color) {
        preview = compose::remember({ settings.seed.to_primitive(),
                                      settings.variant.to_primitive(),
                                      settings.contrast.to_primitive(),
                                      dark },
                                    [settings, dark] {
                                        return selected_color_scheme(settings, dark);
                                    });
        if (settings.apply_to_showcase)
            theme.colors = preview;
    }
    auto screen = ComboBoxHostArgs {
        .content = [owner, state, preview] {
            return toolbar_host({ .content = [owner, state, preview] {
                return owner->screen_body(state, preview, current_theme());
            } });
        },
        .host = [owner, state](Element body, Vec<Element> overlays) {
            return owner->screen_with_overlays(rstd::move(body), rstd::move(overlays), state, current_theme());
        },
    };
    return with_theme({
        .theme = theme,
        .content = [screen] {
            return tooltip_host({ .content = [screen] {
                return color_picker_host({ .content = [screen] {
                    return combo_box_host(screen);
                } });
            } });
        },
    });
}

} // namespace

auto showcase::run(int argc, char **argv) -> int {
    bool run_smoke {}, run_picker_smoke {}, frameless {}, diagnostics {}, open_color_picker {};
    Index width = Index(initial_size.width);
#if LITO_FEAT_DEBUG && !defined(__wasm__)
    vui::debug::Options debug {};
#endif
    auto shadow = ClientShadow::Default;
    auto transparency = WindowTransparency::Default;
    for (int i = 1; i < argc; ++i) {
        const auto argument = CStr::from_ptr(argv[i]).to_str().ok();
        if (argument && *argument == "--smoke"_str)
            run_smoke = true;
        else if (argument && *argument == "--smoke-pickers"_str)
            run_picker_smoke = true;
        else if (argument && *argument == "--diagnostics"_str)
            diagnostics = true;
        else if (argument && *argument == "--compact"_str)
            width = 420;
#if LITO_FEAT_DEBUG && !defined(__wasm__)
        else if (argument && *argument == "--debug-port"_str && i + 1 < argc && !debug.port && !debug.socket) {
            auto value = CStr::from_ptr(argv[++i]).to_str();
            auto port = rstd::from_str<u16>(value.unwrap_or(""_str));
            if (!port || *port == u16()) {
                eprintln("Expected a TCP port from 1 to 65535");
                return 2;
            }
            debug.port = port->to_primitive();
        }
#if defined(__linux__) && !defined(__ANDROID__)
        else if (argument && *argument == "--debug-socket"_str && i + 1 < argc && !debug.port && !debug.socket)
            debug.socket = argv[++i];
#endif
        else if (argument && *argument == "--debug-write"_str)
            debug.write = true;
        else if (argument && *argument == "--debug-inspect"_str)
            debug.inspect = true;
#endif
        else if (argument && *argument == "--color-picker"_str)
            open_color_picker = true;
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
            eprintln("usage: showcase [--smoke|--smoke-pickers] [--diagnostics] [--color-picker] [--compact] "
#if LITO_FEAT_DEBUG && !defined(__wasm__)
                     "[--debug-port PORT"
#if defined(__linux__) && !defined(__ANDROID__)
                     " | --debug-socket PATH"
#endif
                     "] [--debug-write] [--debug-inspect] "
#endif
                     "[--frameless] [--transparent|--opaque] "
                     "[--shadow=default|subtle|none]");
            return 2;
        }
    }
#if LITO_FEAT_DEBUG && !defined(__wasm__)
    const bool debugging = debug.socket || debug.port;
    if ((debugging && (run_smoke || run_picker_smoke)) || (!debugging && (debug.write || debug.inspect))) {
        eprintln("Debug permissions require a debug endpoint. Disable the built-in smoke driver when using one.");
        return 2;
    }
#endif
    if (run_smoke && !ShowcaseSmoke::verify_icon_pixels()) {
        eprintln("Showcase vector icon pixels failed validation");
        return 1;
    }

    Application app;
    auto opened = app.open({ .title = "Vui Material 3 Showcase",
                             .width = width,
                             .height = Index(initial_size.height),
                             .validation = false,
                             .decoration = frameless ? WindowDecoration::Frameless : WindowDecoration::Client,
                             .client_shadow = shadow,
                             .client_corner_radius = window_corner_radius,
                             .transparency = transparency,
                             .diagnostics = diagnostics });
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
#if LITO_FEAT_DEBUG && !defined(__wasm__)
    Option<vui::debug::WindowLease> lease;
    if (debugging) {
        auto attached = vui::debug::attach(app, debug);
        if (!attached) {
            eprintln("Could not attach Vui debug service: {}", attached.unwrap_err().as_str());
            return 1;
        }
        lease = Some(attached.unwrap());
    }
#endif
    auto &session = app.session();
    auto &ui = session.document();
    auto fonts = Box<SystemTextService>::make();
    ui.set_text_service(Box<TextService>::from_raw(rstd::move(fonts).into_raw().template cast<TextService>())).unwrap();
    auto root = ui.create<vui::Stack>().unwrap();
    ui.mount(root).unwrap();
    auto composition = Composition::create(session, root).unwrap();
    Showcase showcase {
        composition,
        WindowBar { app },
        !frameless,
        open_color_picker ? Page::ColorPicker : Page::Components
    };
    bool reveal_color_wheel = open_color_picker && !run_smoke && !run_picker_smoke;
    Option<ShowcaseSmoke> smoke;
    if (run_smoke) {
        smoke = Some(ShowcaseSmoke {});
        showcase.page = Page::Button;
    }
    composition
        .set_content(
            [owner = compose::borrow(showcase), diagnostics](CompositionContext &) -> Element {
                return showcase_content(owner, diagnostics);
            })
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
            TabNavigation {}(router, event);
        }
    });

    bool smoke_passed {}, animating {}, picker_smoke_compact {};
    Option<ShowcaseDemosSmoke> demos;
    if (run_picker_smoke)
        demos = Some(ShowcaseDemosSmoke { true });
    Serial surface_generation {};
    auto hooks = callback_hooks(
        [&](const HostEvents &events) -> Result<empty, UiError> {
            const auto size = events.surface.logical_size;
            surface_generation = events.surface.generation;
            if (!frameless && showcase.window_bar.update())
                composition.invalidate();
            if (size.width > 0 && size.height > 0 && size != showcase.size) {
                showcase.resize(size);
            }
            return ui.set_layout(root, LayoutStyleBuilder {}.width(size.width).height(size.height).build());
        },
        [&](const AdvanceResult &advanced) -> Result<empty, UiError> {
            animating = advanced.animations_active || advanced.state_pending;
            auto result = composition.last_result();
            if (result)
                rstd_try(rstd::move(*result), [&](ComposeError error) {
                    const auto file = rstd::ffi::CStr::from_ptr(error.source.file_name()).to_str().unwrap_or(""_str);
                    eprintln("composition failed page={} stage={} ui={} operation={} path={} at {}:{}",
                             unsigned(showcase.page),
                             unsigned(error.stage),
                             unsigned(error.ui.unwrap_or(UiError::InvalidValue)),
                             error.operation.as_str(),
                             error.path.as_str(),
                             file,
                             error.source.line());
                    return Err(error.ui.unwrap_or(UiError::InvalidValue));
                });
            if (!frameless)
                rstd_try(showcase.window_bar.publish(surface_generation, showcase.navigation_covers_caption(session)));
            (void)session.motion().poll_events();
            return Ok(empty {});
        },
        [&](const FrameEvent &event) -> Result<empty, UiError> {
            if ((!reveal_color_wheel && !smoke && !demos) || smoke_passed)
                return Ok(empty {});
            const auto frame = event.completed_view();
            if (!frame || frame->identity().surface_generation != surface_generation)
                return Ok(empty {});
            if (reveal_color_wheel) {
                auto target = showcase.color_wheel_sample.id();
                auto snapshot = session.input().snapshot();
                if (target && snapshot && snapshot->get(*target) && ui.frame_current(snapshot->revision())) {
                    rstd_try(ui.bring_into_view(*snapshot, *target));
                    reveal_color_wheel = false;
                    app.request_redraw();
                }
            }
            if (!smoke && !demos)
                return Ok(empty {});
            if (demos) {
                if (picker_smoke_compact && showcase.size.width > 420)
                    return Ok(empty {});
                const auto done =
                    rstd_try(demos->advance(session, showcase.page, showcase.page_scroll, Action<void(Page)> { [&showcase](Page page) {
                                                showcase.navigate(page);
                                            } }));
                if (!done) {
                    app.request_redraw();
                } else if (run_picker_smoke && !picker_smoke_compact) {
                    picker_smoke_compact = true;
                    demos = Some(ShowcaseDemosSmoke { true });
                    rstd_try(app.resize(420, Index(initial_size.height)), Err(UiError::InvalidValue));
                } else {
                    smoke_passed = true;
                    app.request_close();
                }
                return Ok(empty {});
            }
            const auto action =
                rstd_try(smoke->advance(*frame, animating, session, showcase.size, showcase.top_height(), showcase.page_scroll, showcase.page_bar, showcase.window_viewport, (showcase.dark ? dark_theme() : light_theme()).colors.surface));
            switch (action) {
            case SmokeAction::FillFavorite:
            case SmokeAction::SwitchIcon:
                if (!showcase.states)
                    return Err(UiError::InvalidId);
                rstd_try(showcase.states->buttons.update([action](ButtonDemo next) {
                    if (action == SmokeAction::FillFavorite)
                        next.icon_modes.favorite = true;
                    else
                        next.icon_modes.alternate = true;
                    return next;
                }),
                         Err(UiError::InvalidValue));
                break;
            case SmokeAction::DarkTheme: {
                const auto semantics = session.semantics().snapshot();
                for (const auto &node : semantics.nodes()) {
                    if (node.properties.role != SemanticsRole::Button || node.properties.label.as_str() != "Dark mode"_str)
                        continue;
                    if (showcase.shows_window_bar() && !showcase.shows_app_bar() &&
                        (node.bounds.width != 32 || node.bounds.height != 24 ||
                         node.bounds.y + node.bounds.height > showcase.caption_height()))
                        return Err(UiError::InvalidValue);
                    rstd_try(session.semantics().perform(node.id, SemanticsAction::Activate), Err(UiError::InvalidValue));
                    break;
                }
                if (!showcase.dark)
                    return Err(UiError::InvalidId);
                break;
            }
            case SmokeAction::ShowHome:
                showcase.navigate(Page::Components);
                break;
            case SmokeAction::ResizeWide:
                rstd_try(app.resize(1000, Index(initial_size.height)), Err(UiError::InvalidValue));
                break;
            case SmokeAction::ResizeCompact:
                rstd_try(app.resize(520, Index(initial_size.height)), Err(UiError::InvalidValue));
                break;
            case SmokeAction::Close:
                demos = Some(ShowcaseDemosSmoke {});
                break;
            case SmokeAction::Wait:
                break;
            }
            app.request_redraw();
            return Ok(empty {});
        },
        [] {
            return true;
        });
    auto run = app.run(hooks);
    if (run.is_err()) {
        auto error = run.unwrap_err();
        eprintln("run failed page={} stage={}", page_title(showcase.page), unsigned(error.stage));
        if (error.session)
            eprintln("session failed stage={} ui={}", unsigned(error.session->stage), unsigned(error.session->ui.unwrap_or(UiError::InvalidValue)));
        if (error.frame)
            eprintln("frame error={}", unsigned(*error.frame));
        if (error.request)
            eprintln("frame request error={}", unsigned(*error.request));
        if (error.gpu) {
            const auto &gpu = *error.gpu;
            eprintln("renderer stage={} vk={}", unsigned(gpu.stage), int(gpu.result));
            if (gpu.text)
                eprintln("text error={}", unsigned(*gpu.text));
            if (gpu.draw_limit)
                eprintln("{}", gpu.draw_limit->as_str());
            auto report = [](const auto &diagnostic) {
                eprintln("{}", diagnostic.message.as_str());
                for (const auto &source : diagnostic.sources)
                    eprintln("caused by {}", source.as_str());
            };
            if (gpu.backend)
                report(*gpu.backend);
            if (gpu.content)
                report(gpu.content->diagnostic);
            if (gpu.graph_error)
                report(gpu.graph_error->diagnostic);
        }
        return 1;
    }
    return (run_smoke || run_picker_smoke) && !smoke_passed ? 1 : 0;
}
