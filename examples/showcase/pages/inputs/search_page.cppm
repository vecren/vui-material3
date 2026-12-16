export module vui.material3.showcase:pages.inputs.search_page;
import :shared.style;
import :icons;
import :pages.inputs.component_search;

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
    Rc<TextEdit> inline_query;
};
} // namespace showcase

namespace showcase {
namespace {
using search::components;
using search::Entry;
using search::lower;

struct SearchAttempt {
    Serial number {};
    bool simulate_failure {};
    friend auto operator==(const SearchAttempt &, const SearchAttempt &) -> bool = default;
};

constexpr auto docked_size = SearchBarSize::ExtraSmall;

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

auto search_label(SearchExample example) -> ref<str> {
    return example == SearchExample::FullScreen ? "Search destinations"_str : "Search components"_str;
}

void submit(State<String> submitted, State<SearchExample> active, ref<str> query) {
    (void)submitted.set(String::make(query));
    (void)active.set(SearchExample::Closed);
}

[[vui::compose]]
auto example_section(const Theme &theme, Scalar width, State<SearchExample> active, SearchExample example,
                     const SearchExampleState &state) -> Element {
    const bool full = example == SearchExample::FullScreen;
    const auto title = full ? "Top app bar"_str : "Docked · asynchronous search"_str;
    auto open = vui::material3::ClickAction { [active, example] {
        (void)active.set(example);
    } };
    Element bar;
    if (full) {
        auto scroll = remember([] {
            return TopAppBarScrollState {};
        });
        const auto viewport = compose::node();
        const auto overlap = compose::state(Scalar {});
        const auto expanded = compose::read(active.value()) == example;
        auto header = app_bar_with_search({
            .query = state.query->clone(),
            .anchor = state.anchor,
            .expanded = expanded,
            .on_open = open,
            .placeholder = String::make(search_label(example)),
            .semantic_label = String::make(search_label(example)),
            .bar = { .overlap_fraction = compose::read(overlap.value()) },
        });
        Vec<Element> cities;
        for (const auto &city : destinations) {
            auto entry = list_item({
                .headline = String::make(city.name),
                .supporting = String::make(city.detail),
                .variant = ListItemVariant::Baseline,
            });
            cities.push(rstd::move(entry).key(compose::Key { city.name }));
        }
        auto list = scroll_view(compose::Column { rstd::move(cities) }, { .motion = { .enabled = true } })
                        .style(NodeStyleBuilder {}.height(148).horizontal(Alignment::Stretch).build())
                        .reference(viewport);
        bar = with_top_app_bar_scroll({
            .scroll_view = viewport,
            .state = scroll,
            .on_change = [overlap, scroll] {
                (void)overlap.set(scroll.progress().overlap_fraction);
            },
            .content = compose::Column { rstd::move(header), rstd::move(list) },
        });
        bar = panel(rstd::move(bar), theme, width, 0);
    } else {
        bar = search_bar({
            .query = state.query->clone(),
            .anchor = state.anchor,
            .on_open = rstd::move(open),
            .placeholder = String::make(search_label(example)),
            .semantic_label = String::make(search_label(example)),
            .size = docked_size,
        });
        bar = rstd::move(bar).style(NodeStyleBuilder {}.width(width).build());
    }
    auto children = elements({ label(title, theme, TypographyRole::TitleMedium), rstd::move(bar) });
    const auto submitted = compose::read(state.submitted.value());
    if (!submitted.is_empty()) {
        auto status = rstd::format("Last search · {}", submitted);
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
    const auto filter = lower(editing.display.text()->trim());
    const auto needle = filter.as_str();
    const bool background = example == SearchExample::Docked && !needle->is_empty();
    search::Results results { search::Status::Ready };
    Option<Element> action;
    if (background) {
        if (active.get() != example)
            return fragment();
        auto service = compose::remember([] {
            return rstd::rc::make_rc<search::ComponentSearch>();
        });
        auto attempt = compose::state(compose::Key { needle }, SearchAttempt {});
        const auto request = attempt.get();
        auto output = produce_state(search::Results {}, { needle, request.number }, [service, query = filter.clone(), fail = request.simulate_failure](UiSender<search::Results> sender) mutable {
            return service.get()->start(query.clone(), fail, rstd::move(sender));
        });
        results = compose::read(output);
        if (results.status != search::Status::Loading) {
            const auto failed = results.status == search::Status::Failed;
            action = Some(button({
                .label = failed ? "Retry"_Str : "Simulate error"_Str,
                .on_click = [attempt, request, failed] {
                    (void)attempt.set({ request.number + 1, !failed });
                },
                .variant = ButtonVariant::Text,
            }));
        }
    }
    const auto body_style = NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build();
    auto palette = list_item_colors(theme);
    palette.normal.container = { 0, 0, 0, 0 };
    auto lead = ListItemSlot { [](const ListItemScope &scope) -> Element {
        return symbol(symbols::search(), scope.icon_size, scope.color).unwrap();
    } };
    Vec<Element> rows;
    for (usize i {}; i < entries.len(); ++i) {
        const auto &entry = entries[i];
        if (background ? !results.matches[i.to_primitive()] : !entry.matches(needle))
            continue;
        auto item = list_item({
            .headline = String::make(entry.name),
            .supporting = String::make(entry.detail),
            .on_click = [query = state.query->clone(), submitted = state.submitted, active, name = entry.name]() mutable {
                query.set_text(name).unwrap();
                submit(submitted, active, name);
            },
            .colors = Some(ListItemColors(palette)),
            .variant = ListItemVariant::Baseline,
            .leading = ListItemSlot(lead),
        });
        rows.push(rstd::move(item).key(compose::Key { entry.name }).style(body_style));
        if (needle->is_empty() && rows.len() == usize(4))
            break;
    }
    const auto heading = results.status == search::Status::Loading  ? "Searching…"_str
                         : results.status == search::Status::Failed ? "Search failed"_str
                         : rows.is_empty()                          ? "No matches"_str
                         : needle->is_empty()                       ? "Suggestions"_str
                                                                    : "Results"_str;
    auto caption =
        compose::Stack { label(heading, theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant) }.style(
            NodeStyleBuilder {}.padding(16).horizontal(Alignment::Stretch).hit_self(false).build());
    Vec<Element> children;
    children.push(rstd::move(caption));
    for (auto &item : rows)
        children.push(rstd::move(item));
    if (action)
        children.push(action.unwrap());
    return scroll_view(compose::Column { rstd::move(children) }.style(body_style), { .motion = { .enabled = true } })
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
}

[[vui::compose]]
auto example_view(const Theme &theme, SearchExample example, const SearchExampleState &state,
                  State<SearchExample> active, bool expanded) -> Element {
    const auto hint = search_label(example);
    return search_view({
        .expanded = expanded,
        .anchor = state.anchor,
        .query = state.query->clone(),
        .on_dismiss_request = [active] {
            (void)active.set(SearchExample::Closed);
        },
        .on_submit = Action<void(ref<str>)> { [submitted = state.submitted, active](ref<str> query) {
            submit(submitted, active, query);
        } },
        .placeholder = String::make(hint),
        .semantic_label = String::make(hint),
        .mode = example == SearchExample::FullScreen ? SearchViewMode::FullScreen : SearchViewMode::Docked,
        .size = example == SearchExample::FullScreen ? SearchBarSize::Medium : docked_size,
        .content = [theme, example, state, active] [[vui::compose]] () -> Element {
            return result_rows(theme, example, state, active);
        },
    });
}

[[vui::compose]]
auto inline_chip_example(const Theme &theme, Scalar width, const TextEdit &edit) -> Element {
    constexpr ref<str> titles[] { "Field notes"_str, "Color study"_str, "Studio notes"_str, "Weekend plans"_str };
    auto query = compose::state(String {});
    auto submitted = compose::state(String {});
    auto chip = search_chip({
        .query = edit.clone(),
        .placeholder = "Search titles"_Str,
        .on_clear = [submitted] {
            submitted.set(String {}).unwrap();
        },
        .on_submit = [submitted](const TextEditState &state) {
            submitted.set(String::make(state.text.text())).unwrap();
        },
        .on_edit = [query](ref<str> value) {
            query.set(String::make(value)).unwrap();
        },
    });
    chip = rstd::move(chip).style(NodeStyleBuilder {}.width(min(Scalar(184), width)).build());

    const auto query_text = query.get();
    const auto filter = lower(query_text.as_str());
    Vec<Element> matches;
    for (const auto title : titles)
        if (lower(title).as_str()->contains(filter.as_str()))
            matches.push(label(title, theme, TypographyRole::BodyMedium));
    if (matches.is_empty())
        matches.push(
            label("No matching titles"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));

    const auto last = compose::read(submitted.value());
    if (!last.is_empty()) {
        auto message = rstd::format("Searched for {}", last);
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
    auto compact = inline_chip_example(theme, width, *state.inline_query);
    return compose::Column { rstd::move(full_screen), rstd::move(docked), rstd::move(compact) }.gap(24);
}

[[vui::compose]]
auto search_overlays(const Theme &theme, const SearchShowcaseState &state) -> Element {
    const auto active = compose::read(state.active.value());
    auto full_screen = example_view(theme, SearchExample::FullScreen, state.full_screen, state.active, active == SearchExample::FullScreen);
    auto docked =
        example_view(theme, SearchExample::Docked, state.docked, state.active, active == SearchExample::Docked);
    return fragment(elements({ rstd::move(full_screen), rstd::move(docked) }));
}
} // namespace showcase
