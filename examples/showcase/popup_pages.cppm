module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:popup_pages;
import :style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;

namespace showcase {
namespace {
enum class DialogExample { None, RemoveFavorite, Shortcuts };
enum class MenuExample { None, Edit, Palette };

auto dialog_label(ref<str> value) -> DialogSlot {
    return DialogSlot{[value](const DialogContentStyle &style) {
        return with_semantics(text(value).format(style.text).color(style.color)
            .style(NodeStyleBuilder{}.hit_test_visible(false).build()),
            {.role = SemanticsRole::Text, .label = String::make(value)});
    }};
}

auto action_icon(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot{[icon](const ButtonContentScope &style) {
        return symbol(icon, style.icon_size, style.color).unwrap();
    }};
}
}
}

export namespace showcase {
struct PopupDemo {
    DialogExample dialog{};
    MenuExample menu{};
    NodeRef edit_anchor, palette_anchor;
    bool favorite_removed{}, shortcuts_closed{};
    ref<str> edit_action{""_str};
    ref<str> palette_color{"Lavender"_str};

    void close() {
        dialog = DialogExample::None;
        menu = MenuExample::None;
    }

    auto dialog_page(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto open = [this, invalidate](DialogExample example) {
            return ClickAction{[this, invalidate, example] {
                dialog = example;
                invalidate();
            }};
        };
        auto alert = rstd_try(button("Remove favorite"_str, open(DialogExample::RemoveFavorite)));
        auto basic = rstd_try(button("Keyboard shortcuts"_str, open(DialogExample::Shortcuts),
            {.variant = ButtonVariant::FilledTonal}));
        Vec<Element> sections;
        sections.push(label("Dialog"_str, theme, TypographyRole::DisplaySmall));
        sections.push(label("Alert dialog"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(alert), theme, width, 16));
        if (favorite_removed)
            sections.push(label("Removed from favorites"_str, theme, TypographyRole::BodyMedium,
                theme.colors.on_surface_variant));
        sections.push(label("Custom content"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(basic), theme, width, 16));
        return Ok(column(rstd::move(sections)).gap(16));
    }

    auto menu_page(const Theme &theme, Scalar width, Scalar window_height, ClickAction invalidate)
        -> ComposeResult<Element> {
        auto open = [this, invalidate](MenuExample example) {
            return ClickAction{[this, invalidate, example] {
                menu = example;
                invalidate();
            }};
        };
        auto edit = rstd_try(button(ButtonSlots{.label = "Edit menu"_str,
            .trailing = Some(action_icon(symbols::expand_more()))}, open(MenuExample::Edit))).reference(edit_anchor);
        auto colors = rstd_try(button(ButtonSlots{.label = "Choose color"_str,
            .trailing = Some(action_icon(symbols::expand_more()))}, open(MenuExample::Palette),
            {.variant = ButtonVariant::FilledTonal})).reference(palette_anchor);
        auto edge = stack({
            label(palette_color, theme, TypographyRole::TitleLarge),
            stack({rstd::move(colors)}).style(NodeStyleBuilder{}.horizontal(Alignment::End)
                .vertical(Alignment::End).hit_self(false).build()),
        }).style(NodeStyleBuilder{}.width(width - 32).height(min(Scalar(440), max(Scalar(104), window_height - 338)))
            .hit_self(false).build());
        Vec<Element> sections;
        sections.push(label("Menu"_str, theme, TypographyRole::DisplaySmall));
        sections.push(label("Document"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(edit), theme, width, 16));
        if (!edit_action.is_empty())
            sections.push(label(edit_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant)
                .key(compose::Key{"edit-action"_str}));
        sections.push(label("Color palette"_str, theme, TypographyRole::TitleMedium));
        sections.push(panel(rstd::move(edge), theme, width, 16).key(compose::Key{"palette-panel"_str}));
        return Ok(column(rstd::move(sections)).gap(16));
    }

