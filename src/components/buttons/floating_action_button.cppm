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

struct [[pmacro::derive("rstd::Clone")]] FloatingActionButtonOptions {
    FloatingActionButtonSize size { FloatingActionButtonSize::Regular };
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool enabled { true }, right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
};

[[vui::compose]]
auto floating_action_button(String label, ButtonSlot content, ClickAction clicked,
                            FloatingActionButtonOptions options = {},
                            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto extended_floating_action_button(ButtonSlots slots, ClickAction clicked, bool expanded = true,
                                     FloatingActionButtonOptions options = {},
                                     source_location source = source_location::current()) -> Element;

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

[[vui::compose]]
auto animate_floating_action_button(bool visible, Element button, FloatingActionButtonVisibilityOptions options = {},
                                    source_location source = source_location::current()) -> Element;

struct ToggleFloatingActionButtonScope {
    ButtonContentScope content;
    Scalar checked_progress;
};

using ToggleFloatingActionButtonSlot = compose::ContentFor<const ToggleFloatingActionButtonScope &>;

struct [[pmacro::derive("rstd::Clone")]] ToggleFloatingActionButtonOptions {
    FloatingActionButtonOptions button;
    Option<Color> checked_container_color, checked_content_color;
    Option<Scalar> checked_size, checked_corner_radius, checked_icon_size;
    Alignment horizontal { Alignment::End }, vertical { Alignment::Start };
};

[[vui::compose]]
auto toggle_floating_action_button(String label, bool checked, Action<void(bool)> changed,
                                   ToggleFloatingActionButtonSlot content,
                                   ToggleFloatingActionButtonOptions options = {},
                                   source_location source = source_location::current()) -> Element;

struct [[pmacro::derive("rstd::Clone")]] FloatingActionButtonMenuItemOptions {
    FloatingActionButtonColor color { FloatingActionButtonColor::PrimaryContainer };
    bool enabled { true }, right_to_left {};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
};

[[vui::compose]]
auto floating_action_button_menu_item(ButtonSlots slots, ClickAction clicked,
                                      FloatingActionButtonMenuItemOptions options = {},
                                      source_location source = source_location::current()) -> Element;

struct FloatingActionButtonMenuOptions {
    Alignment horizontal { Alignment::End };
    Option<Scalar> max_items_height;
};

[[vui::compose]]
auto floating_action_button_menu(Element trigger, bool expanded, ClickAction dismiss, Vec<Element> items,
                                 FloatingActionButtonMenuOptions options = {},
                                 source_location source = source_location::current()) -> Element;
}
