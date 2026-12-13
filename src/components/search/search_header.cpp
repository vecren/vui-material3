module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.search.search_header;
import :components.buttons.icon_button;
import :icons.vector_icons;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::SearchBarTokens;

struct SearchHeaderLayout {
    SearchBarMetrics metrics;
    bool rtl, leading, trailing;
    SearchDensity density;

    auto leading_index() const -> usize { return usize(1); }
    auto trailing_index() const -> usize { return usize(leading ? 2 : 1); }

    auto icon_span(Scalar width, Scalar inset) const -> Scalar {
        if (density == SearchDensity::Chip)
            return width;
        return width - min(max(Scalar(0), width - metrics.icon_size), 2 * inset);
    }

    struct Insets {
        Scalar start, end, left_span, right_span, gap;
        auto text_start(bool leading) const -> Scalar { return start + left_span + (leading ? gap : 0); }
        auto text_end(Scalar width, bool trailing) const -> Scalar {
            return width - end - right_span - (trailing ? gap : 0);
        }
    };

    auto insets(Scalar width, Scalar leading_width, Scalar trailing_width) const -> Insets {
        const bool compact = density == SearchDensity::Chip;
        const auto start = min(compact ? Scalar(8) : metrics.inset, width / 3);
        const auto end = min(compact ? Scalar(trailing ? 4 : 8) : metrics.inset, width / 3);
        const auto left = icon_span(leading_width, start);
        const auto right = icon_span(trailing_width, end);
        const auto room = max(Scalar(0), width - start - end - left - right);
        const auto count = Scalar(leading) + Scalar(trailing);
        const auto gap = min(compact ? Scalar(6) : metrics.icon_gap, room / (count + 1));
        return { start, end, left, right, gap };
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto preferred = density == SearchDensity::Chip ? search_chip_default_width : search_bar_default_width;
        const auto width = limits.max_width.unwrap_or(max(preferred, limits.min_width));
        const auto h = min(metrics.height, limits.max_height.unwrap_or(metrics.height));
        const auto height_limit = Some(Scalar(h));
        const auto space = insets(width, 0, 0);
        const auto room = width - space.start - space.end;
        Size left, right;
        if (leading)
            left = rstd_try(context.measure_child(leading_index(), { Some(room / (trailing ? 2 : 1)), height_limit }));
        if (trailing)
            right = rstd_try(
                context.measure_child(trailing_index(), { Some(max(Scalar(0), room - left.width)), height_limit }));
        const auto layout = insets(width, left.width, right.width);
        const auto text = max(Scalar(0), layout.text_end(width, trailing) - layout.text_start(leading));
        rstd_try(context.measure_child(usize(), { Some(Scalar(text)), height_limit }));
        return Ok(Size { width, max(h, limits.min_height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Size left, right;
        if (leading)
            left = rstd_try(context.desired_child(leading_index()));
        if (trailing)
            right = rstd_try(context.desired_child(trailing_index()));
        const auto layout = insets(size.width, left.width, right.width);
        const auto start = layout.text_start(leading);
        const auto end = layout.text_end(size.width, trailing);
        auto place = [&](usize child, Scalar x, Scalar y, Scalar w, Scalar h) -> Result<empty, UiError> {
            return context.arrange_child(child, { rtl ? size.width - x - w : x, y, w, h });
        };
        rstd_try(place(usize(), start, 0, max(Scalar(0), end - start), size.height));
        if (leading) {
            const auto x = layout.start - (left.width - layout.left_span) / 2;
            rstd_try(
                place(leading_index(), x, max(Scalar(0), (size.height - left.height) / 2), left.width, left.height));
        }
        if (trailing) {
            const auto x = size.width - layout.end - (right.width + layout.right_span) / 2;
            rstd_try(place(trailing_index(), x, max(Scalar(0), (size.height - right.height) / 2), right.width, right.height));
        }
        return Ok(empty {});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

constexpr PathCommand magnifier[] { { PathVerb::Move, { 19.6, 21 } },
                                    { PathVerb::Line, { 13.3, 14.7 } },
                                    { PathVerb::Quadratic, { 9.5, 16 }, { 11.7, 16 } },
                                    { PathVerb::Quadratic, { 3, 9.5 }, { 3, 16 } },
                                    { PathVerb::Quadratic, { 9.5, 3 }, { 3, 3 } },
                                    { PathVerb::Quadratic, { 16, 9.5 }, { 16, 3 } },
                                    { PathVerb::Quadratic, { 14.7, 13.3 }, { 16, 11.7 } },
                                    { PathVerb::Line, { 21, 19.6 } },
                                    { PathVerb::Close },
                                    { PathVerb::Move, { 9.5, 14 } },
                                    { PathVerb::Cubic, { 14, 9.5 }, { 12, 14 }, { 14, 12 } },
                                    { PathVerb::Cubic, { 9.5, 5 }, { 14, 7 }, { 12, 5 } },
                                    { PathVerb::Cubic, { 5, 9.5 }, { 7, 5 }, { 5, 7 } },
                                    { PathVerb::Cubic, { 9.5, 14 }, { 5, 12 }, { 7, 14 } },
                                    { PathVerb::Close } };
constexpr PathCommand arrow[] { { PathVerb::Move, { 20, 11 } }, { PathVerb::Line, { 7.83, 11 } }, { PathVerb::Line, { 13.42, 5.41 } }, { PathVerb::Line, { 12, 4 } }, { PathVerb::Line, { 4, 12 } }, { PathVerb::Line, { 12, 20 } }, { PathVerb::Line, { 13.42, 18.59 } }, { PathVerb::Line, { 7.83, 13 } }, { PathVerb::Line, { 20, 13 } }, { PathVerb::Close } };
constexpr PathCommand close_symbol[] { { PathVerb::Move, { 17.59, 5 } },
                                       { PathVerb::Line, { 12, 10.59 } },
                                       { PathVerb::Line, { 6.41, 5 } },
                                       { PathVerb::Line, { 5, 6.41 } },
                                       { PathVerb::Line, { 10.59, 12 } },
                                       { PathVerb::Line, { 5, 17.59 } },
                                       { PathVerb::Line, { 6.41, 19 } },
                                       { PathVerb::Line, { 12, 13.41 } },
                                       { PathVerb::Line, { 17.59, 19 } },
                                       { PathVerb::Line, { 19, 17.59 } },
                                       { PathVerb::Line, { 13.41, 12 } },
                                       { PathVerb::Line, { 19, 6.41 } },
                                       { PathVerb::Close } };

auto icon(SearchGlyph glyph) -> VectorIcon {
    static constexpr IconPathSegment search[] { { 0, slice<PathCommand>::from_array(magnifier), {} } };
    static constexpr IconPathSegment back[] { { 0, slice<PathCommand>::from_array(arrow), {} } };
    static constexpr IconPathSegment clear[] { { 0, slice<PathCommand>::from_array(close_symbol), {} } };
    switch (glyph) {
    case SearchGlyph::Back:
        return { slice<IconPathSegment>::from_array(back) };
    case SearchGlyph::Clear:
        return { slice<IconPathSegment>::from_array(clear) };
    case SearchGlyph::Search:
        return { slice<IconPathSegment>::from_array(search) };
    }
    return {};
}
}

auto search_symbol(SearchGlyph glyph, Scalar size, Color color, bool rtl) -> Element {
    auto artwork = symbol(icon(glyph), size, color).unwrap();
    if (rtl && glyph == SearchGlyph::Back)
        artwork = rstd::move(artwork).style(NodeStyleBuilder {}
                                                .width(size)
                                                .height(size)
                                                .hit_test_visible(false)
                                                .transform({ -1, 0, 0, 1, size, 0 })
                                                .build());
    return artwork;
}

auto search_bar_metrics(SearchBarSize size) -> SearchBarMetrics {
    using enum SearchBarSize;
    switch (size) {
    case ExtraSmall:
        return { 40, 18, 12, 8, TypographyRole::BodySmall };
    case Small:
        return { 48, 20, 12, 8, TypographyRole::BodyMedium };
    case Medium:
        return { ContainerHeight, IconSize, LeadingSpace, LeadingLeadingIconIconLabelSpace, InputTextFont };
    case Large:
        return { 64, 24, 20, 12, InputTextFont };
    case ExtraLarge:
        return { 72, 32, 24, 16, InputTextFont };
    }
    compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
}

auto search_action(SearchGlyph glyph, String label, Color color, ClickAction action, bool rtl,
                   const SearchBarMetrics &metrics) -> Element {
    const auto icon = metrics.icon_size;
    auto size = icon < IconSize ? ButtonSize::ExtraSmall : ButtonSize::Small;
    Option<ButtonStyle> style;
    if (icon > IconSize) {
        size = ButtonSize::Large;
        auto button = icon_button_style(current_theme(), IconButtonVariant::Standard, ButtonSize::Small);
        button.minimum_width = button.container_height = icon + 16;
        style = Some(rstd::move(button));
    }
    return icon_button({
                           .label = rstd::move(label),
                           .on_click = rstd::move(action),
                           .size = size,
                           .style = rstd::move(style),
                           .right_to_left = rtl,
                           .content = [glyph, color, rtl, icon](const ButtonContentScope &) {
                               return search_symbol(glyph, icon, color, rtl).align_x(Alignment::Center).align_y(Alignment::Center);
                           },
                       })
        .width(min(metrics.height, Scalar(48)));
}

auto search_header(Element text, Option<Element> leading, Option<Element> trailing, SearchBarMetrics metrics, bool rtl,
                   source_location source, SearchDensity density) -> Element {
    const SearchHeaderLayout layout { metrics, rtl, bool(leading), bool(trailing), density };
    auto children = elements({ rstd::move(text) });
    if (leading)
        children.push(leading.unwrap().key(compose::Key { "search-leading"_str }));
    if (trailing)
        children.push(trailing.unwrap().key(compose::Key { "search-trailing"_str }));
    return element(layout, rstd::move(children), source)
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
}
}
