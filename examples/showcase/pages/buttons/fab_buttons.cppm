module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.fab_buttons;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr PathCommand plus_path[]{
    {PathVerb::Move, {11, 5}},  {PathVerb::Line, {13, 5}},  {PathVerb::Line, {13, 11}}, {PathVerb::Line, {19, 11}},
    {PathVerb::Line, {19, 13}}, {PathVerb::Line, {13, 13}}, {PathVerb::Line, {13, 19}}, {PathVerb::Line, {11, 19}},
    {PathVerb::Line, {11, 13}}, {PathVerb::Line, {5, 13}},  {PathVerb::Line, {5, 11}},  {PathVerb::Line, {11, 11}},
    {PathVerb::Close},
};
constexpr PathCommand close_path[]{
    {PathVerb::Move, {6, 5}},   {PathVerb::Line, {12, 11}}, {PathVerb::Line, {18, 5}},  {PathVerb::Line, {19, 6}},
    {PathVerb::Line, {13, 12}}, {PathVerb::Line, {19, 18}}, {PathVerb::Line, {18, 19}}, {PathVerb::Line, {12, 13}},
    {PathVerb::Line, {6, 19}},  {PathVerb::Line, {5, 18}},  {PathVerb::Line, {11, 12}}, {PathVerb::Line, {5, 6}},
    {PathVerb::Close},
};
constexpr IconPathSegment plus_icon[]{{0, slice<PathCommand>::from_array(plus_path), {}}};
constexpr IconPathSegment close_icon[]{{0, slice<PathCommand>::from_array(close_path), {}}};
constexpr VectorIcon plus{slice<IconPathSegment>::from_array(plus_icon)};
constexpr VectorIcon close{slice<IconPathSegment>::from_array(close_icon)};

auto graphic(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot{
        [icon](const ButtonContentScope &value) { return symbol(icon, value.icon_size, value.color).unwrap(); }};
}

struct SampleSize {
    ref<str> name;
    FloatingActionButtonSize size;
    FloatingActionButtonColor color;
};

constexpr SampleSize sizes[]{
    {"Small favorite"_str, FloatingActionButtonSize::Small, FloatingActionButtonColor::SecondaryContainer},
    {"Create note"_str, FloatingActionButtonSize::Regular, FloatingActionButtonColor::PrimaryContainer},
    {"Medium search"_str, FloatingActionButtonSize::Medium, FloatingActionButtonColor::TertiaryContainer},
    {"Large favorite"_str, FloatingActionButtonSize::Large, FloatingActionButtonColor::Primary},
};

struct FabPage {};

[[vui::compose]]
auto sample_fab(Index at, VectorIcon icon, ClickAction clicked) -> ComposeResult<Element> {
    const auto &example = sizes[at];
    return floating_action_button(String::make(example.name), graphic(icon), rstd::move(clicked),
                                  {.size = example.size, .color = example.color});
}

auto sample_panel(const Theme &theme, Scalar width, Scalar padding, ClickAction clicked) -> ComposeResult<Element> {
    auto small = rstd_try(sample_fab(0, symbols::favorite(), clicked));
    auto regular = rstd_try(sample_fab(1, plus, clicked));
    auto medium = rstd_try(sample_fab(2, symbols::search(), clicked));
    auto large = rstd_try(sample_fab(3, symbols::favorite(), clicked));
    auto examples = width >= 390
                        ? row({rstd::move(small), rstd::move(regular), rstd::move(medium), rstd::move(large)}).gap(16)
                        : column({
                                     row({rstd::move(small), rstd::move(regular)}).gap(14),
                                     row({rstd::move(medium), rstd::move(large)}).gap(14),
                                 })
                              .gap(14);
    return Ok(panel(rstd::move(examples), theme, width, padding));
}

auto extended_panel(const Theme &theme, Scalar width, Scalar padding, bool expanded, ClickAction toggle,
                    ClickAction clicked) -> ComposeResult<Element> {
    auto action = rstd_try(extended_floating_action_button(
        {.label = "Search library"_Str, .leading = Some(graphic(symbols::search()))}, clicked, expanded));
    auto large = rstd_try(extended_floating_action_button(
        {.label = "Settings"_Str, .leading = Some(graphic(symbols::settings()))}, clicked, true,
        {.size = FloatingActionButtonSize::Medium, .color = FloatingActionButtonColor::SecondaryContainer}));
    auto control = rstd_try(vui::material3::button(expanded ? "Collapse extended FAB"_Str : "Expand extended FAB"_Str,
                                                   rstd::move(toggle), {.variant = ButtonVariant::Text}));
    return Ok(
        panel(column({rstd::move(action), rstd::move(control), rstd::move(large)}).gap(12), theme, width, padding));
}

