module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.home;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;

namespace showcase {
namespace {
struct Card {
    Page page;
    Color background, accent, on_accent;
    ref<str> short_title {};
};

struct CardArtwork {
    using Node = CardArtwork;
    Page page;
    Color accent, on_accent;

    auto eq(const CardArtwork &other) const noexcept -> bool { return page == other.page && accent == other.accent && on_accent == other.on_accent; }
    auto ne(const CardArtwork &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        const auto size = paint.size();
        auto &canvas = paint.canvas();
        const auto unit = rstd::cmp::min(size.width / 180, size.height / 112);
        canvas.save();
        canvas.transform({ unit, 0, 0, unit, (size.width - 180 * unit) / 2, (size.height - 112 * unit) / 2 });
        auto drawn = draw_buttons(canvas);
        canvas.restore();
        return drawn;
    }

    auto draw_buttons(Canvas &canvas) const -> Result<empty, UiError> {
        switch (page) {
        case Page::Button:
            canvas.border(Shape::capsule({ 65, 57, 94, 32 }), 1.5, accent);
            canvas.fill(Shape::capsule({ 21, 23, 112, 40 }), accent);
            canvas.fill(Shape::capsule({ 56, 41, 53, 4 }), on_accent);
            canvas.fill(Shape::capsule({ 89, 71, 46, 4 }), accent);
            return draw_symbol(canvas, symbols::search(), { 34, 35 }, 16, on_accent);
        case Page::SplitButtons:
            canvas.fill(Shape::rounded_rect({ 19, 34, 97, 44 }, { 22, 8, 8, 22 }), accent);
            canvas.fill(Shape::rounded_rect({ 119, 34, 42, 44 }, { 8, 22, 22, 8 }), accent);
            canvas.fill(Shape::capsule({ 41, 54, 52, 4 }), on_accent);
            return draw_symbol(canvas, symbols::expand_more(), { 128, 44 }, 24, on_accent);
        case Page::SplitView:
            canvas.fill(Shape::rounded_rect({ 16, 19, 54, 74 }, 10), on_accent);
            canvas.fill(Shape::rounded_rect({ 82, 19, 82, 74 }, 10), accent);
            canvas.fill(Shape::capsule({ 74, 43, 4, 26 }), accent);
            canvas.fill(Shape::capsule({ 27, 36, 27, 4 }), accent);
            canvas.fill(Shape::capsule({ 27, 53, 32, 4 }), accent);
            canvas.fill(Shape::capsule({ 27, 70, 22, 4 }), accent);
            canvas.fill(Shape::capsule({ 96, 36, 50, 6 }), on_accent);
            canvas.fill(Shape::capsule({ 96, 53, 54, 4 }), on_accent);
            canvas.fill(Shape::capsule({ 96, 64, 34, 4 }), on_accent);
            break;
        case Page::Toolbars:
            canvas.fill(Shape::capsule({ 16, 39, 102, 34 }), accent);
            canvas.fill(Shape::rounded_rect({ 127, 37, 40, 38 }, 12), accent);
            canvas.fill(Shape::circle({ 34, 56 }, 7), on_accent);
            canvas.fill(Shape::circle({ 57, 56 }, 7), on_accent);
            canvas.fill(Shape::circle({ 80, 56 }, 7), on_accent);
            return draw_symbol(canvas, symbols::add(), { 136, 45 }, 22, on_accent);
        case Page::Gestures:
            canvas.fill(Shape::rounded_rect({ 25, 30, 130, 26 }, 12), accent);
            canvas.fill(Shape::rounded_rect({ 48, 63, 107, 26 }, 12), accent);
            canvas.fill(Shape::capsule({ 75, 42, 58, 3 }), on_accent);
            return draw_symbol(canvas, symbols::arrow_back(), { 24, 64 }, 24, accent);
        case Page::DatePickers:
            return draw_symbol(canvas, symbols::calendar_today(), { 65, 31 }, 50, accent);
        case Page::TimePickers:
            return draw_symbol(canvas, symbols::schedule(), { 65, 31 }, 50, accent);
        case Page::ColorPicker: {
            constexpr Argb samples[] { 0xffe5a6a4_u32, 0xffecc687_u32, 0xffb6c69a_u32, 0xff9dc4d8_u32,
                                       0xffbe5f69_u32, 0xffbf8840_u32, 0xff709571_u32, 0xff477eaa_u32,
                                       0xff773d56_u32, 0xff875a40_u32, 0xff3a685d_u32, 0xff3d5379_u32 };
            canvas.fill(Shape::rounded_rect({ 25, 15, 130, 82 }, 12), on_accent);
            for (int row = 0; row < 3; ++row) {
                for (int column = 0; column < 4; ++column) {
                    const Rect cell { Scalar(31 + column * 30), Scalar(21 + row * 24), 28, 22 };
                    canvas.fill(Shape::rounded_rect(cell, 4), color_from_argb(samples[row * 4 + column]));
                }
            }
            canvas.border(Shape::rounded_rect({ 123, 47, 24, 18 }, 3), 2, { 1, 1, 1, 1 });
            break;
        }
        case Page::SegmentedButtons:
            canvas.border(Shape::capsule({ 15, 36, 150, 40 }), 1.5, accent);
            canvas.fill(Shape::rounded_rect({ 65, 36, 50, 40 }, 0), accent);
            canvas.fill(Shape::capsule({ 33, 54, 19, 4 }), accent);
            canvas.fill(Shape::capsule({ 128, 54, 19, 4 }), accent);
            return draw_symbol(canvas, symbols::check(), { 79, 45 }, 22, on_accent);
        case Page::FloatingActionButtons:
            canvas.border(Shape::rounded_rect({ 73, 54, 85, 38 }, 12), 1.5, accent);
            canvas.fill(Shape::rounded_rect({ 22, 20, 59, 59 }, 18), accent);
            canvas.fill(Shape::capsule({ 111, 71, 30, 4 }), accent);
            rstd_try(draw_symbol(canvas, symbols::add(), { 86, 64 }, 18, accent));
            return draw_symbol(canvas, symbols::add(), { 37, 35 }, 29, on_accent);
        case Page::Dialog:
            canvas.fill(Shape::rounded_rect({ 29, 18, 122, 76 }, 17), accent);
            canvas.fill(Shape::capsule({ 44, 35, 62, 5 }), on_accent);
            canvas.fill(Shape::capsule({ 44, 48, 89, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 44, 56, 65, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 104, 71, 32, 10 }), on_accent);
            break;
        case Page::Menu:
            canvas.fill(Shape::capsule({ 39, 13, 66, 28 }), accent);
            canvas.fill(Shape::rounded_rect({ 63, 46, 80, 53 }, 5), accent);
            canvas.fill(Shape::capsule({ 74, 57, 39, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 74, 71, 58, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 74, 84, 28, 3 }), on_accent);
            return draw_symbol(canvas, symbols::expand_more(), { 64, 19 }, 16, on_accent);
        case Page::Snackbar:
            canvas.fill(Shape::rounded_rect({ 21, 20, 138, 72 }, 12), on_accent);
            canvas.fill(Shape::capsule({ 33, 34, 43, 3 }), accent);
            canvas.fill(Shape::capsule({ 33, 44, 62, 3 }), accent);
            canvas.fill(Shape::rounded_rect({ 12, 62, 156, 32 }, 5), accent);
            canvas.fill(Shape::capsule({ 24, 76, 61, 4 }), on_accent);
            canvas.fill(Shape::capsule({ 116, 76, 15, 4 }), on_accent);
            canvas.fill(Shape::circle({ 151, 78 }, 3), on_accent);
            break;
        case Page::Tooltip:
            canvas.fill(Shape::rounded_rect({ 25, 16, 130, 80 }, 12), on_accent);
            canvas.fill(Shape::rounded_rect({ 42, 27, 96, 24 }, 4), accent);
            canvas.fill(Shape::capsule({ 56, 37, 68, 4 }), on_accent);
            canvas.border(Shape::circle({ 90, 72 }, 16), 1.5, accent);
            return draw_symbol(canvas, symbols::favorite(), { 81, 63 }, 18, accent);
        case Page::Indicators:
            canvas.fill(Shape::circle({ 90, 38 }, 31), accent);
            canvas.save();
            canvas.transform({ 40, 0, 0, 40, 70, 18 });
            canvas.fill_path(material_shape(MaterialShape::SoftBurst).path().unwrap(), on_accent);
            canvas.restore();
            canvas.fill(Shape::capsule({ 30, 87, 76, 8 }), accent);
            canvas.fill(Shape::capsule({ 112, 87, 26, 8 }), on_accent);
            canvas.fill(Shape::circle({ 146, 91 }, 4), accent);
            break;
        case Page::Slider:
            canvas.fill(Shape::rounded_rect({ 20, 48, 78, 16 }, { 8, 2, 2, 8 }), accent);
            canvas.fill(Shape::rounded_rect({ 114, 48, 46, 16 }, { 2, 8, 8, 2 }), on_accent);
            canvas.fill(Shape::capsule({ 104, 34, 4, 44 }), accent);
            canvas.fill(Shape::circle({ 153, 56 }, 2), accent);
            break;
        case Page::Scrollbar:
            canvas.fill(Shape::rounded_rect({ 28, 18, 124, 76 }, 12), on_accent);
            canvas.fill(Shape::capsule({ 45, 37, 57, 4 }), accent);
            canvas.fill(Shape::capsule({ 45, 54, 76, 4 }), accent);
            canvas.fill(Shape::capsule({ 45, 71, 46, 4 }), accent);
            canvas.fill(Shape::capsule({ 132, 28, 8, 56 }), accent.modulate({ .18f, .18f, .18f, .18f }));
            canvas.fill(Shape::capsule({ 132, 42, 8, 24 }), accent);
            break;
        case Page::Switch:
            canvas.border(Shape::capsule({ 22, 38, 60, 36 }), 2, accent);
            canvas.fill(Shape::circle({ 40, 56 }, 9), accent);
            canvas.fill(Shape::capsule({ 96, 38, 60, 36 }), accent);
            canvas.fill(Shape::circle({ 138, 56 }, 13), on_accent);
            return draw_symbol(canvas, symbols::check(), { 130, 48 }, 16, accent);
        case Page::Chips:
            canvas.fill(Shape::capsule({ 19, 25, 88, 28 }), accent);
            canvas.fill(Shape::capsule({ 52, 37, 39, 4 }), on_accent);
            canvas.border(Shape::rounded_rect({ 114, 25, 47, 28 }, 8), 1.5, accent);
            canvas.fill(Shape::capsule({ 124, 37, 27, 4 }), accent);
            canvas.border(Shape::rounded_rect({ 45, 62, 90, 26 }, 8), 1.5, accent);
            canvas.fill(Shape::circle({ 60, 75 }, 7), accent);
            canvas.fill(Shape::capsule({ 74, 73, 45, 4 }), accent);
            return draw_symbol(canvas, symbols::check(), { 27, 30 }, 18, on_accent);
        case Page::Checkbox:
            canvas.border(Shape::rounded_rect({ 30, 42, 26, 26 }, 3), 2, accent);
            canvas.fill(Shape::rounded_rect({ 77, 42, 26, 26 }, 3), accent);
            canvas.fill(Shape::rounded_rect({ 124, 42, 26, 26 }, 3), accent);
            canvas.fill(Shape::capsule({ 131, 54, 12, 2 }), on_accent);
            return draw_symbol(canvas, symbols::check(), { 80, 45 }, 20, on_accent);
        case Page::RadioButton:
            canvas.border(Shape::circle({ 59, 55 }, 17), 2, accent);
            canvas.border(Shape::circle({ 121, 55 }, 17), 2, accent);
            canvas.fill(Shape::circle({ 121, 55 }, 9), accent);
            break;
        case Page::TopAppBar:
            canvas.fill(Shape::rounded_rect({ 19, 25, 142, 62 }, 12), accent);
            canvas.fill(Shape::capsule({ 35, 64, 63, 6 }), on_accent);
            rstd_try(draw_symbol(canvas, symbols::arrow_back(), { 32, 33 }, 16, on_accent));
            return draw_symbol(canvas, symbols::search(), { 130, 33 }, 16, on_accent);
        case Page::Tabs:
            canvas.fill(Shape::rounded_rect({ 16, 24, 148, 64 }, 10), on_accent);
            canvas.fill(Shape::capsule({ 20, 70, 140, 1 }), accent);
            canvas.fill(Shape::rounded_rect({ 29, 67, 28, 4 }, { 2, 2, 0, 0 }), accent);
            canvas.fill(Shape::capsule({ 31, 58, 24, 3 }), accent);
            canvas.fill(Shape::capsule({ 78, 58, 24, 3 }), accent);
            canvas.fill(Shape::capsule({ 125, 58, 24, 3 }), accent);
            rstd_try(draw_symbol(canvas, symbols::home(), { 35, 33 }, 16, accent));
            rstd_try(draw_symbol(canvas, symbols::favorite(), { 82, 33 }, 16, accent));
            return draw_symbol(canvas, symbols::settings(), { 129, 33 }, 16, accent);
        case Page::Lists:
            canvas.fill(Shape::rounded_rect({ 24, 17, 132, 24 }, { 12, 12, 4, 4 }), on_accent);
            canvas.fill(Shape::rounded_rect({ 24, 44, 132, 24 }, 7), accent);
            canvas.fill(Shape::rounded_rect({ 24, 71, 132, 24 }, { 4, 4, 12, 12 }), on_accent);
            canvas.fill(Shape::circle({ 42, 29 }, 6), accent);
            canvas.fill(Shape::circle({ 42, 56 }, 6), on_accent);
            canvas.fill(Shape::circle({ 42, 83 }, 6), accent);
            canvas.fill(Shape::capsule({ 56, 27, 64, 4 }), accent);
            canvas.fill(Shape::capsule({ 56, 52, 54, 4 }), on_accent);
            canvas.fill(Shape::capsule({ 56, 59, 42, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 56, 81, 76, 4 }), accent);
            return draw_symbol(canvas, symbols::check(), { 128, 49 }, 14, on_accent);
        case Page::Cards:
            canvas.border(Shape::rounded_rect({ 96, 48, 63, 44 }, 8), 1.5, accent);
            canvas.fill(Shape::rounded_rect({ 71, 21, 69, 47 }, 8), on_accent);
            canvas.fill(Shape::rounded_rect({ 20, 36, 79, 57 }, 8), accent);
            canvas.fill(Shape::rounded_rect({ 30, 45, 59, 23 }, 3), on_accent);
            canvas.fill(Shape::capsule({ 31, 77, 36, 4 }), on_accent);
            break;
        case Page::TextFields:
            canvas.fill(Shape::rounded_rect({ 25, 17, 130, 32 }, { 5, 5, 0, 0 }), on_accent);
            canvas.fill(Shape::rectangle({ 25, 48, 130, 1.5 }), accent);
            canvas.fill(Shape::capsule({ 57, 31, 51, 4 }), accent);
            canvas.border(Shape::rounded_rect({ 25, 64, 130, 32 }, 5), 1.5, accent);
            canvas.fill(Shape::capsule({ 36, 76, 70, 4 }), accent);
            canvas.fill(Shape::capsule({ 111, 74, 1.5, 8 }), accent);
            return draw_symbol(canvas, symbols::search(), { 32, 24 }, 18, accent);
        case Page::Search:
            canvas.fill(Shape::rounded_rect({ 30, 17, 120, 82 }, 15), on_accent);
            canvas.fill(Shape::capsule({ 20, 17, 140, 35 }), accent);
            canvas.fill(Shape::capsule({ 56, 33, 53, 3 }), on_accent);
            for (Scalar y : { 64, 82 }) {
                canvas.fill(Shape::circle({ 47, y + 2 }, 3), accent);
                canvas.fill(Shape::capsule({ 58, y, y == 64 ? Scalar(65) : Scalar(46), 4 }), accent);
            }
            return draw_symbol(canvas, symbols::search(), { 30, 26 }, 18, on_accent);
        case Page::Sheets:
            canvas.fill(Shape::rounded_rect({ 15, 15, 70, 82 }, 10), on_accent);
            canvas.fill(Shape::rounded_rect({ 20, 52, 60, 40 }, 7), accent);
            canvas.fill(Shape::capsule({ 41, 59, 18, 2 }), on_accent);
            canvas.fill(Shape::capsule({ 30, 72, 31, 3 }), on_accent);
            canvas.fill(Shape::rounded_rect({ 95, 15, 70, 82 }, 10), on_accent);
            canvas.fill(Shape::rounded_rect({ 124, 20, 36, 72 }, 7), accent);
            canvas.fill(Shape::capsule({ 132, 35, 20, 3 }), on_accent);
            canvas.fill(Shape::capsule({ 132, 47, 14, 3 }), on_accent);
            break;
        case Page::ScrollFields: {
            const auto muted = accent.modulate({ .42f, .42f, .42f, .42f });
            for (Scalar x : { 25, 96 }) {
                canvas.fill(Shape::rounded_rect({ x, 18, 59, 76 }, 10), on_accent);
                canvas.fill(Shape::capsule({ x + 18, 31, 23, 4 }), muted);
                canvas.fill(Shape::capsule({ x + 14, 52, 31, 8 }), accent);
                canvas.fill(Shape::capsule({ x + 18, 76, 23, 4 }), muted);
            }
            canvas.fill(Shape::circle({ 90, 52 }, 2), accent);
            canvas.fill(Shape::circle({ 90, 60 }, 2), accent);
            break;
        }
        case Page::Carousel:
            canvas.fill(Shape::rounded_rect({ 14, 30, 84, 52 }, 13), accent);
            canvas.fill(Shape::circle({ 55, 55 }, 16), on_accent);
            canvas.fill(Shape::circle({ 61, 51 }, 12), accent);
            canvas.fill(Shape::rounded_rect({ 104, 30, 35, 52 }, 10), on_accent);
            canvas.fill(Shape::circle({ 121, 56 }, 8), accent);
            canvas.fill(Shape::rounded_rect({ 145, 30, 21, 52 }, 8), on_accent);
            break;
        case Page::Components:
        case Page::Styles:
        case Page::Color:
        case Page::Elevation:
        case Page::Typography:
        case Page::Shape:
        case Page::Motion:
            break;
        }
        return Ok(empty {});
    }
};

auto component_card(const Theme &theme, Scalar width, Card card, ClickAction open) -> Element {
    constexpr Scalar padding = 12;
    constexpr Scalar artwork_height = 126;
    constexpr Scalar caption_height = 42;
    constexpr Scalar gap = 8;
    const auto content_width = width - 2 * padding;
    auto art = native(LayoutKind::Leaf)
                   .style(NodeStyleBuilder {}
                              .width(content_width)
                              .height(artwork_height)
                              .radius(17)
                              .background(card.background)
                              .hit_test_visible(false)
                              .build())
                   .behavior(CardArtwork { card.page, card.accent, card.on_accent });
    const auto title_role = content_width < 180 ? TypographyRole::TitleSmall : TypographyRole::TitleMedium;
    const auto title = card.short_title.is_empty() ? page_title(card.page) : card.short_title;
    auto caption = compose::Stack { center_in_row(label(title, theme, title_role)) }.style(
        NodeStyleBuilder {}.width(content_width).height(caption_height).hit_self(false).build());
    auto content = compose::Column { rstd::move(art), rstd::move(caption) }.gap(gap);
    auto style = button_style(theme);
    style.container = theme.colors.surface_container_lowest;
    style.content = theme.colors.on_surface;
    style.radius = 24;
    style.content_padding = { padding, padding, padding, padding };
    style.container_height = artwork_height + gap + caption_height + 2 * padding;
    auto entry = button(rstd::move(content), rstd::move(open), {
                                                                   .style = Some(style),
                                                                   .indication = { .focus = ButtonFocusIndication::InsetRing },
                                                               });
    auto semantics = Button::default_semantics();
    semantics.label = String::make(title);
    semantics.merge_descendants = true;
    return with_semantics(rstd::move(entry), rstd::move(semantics)).key(compose::Key { Serial(card.page) });
}
} // namespace
} // namespace showcase

