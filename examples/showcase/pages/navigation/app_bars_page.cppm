module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.navigation.app_bars_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::rc::Rc;
using rstd::rc::make_rc;

namespace showcase {
namespace {
constexpr Scalar preview_padding = 8;
constexpr Scalar sample_gap = 16;

auto icon_content(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot {
        [icon](const ButtonContentScope &scope) {
            return symbol(icon, scope.icon_size, scope.color).unwrap();
        }
    };
}

[[vui::compose]]
auto reading_queue_action() -> Element {
    auto saved = compose::state(false);
    const auto checked = saved.get();
    return icon_toggle_button({
        .label = "Save reading queue"_Str,
        .checked = checked,
        .on_change = [saved](bool value) {
            saved.set(value).unwrap();
        },
        .variant = IconButtonVariant::FilledTonal,
        .content = icon_content(symbols::favorite()),
    });
}

auto preview(ref<str> caption, Element content, const Theme &theme, Scalar width, Scalar height) -> Element {
    constexpr Scalar radius = 16;
    const auto inner_width = width - 2 * preview_padding;
    auto frame = compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}
                                                                  .width(inner_width)
                                                                  .height(height)
                                                                  .radius(radius)
                                                                  .clip({ true, { 0, 0, inner_width, height }, radius })
                                                                  .background(theme.colors.surface_container_low)
                                                                  .hit_self(false)
                                                                  .build());
    return compose::Column { label(caption, theme, TypographyRole::TitleMedium),
                             panel(rstd::move(frame), theme, width, preview_padding) }
        .gap(8);
}

auto pair_samples(Element first, Element second, bool paired) -> Element {
    return native(paired ? LayoutKind::Row : LayoutKind::Column, elements({ rstd::move(first), rstd::move(second) }))
        .gap(sample_gap);
}

auto search_entry(ref<str> query, const ButtonContentScope &scope, material3::ClickAction open) -> Element {
    auto format = scope.text_style.view();
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    auto hint = compose::text(query->is_empty() ? "Search books"_str : query).color(scope.color).format(format);
    auto content = compose::Row { symbol(symbols::search(), 24, scope.color).unwrap(), center_in_row(rstd::move(hint)) }
                       .gap(12)
                       .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
    const auto layer = scope.color.modulate({ .12f, .12f, .12f, .12f });
    auto control =
        compose::button(rstd::move(content), [open] {
            open();
        },
                        { .normal = { 0, 0, 0, 0 }, .pressed = layer, .focused = layer, .radius = 28 },
                        { .focus_on_press = true })
            .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).padding(16).build());
    auto semantics = Button::default_semantics();
    semantics.label = String::make("Search books"_str);
    return with_semantics(rstd::move(control), rstd::move(semantics));
}

struct SearchField {
    String query;
    TextFieldStyle appearance;
    Action<void(ref<str>)> submit;
    material3::ClickAction close;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Stack, style);
        context.style(node, style);
        context.owns_children();
        context.on_mount([target = context.target(),
                          query = query.clone(),
                          appearance = appearance,
                          submit = submit,
                          close = close](CommittedContext &committed) -> ComposeResult<EffectLease> {
            const auto failed = [](UiError error) {
                return ComposeError(ComposeStage::Effect, Some(error));
            };
            auto parent = rstd_try(committed.resolve(target));
            auto &session = committed.session();
            auto &ui = session.document();
            auto field_style =
                NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).padding(16).build();
            auto created = TextField::create(session, field_style, query.as_str(), appearance, { .max_graphemes = 64 }, "Search the library"_str);
            if (created.is_err())
                return Err(failed(created.unwrap_err().ui.unwrap_or(UiError::InvalidValue)));
            const auto field = created.unwrap();
            const auto discard = [&](UiError error) -> ComposeResult<EffectLease> {
                (void)ui.destroy(field);
                return Err(failed(error));
            };
            auto submitted = TextField::on_submitted(
                ui,
                field,
                [submit](EventContext &, const TextEditState &value) {
                    submit(value.text.text());
                });
            if (submitted.is_err())
                return discard(submitted.unwrap_err().ui.unwrap_or(UiError::InvalidValue));
            auto cancelled =
                TextField::on_cancelled(ui, field, [close](EventContext &, const TextEditState &) {
                    close();
                });
            if (cancelled.is_err())
                return discard(cancelled.unwrap_err().ui.unwrap_or(UiError::InvalidValue));
            auto attached = ui.attach(parent, field);
            if (attached.is_err())
                return discard(attached.unwrap_err());
            auto focus = session.input().focus_when_ready(field, None<ScopeId>(), submitted->guard());
            if (focus.is_err())
                return discard(UiError::InvalidValue);
            return Ok(EffectLease { [submit = submitted.unwrap(), cancel = cancelled.unwrap()]() mutable {
                submit.disconnect();
                cancel.disconnect();
            } });
        });
        return Ok(node);
    }
};

