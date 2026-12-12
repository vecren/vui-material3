module;
#include <rstd/macro.hpp>

module vui.material3;
import :icons.symbols;
import :styles.surface;
import vectext;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::rc::Rc;
using rstd::rc::make_rc;
using rstd::cmp::max;
using rstd::cmp::min;
using vectext::FontCollection;
using vectext::FontVariation;
using vectext::SystemTextService;
using vectext::font_axis_tag;

namespace vui::material3 {
namespace {
constexpr auto fill_axis = font_axis_tag('F', 'I', 'L', 'L');
constexpr Index fill_steps = 32;
constexpr unsigned layout_capacity = 256;

struct LayoutKey {
    Index codepoint;
    Scalar size;
    Index fill;
    friend auto operator==(const LayoutKey &, const LayoutKey &) -> bool = default;
};

struct PreparedLayout {
    LayoutKey key;
    TextLayout layout;
};

void draw_layout(Canvas &canvas, const TextLayout &layout, Point origin, Scalar size, Color color) {
    const auto box = layout.typographic_bounds();
    canvas.text(TextLayout(layout),
                { origin.x + (size - box.width) / 2 - box.x, origin.y + (size - box.height) / 2 - box.y },
                color);
}

struct SymbolPaint {
    using Node = SymbolPaint;
    TextLayout layout;
    Scalar size;
    Color color;

    auto eq(const SymbolPaint &other) const noexcept -> bool { return layout.id() == other.layout.id() && size == other.size && color == other.color; }
    auto ne(const SymbolPaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        draw_layout(context.paint().canvas(), layout, {}, size, color);
        return Ok(empty {});
    }
};
} // namespace

struct MaterialSymbols::Impl {
    FontSource source;
    mutable SystemTextService service;
    mutable Vec<PreparedLayout> layouts;
    mutable usize next {};

    Impl(FontCollection collection, FontSource value) : source(value), service(rstd::move(collection)) {}
};

MaterialSymbols::MaterialSymbols(Rc<Impl> impl) : impl_(rstd::move(impl)) {}
MaterialSymbols::MaterialSymbols(const MaterialSymbols &) = default;
MaterialSymbols::MaterialSymbols(MaterialSymbols &&) = default;
auto MaterialSymbols::operator=(const MaterialSymbols &) -> MaterialSymbols & = default;
auto MaterialSymbols::operator=(MaterialSymbols &&) -> MaterialSymbols & = default;
MaterialSymbols::~MaterialSymbols() = default;

auto MaterialSymbols::create(slice<unsigned char> bytes) -> Result<MaterialSymbols, TextError> {
    auto collection = rstd_try(FontCollection::create({ .system_fonts = false }));
    auto source = rstd_try(collection.register_font(bytes));
    auto axes = rstd_try(collection.axes(source));
    for (const auto &axis : axes)
        if (axis.tag == fill_axis && axis.minimum <= 0 && axis.maximum >= 1)
            return Ok(MaterialSymbols(make_rc<Impl>(rstd::move(collection), source)));
    return Err(TextError::Unsupported);
}

auto MaterialSymbols::prepare(Index codepoint, Scalar size, Scalar fill) const -> Result<TextLayout, TextError> {
    if (!impl_ || !finite(size) || size <= 0 || !finite(fill))
        return Err(TextError::InvalidValue);
    const auto sample = Index(min(Scalar(1), max(Scalar(0), fill)) * fill_steps + .5);
    const LayoutKey key { codepoint, size, sample };
    const auto &font = *impl_.get();
    for (const auto &entry : font.layouts)
        if (entry.key == key)
            return Ok(TextLayout(entry.layout));

    auto character = rstd::Char::from_u32(u32(codepoint));
    if (!character)
        return Err(TextError::InvalidValue);
    String text;
    text.push(*character);
    FontVariation axis { fill_axis, Scalar(sample) / fill_steps };
    TextRequest request { .text = text.as_str(),
                          .size = size,
                          .direction = TextDirection::LeftToRight,
                          .wrap = TextWrap::None,
                          .source = Some(FontSource(font.source)),
                          .line_metrics = vectext::TextLineMetrics::PrimaryFont,
                          .line_advance = vectext::TextLineAdvance::FontHeight };
    request.variations = slice<FontVariation>::from_raw_parts(&axis, usize(1));
    auto layout = rstd_try(font.service.layout(request));
    auto glyphs = layout.glyphs();
    if (glyphs.len() != usize(1) || glyphs[usize()].missing || !glyphs[usize()].drawable)
        return Err(TextError::InvalidIndex);

    PreparedLayout entry { key, layout };
    if (font.layouts.len() < usize(layout_capacity)) {
        font.layouts.push(rstd::move(entry));
    } else {
        font.layouts[font.next] = rstd::move(entry);
        font.next = (font.next + usize(1)) % usize(layout_capacity);
    }
    return Ok(rstd::move(layout));
}

auto MaterialSymbols::preload(Index codepoint, Scalar size, Scalar fill) const -> Result<empty, TextError> {
    rstd_try(prepare(codepoint, size, fill));
    return Ok(empty {});
}

auto MaterialSymbols::preload_fill(Index codepoint, Scalar size) const -> Result<empty, TextError> {
    for (Index sample {}; sample <= fill_steps; ++sample)
        rstd_try(preload(codepoint, size, Scalar(sample) / fill_steps));
    return Ok(empty {});
}

auto MaterialSymbols::draw(Canvas &canvas, Index codepoint, Point origin, Scalar size, Color color, Scalar fill) const
    -> Result<empty, TextError> {
    if (!finite(origin.x) || !finite(origin.y) || !color.valid())
        return Err(TextError::InvalidValue);
    auto layout = rstd_try(prepare(codepoint, size, fill));
    if (color.a > 0)
        draw_layout(canvas, layout, origin, size, color);
    return Ok(empty {});
}

auto symbol(const MaterialSymbols &font, Index codepoint, Scalar size) -> Result<compose::Element, TextError> {
    return symbol(font, codepoint, size, current_content_color());
}

auto symbol(const MaterialSymbols &font, Index codepoint, Scalar size, Color color, Scalar fill)
    -> Result<Element, TextError> {
    if (!color.valid())
        return Err(TextError::InvalidValue);
    auto layout = rstd_try(font.prepare(codepoint, size, fill));
    return Ok(native(LayoutKind::Leaf)
                  .style(NodeStyleBuilder {}
                             .width(size)
                             .height(size)
                             .horizontal(Alignment::Center)
                             .vertical(Alignment::Center)
                             .hit_test_visible(false)
                             .build())
                  .behavior(SymbolPaint { rstd::move(layout), size, color }));
}
} // namespace vui::material3
