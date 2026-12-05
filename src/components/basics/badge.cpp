module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.basics.badge;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace vui::compose;

namespace vui::material3 {
namespace {
namespace badge_tokens = tokens::BadgeTokens;

struct BadgedBoxLayout {
    bool at_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        rstd_try(context.measure_child(usize(1), { limits.max_width, limits.max_height }));
        return context.measure_child(usize(0), limits);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto mark = rstd_try(context.desired_child(usize(1)));
        const bool labeled = mark.width > badge_tokens::Size;
        const Scalar overlap_x = labeled ? 12 : 6;
        const Scalar overlap_y = labeled ? 14 : 6;
        rstd_try(context.arrange_child(usize(0), { 0, 0, size.width, size.height }));
        const auto x = at_left ? overlap_x - mark.width : size.width - overlap_x;
        return context.arrange_child(usize(1), { x, overlap_y - mark.height, mark.width, mark.height });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto badge_content(String label, BadgeOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto labeled = !label.is_empty();
    const auto default_background = theme.colors.get(labeled ? badge_tokens::LargeColor : badge_tokens::Color);
    const auto background = options.container_color.unwrap_or(default_background);
    const auto foreground = options.content_color.unwrap_or(
        content_color_for(theme.colors, background).unwrap_or(theme.colors.get(badge_tokens::LargeLabelTextColor)));
    const auto size = labeled ? badge_tokens::LargeSize : badge_tokens::Size;
    auto style = NodeStyleBuilder {}
                     .min_width(size)
                     .min_height(size)
                     .radius(size / 2)
                     .background(background)
                     .hit_test_visible(false);
    auto mark = native(LayoutKind::Leaf, {}, source).style(style.build());
    if (labeled) {
        auto format = theme.typography.get(badge_tokens::LargeLabelTextFont).format();
        format.wrap = TextWrap::None;
        format.max_lines = 1;
        format.overflow = TextOverflow::Ellipsis;
        auto caption = compose::text(label, source).format(format).color(foreground);
        auto padding = native(LayoutKind::Leaf, {}, source).style(NodeStyleBuilder {}.width(4).build());
        mark = compose::Row { { padding, rstd::move(caption), rstd::move(padding) }, source }
                   .style(style.build())
                   .linear_layout(
                       { .arrangement = MainAxisArrangement::Center, .cross_axis_alignment = Some(Alignment::Center) });
    }
    if (!options.semantic_label.is_empty())
        return with_semantics(rstd::move(mark),
                              { .role = SemanticsRole::Text, .label = rstd::move(options.semantic_label) });
    return mark;
}
}

auto badge(BadgeOptions options, source_location source) -> Element {
    return badge_content({}, rstd::move(options), source);
}

auto badge(String label, BadgeOptions options, source_location source) -> Element {
    if (options.semantic_label.is_empty())
        options.semantic_label = label.clone();
    return badge_content(rstd::move(label), rstd::move(options), source);
}

auto badge(Index count, BadgeOptions options, source_location source) -> Element {
    if (options.semantic_label.is_empty())
        options.semantic_label = rstd::format("{}", count);
    auto label = options.max_count && count > *options.max_count ? rstd::format("{}+", *options.max_count)
                                                                 : rstd::format("{}", count);
    return badge_content(rstd::move(label), rstd::move(options), source);
}

auto badged_box(Element anchor, Element mark, BadgedBoxOptions options, source_location source) -> Element {
    const auto at_left = (options.placement == BadgePlacement::TopStart) != options.right_to_left;
    auto overlay = compose::Stack { { rstd::move(mark) }, source }.style(NodeStyleBuilder {}.hit_test_visible(false).build());
    return element(BadgedBoxLayout { at_left }, elements({ rstd::move(anchor), rstd::move(overlay) }), source)
        .style(NodeStyleBuilder {}.hit_self(false).build());
}
}
