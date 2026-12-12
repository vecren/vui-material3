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
using rstd::cmp::max;
using rstd::cmp::min;

namespace showcase {
namespace {
constexpr ref<str> view_layouts[] { "Comfortable"_str, "Compact"_str, "Expanded"_str };
constexpr ref<str> sort_orders[] { "Name"_str, "Last edited"_str, "File size"_str };
constexpr ref<str> export_formats[] { "PDF"_str, "Markdown"_str, "Plain text"_str, "HTML"_str };
constexpr ref<str> project_members[] { "Alex Morgan"_str, "Jamie Chen"_str, "Sam Rivera"_str, "Morgan Li"_str };

auto dialog_label(ref<str> value) -> DialogSlot {
    return DialogSlot { [value = String::make(value)](const DialogContentStyle &style) {
        return with_semantics(compose::text(value.as_str())
                                  .format(style.text.view())
                                  .color(style.color)
                                  .style(NodeStyleBuilder {}.hit_test_visible(false).build()),
                              { .role = SemanticsRole::Text, .label = value.clone() });
    } };
}

auto action_icon(VectorIcon icon) -> ButtonSlot {
    return ButtonSlot {
        [icon](const ButtonContentScope &style) {
            return symbol(icon, style.icon_size, style.color).unwrap();
        }
    };
}

[[vui::compose]]
auto member_picker(Scalar width) -> Element {
    auto editor = compose::remember([] {
        return TextEdit::create(""_str).unwrap();
    });
    const auto query = compose::snapshot(editor.value());
    auto filter = String::make(query.value().text.text());
    filter.as_mut_str().make_ascii_lowercase();
    Vec<ComboBoxItem> choices;
    Option<compose::Key> selected;
    for (Index i {}; i < sizeof(project_members) / sizeof(project_members[0]); ++i) {
        const auto name = project_members[i];
        auto candidate = String::make(name);
        candidate.as_mut_str().make_ascii_lowercase();
        if (query.value().text.text() == name)
            selected = Some(compose::Key { Serial(i) });
        if (candidate.as_str()->contains(filter.as_str()))
            choices.push({ compose::Key { Serial(i) }, String::make(name) });
    }
    auto choose = Action<void(compose::Key)> { [editor = editor.clone()](compose::Key key) mutable {
        for (Index i {}; i < sizeof(project_members) / sizeof(project_members[0]); ++i)
            if (key == compose::Key { Serial(i) }) {
                editor.set_text(project_members[i]).unwrap();
                return;
            }
    } };
    return editable_combo_box({
                                  .editor = editor.clone(),
                                  .label = "Project owner"_Str,
                                  .items = rstd::move(choices),
                                  .selected = rstd::move(selected),
                                  .on_selected = rstd::move(choose),
                                  .placeholder = "Type a name"_Str,
                                  .toggle_label = "Show project members"_Str,
                              })
        .layout(LayoutStyle { .width = Some(width) });
}
}
}

export namespace showcase {
enum class DialogExample { None,
                           RemoveFavorite,
                           Shortcuts,
                           Notifications };
enum class MenuExample { None,
                         View,
                         Edit,
                         Commands,
                         Sort };

struct NotificationSettings {
    bool mentions { true }, assignments { true }, comments {}, daily_digest {}, weekly_summary { true }, product_updates {};
    friend auto operator==(const NotificationSettings &, const NotificationSettings &) -> bool = default;
};

struct PopupState {
    DialogExample dialog {};
    MenuExample menu {};
    bool favorite_removed {}, document_archived {}, notifications_saved {};
    Index view_layout {}, sort_order {}, export_format {};
    bool show_toolbar { true }, show_status_bar {};
    Option<Index> applied_layout;
    ref<str> edit_action { ""_str }, command_action { ""_str };
    NotificationSettings saved_notifications, draft_notifications;

    void close() {
        dialog = DialogExample::None;
        menu = MenuExample::None;
    }

    friend auto operator==(const PopupState &, const PopupState &) -> bool = default;
};

struct PopupDemo {
    NodeRef view_anchor, edit_anchor, commands_anchor, sort_anchor;