export namespace showcase {
auto home(const Theme &theme, Scalar width, Action<void(Page)> open) -> Element {
    const auto &colors = theme.colors;
    const Card entries[] {
        { Page::Button, colors.primary_container, colors.primary, colors.on_primary },
        { Page::SplitButtons, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::SegmentedButtons, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::FloatingActionButtons, colors.primary_container, colors.primary, colors.on_primary, "FAB"_str },
        { Page::Dialog, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Menu, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Snackbar, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Tooltip, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Indicators, colors.primary_container, colors.primary, colors.on_primary },
        { Page::Slider, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Scrollbar, colors.primary_container, colors.primary, colors.on_primary },
        { Page::Switch, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Chips, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Checkbox, colors.primary_container, colors.primary, colors.on_primary },
        { Page::RadioButton, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::TopAppBar, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Toolbars, colors.primary_container, colors.primary, colors.on_primary },
        { Page::Tabs, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Lists, colors.primary_container, colors.primary, colors.on_primary },
        { Page::Gestures, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::SplitView, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Cards, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::TextFields, colors.primary_container, colors.primary, colors.on_primary },
        { Page::DatePickers, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::TimePickers, colors.primary_container, colors.primary, colors.on_primary },
        { Page::ColorPicker, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::Search, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Sheets, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
        { Page::ScrollFields, colors.secondary_container, colors.secondary, colors.on_secondary },
        { Page::Carousel, colors.tertiary_container, colors.tertiary, colors.on_tertiary },
    };
    constexpr Scalar gap = 12;
    const auto card_width = (width - gap) / 2;
    Vec<Element> rows;
    Vec<Element> cards;
    for (const auto &entry : entries) {
        cards.push(component_card(theme, card_width, entry, ClickAction { [open, page = entry.page] {
                                      open(page);
                                  } }));
        if (cards.len() == usize(2)) {
            rows.push(compose::Row { rstd::move(cards) }.gap(gap));
            cards = Vec<Element> {};
        }
    }
    if (!cards.is_empty())
        rows.push(compose::Row { rstd::move(cards) }.gap(gap));
    return compose::Column { rstd::move(rows) }.gap(gap);
}
} // namespace showcase
