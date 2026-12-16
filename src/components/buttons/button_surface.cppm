module vui.material3:components.buttons.button_surface;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Element;

namespace vui::material3 {
[[vui::compose]]
auto button_tooltip(const String &label, TooltipOptions options, bool right_to_left) -> compose::Modifier;

auto state_layer_color(Color background, Color content, float opacity) -> Color;
auto compose_button_slot(const ButtonSlot &slot, ref<str> key, const ButtonContentScope &scope) -> Element;
auto button_content(ButtonSlots slots, const ButtonContentScope &scope, bool right_to_left) -> Element;

struct ButtonWidthReveal {
    Scalar fraction { 1 };
    Alignment alignment { Alignment::End };

    auto operator==(const ButtonWidthReveal &) const -> bool = default;
};

struct ButtonSelectionMotion {
    SpringSpec spatial, effects;

    auto operator==(const ButtonSelectionMotion &) const -> bool = default;
};

struct ButtonSelectionLabel {
    compose::NodeRef node;
    Scalar top_adjustment;

    auto operator==(const ButtonSelectionLabel &other) const -> bool {
        return top_adjustment == other.top_adjustment && node.link().get() == other.node.link().get();
    }
};

struct ButtonContentFrame {
    Option<Scalar> width, height;
    Alignment vertical_content_alignment { Alignment::Center };
    // When set, selection drives the container fill apart from the interaction shape.
    Option<bool> selected;
    Option<ButtonSelectionMotion> selection_motion;

    auto operator==(const ButtonContentFrame &) const -> bool = default;
};

struct ButtonSurfaceOptions {
    bool enabled { true };
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool right_to_left {};
};

struct ButtonSurfaceSpec {
    ButtonStyle style;
    ButtonShapes shapes;
    MotionScheme motion;
    bool animate_configuration { true };
    Option<Scalar> resting_z_index;
    Option<ButtonWidthReveal> width_reveal;
    Option<ButtonContentFrame> content_frame;
    Option<ButtonSelectionLabel> selection_label;

    auto copy() const -> ButtonSurfaceSpec;
    auto operator==(const ButtonSurfaceSpec &) const -> bool = default;
};

auto button_surface(Element content, ClickAction clicked, ButtonSurfaceSpec spec, const ButtonSurfaceOptions &options,
                    source_location source, Alignment content_alignment = Alignment::Center,
                    bool activation_enabled = true) -> Element;
auto button_surface(Element content, ClickResultAction clicked, ButtonSurfaceSpec spec, const ButtonSurfaceOptions &options,
                    source_location source, Alignment content_alignment = Alignment::Center,
                    bool activation_enabled = true) -> Element;

auto button_surface(Element content, ClickAction clicked, ButtonStyle style, ButtonShapes shapes, MotionScheme motion,
                    const ButtonSurfaceOptions &options, source_location source, bool animate_configuration = true,
                    Option<Scalar> resting_z_index = {}, Option<ButtonWidthReveal> width_reveal = {},
                    Alignment content_alignment = Alignment::Center, Option<ButtonContentFrame> content_frame = {},
                    Option<ButtonSelectionLabel> selection_label = {})
    -> Element;

auto container_surface(Element content, Option<ClickAction> clicked, ButtonStyle style, ShapeSpec shape,
                       MotionScheme motion, const ButtonSurfaceOptions &options, Option<Scalar> elevation_override,
                       source_location source, bool focus_on_press = false) -> Element;
}
