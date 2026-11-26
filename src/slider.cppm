export module vui.material3:slider;
import :theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
struct SliderStyle {
    Color active, inactive, thumb, focus;
    Scalar length{200}, thickness{8}, thumb_size{20};
    ShapeSpec active_shape, inactive_shape, thumb_shape;

    friend auto operator==(const SliderStyle &, const SliderStyle &) -> bool = default;
};

struct SliderSlots {
    Option<Element> track, thumb;
};

struct SliderOptions {
    vui::SliderOptions input;
    Option<SliderStyle> style;
    SliderSlots slots;
    Option<NodeRef> reference;
};

using ValueAction = Action<void(Scalar)>;

auto slider_style(const Theme &theme) -> SliderStyle;
auto slider(ref<str> label, Scalar value, ValueAction changed, SliderOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
}
