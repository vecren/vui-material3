export module vui.material3:components.inputs.scrollbar;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct ScrollbarStyle {
    Color thumb, hovered_thumb, pressed_thumb, dragged_thumb;
    Color track { 0, 0, 0, 0 };
    Scalar thickness { 4 }, minimum_thumb_length { 24 }, maximum_thumb_fraction { .9 };
    Scalar main_axis_inset { 2 }, cross_axis_inset {};
    Serial fade_delay_ns { 400'000'000 }, fade_duration_ns { 250'000'000 };
    Scalar idle_thickness { 4 };
    // Insets the expanded thumb on both sides and centers the idle thumb on the same rail.
    Option<Scalar> thumb_cross_padding;

    auto operator==(const ScrollbarStyle &) const -> bool = default;
};

struct ScrollbarOptions {
    ScrollbarAxis axis { ScrollbarAxis::Vertical };
    bool right_to_left {}, reverse_direction {}, fade { true };
    Option<ScrollbarStyle> style;
};

auto non_interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle;
auto interactive_scrollbar_style(const Theme &theme) -> ScrollbarStyle;

struct ScrollbarArgs {
    Element viewport;
    NodeRef scroll;
    ScrollbarOptions options;
    compose::Modifier modifier;
};

[[vui::compose]]
auto non_interactive_scrollbar(ScrollbarArgs args) -> compose::Element;
[[vui::compose]]
auto interactive_scrollbar(ScrollbarArgs args) -> compose::Element;
}

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::interactive_scrollbar>;