auto menu_panel(const Theme &theme, Scalar width, Scalar padding, bool expanded, Action<void(bool)> changed,
                ClickAction clicked) -> ComposeResult<Element> {
    auto trigger = rstd_try(
        toggle_floating_action_button("FAB menu"_Str, expanded, changed,
                                      ToggleFloatingActionButtonSlot{[](const ToggleFloatingActionButtonScope &scope) {
                                          auto icon = scope.checked_progress < .5 ? plus : close;
                                          return symbol(icon, scope.content.icon_size, scope.content.color).unwrap();
                                      }}));
    const auto choose = ClickAction{[changed, clicked] {
        clicked();
        changed(false);
    }};
    auto document = rstd_try(
        floating_action_button_menu_item({.label = "New document"_Str, .leading = Some(graphic(plus))}, choose));
    auto favorites = rstd_try(
        floating_action_button_menu_item({.label = "Open favorites"_Str, .leading = Some(graphic(symbols::favorite()))},
                                         choose, {.color = FloatingActionButtonColor::SecondaryContainer}));
    Vec<Element> items;
    items.push(rstd::move(document));
    items.push(rstd::move(favorites));
    auto menu = rstd_try(floating_action_button_menu(rstd::move(trigger), expanded,
                                                     ClickAction{[changed] { changed(false); }}, rstd::move(items)));
    auto anchored =
        stack({rstd::move(menu)})
            .style(NodeStyleBuilder{}.horizontal(Alignment::End).vertical(Alignment::End).hit_self(false).build());
    auto demo = stack({rstd::move(anchored)})
                    .style(NodeStyleBuilder{}.width(width - 2 * padding).height(184).hit_self(false).build());
    return Ok(panel(rstd::move(demo), theme, width, padding));
}
} // namespace
} // namespace showcase

export namespace showcase {
auto fab_buttons_page(const Theme &theme, Scalar width) -> ComposeResult<Element> {
    return Ok(component<FabPage>(
        compose::Key{"fab-page"_str}, [theme, width](CompositionContext &context) -> ComposeResult<Element> {
            const Scalar padding = width >= 460 ? 20 : 12;
            auto extension = rstd_try(context.state<bool>(compose::Key{"extension"_str}, true));
            auto menu = rstd_try(context.state<bool>(compose::Key{"menu"_str}, false));
            auto counter = rstd_try(context.state<unsigned>(compose::Key{"counter"_str}, 0));
            const auto expanded = rstd_try(context.read(extension.value())).value();
            const auto menu_open = rstd_try(context.read(menu.value())).value();
            const auto actions = rstd_try(context.read(counter.value())).value();
            auto clicked =
                ClickAction{[counter] { counter.update([](unsigned value) { return value + 1; }).unwrap(); }};
            auto examples = rstd_try(sample_panel(theme, width, padding, clicked));
            auto extended = rstd_try(
                extended_panel(theme, width, padding, expanded,
                               ClickAction{[extension, expanded] { extension.set(!expanded).unwrap(); }}, clicked));
            auto menu_demo =
                rstd_try(menu_panel(theme, width, padding, menu_open,
                                    Action<void(bool)>{[menu](bool value) { menu.set(value).unwrap(); }}, clicked));
            Vec<Element> sections;
            sections.push(
                column({label("Sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(examples)}).gap(10));
            sections.push(
                column({label("Extended"_str, theme, TypographyRole::TitleLarge), rstd::move(extended)}).gap(10));
            sections.push(
                column({label("Menu"_str, theme, TypographyRole::TitleLarge), rstd::move(menu_demo)}).gap(10));
            if (actions) {
                auto count = rstd::format("{} actions", actions);
                sections.push(label(count.as_str(), theme, TypographyRole::LabelMedium));
            }
            return Ok(column(rstd::move(sections)).gap(22));
        }));
}
} // namespace showcase