auto books(const Theme &theme) -> Element {
    constexpr ref<str> titles[] { "Pride and Prejudice"_str, "The Secret Garden"_str,  "Jane Eyre"_str,
                                  "The Time Machine"_str,    "A Room with a View"_str, "Little Women"_str,
                                  "The Odyssey"_str,         "The Blue Castle"_str,    "The Wonderful Wizard of Oz"_str,
                                  "Treasure Island"_str };
    Vec<Element> entries;
    for (const auto title : titles) {
        auto inset = native(LayoutKind::Leaf).style(NodeStyleBuilder {}.width(16).hit_test_visible(false).build());
        entries.push(compose::Row { rstd::move(inset), center_in_row(label(title, theme, TypographyRole::BodyLarge)) }
                         .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).height(48).hit_self(false).build())
                         .key(compose::Key { title }));
        if (title != titles[sizeof(titles) / sizeof(*titles) - 1])
            entries.push(native(LayoutKind::Leaf)
                             .style(NodeStyleBuilder {}
                                        .horizontal(Alignment::Stretch)
                                        .height(1)
                                        .background(theme.colors.outline_variant)
                                        .hit_test_visible(false)
                                        .build()));
    }
    return compose::Column { rstd::move(entries) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
}
}
}

export namespace showcase {
struct AppBarsState {
    bool favorite_only {}, search_open {};
    Rc<String> query = make_rc<String>();
    ref<str> last_action { ""_str };

    friend auto operator==(const AppBarsState &a, const AppBarsState &b) -> bool {
        return a.favorite_only == b.favorite_only && a.search_open == b.search_open && a.last_action == b.last_action &&
               a.query->as_str() == b.query->as_str();
    }
};

struct AppBarsDemo {
    NodeRef scroll_view_;
    TopAppBarScrollState scroll_state_;

    void leave(State<AppBarsState> state) {
        state
            .update([](AppBarsState value) {
                value.search_open = false;
                return value;
            })
            .unwrap();
        scroll_view_ = NodeRef {};
        scroll_state_ = TopAppBarScrollState {};
    }
};

}

namespace showcase {
namespace {
auto small_bar(bool favorite_only, State<AppBarsState> state) -> Element {
    auto select = [state](bool favorite) {
        return material3::ClickAction { [state, favorite] {
            state
                .update([favorite](AppBarsState value) {
                    value.favorite_only = favorite;
                    return value;
                })
                .unwrap();
        } };
    };
    return top_app_bar({
        .title = favorite_only ? "Favorites"_Str : "Library"_Str,
        .navigation = [select](const ButtonContentScope &) {
            return icon_button({
                .label = "Show library"_Str,
                .on_click = select(false),
                .content = icon_content(symbols::home()),
            });
        },
        .actions = [select](const ButtonContentScope &) {
            return icon_button({
                .label = "Show favorites"_Str,
                .on_click = select(true),
                .content = icon_content(symbols::favorite()),
            });
        },
    });
}

auto centered_bar() -> Element {
    return top_app_bar({
        .title = "Reading queue"_Str,
        .options = { .alignment = TopAppBarAlignment::Center },
        .actions = [](const ButtonContentScope &) {
            return reading_queue_action();
        },
    });
}

auto overflow_bar(State<AppBarsState> state) -> Element {
    constexpr ref<str> commands[] { "Sort by title"_str, "Mark as read"_str, "Move to archive"_str, "Share collection"_str };
    Vec<ButtonGroupItem> actions;
    for (const auto command : commands)
        actions.push(
            button_group_item(compose::Key { command }, { .label = String::make(command) }, material3::ClickAction { [state, command] {
                                  state
                                      .update([command](AppBarsState value) {
                                          value.last_action = command;
                                          return value;
                                      })
                                      .unwrap();
                              } }));
    return top_app_bar({
        .title = "Collection"_Str,
        .options = { .minimum_title_width = 118 },
        .actions = top_app_bar_actions(compose::Key { "collection-actions"_str }, rstd::move(actions)),
    });
}

auto search_bar(const Theme &theme, const AppBarsState &current, State<AppBarsState> state) -> Element {
    TopAppBarOptions options { .variant = TopAppBarVariant::Search };
    if (!current.search_open) {
        auto open = material3::ClickAction { [state] {
            state
                .update([](AppBarsState value) {
                    value.search_open = true;
                    return value;
                })
                .unwrap();
        } };
        return top_app_bar({
            .options = options,
            .search_content = [query = current.query, open](const ButtonContentScope &scope) {
                return search_entry(query->as_str(), scope, open);
            },
        });
    }

    auto close = material3::ClickAction { [state] {
        state
            .update([](AppBarsState value) {
                value.search_open = false;
                return value;
            })
            .unwrap();
    } };
    auto submit = Action<void(ref<str>)> { [state](ref<str> query) {
        state
            .update([query](AppBarsState value) {
                value.query = make_rc<String>(String::make(query));
                value.search_open = false;
                return value;
            })
            .unwrap();
    } };
    const auto &colors = theme.colors;
    options.search_container_color = Some(Color(colors.primary_fixed));
    auto format = theme.typography.get(TypographyRole::BodyLarge).format();
    format.wrap = TextWrap::None;
    return top_app_bar({
        .options = options,
        .navigation = [close](const ButtonContentScope &) {
            return icon_button({
                .label = "Close search"_Str,
                .on_click = close,
                .content = icon_content(symbols::arrow_back()),
            });
        },
        .search_content = [query = current.query, format, colors, submit, close](const ButtonContentScope &) {
            auto field = SearchField {
                query->clone(),
                { .format = format,
                  .text = colors.on_primary_fixed,
                  .placeholder = colors.on_primary_fixed_variant,
                  .selection = colors.primary_fixed_dim,
                  .caret = colors.on_primary_fixed,
                  .composition = colors.on_primary_fixed },
                submit,
                close,
            };
            return element(rstd::move(field), {})
                .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build());
        },
    });
}

[[vui::compose]]
auto scrolling_sample(const Theme &theme, Scalar width, Borrowed<AppBarsDemo> owner) -> Element {
    constexpr Scalar height = 306;
    const auto scroll = owner->scroll_state_;
    auto fractions = compose::state(Point {});
    const auto progress = fractions.get();
    const TopAppBarOptions options {
        .variant = TopAppBarVariant::MediumFlexible,
        .collapse_fraction = progress.x,
        .overlap_fraction = progress.y
    };
    const auto expanded = top_app_bar_expanded_height(options, true);
    const auto distance = expanded - top_app_bar_collapsed_height(options);
    auto bar = top_app_bar({ .title = "Recent books"_Str, .subtitle = "Library history"_Str, .options = options });
    auto viewport = scroll_view(books(theme), { .motion = { .enabled = true } })
                        .style(NodeStyleBuilder {}
                                   .horizontal(Alignment::Stretch)
                                   .height(height - expanded + distance * progress.x)
                                   .build())
                        .reference(owner->scroll_view_);
    auto content = with_top_app_bar_scroll({
        .scroll_view = owner->scroll_view_,
        .state = scroll,
        .on_change = [scroll, fractions] {
            const auto progress = scroll.progress();
            fractions.set({ progress.collapsed_fraction, progress.overlap_fraction }).unwrap();
        },
        .options = { .behavior = TopAppBarScrollBehavior::ExitUntilCollapsed, .collapse_distance = distance },
        .content = compose::Column { rstd::move(bar), rstd::move(viewport) },
    });
    return preview("Medium flexible · Scroll to collapse"_str, rstd::move(content), theme, width, height);
}
}
}

