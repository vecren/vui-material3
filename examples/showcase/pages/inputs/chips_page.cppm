module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.inputs.chips_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;

namespace showcase {
namespace {
struct FlowCursor {
    Scalar x{}, y{}, line_height{}, used_width{};

    auto place(Size child, Scalar width) -> Rect {
        constexpr Scalar spacing = 8;
        if (x > 0 && x + child.width > width) {
            x = 0;
            y += line_height + spacing;
            line_height = 0;
        }
        Rect result{x, y, child.width, child.height};
        used_width = max(used_width, x + child.width);
        x += child.width + spacing;
        line_height = max(line_height, child.height);
        return result;
    }
};

struct ChipFlow {
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        FlowCursor cursor;
        for (usize i{}; i < context.child_count(); ++i) {
            const auto size = rstd_try(context.measure_child(i, {limits.max_width, {}}));
            (void)cursor.place(size, limits.max_width.unwrap_or(cursor.x + size.width));
        }
        return Ok(Size{max(limits.min_width, cursor.used_width), cursor.y + cursor.line_height});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        FlowCursor cursor;
        for (usize i{}; i < context.child_count(); ++i) {
            const auto child = rstd_try(context.desired_child(i));
            rstd_try(context.arrange_child(i, cursor.place(child, size.width)));
        }
        return Ok(empty{});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto chip_panel(Vec<Element> items, const Theme &theme, Scalar width) -> Element {
    constexpr Scalar padding = 12;
    auto flow = element(ChipFlow{}, rstd::move(items))
                    .style(NodeStyleBuilder{}.width(width - 2 * padding).hit_self(false).build());
    return panel(rstd::move(flow), theme, width, padding);
}

auto icon(VectorIcon value) -> ChipSlot {
    return ChipSlot{[value](const ChipContentScope &scope) -> ComposeResult<Element> {
        return Ok(rstd_try(symbol(value, scope.icon_size, scope.color),
                           Err(ComposeError(ComposeStage::Evaluation, Some(_e)))));
    }};
}

auto initials(ref<str> value, Color background, Color foreground) -> ChipSlot {
    return ChipSlot{[value = String::make(value), background, foreground](const ChipContentScope &scope) {
        auto format = scope.text_style.view();
        format.size = 11;
        auto caption = text(value.as_str())
                           .format(format)
                           .color(foreground)
                           .style(NodeStyleBuilder{}.horizontal(Alignment::Center).vertical(Alignment::Center).build());
        return stack({rstd::move(caption)})
            .style(NodeStyleBuilder{}.width(scope.icon_size).height(scope.icon_size).background(background).build());
    }};
}

struct Contact {
    ref<str> name, abbreviation, remove;
};

constexpr Contact contacts[]{
    {"Maya"_str, "M"_str, "Remove Maya"_str},
    {"Lin"_str, "L"_str, "Remove Lin"_str},
    {"Noah"_str, "N"_str, "Remove Noah"_str},
};
} // namespace
}

export namespace showcase {
struct ChipsDemo {
    unsigned calendar_opens{}, selected_contacts{1}, visible_contacts{7};
    bool indoor{true}, outdoor{}, available{};
    ref<str> last_action{""_str};

    auto passed() const -> bool {
        return calendar_opens == 1 && outdoor && visible_contacts == 5 && selected_contacts == 1 &&
               last_action == "Near me"_str;
    }

    auto screen(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        auto record = [this, invalidate](ref<str> name) {
            return ClickAction{[this, invalidate, name] {
                last_action = name;
                invalidate();
            }};
        };
        auto toggle = [invalidate](bool &selected) {
            return ClickAction{[&selected, invalidate] {
                selected = !selected;
                invalidate();
            }};
        };
        auto calendar =
            rstd_try(assist_chip({.label = "Open calendar"_Str, .leading = Some(icon(symbols::arrow_forward()))},
                                 ClickAction{[this, invalidate] {
                                     ++calendar_opens;
                                     last_action = "Calendar opened"_str;
                                     invalidate();
                                 }}));
        auto reminder = rstd_try(elevated_assist_chip(
            {.label = "Set reminder"_Str, .leading = Some(icon(symbols::add()))}, record("Reminder set"_str)));
        auto sync = rstd_try(assist_chip({.label = "Sync"_Str}, record("Synced"_str), {.enabled = false}));
        auto indoors = rstd_try(
            filter_chip({.label = "Indoor"_Str, .leading = indoor ? Some(icon(symbols::check())) : None<ChipSlot>()},
                        indoor, toggle(indoor)));
        auto outdoors = rstd_try(
            filter_chip({.label = "Outdoor"_Str, .leading = outdoor ? Some(icon(symbols::check())) : None<ChipSlot>()},
                        outdoor, toggle(outdoor), {.shapes = Some(chip_shapes(theme))}));
        auto availability = rstd_try(elevated_filter_chip(
            {.label = "Available"_Str, .leading = available ? Some(icon(symbols::check())) : None<ChipSlot>()},
            available, toggle(available), {.shapes = Some(chip_shapes(theme))}));
        Vec<Element> recipients;
        for (unsigned i{}; i < sizeof(contacts) / sizeof(contacts[0]); ++i) {
            const auto mask = 1u << i;
            if (!(visible_contacts & mask))
                continue;
            const auto entry = contacts[i];
            const auto &colors = theme.colors;
            auto avatar = initials(entry.abbreviation, colors.tertiary_container, colors.on_tertiary_container);
            auto remove = ChipDismiss{String::make(entry.remove), ClickAction{[this, mask, invalidate] {
                                          visible_contacts &= ~mask;
                                          selected_contacts &= ~mask;
                                          invalidate();
                                      }}};
            auto contact = rstd_try(input_chip({.label = String::make(entry.name), .avatar = Some(rstd::move(avatar))},
                                               bool(selected_contacts & mask), ClickAction{[this, mask, invalidate] {
                                                   selected_contacts ^= mask;
                                                   invalidate();
                                               }},
                                               {.shapes = Some(chip_shapes(theme))}, Some(rstd::move(remove))));
            recipients.push(rstd::move(contact).key(compose::Key{entry.name}));
        }
        auto nearby = rstd_try(suggestion_chip({.label = "Near me"_Str}, record("Near me"_str)));
        auto week = rstd_try(elevated_suggestion_chip({.label = "This week"_Str}, record("This week"_str)));
        auto sections = elements({
            label("Assist"_str, theme, TypographyRole::TitleMedium),
            chip_panel(elements({rstd::move(calendar), rstd::move(reminder), rstd::move(sync)}), theme, width),
            label("Filter"_str, theme, TypographyRole::TitleMedium),
            chip_panel(elements({rstd::move(indoors), rstd::move(outdoors), rstd::move(availability)}), theme, width),
            label("Input"_str, theme, TypographyRole::TitleMedium),
            chip_panel(rstd::move(recipients), theme, width),
            label("Suggestion"_str, theme, TypographyRole::TitleMedium),
            chip_panel(elements({rstd::move(nearby), rstd::move(week)}), theme, width),
        });
        if (!last_action.is_empty())
            sections.push(label(last_action, theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant));
        return Ok(column(rstd::move(sections)).gap(10));
    }
};
}
