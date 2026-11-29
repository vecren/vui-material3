module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.inputs.selection_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
constexpr Scalar row_height = 48;
constexpr Scalar panel_padding = 12;

auto selection_row(ref<str> name, Element indicator, const Theme &theme, Scalar width, bool enabled = true) -> Element {
    auto mark = stack({stack({rstd::move(indicator)})
                           .style(NodeStyleBuilder{}
                                      .horizontal(Alignment::Center)
                                      .vertical(Alignment::Center)
                                      .hit_self(false)
                                      .build())})
                    .style(NodeStyleBuilder{}.width(row_height).height(row_height).hit_self(false).build());
    const auto color = enabled ? theme.colors.on_surface : theme.colors.on_surface.modulate({.38f, .38f, .38f, .38f});
    auto caption = text(name)
                       .color(color)
                       .format(theme.typography.get(TypographyRole::BodyLarge).format())
                       .style(NodeStyleBuilder{}.hit_test_visible(false).build());
    return row({rstd::move(mark), center_in_row(rstd::move(caption))})
        .style(NodeStyleBuilder{}.width(width).min_height(row_height).hit_self(false).build());
}

auto selection_action_row(ref<str> name, Element indicator, SemanticsRole role, bool checked, ClickAction clicked,
                          const Theme &theme, Scalar width, bool enabled = true) -> Element {
    auto content = selection_row(name, rstd::move(indicator), theme, width, enabled);
    const auto layer = theme.colors.on_surface.modulate({.1f, .1f, .1f, .1f});
    auto control = compose::button(
                       rstd::move(content), [clicked] { clicked(); },
                       vui::ButtonStyle{.normal = {0, 0, 0, 0}, .pressed = layer, .focused = layer, .radius = 8})
                       .style(NodeStyleBuilder{}.width(width).min_height(row_height).enabled(enabled).build());
    auto semantics = Button::default_semantics();
    semantics.role = role;
    semantics.label = String::make(name);
    semantics.checked = Some(bool(checked));
    return with_semantics(rstd::move(control), rstd::move(semantics));
}
} // namespace
}

export namespace showcase {
struct SelectionDemo {
    bool remember_device{}, error_option{}, include_metadata{};
    unsigned file_choices{1};
    unsigned radio_choice{};
    friend auto operator==(const SelectionDemo &, const SelectionDemo &) -> bool = default;

    auto passed() const -> bool {
        return remember_device && file_choices == 6 && include_metadata && radio_choice == 1;
    }
};

[[vui::compose]]
auto checkbox_page(const Theme &theme, Scalar width, State<SelectionDemo> demo) -> Element {
    const auto snapshot = compose::read(demo.value());
    const auto &selection = snapshot.value();
    const auto row_width = width - 2 * panel_padding;
    auto change = [demo](bool SelectionDemo::*member) {
        return Action<void(bool)>{[demo, member](bool checked) {
            demo.update([member, checked](SelectionDemo next) {
                    next.*member = checked;
                    return next;
                })
                .unwrap();
        }};
    };
    auto device = checkbox("Remember device"_Str, selection.remember_device, change(&SelectionDemo::remember_device));
    auto disabled = checkbox("Unavailable option"_Str, true, Action<void(bool)>{[](bool) {}}, {.enabled = false});
    auto error =
        checkbox("Required option"_Str, selection.error_option, change(&SelectionDemo::error_option), {.error = true});

    const auto state = selection.file_choices == 0   ? CheckboxState::Unchecked
                       : selection.file_choices == 7 ? CheckboxState::Checked
                                                     : CheckboxState::Indeterminate;
    auto toggle_all = ClickAction{[demo] {
        demo.update([](SelectionDemo next) {
                next.file_choices = next.file_choices == 7 ? 0 : 7;
                return next;
            })
            .unwrap();
    }};
    auto all = tri_state_checkbox("Select all"_Str, state, rstd::move(toggle_all));
    auto files = elements({selection_row("Select all"_str, rstd::move(all), theme, row_width)});
    constexpr ref<str> file_names[]{"Photos"_str, "Documents"_str, "Videos"_str};
    for (unsigned index{}; index < 3; ++index) {
        const auto name = file_names[index];
        const auto bit = 1u << index;
        auto toggle = Action<void(bool)>{[demo, bit](bool checked) {
            demo.update([bit, checked](SelectionDemo next) {
                    next.file_choices = checked ? next.file_choices | bit : next.file_choices & ~bit;
                    return next;
                })
                .unwrap();
        }};
        auto control = checkbox(String::make(name), bool(selection.file_choices & bit), rstd::move(toggle));
        files.push(selection_row(name, rstd::move(control), theme, row_width).key(compose::Key{name}));
    }

    auto passive = checkbox(selection.include_metadata);
    auto metadata = selection_action_row("Include metadata"_str, rstd::move(passive), SemanticsRole::Checkbox,
                                         selection.include_metadata, ClickAction{[demo] {
                                             demo.update([](SelectionDemo next) {
                                                     next.include_metadata = !next.include_metadata;
                                                     return next;
                                                 })
                                                 .unwrap();
                                         }},
                                         theme, row_width);
    return column(
               {
                   label("States"_str, theme, TypographyRole::TitleMedium),
                   panel(column({selection_row("Remember device"_str, rstd::move(device), theme, row_width),
                                 selection_row("Unavailable option"_str, rstd::move(disabled), theme, row_width, false),
                                 selection_row("Required option"_str, rstd::move(error), theme, row_width)}),
                         theme, width, panel_padding),
                   label("Select files"_str, theme, TypographyRole::TitleMedium),
                   panel(column(rstd::move(files)), theme, width, panel_padding),
                   label("Labeled checkbox"_str, theme, TypographyRole::TitleMedium),
                   panel(rstd::move(metadata), theme, width, panel_padding),
               })
        .gap(10);
}

[[vui::compose]]
auto radio_page(const Theme &theme, Scalar width, State<SelectionDemo> demo) -> Element {
    const auto selected_option = compose::read(demo.value()).value().radio_choice;
    const auto row_width = width - 2 * panel_padding;
    constexpr ref<str> names[]{"Fast"_str, "Balanced"_str, "Detailed"_str, "Unavailable mode"_str};
    Vec<Element> options;
    for (unsigned index{}; index < 3; ++index) {
        const auto name = names[index];
        const auto selected = selected_option == index;
        auto mark = radio_button(selected);
        auto clicked = ClickAction{[demo, index] {
            demo.update([index](SelectionDemo next) {
                    next.radio_choice = index;
                    return next;
                })
                .unwrap();
        }};
        options.push(selection_action_row(name, rstd::move(mark), SemanticsRole::RadioButton, selected,
                                          rstd::move(clicked), theme, row_width)
                         .key(compose::Key{name}));
    }
    auto disabled = radio_button(String::make(names[3]), false, ClickAction{[] {}}, {.enabled = false});
    options.push(selection_row(names[3], rstd::move(disabled), theme, row_width, false).key(compose::Key{names[3]}));
    return column({
                      label("Preview quality"_str, theme, TypographyRole::TitleMedium),
                      panel(radio_group(column(rstd::move(options)), 4), theme, width, panel_padding),
                  })
        .gap(10);
}
}
