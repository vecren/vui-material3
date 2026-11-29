module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.popups.popup_pages;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
enum class DialogExample { None, RemoveFavorite, Shortcuts };
enum class MenuExample { None, View, Edit, Commands, Sort };

constexpr ref<str> view_layouts[]{"Comfortable"_str, "Compact"_str, "Expanded"_str};
constexpr ref<str> sort_orders[]{"Name"_str, "Last edited"_str, "File size"_str};

auto dialog_label(ref<str> value) -> DialogSlot {
    return DialogSlot{[value = String::make(value)](const DialogContentStyle &style) {
        return with_semantics(text(value.as_str())
                                  .format(style.text.view())
                                  .color(style.color)
                                  .style(NodeStyleBuilder{}.hit_test_visible(false).build()),
                              {.role = SemanticsRole::Text, .label = value.clone()});
    }};
}

auto action_icon(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot{
        [icon](const ButtonContentScope &style) { return symbol(icon, style.icon_size, style.color).unwrap(); }};
}

}
}

export namespace showcase {
struct PopupDemo {
    DialogExample dialog{};
    MenuExample menu{};
    NodeRef view_anchor, edit_anchor, commands_anchor, sort_anchor;
    bool favorite_removed{}, shortcuts_closed{};
    Index view_layout{}, sort_order{};
    bool show_toolbar{true}, show_status_bar{};
    Option<Index> applied_layout;
    ref<str> edit_action{""_str}, command_action{""_str};

    void close() {
        dialog = DialogExample::None;
        menu = MenuExample::None;
    }

    void leave() {
        close();
        view_anchor = NodeRef{};
        edit_anchor = NodeRef{};
        commands_anchor = NodeRef{};
        sort_anchor = NodeRef{};
    }

    auto dialog_page(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto open = [this, invalidate](DialogExample example) {
            return ClickAction{[this, invalidate, example] {
                dialog = example;
                invalidate();
            }};
        };
        auto alert = rstd_try(button("Remove favorite"_Str, open(DialogExample::RemoveFavorite)));
        auto basic = rstd_try(
            button("Keyboard shortcuts"_Str, open(DialogExample::Shortcuts), {.variant = ButtonVariant::FilledTonal}));
        Vec<Element> sections;
        sections.push(label("Alert dialog"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(alert), theme, width, 16));
        if (favorite_removed)
            sections.push(label("Removed from favorites"_str, theme, TypographyRole::BodyMedium,
                                theme.colors.on_surface_variant));
        sections.push(label("Custom content"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(basic), theme, width, 16));
        return Ok(column(rstd::move(sections)).gap(16));
    }

