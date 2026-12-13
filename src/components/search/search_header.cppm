module vui.material3:components.search.search_header;
import :components.search.search_bar;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
inline constexpr Scalar search_bar_default_width = 360;
inline constexpr Scalar search_bar_max_width = 720;
inline constexpr Scalar search_chip_default_width = 200;

enum class SearchGlyph { Search,
                         Back,
                         Clear };
enum class SearchDensity { Bar,
                           Chip };

auto search_symbol(SearchGlyph glyph, Scalar size, Color color, bool rtl = false) -> Element;
[[vui::compose]]
auto search_action(SearchGlyph glyph, String label, Color color, ClickAction action, bool rtl,
                   const SearchBarMetrics &metrics) -> Element;
auto search_header(Element text, Option<Element> leading, Option<Element> trailing, SearchBarMetrics metrics, bool rtl,
                   source_location source, SearchDensity density = SearchDensity::Bar) -> Element;
}
