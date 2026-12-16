export module vui.material3:components.buttons.floating_action_button;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class FloatingActionButtonSize { Small,
                                      Regular,
                                      Medium,
                                      Large };
enum class FloatingActionButtonColor {
    PrimaryContainer,
    Primary,
    SecondaryContainer,
    Secondary,
    TertiaryContainer,
    Tertiary
};

struct [[pmacro::derive("rstd::Clone")]] FloatingActionButtonArgs {
    String label;
    ClickAction on_click;
    bool enabled { true };
    FloatingActionButtonSize size { FloatingActionButtonSize::Regular };
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    compose::Modifier modifier;
    ButtonSlot content;
};

struct [[pmacro::derive("rstd::Clone")]] ExtendedFloatingActionButtonArgs {
    String label;
    ClickAction on_click;
    bool expanded { true };
    bool enabled { true };
    FloatingActionButtonSize size { FloatingActionButtonSize::Regular };
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    compose::Modifier modifier;
    OptionalButtonSlot leading, trailing, content;
};

[[vui::compose]]
auto floating_action_button(FloatingActionButtonArgs args) -> Element;
[[vui::compose]]
auto extended_floating_action_button(ExtendedFloatingActionButtonArgs args) -> Element;

struct FloatingActionButtonVisibilityOptions {
    Scalar hidden_scale { 0.2 };
    Point hidden_offset {};
    // An explicit duration uses linear motion. Zero snaps; unset uses the theme springs.
    Option<Serial> duration_ns;
    Alignment horizontal_origin { Alignment::Center }, vertical_origin { Alignment::Center };
    bool right_to_left {};
    Option<SpringSpec> scale_spring, alpha_spring;

    friend auto operator==(const FloatingActionButtonVisibilityOptions &, const FloatingActionButtonVisibilityOptions &)
        -> bool = default;
};

struct AnimateFloatingActionButtonArgs {
    bool visible;
    Element button;
    FloatingActionButtonVisibilityOptions options;
};

[[vui::compose]]
auto animate_floating_action_button(AnimateFloatingActionButtonArgs args) -> Element;

struct ToggleFloatingActionButtonScope {
    ButtonContentScope content;
    Scalar checked_progress;
};

using ToggleFloatingActionButtonSlot = compose::ContentFor<const ToggleFloatingActionButtonScope &>;

struct [[pmacro::derive("rstd::Clone")]] ToggleFloatingActionButtonArgs {
    String label;
    bool checked;
    Action<void(bool)> on_change;
    bool enabled { true };
    FloatingActionButtonSize size { FloatingActionButtonSize::Regular };
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    Option<Color> checked_container_color, checked_content_color;
    Option<Scalar> checked_size, checked_corner_radius, checked_icon_size;
    Alignment horizontal { Alignment::End }, vertical { Alignment::Start };
    compose::Modifier modifier;
    ToggleFloatingActionButtonSlot content;
};

[[vui::compose]]
auto toggle_floating_action_button(ToggleFloatingActionButtonArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] FloatingActionButtonMenuItemArgs {
    String label;
    ClickAction on_click;
    bool enabled { true };
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    OptionalButtonSlot leading, trailing, content;
};

[[vui::compose]]
auto floating_action_button_menu_item(FloatingActionButtonMenuItemArgs args) -> Element;

struct FloatingActionButtonMenuOptions {
    Alignment horizontal { Alignment::End };
    Option<Scalar> max_items_height;
};

struct FabMenuEntry {
    compose::Key key;
    compose::Content content;
};

struct [[pmacro::derive("rstd::Clone")]] FloatingActionButtonMenuArgs {
    Element trigger;
    bool expanded;
    ClickAction on_dismiss_request;
    // Supply either fixed items by position or keyed entries for a dynamic menu.
    Vec<Element> items;
    Vec<FabMenuEntry> entries;
    FloatingActionButtonMenuOptions options;
};

[[vui::compose]]
auto floating_action_button_menu(FloatingActionButtonMenuArgs args) -> Element;
}