    auto menu_page(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto open = [this, invalidate](MenuExample example) {
            return ClickAction{[this, invalidate, example] {
                menu = example;
                invalidate();
            }};
        };
        auto view = rstd_try(button(ButtonSlots{.label = "View options"_Str,
                                                .trailing = Some(action_icon(symbols::expand_more()))},
                                    open(MenuExample::View)))
                        .reference(view_anchor);
        auto edit = rstd_try(button(ButtonSlots{.label = "Edit menu"_Str,
                                                .trailing = Some(action_icon(symbols::expand_more()))},
                                    open(MenuExample::Edit), {.variant = ButtonVariant::FilledTonal}))
                        .reference(edit_anchor);
        auto commands = rstd_try(button(ButtonSlots{.label = "Document actions"_Str,
                                                    .trailing = Some(action_icon(symbols::expand_more()))},
                                        open(MenuExample::Commands)))
                            .reference(commands_anchor);
        auto sort = rstd_try(button(ButtonSlots{.label = "Sort files"_Str,
                                                .trailing = Some(action_icon(symbols::expand_more()))},
                                    open(MenuExample::Sort), {.variant = ButtonVariant::FilledTonal}))
                        .reference(sort_anchor);
        Vec<Element> sections;
        constexpr Scalar gap = 16;
        const bool wide = width >= 480;
        const auto sample_width = wide ? (width - gap) / 2 : width;
        auto expressive_parts = elements({label("Expressive"_str, theme, TypographyRole::TitleMedium),
                                          panel(rstd::move(view), theme, sample_width, 16)});
        auto legacy_parts = elements({label("Legacy"_str, theme, TypographyRole::TitleMedium),
                                      panel(rstd::move(edit), theme, sample_width, 16)});
        if (applied_layout)
            expressive_parts.push(label(view_layouts[*applied_layout], theme, TypographyRole::BodyMedium,
                                        theme.colors.on_surface_variant));
        if (!edit_action.is_empty())
            legacy_parts.push(label(edit_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
        auto divider_parts = elements({label("With divider"_str, theme, TypographyRole::TitleMedium),
                                       panel(rstd::move(commands), theme, sample_width, 16)});
        if (!command_action.is_empty())
            divider_parts.push(
                label(command_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
        auto vibrant_parts = elements(
            {label("Vibrant"_str, theme, TypographyRole::TitleMedium), panel(rstd::move(sort), theme, sample_width, 16),
             label(sort_orders[sort_order], theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant)});
        auto pair = [wide](Vec<Element> first, Vec<Element> second) {
            auto cards = elements({column(rstd::move(first)).gap(8), column(rstd::move(second)).gap(8)});
            return wide ? row(rstd::move(cards)).gap(gap) : column(rstd::move(cards)).gap(gap);
        };
        sections.push(
            pair(rstd::move(expressive_parts), rstd::move(legacy_parts)).key(compose::Key{"menu-variants"_str}));
        sections.push(pair(rstd::move(divider_parts), rstd::move(vibrant_parts)).key(compose::Key{"menu-layouts"_str}));
        return Ok(column(rstd::move(sections)).gap(16));
    }

    auto view_options_groups(ClickAction invalidate) -> ComposeResult<Element> {
        constexpr Index group_count = 2;
        constexpr Index layout_count = sizeof(view_layouts) / sizeof(view_layouts[0]);
        Vec<Element> layout_items;
        layout_items.push(rstd_try(dropdown_menu_group_label("Layout"_Str)).key(compose::Key{"layout-label"_str}));
        for (Index i{}; i < layout_count; ++i) {
            const auto selected = view_layout == i;
            const auto name = view_layouts[i];
            auto item = rstd_try(dropdown_menu_item(
                {.label = String::make(name), .selected_leading = Some(action_icon(symbols::check()))},
                ClickAction{[this, invalidate, i] {
                    view_layout = i;
                    invalidate();
                }},
                {.selected = Some(bool(selected)), .position = {i, layout_count}}));
            layout_items.push(rstd::move(item).key(compose::Key{name}));
        }
        auto layout = rstd_try(dropdown_menu_group(rstd::move(layout_items), {.position = {0, group_count}}));

        constexpr Index display_count = 3;
        auto toolbar =
            rstd_try(dropdown_menu_item({.label = "Show toolbar"_Str}, ClickAction{[this, invalidate] {
                                            show_toolbar = !show_toolbar;
                                            invalidate();
                                        }},
                                        {.checked = Some(bool(show_toolbar)), .position = {0, display_count}}));
        auto status =
            rstd_try(dropdown_menu_item({.label = "Show status bar"_Str}, ClickAction{[this, invalidate] {
                                            show_status_bar = !show_status_bar;
                                            invalidate();
                                        }},
                                        {.checked = Some(bool(show_status_bar)), .position = {1, display_count}}));
        auto apply = rstd_try(dropdown_menu_item({.label = "Apply view"_Str}, ClickAction{[this, invalidate] {
                                                     applied_layout = Some(Index(view_layout));
                                                     menu = MenuExample::None;
                                                     invalidate();
                                                 }},
                                                 {.position = {2, display_count}}));
        auto display_label = rstd_try(dropdown_menu_group_label("Display"_Str));
        auto display =
            rstd_try(dropdown_menu_group(elements({rstd::move(display_label).key(compose::Key{"display-label"_str}),
                                                   rstd::move(toolbar), rstd::move(status), rstd::move(apply)}),
                                         {.position = {1, group_count}}));
        return Ok(fragment({rstd::move(layout).key(compose::Key{"layout-group"_str}),
                            rstd::move(display).key(compose::Key{"display-group"_str})}));
    }

    auto document_commands_group(ClickAction invalidate) -> ComposeResult<Element> {
        auto perform = [this, invalidate](ref<str> feedback) {
            return ClickAction{[this, invalidate, feedback] {
                command_action = feedback;
                close();
                invalidate();
            }};
        };
        auto find = rstd_try(dropdown_menu_item(
            {.label = "Find"_Str, .leading = Some(action_icon(symbols::search())), .trailing_text = Some("Ctrl+F"_Str)},
            perform("Find opened"_str), {.position = {0, 3}}));
        auto duplicate = rstd_try(dropdown_menu_item({.label = "Duplicate"_Str,
                                                      .leading = Some(action_icon(symbols::add())),
                                                      .supporting_text = Some("Keep the original"_Str),
                                                      .trailing_text = Some("Ctrl+D"_Str)},
                                                     perform("Document duplicated"_str), {.position = {1, 3}}));
        auto divider = rstd_try(dropdown_menu_divider());
        auto remove = rstd_try(
            dropdown_menu_item({.label = "Delete"_Str}, ClickAction{[] {}}, {.enabled = false, .position = {2, 3}}));
        return dropdown_menu_group(
            elements({rstd::move(find), rstd::move(duplicate), rstd::move(divider), rstd::move(remove)}));
    }

    auto sort_group(ClickAction invalidate) -> ComposeResult<Element> {
        constexpr auto colors = MenuColorStyle::Vibrant;
        constexpr Index count = sizeof(sort_orders) / sizeof(sort_orders[0]);
        auto heading = rstd_try(dropdown_menu_group_label("Sort by"_Str, colors));
        auto items = elements({rstd::move(heading)});
        for (Index i{}; i < count; ++i) {
            auto item = rstd_try(dropdown_menu_item(
                {.label = String::make(sort_orders[i]), .selected_leading = Some(action_icon(symbols::check()))},
                ClickAction{[this, invalidate, i] {
                    sort_order = i;
                    close();
                    invalidate();
                }},
                {.selected = Some(sort_order == i), .position = {i, count}, .colors = colors}));
            items.push(rstd::move(item).key(compose::Key{sort_orders[i]}));
        }
        return dropdown_menu_group(rstd::move(items), {.colors = colors});
    }

    auto overlays(const Theme &theme, ClickAction invalidate, bool show_menus) -> ComposeResult<Vec<Element>> {
        Vec<Element> result;
        const auto dismiss = ClickAction{[this, invalidate] {
            close();
            invalidate();
        }};
        const auto dismiss_requested = Action<void(PopupCloseReason)>{[dismiss](PopupCloseReason) { dismiss(); }};
        if (dialog == DialogExample::RemoveFavorite) {
            auto cancel = rstd_try(button("Keep favorite"_Str, dismiss, {.variant = ButtonVariant::Text}));
            auto confirm = rstd_try(button("Remove from favorites"_Str, ClickAction{[this, dismiss] {
                                               favorite_removed = true;
                                               dismiss();
                                           }},
                                           {.variant = ButtonVariant::Text}));
            result.push(
                rstd_try(alert_dialog({.confirm = rstd::move(confirm),
                                       .dismiss = Some(rstd::move(cancel)),
                                       .icon = Some(DialogSlot{[](const DialogContentStyle &style) {
                                           return symbol(symbols::favorite(), style.icon_size, style.color).unwrap();
                                       }}),
                                       .title = Some(dialog_label("Remove from favorites?"_str)),
                                       .text = Some(dialog_label(
                                           "You can add this document to your favorites again at any time."_str))},
                                      dismiss_requested))
                    .key(compose::Key{"favorites-dialog"_str}));
        }
        if (dialog == DialogExample::Shortcuts) {
            auto done = rstd_try(button("Done"_Str, ClickAction{[this, dismiss] {
                                            shortcuts_closed = true;
                                            dismiss();
                                        }},
                                        {.variant = ButtonVariant::Text}));
            auto content = column({
                                      label("Keyboard shortcuts"_str, theme, TypographyRole::HeadlineSmall),
                                      label("Tab   Next control"_str, theme, TypographyRole::BodyMedium),
                                      label("Enter   Activate"_str, theme, TypographyRole::BodyMedium),
                                      label("Esc   Close"_str, theme, TypographyRole::BodyMedium),
                                      stack({rstd::move(done)})
                                          .style(NodeStyleBuilder{}.horizontal(Alignment::End).hit_self(false).build()),
                                  })
                               .style(NodeStyleBuilder{}
                                          .padding(24)
                                          .gap(10)
                                          .background(theme.colors.surface_container_high)
                                          .radius(28)
                                          .horizontal(Alignment::Stretch)
                                          .build());
            result.push(rstd_try(basic_alert_dialog(rstd::move(content), dismiss_requested))
                            .key(compose::Key{"shortcuts-dialog"_str}));
        }
        if (show_menus) {
            auto self = borrow(*this);
            auto view =
                rstd_try(dropdown_menu(menu == MenuExample::View, view_anchor,
                                       Content{[self, invalidate] { return self->view_options_groups(invalidate); }},
                                       dismiss_requested, {.max_height = Some(Scalar(360))}));
            auto commands = rstd_try(dropdown_menu(
                menu == MenuExample::Commands, commands_anchor,
                Content{[self, invalidate] { return self->document_commands_group(invalidate); }}, dismiss_requested));
            auto sort = rstd_try(dropdown_menu(menu == MenuExample::Sort, sort_anchor,
                                               Content{[self, invalidate] { return self->sort_group(invalidate); }},
                                               dismiss_requested));
            result.push(rstd::move(view).key(compose::Key{"view-options-menu"_str}));
            result.push(rstd::move(commands).key(compose::Key{"document-actions-menu"_str}));
            result.push(rstd::move(sort).key(compose::Key{"sort-files-menu"_str}));
        }
        if (menu == MenuExample::Edit) {
            auto find = rstd_try(legacy_dropdown_menu_item(
                {.label = "Find in document"_Str, .leading = Some(action_icon(symbols::search()))},
                ClickAction{[this, dismiss] {
                    edit_action = "Find in document"_str;
                    dismiss();
                }}));
            auto duplicate =
                rstd_try(legacy_dropdown_menu_item({.label = "Duplicate document"_Str}, ClickAction{[this, dismiss] {
                                                       edit_action = "Duplicated document"_str;
                                                       dismiss();
                                                   }}));
            auto undo =
                rstd_try(legacy_dropdown_menu_item({.label = "Undo"_Str}, ClickAction{[] {}}, {.enabled = false}));
            result.push(rstd_try(legacy_dropdown_menu(
                                     edit_anchor, elements({rstd::move(find), rstd::move(duplicate), rstd::move(undo)}),
                                     dismiss_requested))
                            .key(compose::Key{"edit-menu"_str}));
        }
        return Ok(rstd::move(result));
    }
};
}
