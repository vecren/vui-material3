module vui.material3:components.search.search_header;
import :components.search.search_bar;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
inline constexpr Scalar search_bar_default_width = 360;
inline constexpr Scalar search_bar_max_width = 720;

enum class SearchGlyph { Search, Back, Clear };

auto search_symbol(SearchGlyph glyph, Scalar size, Color color, bool rtl = false) -> Element;
auto search_header(Element text, Option<Element> leading, Option<Element> trailing, Scalar height, bool rtl,
                   source_location source) -> Element;
}
