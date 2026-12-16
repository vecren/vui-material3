export module vui.material3:components.inputs.slider;
import :styles.theme;
import :icons.vector_icons;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class SliderVariant { Expressive,
                           Legacy };
enum class SliderSize { ExtraSmall,
                        Small,
                        Medium,
                        Large,
                        ExtraLarge };
enum class SliderLabelVisibility { Default,
                                   Automatic,
                                   Always,
                                   Never,
                                   Floating };

struct SliderStyle {
    Color active, inactive, thumb;
    Color focus { 0, 0, 0, 0 };
    Scalar length { 200 }, thickness { 8 }, thumb_size { 20 };
    ShapeSpec active_shape, inactive_shape, thumb_shape;
    Option<Scalar> thumb_height, pressed_thumb_size;
    Scalar gap {}, inner_corner {}, stop_size {}, stop_inset {}, tick_size {};
    Color active_stop, inactive_stop;
    bool inactive_ticks { true };
    // The minimum hit extent perpendicular to the track.
    Scalar minimum_interactive_size { Theme::default_minimum_interactive_size };
    Color thumb_outline { 0, 0, 0, 0 };
    Scalar thumb_outline_width {};

    friend auto operator==(const SliderStyle &, const SliderStyle &) -> bool = default;
};

struct SliderTrackIcon {
    VectorIcon icon;
    Color color;
    Scalar size { 24 }, padding { 10 };
};

struct SliderTrackScope {
    SliderStyle style;
    vui::SliderOptions input;
    // Single sliders expose the minimum and current value.
    SliderRange values;
    bool range {}, centered {}, enabled { true };
};

struct SliderThumbScope {
    SliderStyle style;
    vui::SliderOptions input;
    Scalar value;
    bool enabled { true };
};

using SliderTrackContent = compose::ContentFor<const SliderTrackScope &>;
using SliderThumbContent = compose::ContentFor<const SliderThumbScope &>;

using ValueAction = Action<void(Scalar)>;
using RangeValueAction = Action<void(SliderRange)>;

struct [[pmacro::derive("rstd::Clone")]] SliderArgs {
    String label;
    Scalar value {};
    ValueAction on_change;
    vui::SliderOptions input;
    Option<SliderStyle> style;
    Option<NodeRef> reference;
    SliderVariant variant { SliderVariant::Expressive };
    SliderLabelVisibility label_visibility { SliderLabelVisibility::Default };
    compose::OptionalAction<String(Scalar)> format_value;
    bool centered {}, enabled { true };
    compose::SliderInteractionCallbacks interaction;
    Option<SliderTrackIcon> active_start_icon;
    compose::OptionalContentFor<const SliderTrackScope &> track;
    compose::OptionalContentFor<const SliderThumbScope &> thumb;
    compose::Modifier modifier;
};

struct [[pmacro::derive("rstd::Clone")]] RangeSliderArgs {
    String label;
    SliderRange values;
    RangeValueAction on_change;
    vui::SliderOptions input;
    Option<SliderStyle> style;
    Option<NodeRef> reference;
    SliderLabelVisibility label_visibility { SliderLabelVisibility::Default };
    compose::OptionalAction<String(Scalar)> format_value;
    bool enabled { true };
    compose::SliderInteractionCallbacks interaction;
    compose::OptionalContentFor<const SliderTrackScope &> track;
    compose::OptionalContentFor<const SliderThumbScope &> start_thumb, end_thumb;
    compose::Modifier modifier;
};

auto slider_style(const Theme &theme, SliderVariant variant = SliderVariant::Expressive) -> SliderStyle;
auto slider_style(const Theme &theme, SliderSize size) -> SliderStyle;
[[vui::compose]]
auto slider(SliderArgs args) -> compose::Element;
[[vui::compose]]
auto range_slider(RangeSliderArgs args) -> compose::Element;
}
