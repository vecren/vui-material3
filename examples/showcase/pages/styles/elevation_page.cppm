module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.styles.elevation_page;
import :shared.style;
import vui.material3.tokens.foundation;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace tokens::ElevationTokens;
using rstd::cmp::max;
using rstd::cmp::min;

namespace showcase {
namespace {
struct SurfacePaint {
    using Node = SurfacePaint;
    ShapeSpec shape;
    Color fill, shadow, border;
    Scalar elevation;

    auto eq(const SurfacePaint &other) const noexcept -> bool {
        return shape == other.shape && fill == other.fill && shadow == other.shadow && border == other.border &&
               elevation == other.elevation;
    }
    auto ne(const SurfacePaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        const auto outline = shape.resolve({ 0, 0, size.width, size.height });
        auto &canvas = paint.canvas();
        if (elevation > 0)
            canvas.shadow(outline, { .color = shadow, .offset = { 0, elevation }, .sigma = .75 * elevation });
        canvas.fill(outline, fill);
        if (border.a > 0)
            canvas.border(outline, 1, border);
        return context.draw_content();
    }
};

struct Sample {
    ref<str> title;
    ShapeSpec shape;
    Color fill;
    Scalar elevation;
    Color border { 0, 0, 0, 0 };
};

struct Level {
    ref<str> title;
    Scalar elevation;
};
constexpr Level levels[] {
    { "0 dp"_str, Level0 },
    { "1 dp"_str, Level1 },
    { "3 dp"_str, Level2 },
    { "6 dp"_str, Level3 },
    { "8 dp"_str, Level4 },
    { "12 dp"_str, Level5 },
};

auto tile(const Theme &theme, const Sample &sample, Scalar width, Scalar height) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(height)
                   .horizontal(Alignment::Center)
                   .hit_test_visible(false)
                   .build())
        .behavior(
                  SurfacePaint { sample.shape, sample.fill, theme.colors.shadow.modulate({ .24f, .24f, .24f, .24f }), sample.border, sample.elevation });
}

auto samples(const Theme &theme, slice<Sample> items, Scalar width, unsigned columns) -> Element {
    constexpr Scalar inset = 14, gap = 12, tile_height = 64;
    const auto cell = (width - 2 * inset - gap * (columns - 1)) / columns;
    const auto tile_width = min(Scalar(96), max(Scalar(50), cell - 32));
    Vec<Element> lines, line;
    for (const auto &sample : items) {
        auto art = compose::Stack { tile(theme, sample, tile_width, tile_height) }.style(
            NodeStyleBuilder {}.width(cell).height(106).padding(10).hit_self(false).build());
        auto caption = label(sample.title, theme, TypographyRole::LabelMedium)
                           .style(NodeStyleBuilder {}.horizontal(Alignment::Center).hit_test_visible(false).build());
        auto title = compose::Stack { rstd::move(caption) }.style(
            NodeStyleBuilder {}.width(cell).height(22).hit_self(false).build());
        line.push(compose::Column { rstd::move(art), rstd::move(title) }.key(compose::Key { sample.title }));
        if (line.len() == usize(columns)) {
            lines.push(compose::Row { rstd::move(line) }.gap(gap));
            line = Vec<Element> {};
        }
    }
    if (!line.is_empty())
        lines.push(compose::Row { rstd::move(line) }.gap(gap));
    return compose::Column { rstd::move(lines) }.style(NodeStyleBuilder {}
                                                           .width(width)
                                                           .padding(inset)
                                                           .gap(10)
                                                           .radius(theme.shapes.large.radii.top_left)
                                                           .background(theme.colors.surface_container)
                                                           .hit_self(false)
                                                           .build());
}

auto comparison(const Theme &theme, Scalar width, unsigned columns, bool tonal) -> Element {
    const auto border = tonal ? theme.colors.outline_variant.modulate({ .5f, .5f, .5f, .5f }) : Color { 0, 0, 0, 0 };
    Vec<Sample> items;
    for (const auto &level : levels) {
        const auto fill =
            tonal ? surface_color_at_elevation(theme.colors, level.elevation) : theme.colors.surface_bright;
        items.push({ level.title, theme.shapes.medium, fill, tonal ? Level0 : level.elevation, border });
    }
    auto title = label(tonal ? "Tonal elevation"_str : "Shadow elevation"_str, theme, TypographyRole::TitleLarge);
    return compose::Column { rstd::move(title), samples(theme, items.as_slice(), width, columns) }.gap(10);
}
}
}

export namespace showcase {
auto elevation_artwork(const Theme &theme, Scalar width) -> Element {
    const auto tile_width = min(Scalar(60), width / 5);
    Vec<Element> children;
    for (const auto level : { Level0, Level2, Level3 })
        children.push(compose::Stack {
            tile(theme, { "Elevation"_str, theme.shapes.medium, theme.colors.surface_bright, level }, tile_width, 36) }
                          .style(NodeStyleBuilder {}.width(width / 3).height(56).padding(3).hit_self(false).build()));
    return compose::Row { rstd::move(children) };
}

auto elevation_page(const Theme &theme, Scalar width) -> Element {
    constexpr Scalar gap = 16;
    const bool wide = width >= 640;
    const auto panel_width = wide ? (width - gap) / 2 : width;
    const auto columns = panel_width < 340 ? 2u : 3u;
    auto comparisons =
        elements({ comparison(theme, panel_width, columns, false), comparison(theme, panel_width, columns, true) });
    auto elevations = native(wide ? LayoutKind::Row : LayoutKind::Column, rstd::move(comparisons)).gap(gap);
    const auto fill = theme.colors.surface_bright;
    const Sample corners[] {
        { "Square"_str, theme.shapes.none, fill, Level3 },
        { "Extra small"_str, theme.shapes.extra_small, fill, Level3 },
        { "Medium"_str, theme.shapes.medium, fill, Level3 },
        { "Extra large"_str, theme.shapes.extra_large, fill, Level3 },
        { "Top only"_str, theme.shapes.get(ShapeRole::CornerExtraLargeTop), fill, Level3 },
        { "Full"_str, theme.shapes.full, fill, Level3 },
    };
    auto shapes =
        compose::Column {
            label("Corners at 6 dp"_str, theme, TypographyRole::TitleLarge),
            samples(theme, slice<Sample>::from_array(corners), width, wide ? 6 : columns),
        }
            .gap(10);
    return compose::Column {
        rstd::move(elevations),
        rstd::move(shapes),
    }
        .gap(20);
}
}
