module vui.material3:components.inputs.scroll_field_presentation;
import :components.inputs.scroll_field;

using namespace rstd::prelude;
using rstd::rc::Rc;
using vui::compose::Element;

namespace vui::material3 {
auto scroll_field_item_scope(Index index, bool selected, bool enabled, const Theme &theme,
                             const ScrollFieldColors &colors) -> ScrollFieldItemScope;
auto scroll_field_default_item(String label, const ScrollFieldItemScope &scope, const Theme &theme,
                               const ScrollFieldColors &colors, source_location source) -> Element;
auto scroll_field_presentation(Vec<Element> items, long long first_page, Rc<Scalar> position,
                               const ScrollFieldOptions &options, ScrollFieldColors colors, ShapeSpec shape,
                               Color focus_color, source_location source) -> Element;
}