export namespace showcase {
[[vui::compose]]
auto app_bars_page(const Theme &theme, Scalar width, State<AppBarsState> state, Borrowed<AppBarsDemo> owner)
    -> Element {
    const bool paired = width >= 592;
    const auto sample_width = paired ? (width - sample_gap) / 2 : width;
    auto current = compose::snapshot(state);
    auto small = small_bar(current.value().favorite_only, state);
    auto centered = centered_bar();
    auto actions = overflow_bar(state);
    auto search = search_bar(theme, current.value(), state);
    auto scrolling = scrolling_sample(theme, width, owner);
    const TopAppBarOptions search_options { .variant = TopAppBarVariant::Search };
    const TopAppBarOptions large_options { .variant = TopAppBarVariant::LargeFlexible };
    const TopAppBarOptions medium_baseline { .variant = TopAppBarVariant::Medium };
    const TopAppBarOptions large_baseline { .variant = TopAppBarVariant::Large };
    auto large = top_app_bar({
        .title = "Reading lists"_Str,
        .subtitle = "Organize books by topic"_Str,
        .options = large_options,
    });
    auto medium_classic = top_app_bar({ .title = "Authors"_Str, .options = medium_baseline });
    auto large_classic = top_app_bar({ .title = "Collections"_Str, .options = large_baseline });
    const auto small_height = top_app_bar_collapsed_height();
    return compose::Column {
        pair_samples(preview("Small"_str, rstd::move(small), theme, sample_width, small_height),
                     preview("Center-aligned"_str, rstd::move(centered), theme, sample_width, small_height),
                     paired),
        preview("Action overflow"_str, rstd::move(actions), theme, width, small_height),
        current.value().last_action.is_empty()
            ? fragment()
            : label(current.value().last_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
        preview("Search"_str, rstd::move(search), theme, width, top_app_bar_collapsed_height(search_options)),
        rstd::move(scrolling),
        preview("Large flexible"_str, rstd::move(large), theme, width, top_app_bar_expanded_height(large_options, true)),
        pair_samples(preview("Medium (baseline)"_str, rstd::move(medium_classic), theme, sample_width, top_app_bar_expanded_height(medium_baseline)),
                     preview("Large (baseline)"_str, rstd::move(large_classic), theme, sample_width, top_app_bar_expanded_height(large_baseline)),
                     paired),
    }
        .gap(sample_gap);
}
}
