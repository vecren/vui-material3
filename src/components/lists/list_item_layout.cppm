module vui.material3:components.lists.list_item_layout;
import :components.lists.list_item;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
struct ListItemLayoutOptions {
    Option<Insets> padding;
    ListItemAlignment vertical_alignment;
    bool right_to_left;
    ListItemVariant variant;
    bool trailing_fill_height;
};

auto list_item_layout(Element headline, Option<Element> overline, Option<Element> supporting, Option<Element> leading,
                      Option<Element> trailing, Option<Element> footer, const ListItemLayoutOptions &options,
                      Scalar supporting_multiline_height, source_location source) -> Element;
}
