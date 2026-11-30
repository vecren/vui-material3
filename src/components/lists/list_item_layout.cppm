module vui.material3:components.lists.list_item_layout;
import :components.lists.list_item;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
auto list_item_layout(Element headline, Option<Element> overline, Option<Element> supporting, Option<Element> leading,
                      Option<Element> trailing, Insets padding, ListItemAlignment alignment, bool right_to_left,
                      Scalar supporting_multiline_height, source_location source) -> Element;
}
