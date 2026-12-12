module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.lists.list_item_layout;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens::ListTokens;

enum Part { Leading,
            Trailing,
            Overline,
            Headline,
            Supporting,
            Footer,
            PartCount };
constexpr Part main_parts[] { Overline, Headline, Supporting };
constexpr Scalar footer_gap = 4;
constexpr Scalar center_limit =
    (ItemTwoLineContainerHeight + ItemThreeLineContainerHeight) / 2 - ItemTopSpace - ItemBottomSpace;

auto reduce(Option<Scalar> limit, Scalar used) -> Option<Scalar> {
    return limit ? Some(max(Scalar(0), *limit - used)) : None();
}

struct ListItemLayout {
    Option<Insets> padding_override;
    ListItemAlignment alignment;
    bool right_to_left;
    ListItemVariant variant;
    bool trailing_fill_height;
    Scalar supporting_multiline_height;
    Option<usize> indices[PartCount];

    auto baseline() const -> bool { return variant == ListItemVariant::Baseline; }

    auto three_line(Scalar supporting_height) const -> bool {
        return (indices[Overline] && indices[Supporting]) || supporting_height > supporting_multiline_height;
    }

    auto padding(bool three_lines) const -> Insets {
        if (padding_override)
            return *padding_override;
        if (baseline()) {
            const Scalar vertical = three_lines ? 12 : 8;
            return { 16, vertical, 16, vertical };
        }
        return { ItemLeadingSpace, ItemTopSpace, ItemTrailingSpace, ItemBottomSpace };
    }

    auto columns() const -> unsigned { return unsigned(bool(indices[Leading])) + unsigned(bool(indices[Trailing])); }

    auto spacing() const -> Scalar { return baseline() ? 16 : ItemBetweenSpace; }

