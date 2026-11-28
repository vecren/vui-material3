export module vui.material3:slider;
import :theme;
import :vector_icons;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class SliderVariant { Expressive, Legacy };
enum class SliderSize { ExtraSmall, Small, Medium, Large, ExtraLarge };
enum class SliderLabelVisibility { Default, Automatic, Always, Never };

struct SliderStyle {
    Color active, inactive, thumb;
    Color focus{0, 0, 0, 0};
    Scalar length{200}, thickness{8}, thumb_size{20};
    ShapeSpec active_shape, inactive_shape, thumb_shape;
    Option<Scalar> thumb_height, pressed_thumb_size;
    Scalar gap{}, inner_corner{}, stop_size{}, stop_inset{}, tick_size{};
    Color active_stop, inactive_stop;
    bool inactive_ticks{true};

    friend auto operator==(const SliderStyle &, const SliderStyle &) -> bool = default;
};

struct SliderTrackIcon {
    VectorIcon icon;
    Color color;
    Scalar size{24}, padding{10};
};

struct SliderSlots {
    Option<Element> track, thumb;
    Option<SliderTrackIcon> active_start_icon;
};

struct SliderOptions {
    vui::SliderOptions input;
    Option<SliderStyle> style;
    SliderSlots slots;
    Option<NodeRef> reference;
    SliderVariant variant{SliderVariant::Expressive};
    SliderLabelVisibility label_visibility{SliderLabelVisibility::Default};
    Option<Action<String(Scalar)>> format_value;
    bool centered{}, enabled{true};
};

struct RangeSliderSlots {
    Option<Element> track, start_thumb, end_thumb;
};

struct RangeSliderOptions {
    vui::SliderOptions input;
    Option<SliderStyle> style;
    RangeSliderSlots slots;
    Option<NodeRef> reference;
    bool enabled{true};
};

using ValueAction = Action<void(Scalar)>;
using RangeValueAction = Action<void(SliderRange)>;

auto slider_style(const Theme &theme, SliderVariant variant = SliderVariant::Expressive) -> SliderStyle;
auto slider_style(const Theme &theme, SliderSize size) -> SliderStyle;
auto slider(ref<str> label, Scalar value, ValueAction changed, SliderOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto range_slider(ref<str> label, SliderRange values, RangeValueAction changed, RangeSliderOptions options = {},
                  source_location source = source_location::current()) -> ComposeResult<Element>;
}
