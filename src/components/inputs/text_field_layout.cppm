module vui.material3:components.inputs.text_field_layout;
import :components.inputs.text_field;
using namespace rstd::prelude;
using rstd::rc::Rc;
using vui::compose::FocusRequester;

namespace vui::material3 {
enum class TextFieldPart : unsigned { Editor,
                                      Label,
                                      Prefix,
                                      Suffix,
                                      Leading,
                                      Trailing,
                                      Supporting,
                                      Counter,
                                      Count };

struct TextFieldParts {
    Option<usize> indices[unsigned(TextFieldPart::Count)];
    auto operator[](TextFieldPart part) const -> Option<usize> { return indices[unsigned(part)]; }
};

struct TextFieldGeometry {
    Scalar label_progress {};
    Rect container;
    Scalar notch_left {}, notch_right {};
    auto operator==(const TextFieldGeometry &) const -> bool = default;
};

struct TextFieldSizeMetrics {
    Scalar container_height, text_inset, vertical_inset, icon_inset, icon_size, icon_gap;
    TypographyRole input_font;
};

struct TextFieldPresentation {
    TextFieldVariant variant;
    bool enabled, right_to_left, floating;
    Index max_lines;
    ShapeSpec shape;
    Color container, indicator;
    Scalar thickness, label_scale, label_line_height;
    SpringSpec motion;
    TextFieldSizeMetrics size;
};

auto text_field_layout(Vec<Element> children, TextFieldParts parts, const TextFieldPresentation &presentation,
                       Rc<TextFieldGeometry> geometry, FocusRequester focus, compose::State<bool> hovered,
                       source_location source) -> Element;
}
