export module vui.material3.showcase:pages.inputs.search_page;
import :shared.style;
import :icons;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using rstd::cmp::min;
using rstd::rc::Rc;

export namespace showcase {
enum class SearchExample { Closed,
                           FullScreen,
                           Docked };

struct SearchExampleState {
    Rc<TextEdit> query;
    NodeRef anchor;
    State<String> submitted;
};

struct SearchShowcaseState {
    State<SearchExample> active;
    SearchExampleState full_screen, docked;
};
} // namespace showcase

namespace showcase {
namespace {
struct Entry {
    ref<str> name, detail;
};

constexpr Entry destinations[] {
    { "Amsterdam"_str, "Netherlands"_str },
    { "Barcelona"_str, "Spain"_str },
    { "Copenhagen"_str, "Denmark"_str },
    { "Kyoto"_str, "Japan"_str },
    { "Lisbon"_str, "Portugal"_str },
    { "Melbourne"_str, "Australia"_str },
    { "Oslo"_str, "Norway"_str },
    { "Stockholm"_str, "Sweden"_str },
    { "Tokyo"_str, "Japan"_str },
};

constexpr Entry components[] {
    { "Button"_str, "Actions"_str },
    { "Cards"_str, "Containment"_str },
    { "Dialog"_str, "Containment"_str },
    { "Menu"_str, "Selection"_str },
    { "Search"_str, "Navigation"_str },
    { "Slider"_str, "Selection"_str },
    { "Snackbar"_str, "Communication"_str },
    { "Text fields"_str, "Input"_str },
    { "Tooltip"_str, "Communication"_str },
};

auto lower(ref<str> value) -> String {
    auto text = String::make(value);
    text.as_mut_str().make_ascii_lowercase();
    return text;
}

auto search_label(SearchExample example) -> ref<str> {
    return example == SearchExample::FullScreen ? "Search destinations"_str : "Search components"_str;
}

auto slots_for(SearchExample example) -> SearchSlots {
    const auto hint = search_label(example);
    return { .placeholder = String::make(hint), .semantic_label = String::make(hint) };
}

void submit(State<String> submitted, State<SearchExample> active, ref<str> query) {
    (void)submitted.set(String::make(query));
    (void)active.set(SearchExample::Closed);
}

[[vui::compose]]
auto example_section(const Theme &theme, Scalar width, State<SearchExample> active, SearchExample example,
                     const SearchExampleState &state) -> Element {
    const bool full = example == SearchExample::FullScreen;
    const auto title = full ? "Top app bar"_str : "Docked"_str;
    auto open = ClickAction { [active, example] {
        (void)active.set(example);
    } };
    Element bar;
    if (full) {
        auto scroll = *compose::require(remember<TopAppBarScrollState>([] {
                                            return TopAppBarScrollState {};
                                        }).get());
        const auto viewport = compose::node();
        const auto overlap = compose::state(Scalar {});
        const auto expanded = compose::read(active.value()).value() == example;
        auto header = app_bar_with_search(*state.query, state.anchor, expanded, open, { .input = slots_for(example) }, { .overlap_fraction = compose::read(overlap.value()).value() });
        Vec<Element> cities;
        for (const auto &city : destinations)
            cities.push(list_item({ .headline = String::make(city.name), .supporting = String::make(city.detail) },
                                  { .variant = ListItemVariant::Baseline })
                            .key(compose::Key { city.name }));
        auto list = scroll_view(compose::Column { rstd::move(cities) }, { .motion = { .enabled = true } })
                        .style(NodeStyleBuilder {}.height(148).horizontal(Alignment::Stretch).build())
                        .reference(viewport);
        bar = with_top_app_bar_scroll(
            compose::Column { rstd::move(header), rstd::move(list) },
            viewport,
            scroll,
            ClickAction { [overlap, scroll] {
                (void)overlap.set(scroll.progress().overlap_fraction);
            } });
        bar = panel(rstd::move(bar), theme, width, 0);
    } else {
        bar = search_bar(*state.query, state.anchor, rstd::move(open), slots_for(example))
                  .style(NodeStyleBuilder {}.width(width).build());
    }
    auto children = elements({ label(title, theme, TypographyRole::TitleMedium), rstd::move(bar) });
    const auto submitted = compose::read(state.submitted.value());
    if (!submitted.value().is_empty()) {
        auto status = rstd::format("Last search · {}", submitted.value());
        children.push(label(status.as_str(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    }
    return compose::Column { rstd::move(children) }.gap(8);
}

[[vui::compose]]
auto result_rows(const Theme &theme, SearchExample example, const SearchExampleState &state,
                 State<SearchExample> active) -> Element {
    const auto entries = example == SearchExample::FullScreen ? slice<Entry>::from_array(destinations)
                                                              : slice<Entry>::from_array(components);
    const auto editing = compose::read(state.query->value());
    const auto filter = lower(editing.value().display.text()->trim());
    const auto needle = filter.as_str();
    const auto body_style = NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build();
    auto palette = list_item_colors(theme);
    palette.normal.container = { 0, 0, 0, 0 };
    auto lead = ListItemSlot { [](const ListItemScope &scope) -> Element {
        return symbol(symbols::search(), scope.icon_size, scope.color).unwrap();
    } };
    Vec<Element> rows;
    for (const auto &entry : entries) {
        if (!needle->is_empty() && !lower(entry.name).as_str()->contains(needle) &&
            !lower(entry.detail).as_str()->contains(needle))
            continue;
        auto item = list_item({ .headline = String::make(entry.name),
                                .supporting = String::make(entry.detail),
                                .leading = Some(ListItemSlot(lead)) },
                              ClickAction { [query = state.query->clone(), submitted = state.submitted, active, name = entry.name]() mutable {
                                  query.set_text(name).unwrap();
                                  submit(submitted, active, name);
                              } },
                              { .colors = Some(ListItemColors(palette)), .variant = ListItemVariant::Baseline });
        rows.push(rstd::move(item).key(compose::Key { entry.name }).style(body_style));
        if (needle->is_empty() && rows.len() == usize(4))
            break;
    }
    const auto heading = rows.is_empty() ? "No matches"_str : needle->is_empty() ? "Suggestions"_str
                                                                                 : "Results"_str;
    auto caption =
        compose::Stack { label(heading, theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant) }.style(
            NodeStyleBuilder {}.padding(16).horizontal(Alignment::Stretch).hit_self(false).build());
    Vec<Element> children;
    children.push(rstd::move(caption));
    for (auto &item : rows)
        children.push(rstd::move(item));
    return scroll_view(compose::Column { rstd::move(children) }.style(body_style), { .motion = { .enabled = true } })
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
}

[[vui::compose]]
auto example_view(const Theme &theme, SearchExample example, const SearchExampleState &state,
                  State<SearchExample> active, bool expanded) -> Element {
    const auto hint = search_label(example);
    return search_view(
        {
            .expanded = expanded,
            .anchor = state.anchor,
            .query = *state.query,
            .content = Content { [theme, example, state, active] [[vui::compose]] () -> Element {
                return result_rows(theme, example, state, active);
            } },
            .on_dismiss = ClickAction { [active] { (void)active.set(SearchExample::Closed); } },
            .on_submit = Action<void(ref<str>)> { [submitted = state.submitted, active](ref<str> query) {
                submit(submitted, active, query);
            } },
        },
        {
            search_view_option::placeholder = String::make(hint),
            search_view_option::mode = example == SearchExample::FullScreen ? SearchViewMode::FullScreen : SearchViewMode::Docked,
            search_view_option::semantic_label = String::make(hint),
        });
}

[[vui::compose]]
auto inline_chip_example(const Theme &theme, Scalar width) -> Element {
    constexpr ref<str> titles[] { "Field notes"_str, "Color study"_str, "Studio notes"_str, "Weekend plans"_str };
    auto edit = remember<TextEdit>([] {
        return TextEdit::create(""_str).unwrap();
    });
    auto query = compose::state(String {});
    auto submitted = compose::state(String {});
    auto chip = search_chip(*require(edit.get()),
                            { .placeholder = "Search titles"_Str,
                              .cleared = Some(ClickAction { [submitted] {
                                  submitted.set(String {}).unwrap();
                              } }),
                              .submitted = Some(TextFieldSubmitAction { [submitted](const TextEditState &state) {
                                  submitted.set(String::make(state.text.text())).unwrap();
                              } }),
                              .edited = Some(SearchChipEditAction {
                                  [query](ref<str> value) {
                                      query.set(String::make(value)).unwrap();
                                  } }) })
                    .style(NodeStyleBuilder {}.width(min(Scalar(184), width)).build());

    const auto filter = lower(compose::read(query.value()).value().as_str());
    Vec<Element> matches;
    for (const auto title : titles)
        if (lower(title).as_str()->contains(filter.as_str()))
            matches.push(label(title, theme, TypographyRole::BodyMedium));
    if (matches.is_empty())
        matches.push(
            label("No matching titles"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));

    const auto last = compose::read(submitted.value());
    if (!last.value().is_empty()) {
        auto message = rstd::format("Searched for {}", last.value());
        matches.push(label(message.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant));
    }
    return compose::Column { label("Inline chip"_str, theme, TypographyRole::TitleMedium), rstd::move(chip), panel(compose::Column { rstd::move(matches) }.gap(8), theme, min(Scalar(360), width), 12) }
        .gap(8);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto search_page(const Theme &theme, Scalar width, const SearchShowcaseState &state) -> Element {
    const auto bar_width = min(Scalar(480), width);
    auto full_screen = example_section(theme, bar_width, state.active, SearchExample::FullScreen, state.full_screen);
    auto docked = example_section(theme, bar_width, state.active, SearchExample::Docked, state.docked);
    auto compact = inline_chip_example(theme, width);
    return compose::Column { rstd::move(full_screen), rstd::move(docked), rstd::move(compact) }.gap(24);
}

[[vui::compose]]
auto search_overlays(const Theme &theme, const SearchShowcaseState &state) -> Element {
    const auto active = compose::read(state.active.value()).value();
    auto full_screen = example_view(theme, SearchExample::FullScreen, state.full_screen, state.active, active == SearchExample::FullScreen);
    auto docked =
        example_view(theme, SearchExample::Docked, state.docked, state.active, active == SearchExample::Docked);
    return fragment(elements({ rstd::move(full_screen), rstd::move(docked) }));
}
} // namespace showcase