    void leave(State<PopupState> state) {
        state
            .update([](PopupState next) {
                next.close();
                return next;
            })
            .unwrap();
        view_anchor = NodeRef {};
        edit_anchor = NodeRef {};
        commands_anchor = NodeRef {};
        sort_anchor = NodeRef {};
    }
};

[[vui::compose]]
auto dialog_page(const Theme &theme, Scalar width, State<PopupState> state) -> Element {
    const auto snapshot = compose::snapshot(state);
    auto open = [state](DialogExample example) {
        return material3::ClickAction { [state, example] {
            state
                .update([example](PopupState next) {
                    next.dialog = example;
                    if (example == DialogExample::Notifications)
                        next.draft_notifications = next.saved_notifications;
                    return next;
                })
                .unwrap();
        } };
    };
    auto alert = button({ .label = "Remove favorite"_Str, .on_click = open(DialogExample::RemoveFavorite) });
    auto basic =
        button({
            .label = "Keyboard shortcuts"_Str,
            .on_click = open(DialogExample::Shortcuts),
            .variant = ButtonVariant::FilledTonal,
        });
    auto notifications = button({ .label = "Edit notifications"_Str, .on_click = open(DialogExample::Notifications) });
    Vec<Element> sections;
    sections.push(label("Alert dialog"_str, theme, TypographyRole::TitleMedium));
    sections.push(panel(rstd::move(alert), theme, width, 16));
    if (snapshot.value().favorite_removed)
        sections.push(label(snapshot.value().document_archived ? "Archived document"_str : "Removed from favorites"_str,
                            theme,
                            TypographyRole::BodyMedium,
                            theme.colors.on_surface_variant));
    sections.push(label("Custom content"_str, theme, TypographyRole::TitleMedium));
    sections.push(panel(rstd::move(basic), theme, width, 16));
    sections.push(label("Page dialog"_str, theme, TypographyRole::TitleMedium));
    sections.push(panel(rstd::move(notifications), theme, width, 16));
    if (snapshot.value().notifications_saved)
        sections.push(label("Notification settings saved"_str, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    return compose::Column { rstd::move(sections) }.gap(16);
}

[[vui::compose]]
auto menu_page(const Theme &theme, Scalar width, State<PopupState> state, Borrowed<PopupDemo> owner) -> Element {
    const auto snapshot = compose::snapshot(state);
    const auto &menu = snapshot.value();
    auto open = [state](MenuExample example) {
        return material3::ClickAction { [state, example] {
            state
                .update([example](PopupState next) {
                    next.menu = example;
                    return next;
                })
                .unwrap();
        } };
    };
    auto view = button({
                           .label = "View options"_Str,
                           .on_click = open(MenuExample::View),
                           .trailing = action_icon(symbols::expand_more()),
                       })
                    .reference(owner->view_anchor);
    auto edit = button({
                           .label = "Edit menu"_Str,
                           .on_click = open(MenuExample::Edit),
                           .variant = ButtonVariant::FilledTonal,
                           .trailing = action_icon(symbols::expand_more()),
                       })
                    .reference(owner->edit_anchor);
    auto commands =
        button({
                   .label = "Document actions"_Str,
                   .on_click = open(MenuExample::Commands),
                   .trailing = action_icon(symbols::expand_more()),
               })
            .reference(owner->commands_anchor);
    auto sort = button({
                           .label = "Sort files"_Str,
                           .on_click = open(MenuExample::Sort),
                           .variant = ButtonVariant::FilledTonal,
                           .trailing = action_icon(symbols::expand_more()),
                       })
                    .reference(owner->sort_anchor);
    Vec<Element> sections;
    constexpr Scalar gap = 16;
    const bool wide = width >= 480;
    const auto sample_width = wide ? (width - gap) / 2 : width;
    constexpr Index choice_count = sizeof(export_formats) / sizeof(export_formats[0]);
    Vec<ComboBoxItem> formats;
    for (Index i {}; i < choice_count; ++i)
        formats.push(ComboBoxItem { compose::Key { Serial(i) }, String::make(export_formats[i]), i + 1 != choice_count });
    auto select_format = Action<void(compose::Key)> { [state](compose::Key key) {
        for (Index i {}; i < choice_count; ++i) {
            if (compose::Key { Serial(i) } != key)
                continue;
            state
                .update([i](PopupState next) {
                    next.export_format = i;
                    return next;
                })
                .unwrap();
            break;
        }
    } };
    auto export_picker = combo_box({
        .label = "Export format"_Str,
        .items = rstd::move(formats),
        .selected = Some(compose::Key { Serial(menu.export_format) }),
        .on_selected = rstd::move(select_format),
    });
    export_picker = rstd::move(export_picker).layout(LayoutStyle { .width = Some(min(Scalar(304), max(Scalar(0), width - 32))) });
    auto expressive_parts = elements({ label("Expressive"_str, theme, TypographyRole::TitleMedium),
                                       panel(rstd::move(view), theme, sample_width, 16) });
    auto legacy_parts = elements(
        { label("Legacy"_str, theme, TypographyRole::TitleMedium), panel(rstd::move(edit), theme, sample_width, 16) });
    if (menu.applied_layout)
        expressive_parts.push(label(view_layouts[*menu.applied_layout], theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    if (!menu.edit_action.is_empty())
        legacy_parts.push(label(menu.edit_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    auto divider_parts = elements({ label("With divider"_str, theme, TypographyRole::TitleMedium),
                                    panel(rstd::move(commands), theme, sample_width, 16) });
    if (!menu.command_action.is_empty())
        divider_parts.push(
            label(menu.command_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    auto vibrant_parts =
        elements({ label("Vibrant"_str, theme, TypographyRole::TitleMedium),
                   panel(rstd::move(sort), theme, sample_width, 16),
                   label(sort_orders[menu.sort_order], theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) });
    auto pair = [wide](Vec<Element> first, Vec<Element> second) {
        auto cards = elements({ compose::Column { rstd::move(first) }.gap(8), compose::Column { rstd::move(second) }.gap(8) });
        return wide ? compose::Row { rstd::move(cards) }.gap(gap) : compose::Column { rstd::move(cards) }.gap(gap);
    };
    sections.push(label("ComboBox"_str, theme, TypographyRole::TitleMedium));
    sections.push(panel(rstd::move(export_picker), theme, width, 16));
    sections.push(label("Editable dropdown"_str, theme, TypographyRole::TitleMedium));
    sections.push(panel(member_picker(min(Scalar(304), max(Scalar(0), width - 32))), theme, width, 16));
    sections.push(pair(rstd::move(expressive_parts), rstd::move(legacy_parts)).key(compose::Key { "menu-variants"_str }));
    sections.push(pair(rstd::move(divider_parts), rstd::move(vibrant_parts)).key(compose::Key { "menu-layouts"_str }));
    return compose::Column { rstd::move(sections) }.gap(16);
}

}

namespace showcase {
namespace {
struct NotificationSetting {
    ref<str> name, description;
    bool NotificationSettings::*value;
};

constexpr NotificationSetting workspace_settings[] {
    { "Mentions"_str, "When someone tags you in a document."_str, &NotificationSettings::mentions },
    { "Assignments"_str, "When a task is assigned to you."_str, &NotificationSettings::assignments },
    { "Comments"_str, "Replies on documents you follow."_str, &NotificationSettings::comments },
};

constexpr NotificationSetting email_settings[] {
    { "Daily digest"_str, "A morning summary of unread activity."_str, &NotificationSettings::daily_digest },
    { "Weekly summary"_str, "A Friday recap of your workspace."_str, &NotificationSettings::weekly_summary },
    { "Product updates"_str, "New features and release notes."_str, &NotificationSettings::product_updates },
};

auto notification_group(ref<str> heading, slice<NotificationSetting> settings, const Theme &theme,
                        NotificationSettings draft, State<PopupState> state) -> Element {
    Vec<Element> rows;
    rows.push(label(heading, theme, TypographyRole::TitleMedium, theme.colors.primary));
    for (const auto &setting : settings) {
        auto text = compose::Column { label(setting.name, theme, TypographyRole::BodyLarge),
                                      label(setting.description, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant) }
                        .gap(4);
        auto change = Action<void(bool)> { [state, member = setting.value](bool selected) {
            state
                .update([member, selected](PopupState next) {
                    next.draft_notifications.*member = selected;
                    return next;
                })
                .unwrap();
        } };
        auto control = switch_control({
            .label = String::make(setting.name),
            .checked = draft.*setting.value,
            .on_change = rstd::move(change),
        });
        auto row = compose::Row { center_in_row(rstd::move(text)).weight(1), center_in_row(rstd::move(control)) }
                       .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).min_height(64).hit_self(false).build())
                       .gap(16);
        rows.push(rstd::move(row).key(compose::Key { setting.name }));
    }
    return compose::Column { rstd::move(rows) }.gap(6);
}

[[vui::compose]]
auto notifications_dialog(const Theme &theme, NotificationSettings draft, State<PopupState> state, material3::ClickAction dismiss,
                          Action<void(PopupCloseReason)> dismiss_requested, bool open) -> Element {
    auto save = material3::ClickAction { [state] {
        state
            .update([](PopupState next) {
                next.saved_notifications = next.draft_notifications;
                next.notifications_saved = true;
                next.close();
                return next;
            })
            .unwrap();
    } };
    return page_dialog({
        .on_dismiss_request = rstd::move(dismiss_requested),
        .options = { .presentation = PageDialogPresentation::FillContent, .label = Some("Notification settings"_Str), .open = open },
        .app_bar = [theme, dismiss, save] {
            return top_app_bar({
                .title = "Notifications"_Str,
                .options = { .container_color = Some(Color(theme.colors.surface_container_low)) },
                .navigation = [dismiss](const ButtonContentScope &) {
                    return icon_button({
                        .label = "Cancel notification settings"_Str,
                        .on_click = dismiss,
                        .content = action_icon(symbols::close()),
                    });
                },
                .actions = [save](const ButtonContentScope &) {
                    return button({ .label = "Save settings"_Str, .on_click = save, .variant = ButtonVariant::Text });
                },
            });
        },
        .content = [theme, draft, state] {
            auto form = compose::Column {
                notification_group("Workspace"_str, slice<NotificationSetting>::from_array(workspace_settings), theme, draft, state),
                notification_group("Email"_str, slice<NotificationSetting>::from_array(email_settings), theme, draft, state),
            }
                            .style(NodeStyleBuilder {}.width(560).horizontal(Alignment::Center).padding(16).hit_self(false).build())
                            .gap(24);
            auto scroll_content = compose::Stack { rstd::move(form) }.style(
                NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
            return scroll_view(rstd::move(scroll_content), { .axes = { false, true }, .motion = { .enabled = true } })
                .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
        },
    });
}

[[vui::compose]]
auto view_options_groups(State<PopupState> state) -> Element {
    const auto snapshot = compose::snapshot(state);
    const auto &settings = snapshot.value();
    constexpr Index group_count = 2;
    constexpr Index layout_count = sizeof(view_layouts) / sizeof(view_layouts[0]);
    Vec<Element> layout_items;
    layout_items.push(dropdown_menu_group_label({ .label = "Layout"_Str }).key(compose::Key { "layout-label"_str }));
    for (Index i {}; i < layout_count; ++i) {
        const auto selected = settings.view_layout == i;
        const auto name = view_layouts[i];
        auto item =
            dropdown_menu_item({
                .label = String::make(name),
                .on_click = [state, i] {
                    state
                        .update([i](PopupState next) {
                            next.view_layout = i;
                            return next;
                        })
                        .unwrap();
                },
                .selected = Some(bool(selected)),
                .position = { i, layout_count },
                .selected_leading = action_icon(symbols::check()),
            });
        layout_items.push(rstd::move(item).key(compose::Key { name }));
    }
    auto layout = dropdown_menu_group({
        .items = rstd::move(layout_items),
        .options = { .position = { 0, group_count } },
    });

    constexpr Index display_count = 3;
    auto toolbar = dropdown_menu_item({
        .label = "Show toolbar"_Str,
        .on_click = [state] {
            state
                .update([](PopupState next) {
                    next.show_toolbar = !next.show_toolbar;
                    return next;
                })
                .unwrap();
        },
        .checked = Some(bool(settings.show_toolbar)),
        .position = { 0, display_count },
    });
    auto status = dropdown_menu_item({
        .label = "Show status bar"_Str,
        .on_click = [state] {
            state
                .update([](PopupState next) {
                    next.show_status_bar = !next.show_status_bar;
                    return next;
                })
                .unwrap();
        },
        .checked = Some(bool(settings.show_status_bar)),
        .position = { 1, display_count },
    });
    auto apply = dropdown_menu_item({
        .label = "Apply view"_Str,
        .on_click = [state] {
            state
                .update([](PopupState next) {
                    next.applied_layout = Some(Index(next.view_layout));
                    next.menu = MenuExample::None;
                    return next;
                })
                .unwrap();
        },
        .position = { 2, display_count },
    });
    auto display_label = dropdown_menu_group_label({ .label = "Display"_Str });
    auto display = dropdown_menu_group({
        .items = elements({ rstd::move(display_label).key(compose::Key { "display-label"_str }),
                            rstd::move(toolbar),
                            rstd::move(status),
                            rstd::move(apply) }),
        .options = { .position = { 1, group_count } },
    });
    return fragment({ rstd::move(layout).key(compose::Key { "layout-group"_str }),
                      rstd::move(display).key(compose::Key { "display-group"_str }) });
}

auto document_commands_group(State<PopupState> state) -> Element {
    auto perform = [state](ref<str> feedback) {
        return material3::ClickAction { [state, feedback] {
            state
                .update([feedback](PopupState next) {
                    next.command_action = feedback;
                    next.close();
                    return next;
                })
                .unwrap();
        } };
    };
    return dropdown_menu_group({
        .items = elements({
            dropdown_menu_item({
                .label = "Find"_Str,
                .on_click = perform("Find opened"_str),
                .position = MenuPosition { 0, 3 },
                .trailing_text = Some("Ctrl+F"_Str),
                .leading = action_icon(symbols::search()),
            }),
            dropdown_menu_item({
                .label = "Duplicate"_Str,
                .on_click = perform("Document duplicated"_str),
                .position = MenuPosition { 1, 3 },
                .supporting_text = Some("Keep the original"_Str),
                .trailing_text = Some("Ctrl+D"_Str),
                .leading = action_icon(symbols::add()),
            }),
            dropdown_menu_divider(),
            dropdown_menu_item({
                .label = "Delete"_Str,
                .on_click = [] {},
                .enabled = false,
                .position = MenuPosition { 2, 3 },
            }),
        }),
    });
}

[[vui::compose]]
auto sort_group(State<PopupState> state) -> Element {
    const auto order = state.get().sort_order;
    constexpr auto colors = MenuColorStyle::Vibrant;
    constexpr Index count = sizeof(sort_orders) / sizeof(sort_orders[0]);
    auto heading = dropdown_menu_group_label({ .label = "Sort by"_Str, .colors = colors });
    auto items = elements({ rstd::move(heading) });
    for (Index i {}; i < count; ++i) {
        auto item = dropdown_menu_item({
            .label = String::make(sort_orders[i]),
            .on_click = [state, i] {
                state
                    .update([i](PopupState next) {
                        next.sort_order = i;
                        next.close();
                        return next;
                    })
                    .unwrap();
            },
            .selected = Some(order == i),
            .position = { i, count },
            .colors = colors,
            .selected_leading = action_icon(symbols::check()),
        });
        items.push(rstd::move(item).key(compose::Key { sort_orders[i] }));
    }
    return dropdown_menu_group({ .items = rstd::move(items), .options = { .colors = colors } });
}

}
}

export namespace showcase {
[[vui::compose]]
auto popup_overlays(const Theme &theme, State<PopupState> state, Borrowed<PopupDemo> owner, bool show_dialogs, bool show_menus)
    -> Element {
    Vec<Element> result;
    const auto snapshot = compose::snapshot(state);
    const auto &popup = snapshot.value();
    const auto dismiss = material3::ClickAction { [state] {
        state
            .update([](PopupState next) {
                next.close();
                return next;
            })
            .unwrap();
    } };
    const auto dismiss_requested = Action<void(PopupCloseReason)> { [dismiss](PopupCloseReason) {
        dismiss();
    } };
    if (show_dialogs) {
        auto finish = [state](bool archive) {
            state
                .update([archive](PopupState next) {
                    next.favorite_removed = true;
                    next.document_archived = archive;
                    next.close();
                    return next;
                })
                .unwrap();
        };
        auto favorite = alert_dialog({
            .on_dismiss_request = dismiss_requested,
            .options = { .width = Some(Scalar(400)), .open = popup.dialog == DialogExample::RemoveFavorite },
            .icon = [](const DialogContentStyle &style) {
                return symbol(symbols::favorite(), style.icon_size, style.color).unwrap();
            },
            .title = dialog_label("Remove from favorites?"_str),
            .text = dialog_label("Remove this document from favorites, or archive it to hide it from your library."_str),
            .auxiliary_action = [finish] {
                return button({
                    .label = "Archive document"_Str,
                    .on_click = [finish] {
                        finish(true);
                    },
                    .variant = ButtonVariant::Text,
                });
            },
            .dismiss_button = [dismiss] {
                return button({ .label = "Keep favorite"_Str, .on_click = dismiss, .variant = ButtonVariant::Text });
            },
            .confirm_button = [finish] {
                return button({
                    .label = "Remove from favorites"_Str,
                    .on_click = [finish] {
                        finish(false);
                    },
                    .variant = ButtonVariant::Text,
                });
            },
        });
        result.push(rstd::move(favorite).key(compose::Key { "favorites-dialog"_str }));
        auto shortcuts = basic_alert_dialog({
            .on_dismiss_request = dismiss_requested,
            .options = { .open = popup.dialog == DialogExample::Shortcuts },
            .content = [theme, dismiss] {
                auto done = button({ .label = "Done"_Str, .on_click = dismiss, .variant = ButtonVariant::Text });
                return compose::Column {
                    label("Keyboard shortcuts"_str, theme, TypographyRole::HeadlineSmall),
                    label("Tab   Next control"_str, theme, TypographyRole::BodyMedium),
                    label("Enter   Activate"_str, theme, TypographyRole::BodyMedium),
                    label("Esc   Close"_str, theme, TypographyRole::BodyMedium),
                    compose::Stack { rstd::move(done) }.style(
                        NodeStyleBuilder {}.horizontal(Alignment::End).hit_self(false).build()),
                }
                    .style(NodeStyleBuilder {}
                               .padding(24)
                               .gap(10)
                               .background(theme.colors.surface_container_high)
                               .radius(28)
                               .horizontal(Alignment::Stretch)
                               .build());
            },
        });
        result.push(rstd::move(shortcuts).key(compose::Key { "shortcuts-dialog"_str }));
        result.push(notifications_dialog(theme,
                                         popup.draft_notifications,
                                         state,
                                         dismiss,
                                         dismiss_requested,
                                         popup.dialog == DialogExample::Notifications)
                        .key(compose::Key { "notifications-dialog"_str }));
    }
    if (show_menus) {
        auto view = dropdown_menu({
            .expanded = popup.menu == MenuExample::View,
            .anchor = owner->view_anchor,
            .on_dismiss_request = dismiss_requested,
            .options = { .max_height = Some(Scalar(360)) },
            .content = [state] {
                return view_options_groups(state);
            },
        });
        auto commands = dropdown_menu({
            .expanded = popup.menu == MenuExample::Commands,
            .anchor = owner->commands_anchor,
            .on_dismiss_request = dismiss_requested,
            .content = [state] {
                return document_commands_group(state);
            },
        });
        auto sort = dropdown_menu({
            .expanded = popup.menu == MenuExample::Sort,
            .anchor = owner->sort_anchor,
            .on_dismiss_request = dismiss_requested,
            .content = [state] {
                return sort_group(state);
            },
        });
        result.push(rstd::move(view).key(compose::Key { "view-options-menu"_str }));
        result.push(rstd::move(commands).key(compose::Key { "document-actions-menu"_str }));
        result.push(rstd::move(sort).key(compose::Key { "sort-files-menu"_str }));
    }
    if (popup.menu == MenuExample::Edit) {
        auto find = legacy_dropdown_menu_item({
            .slots = { .label = "Find in document"_Str, .leading = action_icon(symbols::search()) },
            .on_click = [state] {
                state
                    .update([](PopupState next) {
                        next.edit_action = "Find in document"_str;
                        next.close();
                        return next;
                    })
                    .unwrap();
            },
        });
        auto duplicate = legacy_dropdown_menu_item({
            .slots = { .label = "Duplicate document"_Str },
            .on_click = [state] {
                state
                    .update([](PopupState next) {
                        next.edit_action = "Duplicated document"_str;
                        next.close();
                        return next;
                    })
                    .unwrap();
            },
        });
        auto undo = legacy_dropdown_menu_item({
            .slots = { .label = "Undo"_Str },
            .on_click = [] {},
            .options = { .enabled = false },
        });
        auto edit = legacy_dropdown_menu({
            .anchor = owner->edit_anchor,
            .items = elements({ rstd::move(find), rstd::move(duplicate), rstd::move(undo) }),
            .on_dismiss_request = dismiss_requested,
        });
        result.push(rstd::move(edit).key(compose::Key { "edit-menu"_str }));
    }
    return fragment(rstd::move(result));
}
}