    auto overlays(const Theme &theme, ClickAction invalidate) -> ComposeResult<Vec<Element>> {
        Vec<Element> result;
        const auto dismiss = ClickAction{[this, invalidate] { close(); invalidate(); }};
        const auto dismiss_requested = Action<void(PopupCloseReason)>{[dismiss](PopupCloseReason) { dismiss(); }};
        if (dialog == DialogExample::RemoveFavorite) {
            auto cancel = rstd_try(button("Keep favorite"_str, dismiss, {.variant = ButtonVariant::Text}));
            auto confirm = rstd_try(button("Remove from favorites"_str, ClickAction{[this, dismiss] {
                favorite_removed = true;
                dismiss();
            }}, {.variant = ButtonVariant::Text}));
            result.push(rstd_try(alert_dialog({.confirm = rstd::move(confirm), .dismiss = Some(rstd::move(cancel)),
                .icon = Some(DialogSlot{[](const DialogContentStyle &style) {
                    return symbol(symbols::favorite(), style.icon_size, style.color).unwrap();
                }}),
                .title = Some(dialog_label("Remove from favorites?"_str)),
                .text = Some(dialog_label("You can add this document to your favorites again at any time."_str))},
                dismiss_requested)).key(compose::Key{"favorites-dialog"_str}));
        }
        if (dialog == DialogExample::Shortcuts) {
            auto done = rstd_try(button("Done"_str, ClickAction{[this, dismiss] {
                shortcuts_closed = true;
                dismiss();
            }}, {.variant = ButtonVariant::Text}));
            auto content = column({
                label("Keyboard shortcuts"_str, theme, TypographyRole::HeadlineSmall),
                label("Tab   Next control"_str, theme, TypographyRole::BodyMedium),
                label("Enter   Activate"_str, theme, TypographyRole::BodyMedium),
                label("Esc   Close"_str, theme, TypographyRole::BodyMedium),
                stack({rstd::move(done)}).style(NodeStyleBuilder{}.horizontal(Alignment::End).hit_self(false).build()),
            }).style(NodeStyleBuilder{}.padding(24).gap(10).background(theme.colors.surface_container_high)
                .radius(28).horizontal(Alignment::Stretch).build());
            result.push(rstd_try(basic_alert_dialog(rstd::move(content), dismiss_requested))
                .key(compose::Key{"shortcuts-dialog"_str}));
        }
        if (menu == MenuExample::Edit) {
            auto find = rstd_try(dropdown_menu_item({.label = "Find in document"_str,
                .leading = Some(action_icon(symbols::search()))}, ClickAction{[this, dismiss] {
                    edit_action = "Find in document"_str;
                    dismiss();
                }}));
            auto duplicate = rstd_try(dropdown_menu_item({.label = "Duplicate document"_str},
                ClickAction{[this, dismiss] { edit_action = "Duplicated document"_str; dismiss(); }}));
            auto undo = rstd_try(dropdown_menu_item({.label = "Undo"_str}, ClickAction{[] {}}, {.enabled = false}));
            result.push(rstd_try(dropdown_menu(edit_anchor,
                elements({rstd::move(find), rstd::move(duplicate), rstd::move(undo)}), dismiss_requested))
                .key(compose::Key{"edit-menu"_str}));
        }
        if (menu == MenuExample::Palette) {
            constexpr ref<str> names[]{
                "Lavender"_str, "Iris"_str, "Plum"_str, "Cobalt"_str, "Sky"_str, "Teal"_str, "Mint"_str,
                "Fir"_str, "Lime"_str, "Moss"_str, "Gold"_str, "Amber"_str, "Peach"_str, "Coral"_str,
                "Rose"_str, "Crimson"_str, "Clay"_str, "Slate"_str, "Charcoal"_str,
            };
            Vec<Element> items;
            for (const auto name : names) {
                const auto selected = palette_color == name;
                auto icon = selected ? Some(action_icon(symbols::check())) : None<ButtonSlot>();
                items.push(rstd_try(dropdown_menu_item({.label = name, .trailing = rstd::move(icon)},
                    ClickAction{[this, dismiss, name] {
                        palette_color = name;
                        dismiss();
                    }}, {.checked = Some(bool(selected))})).key(compose::Key{name}));
            }
            result.push(rstd_try(dropdown_menu(palette_anchor, rstd::move(items), dismiss_requested,
                {.align_end = true, .max_height = Some(Scalar(336))}))
                .key(compose::Key{"palette-menu"_str}));
        }
        return Ok(rstd::move(result));
    }
};
}
