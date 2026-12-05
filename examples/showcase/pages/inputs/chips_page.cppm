export module vui.material3.showcase:pages.inputs.chips_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
auto chip_panel(Vec<Element> items, const Theme &theme, Scalar width) -> Element {
    constexpr Scalar padding = 12;
    auto flow = flow_row(rstd::move(items), { .column_spacing = 8, .row_spacing = 8 })
                    .style(NodeStyleBuilder {}.width(width - 2 * padding).hit_self(false).build());
    return panel(rstd::move(flow), theme, width, padding);
}

auto icon(VectorIcon value) -> ChipSlot {
    return ChipSlot { [value](const ChipContentScope &scope) -> Element {
        return vui::compose::require(symbol(value, scope.icon_size, scope.color),
                                     [&](auto _e) {
                                         return ComposeError(ComposeStage::Evaluation, Some(_e));
                                     });
    } };
}

auto initials(ref<str> value, Color background, Color foreground) -> ChipSlot {
    return ChipSlot { [value = String::make(value), background, foreground](const ChipContentScope &scope) {
        auto format = scope.text_style.view();
        format.size = 11;
        auto caption = compose::text(value.as_str())
                           .format(format)
                           .color(foreground)
                           .style(NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).build());
        return compose::Stack { rstd::move(caption) }.style(
            NodeStyleBuilder {}.width(scope.icon_size).height(scope.icon_size).background(background).build());
    } };
}

struct Contact {
    ref<str> name, abbreviation, remove;
};

constexpr Contact contacts[] {
    { "Maya"_str, "M"_str, "Remove Maya"_str },
    { "Lin"_str, "L"_str, "Remove Lin"_str },
    { "Noah"_str, "N"_str, "Remove Noah"_str },
};
} // namespace
}

export namespace showcase {
struct ChipsDemo {
    unsigned selected_contacts { 1 }, visible_contacts { 7 };
    bool indoor { true }, outdoor {}, available {};
    ref<str> last_action { ""_str };
    friend auto operator==(const ChipsDemo &, const ChipsDemo &) -> bool = default;
};

[[vui::compose]]
auto chips_page(const Theme &theme, Scalar width, State<ChipsDemo> demo) -> Element {
    const auto snapshot = compose::read(demo.value());
    const auto &selection = snapshot.value();
    auto record = [demo](ref<str> name) {
        return ClickAction { [demo, name] {
            demo.update([name](ChipsDemo next) {
                    next.last_action = name;
                    return next;
                })
                .unwrap();
        } };
    };
    auto toggle = [demo](bool ChipsDemo::*member) {
        return ClickAction { [demo, member] {
            demo.update([member](ChipsDemo next) {
                    next.*member = !(next.*member);
                    return next;
                })
                .unwrap();
        } };
    };
    auto calendar = assist_chip({ .label = "Open calendar"_Str, .leading = Some(icon(symbols::arrow_forward())) },
                                ClickAction { [demo] {
                                    demo.update([](ChipsDemo next) {
                                            next.last_action = "Calendar opened"_str;
                                            return next;
                                        })
                                        .unwrap();
                                } });
    auto reminder = elevated_assist_chip({ .label = "Set reminder"_Str, .leading = Some(icon(symbols::add())) },
                                         record("Reminder set"_str));
    auto sync = assist_chip({ .label = "Sync"_Str }, record("Synced"_str), { .enabled = false });
    auto indoors = filter_chip({ .label = "Indoor"_Str, .leading = Some(icon(symbols::home())) }, selection.indoor, toggle(&ChipsDemo::indoor), { .show_selection_indicator = true });
    auto outdoors = filter_chip({ .label = "Outdoor"_Str }, selection.outdoor, toggle(&ChipsDemo::outdoor), { .shapes = Some(chip_shapes(theme)), .show_selection_indicator = true });
    auto availability =
        elevated_filter_chip({ .label = "Available"_Str }, selection.available, toggle(&ChipsDemo::available), { .shapes = Some(chip_shapes(theme)), .show_selection_indicator = true });
    Vec<Element> recipients;
    for (unsigned i {}; i < sizeof(contacts) / sizeof(contacts[0]); ++i) {
        const auto mask = 1u << i;
        if (!(selection.visible_contacts & mask))
            continue;
        const auto entry = contacts[i];
        const auto &colors = theme.colors;
        auto avatar = initials(entry.abbreviation, colors.tertiary_container, colors.on_tertiary_container);
        auto remove = ChipDismiss { String::make(entry.remove), ClickAction { [demo, mask] {
                                        demo.update([mask](ChipsDemo next) {
                                                next.visible_contacts &= ~mask;
                                                next.selected_contacts &= ~mask;
                                                return next;
                                            })
                                            .unwrap();
                                    } } };
        auto contact = input_chip({ .label = String::make(entry.name), .avatar = Some(rstd::move(avatar)) },
                                  bool(selection.selected_contacts & mask),
                                  ClickAction { [demo, mask] {
                                      demo.update([mask](ChipsDemo next) {
                                              next.selected_contacts ^= mask;
                                              return next;
                                          })
                                          .unwrap();
                                  } },
                                  { .shapes = Some(chip_shapes(theme)) },
                                  Some(rstd::move(remove)));
        recipients.push(rstd::move(contact).key(compose::Key { entry.name }));
    }
    auto nearby = suggestion_chip({ .label = "Near me"_Str }, record("Near me"_str));
    auto week = elevated_suggestion_chip({ .label = "This week"_Str }, record("This week"_str));
    auto sections = elements({
        label("Assist"_str, theme, TypographyRole::TitleMedium),
        chip_panel(elements({ rstd::move(calendar), rstd::move(reminder), rstd::move(sync) }), theme, width),
        label("Filter"_str, theme, TypographyRole::TitleMedium),
        chip_panel(elements({ rstd::move(indoors), rstd::move(outdoors), rstd::move(availability) }), theme, width),
        label("Input"_str, theme, TypographyRole::TitleMedium),
        chip_panel(rstd::move(recipients), theme, width),
        label("Suggestion"_str, theme, TypographyRole::TitleMedium),
        chip_panel(elements({ rstd::move(nearby), rstd::move(week) }), theme, width),
    });
    if (!selection.last_action.is_empty())
        sections.push(label(selection.last_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
    return compose::Column { rstd::move(sections) }.gap(10);
}
}
