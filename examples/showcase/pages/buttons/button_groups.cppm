module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.button_groups;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

export namespace showcase {
struct ButtonGroupDemo {
    unsigned selected {};
    ref<str> last_action { "No action yet"_str };
    friend auto operator==(const ButtonGroupDemo &, const ButtonGroupDemo &) -> bool = default;
};

auto button_group_examples(const Theme &theme, Scalar width, unsigned selected, Action<void(ref<str>)> on_action,
                           Action<void(unsigned)> on_select) -> Element {
    const auto action = [on_action](ref<str> name) {
        return vui::material3::ClickAction { [on_action, name] {
            on_action(name);
        } };
    };
    Vec<ButtonGroupItem> actions;
    actions.push(button_group_item(compose::Key { 1 }, { .label = "Edit"_Str }, action("Edit"_str)));
    actions.push(button_group_item(compose::Key { 2 }, { .label = "Share"_Str }, action("Share"_str)));
    actions.push(button_group_item(compose::Key { 3 }, { .label = "Duplicate"_Str }, action("Duplicate"_str)));
    actions.push(button_group_item(compose::Key { 4 }, { .label = "Archive"_Str }, action("Archive"_str)));
    auto standard = button_group({ .key = compose::Key { "standard-actions"_str }, .items = rstd::move(actions) });
    constexpr ref<str> modes[] { "Grid"_str, "List"_str, "Tiles"_str };
    Vec<ButtonGroupItem> choices;
    for (unsigned i = 0; i < 3; ++i) {
        choices.push(button_group_item(
            compose::Key { Serial(i) },
            { .label = String::make(modes[i]) },
            i == selected,
            [on_select, i](bool checked) {
                if (checked)
                    on_select(i);
            }));
    }
    auto connected = button_group({
        .key = compose::Key { "connected-choices"_str },
        .items = rstd::move(choices),
        .connected = true,
    });

    Vec<ButtonGroupItem> constrained;
    constrained.push(button_group_item(compose::Key { 1 }, { .label = "Copy"_Str }, action("Copy"_str)));
    constrained.push(button_group_item(compose::Key { 2 }, { .label = "Paste"_Str }, action("Paste"_str)));
    constrained.push(button_group_item(compose::Key { 3 }, { .label = "Download"_Str }, action("Download"_str)));
    constrained.push(button_group_item(compose::Key { 4 }, { .label = "Print"_Str }, action("Print"_str)));
    auto overflow = button_group({ .key = compose::Key { "overflow-examples"_str }, .items = rstd::move(constrained) })
                        .style(NodeStyleBuilder {}.width(min(Scalar(248), width - 32)).hit_self(false).build());
    return compose::Column {
        label("Button groups"_str, theme, TypographyRole::TitleLarge),
        label("Standard"_str, theme, TypographyRole::TitleMedium),
        panel(rstd::move(standard), theme, width, 16),
        label("Connected"_str, theme, TypographyRole::TitleMedium),
        panel(rstd::move(connected), theme, width, 16),
        label("Overflow"_str, theme, TypographyRole::TitleMedium),
        panel(rstd::move(overflow), theme, width, 16),
    }
        .gap(12);
}
}
