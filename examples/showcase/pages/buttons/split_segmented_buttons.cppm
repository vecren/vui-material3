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
    bool export_expanded{}, share_expanded{}, print_expanded{}, build_expanded{}, exported_pdf{};
    unsigned clicks{};
};

struct SegmentedButtonDemo {
    Index selected{};
    bool compact{true}, archived{};
};
} // namespace showcase

namespace showcase {
namespace {
auto action_choice(ref<str> name, ref<str> options_label, bool &expanded, SplitButtonDemo &demo, ClickAction invalidate,
                   SplitButtonOptions options, Option<SplitButtonTrailingSlot> trailing = {})
    -> ComposeResult<Element> {
    return split_button({{String::make(name)}, String::make(options_label), rstd::move(trailing)},
                        ClickAction{[&demo, invalidate] {
                            ++demo.clicks;
                            invalidate();
                        }},
                        expanded, Action<void(bool)>{[&expanded, invalidate](bool next) {
                            expanded = next;
                            invalidate();
                        }},
                        rstd::move(options));
}

auto split_section(const Theme &theme, Scalar width, Scalar padding, SplitButtonDemo &demo, ClickAction invalidate)
    -> ComposeResult<Element> {
    auto export_button =
        rstd_try(action_choice("Export"_str, "Open export options"_str, demo.export_expanded, demo, invalidate, {}));
    Vec<Element> content;
    content.push(rstd::move(export_button));
    if (demo.export_expanded) {
        auto pdf = rstd_try(button("Export as PDF"_Str, ClickAction{[&demo, invalidate] {
                                       demo.exported_pdf = true;
                                       demo.export_expanded = false;
                                       invalidate();
                                   }},
                                   {.variant = ButtonVariant::Text}));
        auto csv = rstd_try(button("Export as CSV"_Str, ClickAction{[&demo, invalidate] {
                                       demo.exported_pdf = false;
                                       demo.export_expanded = false;
                                       invalidate();
                                   }},
                                   {.variant = ButtonVariant::Text}));
        content.push(row({rstd::move(pdf), rstd::move(csv)}).gap(6));
    }
    if (demo.clicks || demo.exported_pdf) {
        auto message = demo.exported_pdf ? String::make("PDF selected"_str) : rstd::format("Actions {}", demo.clicks);
        content.push(label(message.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant));
    }
    return Ok(panel(column(rstd::move(content)).gap(8), theme, width, padding));
}

auto split_variants(const Theme &theme, Scalar width, Scalar padding, SplitButtonDemo &demo, ClickAction invalidate)
    -> ComposeResult<Element> {
    auto share = rstd_try(action_choice("Share"_str, "Share options"_str, demo.share_expanded, demo, invalidate,
                                        {.variant = ButtonVariant::FilledTonal, .size = ButtonSize::ExtraSmall}));
    auto print = rstd_try(
        action_choice("Print"_str, "Print options"_str, demo.print_expanded, demo, invalidate,
                      {.variant = ButtonVariant::Outlined, .size = ButtonSize::Medium},
                      Some(SplitButtonTrailingSlot{[](const SplitButtonTrailingScope &scope) {
                          return symbol(symbols::settings(), scope.content.icon_size, scope.content.color).unwrap();
                      }})));
    auto build = rstd_try(action_choice("Build"_str, "Build options"_str, demo.build_expanded, demo, invalidate,
                                        {.variant = ButtonVariant::Elevated, .trailing_enabled = false}));
    auto samples = width - padding * 2 >= 486
                       ? row({center_in_row(rstd::move(share)), center_in_row(rstd::move(print)),
                              center_in_row(rstd::move(build))})
                             .gap(12)
                       : column({rstd::move(share), rstd::move(print), rstd::move(build)}).gap(8);
    return Ok(panel(rstd::move(samples), theme, width, padding));
}
} // namespace
} // namespace showcase

export namespace showcase {
auto split_buttons_page(const Theme &theme, Scalar width, SplitButtonDemo &demo, ClickAction invalidate)
    -> ComposeResult<Element> {
    const Scalar padding = width >= 460 ? 20 : 12;
    auto action = rstd_try(split_section(theme, width, padding, demo, invalidate));
    auto variants = rstd_try(split_variants(theme, width, padding, demo, rstd::move(invalidate)));
    return Ok(
        column({
                   column({label("Action and options"_str, theme, TypographyRole::TitleLarge), rstd::move(action)})
                       .gap(10),
                   column({label("Variants"_str, theme, TypographyRole::TitleLarge), rstd::move(variants)}).gap(10),
               })
            .gap(22));
}

auto segmented_buttons_page(const Theme &theme, Scalar width, SegmentedButtonDemo &demo, ClickAction invalidate)
    -> ComposeResult<Element> {
    const Scalar padding = width >= 460 ? 20 : 12;
    const SegmentedButtonItem single[]{
        {compose::Key{0}, "Day"_Str, demo.selected == 0},
        {compose::Key{1}, "Week"_Str, demo.selected == 1},
        {compose::Key{2}, "Month"_Str, demo.selected == 2, false},
    };
    auto single_row = rstd_try(single_choice_segmented_button_row(
        Vec<SegmentedButtonItem>::from(slice<SegmentedButtonItem>::from_array(single)),
        Action<void(compose::Key)>{[&demo, invalidate](compose::Key key) {
            for (Index i{}; i < 3; ++i)
                if (key == compose::Key{i})
                    demo.selected = i;
            invalidate();
        }}));
    const SegmentedButtonItem multi[]{
        {.key = compose::Key{"compact"_str},
         .label = "Compact"_Str,
         .selected = demo.compact,
         .selected_icon = Some(ButtonSlot{[](const ButtonContentScope &scope) {
             return symbol(symbols::home(), scope.icon_size, scope.color).unwrap();
         }})},
        {.key = compose::Key{"archived"_str},
         .label = "Include archived"_Str,
         .selected = demo.archived,
         .content = Some(ButtonSlot{[](const ButtonContentScope &scope) {
             return text("Archived"_str)
                 .format(scope.text_style.view())
                 .color(scope.color)
                 .style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_test_visible(false).build());
         }})},
    };
    auto multi_row = rstd_try(multi_choice_segmented_button_row(
        Vec<SegmentedButtonItem>::from(slice<SegmentedButtonItem>::from_array(multi)),
        Action<void(compose::Key, bool)>{[&demo, invalidate](compose::Key key, bool enabled) {
            if (key == compose::Key{"compact"_str})
                demo.compact = enabled;
            else if (key == compose::Key{"archived"_str})
                demo.archived = enabled;
            invalidate();
        }}));
    return Ok(column({
                         column({label("Single selection"_str, theme, TypographyRole::TitleLarge),
                                 panel(rstd::move(single_row), theme, width, padding)})
                             .gap(10),
                         column({label("Multiple selection"_str, theme, TypographyRole::TitleLarge),
                                 panel(rstd::move(multi_row), theme, width, padding)})
                             .gap(10),
                     })
                  .gap(22));
}
} // namespace showcase
