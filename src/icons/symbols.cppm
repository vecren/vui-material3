export module vui.material3:icons.symbols;
import vui.compose;

using namespace rstd::prelude;

export namespace vui::material3 {
class MaterialSymbols {
    struct Impl;
    rstd::rc::Rc<Impl> impl_;

    explicit MaterialSymbols(rstd::rc::Rc<Impl> impl);
    auto prepare(Index codepoint, Scalar size, Scalar fill) const -> Result<TextLayout, TextError>;
    friend auto symbol(const MaterialSymbols &, Index, Scalar, Color, Scalar) -> Result<compose::Element, TextError>;

  public:
    static auto create(slice<unsigned char> bytes) -> Result<MaterialSymbols, TextError>;
    MaterialSymbols(const MaterialSymbols &);
    MaterialSymbols(MaterialSymbols &&);
    auto operator=(const MaterialSymbols &) -> MaterialSymbols &;
    auto operator=(MaterialSymbols &&) -> MaterialSymbols &;
    ~MaterialSymbols();

    auto preload(Index codepoint, Scalar size, Scalar fill = 0) const -> Result<empty, TextError>;
    auto preload_fill(Index codepoint, Scalar size) const -> Result<empty, TextError>;
    // Fill amounts are clamped and sampled on a fixed grid. The origin is the icon box's top left.
    auto draw(Canvas &canvas, Index codepoint, Point origin, Scalar size, Color color, Scalar fill = 0) const
        -> Result<empty, TextError>;
};

[[vui::compose]]
auto symbol(const MaterialSymbols &font, Index codepoint, Scalar size) -> Result<compose::Element, TextError>;
auto symbol(const MaterialSymbols &font, Index codepoint, Scalar size, Color color, Scalar fill = 0)
    -> Result<compose::Element, TextError>;
} // namespace vui::material3