    auto gap(Scalar remaining) const -> Scalar {
        const auto count = columns();
        return count ? min(spacing(), remaining / Scalar(count)) : 0;
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        auto measure = [&](Part part, LayoutConstraints child) -> Result<Size, UiError> {
            if (const auto index = indices[part])
                return context.measure_child(*index, child);
            return Ok(Size {});
        };

        const auto initial_padding = padding(three_line(0));
        const auto horizontal_padding = initial_padding.left + initial_padding.right;
        const auto inner_width = reduce(limits.max_width, horizontal_padding);
        LayoutConstraints room { inner_width,
                                 reduce(limits.max_height, initial_padding.top + initial_padding.bottom) };
        const auto leading = rstd_try(measure(Leading, room));
        room.max_width = reduce(room.max_width, leading.width);
        const auto trailing =
            rstd_try(measure(Trailing, { room.max_width, trailing_fill_height ? limits.max_height : room.max_height }));
        room.max_width = reduce(room.max_width, trailing.width);
        const auto gaps = (room.max_width ? gap(*room.max_width) : spacing()) * Scalar(columns());
        room.max_width = reduce(room.max_width, gaps);

        Size main;
        Scalar supporting_height {};
        for (const auto part : main_parts) {
            const auto size = rstd_try(measure(part, room));
            main.width = max(main.width, size.width);
            main.height += size.height;
            room.max_height = reduce(room.max_height, size.height);
            if (part == Supporting)
                supporting_height = size.height;
        }

        const bool three_lines = three_line(supporting_height);
        const auto insets = padding(three_lines);
        const auto minimum_height = three_lines                                ? ItemThreeLineContainerHeight
                                    : indices[Overline] || indices[Supporting] ? ItemTwoLineContainerHeight
                                                                               : ItemOneLineContainerHeight;
        const auto vertical_padding = insets.top + insets.bottom;
        const auto main_height = vertical_padding + max(main.height, leading.height);
        const auto trailing_height = trailing.height + (trailing_fill_height ? 0 : vertical_padding);
        const auto row_height = max(minimum_height, max(main_height, trailing_height));
        // A full-height trailing slot already occupies the row's bottom padding.
        const auto footer_inset = trailing_fill_height ? insets.bottom : 0;
        const auto footer =
            rstd_try(measure(Footer, { inner_width, reduce(limits.max_height, row_height + footer_inset + footer_gap) }));
        const auto natural_width = max(horizontal_padding + leading.width + gaps + main.width + trailing.width,
                                       horizontal_padding + footer.width);
        const auto width = limits.max_width && !context.measuring_intrinsics()
                               ? *limits.max_width
                               : max(limits.min_width, min(natural_width, limits.max_width.unwrap_or(natural_width)));
        const auto footer_extent = footer.height > 0 ? footer_gap + footer.height + footer_inset : 0;
        const auto height = max(limits.min_height, row_height + footer_extent);
        return Ok(Size { width, min(height, limits.max_height.unwrap_or(height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Size measured[PartCount];
        for (unsigned part {}; part < PartCount; ++part)
            if (const auto index = indices[part])
                measured[part] = rstd_try(context.desired_child(*index));

        const bool three_lines = three_line(measured[Supporting].height);
        const auto insets = padding(three_lines);
        const auto left = min(insets.left, size.width);
        const auto right = min(insets.right, size.width - left);
        const auto top = min(insets.top, size.height);
        const auto bottom = min(insets.bottom, size.height - top);
        const auto inner_width = max(Scalar(0), size.width - left - right);
        const auto inner_height = max(Scalar(0), size.height - top - bottom);
        const auto footer_height = min(measured[Footer].height, max(Scalar(0), inner_height - footer_gap));
        const auto footer_inset = trailing_fill_height ? bottom : 0;
        const auto footer_extent = footer_height > 0 ? footer_gap + footer_height + footer_inset : 0;
        const auto row_height = size.height - footer_extent;
        const auto row_inner_height = max(Scalar(0), inner_height - footer_extent);
        const auto leading_width = min(inner_width, measured[Leading].width);
        const auto trailing_width = min(inner_width - leading_width, measured[Trailing].width);
        const auto remaining = max(Scalar(0), inner_width - leading_width - trailing_width);
        const auto spacing = gap(remaining);
        const auto text_start = leading_width + (indices[Leading] ? spacing : 0);
        const auto text_width = max(Scalar(0), remaining - Scalar(columns()) * spacing);

        const bool auto_center = baseline() ? !three_lines : row_inner_height < center_limit;
        auto vertical = [&](Scalar height) -> Scalar {
            const auto free_space = max(Scalar(0), row_inner_height - height);
            if (alignment == ListItemAlignment::Bottom)
                return top + free_space;
            if (alignment == ListItemAlignment::Center || (alignment == ListItemAlignment::Auto && auto_center))
                return top + free_space / 2;
            return top;
        };
        auto place = [&](Part part, Scalar start, Scalar y, Scalar width, Scalar height) -> Result<empty, UiError> {
            if (const auto index = indices[part]) {
                const auto x = right_to_left ? inner_width - start - width : start;
                return context.arrange_child(*index, { left + max(Scalar(0), x), y, width, height });
            }
            return Ok(empty {});
        };

        const auto leading_height = min(row_inner_height, measured[Leading].height);
        const auto trailing_height = min(row_inner_height, measured[Trailing].height);
        rstd_try(place(Leading, 0, vertical(leading_height), leading_width, leading_height));
        if (trailing_fill_height && indices[Trailing]) {
            const auto x = right_to_left ? left : left + inner_width - trailing_width;
            const Rect slot { x, 0, trailing_width, row_height };
            rstd_try(context.place_child(*indices[Trailing], { slot, { slot.width, slot.height }, {} }));
        } else {
            rstd_try(place(Trailing, inner_width - trailing_width, vertical(trailing_height), trailing_width, trailing_height));
        }

        const auto main_height =
            min(row_inner_height, measured[Overline].height + measured[Headline].height + measured[Supporting].height);
        auto y = vertical(main_height);
        auto height_left = main_height;
        for (const auto part : main_parts) {
            const auto width = min(text_width, measured[part].width);
            const auto height = min(height_left, measured[part].height);
            rstd_try(place(part, text_start, y, width, height));
            y += height;
            height_left -= height;
        }
        return place(Footer, 0, size.height - bottom - footer_height, inner_width, footer_height);
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct TrailingFillLayout {
    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        return context.measure_child(usize(), limits);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        return context.place_child(usize(), { { 0, 0, size.width, size.height }, size, {} });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};
}

auto list_item_layout(Element headline, Option<Element> overline, Option<Element> supporting, Option<Element> leading,
                      Option<Element> trailing, Option<Element> footer, const ListItemLayoutOptions &options,
                      Scalar supporting_multiline_height, source_location source) -> Element {
    ListItemLayout layout { options.padding,
                            options.vertical_alignment,
                            options.right_to_left,
                            options.variant,
                            options.trailing_fill_height,
                            supporting_multiline_height,
                            {} };
    Vec<Element> children;
    auto push = [&](Part part, Option<Element> child, ref<str> key) {
        if (!child)
            return;
        layout.indices[part] = Some(children.len());
        auto body = elements({ child.unwrap() });
        auto slot = part == Trailing && options.trailing_fill_height
                        ? element(TrailingFillLayout {}, rstd::move(body), source)
                        : compose::Stack { rstd::move(body), source };
        auto style = NodeStyleBuilder {}.hit_self(false);
        if (part == Footer)
            style.horizontal(Alignment::Stretch);
        children.push(rstd::move(slot).style(style.build()).key(compose::Key { key }));
    };
    push(Leading, rstd::move(leading), "leading"_str);
    push(Trailing, rstd::move(trailing), "trailing"_str);
    push(Overline, rstd::move(overline), "overline"_str);
    push(Headline, Some(rstd::move(headline)), "headline"_str);
    push(Supporting, rstd::move(supporting), "supporting"_str);
    push(Footer, rstd::move(footer), "footer"_str);
    return element(layout, rstd::move(children), source)
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
}
}
