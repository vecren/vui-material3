module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.split_segmented_buttons;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

export namespace showcase {
struct SplitButtonDemo {
    bool export_expanded {}, share_expanded {}, print_expanded {}, build_expanded {}, exported_pdf {};
    unsigned clicks {};
    friend auto operator==(const SplitButtonDemo &, const SplitButtonDemo &) -> bool = default;
};

struct SegmentedButtonDemo {
    Index selected {};
    bool compact { true }, archived {};
    friend auto operator==(const SegmentedButtonDemo &, const SegmentedButtonDemo &) -> bool = default;
};
} // namespace showcase

namespace showcase {
namespace {
auto action_choice(ref<str> name, ref<str> options_label, bool expanded, bool SplitButtonDemo::*member,
                   State<SplitButtonDemo> state, ButtonVariant variant = ButtonVariant::Filled,
                   ButtonSize size = ButtonSize::Small, bool trailing_enabled = true,
                   compose::OptionalContentFor<const SplitButtonTrailingScope &> trailing = {}) -> Element {
    return split_button({
        .label = String::make(name),
        .trailing_label = String::make(options_label),
        .on_click =
            [state] {
                state.update([](SplitButtonDemo next) {
                         ++next.clicks;
                         return next;
                     })
                    .unwrap();
            },
        .expanded = expanded,
        .on_expanded_change =
            [state, member](bool value) {
                state.update([member, value](SplitButtonDemo next) {
                         next.*member = value;
                         return next;
                     })
                    .unwrap();
            },
        .variant = variant,
        .size = size,
        .trailing_enabled = trailing_enabled,
        .trailing_content = rstd::move(trailing),
    });
}

auto split_section(const Theme &theme, Scalar width, Scalar padding, const SplitButtonDemo &demo,
                   State<SplitButtonDemo> state) -> Element {
    auto export_button = action_choice("Export"_str, "Open export options"_str, demo.export_expanded, &SplitButtonDemo::export_expanded, state);
    Vec<Element> content;
    content.push(rstd::move(export_button));
    if (demo.export_expanded) {
        const auto select_format = [state](bool pdf) {
            return vui::material3::ClickAction { [state, pdf] {
                state
                    .update([pdf](SplitButtonDemo next) {
                        next.exported_pdf = pdf;
                        next.export_expanded = false;
                        return next;
                    })
                    .unwrap();
            } };
        };
        auto pdf = button({
            .label = "Export as PDF"_Str,
            .on_click = select_format(true),
            .variant = ButtonVariant::Text,
        });
        auto csv = button({
            .label = "Export as CSV"_Str,
            .on_click = select_format(false),
            .variant = ButtonVariant::Text,
        });
        content.push(compose::Row { rstd::move(pdf), rstd::move(csv) }.gap(6));
    }
    if (demo.clicks || demo.exported_pdf) {
        auto message = demo.exported_pdf ? String::make("PDF selected"_str) : rstd::format("Actions {}", demo.clicks);
        content.push(label(message.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant));
    }
    return panel(compose::Column { rstd::move(content) }.gap(8), theme, width, padding);
}

auto split_variants(const Theme &theme, Scalar width, Scalar padding, const SplitButtonDemo &demo,
                    State<SplitButtonDemo> state) -> Element {
    auto share = action_choice("Share"_str,
                               "Share options"_str,
                               demo.share_expanded,
                               &SplitButtonDemo::share_expanded,
                               state,
                               ButtonVariant::FilledTonal,
                               ButtonSize::ExtraSmall);
    auto print =
        action_choice("Print"_str,
                      "Print options"_str,
                      demo.print_expanded,
                      &SplitButtonDemo::print_expanded,
                      state,
                      ButtonVariant::Outlined,
                      ButtonSize::Medium,
                      true,
                      [](const SplitButtonTrailingScope &scope) {
                          return symbol(symbols::settings(), scope.content.icon_size, scope.content.color).unwrap();
                      });
    auto build = action_choice("Build"_str,
                               "Build options"_str,
                               demo.build_expanded,
                               &SplitButtonDemo::build_expanded,
                               state,
                               ButtonVariant::Elevated,
                               ButtonSize::Small,
                               false);
    auto samples = width - padding * 2 >= 486
                       ? compose::Row { center_in_row(rstd::move(share)), center_in_row(rstd::move(print)), center_in_row(rstd::move(build)) }
                             .gap(12)
                       : compose::Column { rstd::move(share), rstd::move(print), rstd::move(build) }.gap(8);
    return panel(rstd::move(samples), theme, width, padding);
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto split_buttons_page(const Theme &theme, Scalar width, State<SplitButtonDemo> state) -> Element {
    const auto demo = state.get();
    const Scalar padding = width >= 460 ? 20 : 12;
    auto action = split_section(theme, width, padding, demo, state);
    auto variants = split_variants(theme, width, padding, demo, state);
    return compose::Column {
        compose::Column { label("Action and options"_str, theme, TypographyRole::TitleLarge), rstd::move(action) }.gap(10),
        compose::Column { label("Variants"_str, theme, TypographyRole::TitleLarge), rstd::move(variants) }.gap(10),
    }
        .gap(22);
}

[[vui::compose]]
auto segmented_buttons_page(const Theme &theme, Scalar width, State<SegmentedButtonDemo> state) -> Element {
    const auto demo = state.get();
    const Scalar padding = width >= 460 ? 20 : 12;
    const SegmentedButtonItem single[] {
        { compose::Key { 0 }, "Day"_Str, demo.selected == 0 },
        { compose::Key { 1 }, "Week"_Str, demo.selected == 1 },
        { compose::Key { 2 }, "Month"_Str, demo.selected == 2, false },
    };
    auto single_row = single_choice_segmented_button_row({
        .items = Vec<SegmentedButtonItem>::from(slice<SegmentedButtonItem>::from_array(single)),
        .on_selected =
            [state](compose::Key key) {
                for (Index i {}; i < 3; ++i) {
                    if (key == compose::Key { i }) {
                        state
                            .update([i](SegmentedButtonDemo next) {
                                next.selected = i;
                                return next;
                            })
                            .unwrap();
                        return;
                    }
                }
            },
    });
    const SegmentedButtonItem multi[] {
        { .key = compose::Key { "compact"_str },
          .label = "Compact"_Str,
          .selected = demo.compact,
          .selected_icon = [](const ButtonContentScope &scope) {
              return symbol(symbols::home(), scope.icon_size, scope.color).unwrap();
          } },
        { .key = compose::Key { "archived"_str },
          .label = "Include archived"_Str,
          .selected = demo.archived,
          .content = [](const ButtonContentScope &scope) {
              return compose::text("Archived"_str)
                  .format(scope.text_style.view())
                  .color(scope.color)
                  .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
          } },
    };
    auto multi_row = multi_choice_segmented_button_row({
        .items = Vec<SegmentedButtonItem>::from(slice<SegmentedButtonItem>::from_array(multi)),
        .on_selection_change =
            [state](compose::Key key, bool enabled) {
                state
                    .update([key, enabled](SegmentedButtonDemo next) {
                        if (key == compose::Key { "compact"_str })
                            next.compact = enabled;
                        else if (key == compose::Key { "archived"_str })
                            next.archived = enabled;
                        return next;
                    })
                    .unwrap();
            },
        .options = { .size = Some(ButtonSize::ExtraSmall), .equal_widths = false },
    });
    return compose::Column {
        compose::Column { label("Single selection"_str, theme, TypographyRole::TitleLarge),
                          panel(rstd::move(single_row), theme, width, padding) }
            .gap(10),
        compose::Column { label("Multiple selection"_str, theme, TypographyRole::TitleLarge),
                          panel(rstd::move(multi_row), theme, width, padding) }
            .gap(10),
    }
        .gap(22);
}
} // namespace showcase
