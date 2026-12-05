module;
#include <rstd/enum.hpp>

export module vui.material3:components.buttons.floating_action_button;
import :components.buttons.button;
import :components.options;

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

struct FloatingActionButtonRequired {
    String label;
    ClickAction on_click;
    ButtonSlot content;
};

class FloatingActionButtonArg {
    RSTD_ENUM(FloatingActionButtonArg,
              (Enabled, (bool value;)),
              (Size, (FloatingActionButtonSize value;)),
              (ColorVariant, (FloatingActionButtonColor value;)),
              (ContainerColor, (Color value;)),
              (ContentColor, (Color value;)),
              (Shape, (ShapeSpec value;)),
              (Elevation, (ButtonElevation value;)),
              (InteractionSource, (ButtonInteractionSource value;)),
              (Indication, (ButtonIndication value;)),
              (RightToLeft, (bool value;)),
              (Modifier, (compose::Modifier value;)))

    FloatingActionButtonArg(option::EnabledArg option) : FloatingActionButtonArg(Enabled(option.value)) {}
    FloatingActionButtonArg(option::RightToLeftArg option) : FloatingActionButtonArg(RightToLeft(option.value)) {}
    FloatingActionButtonArg(option::ModifierArg option) : FloatingActionButtonArg(Modifier(rstd::move(option.value))) {}
};

namespace fab_option {
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, FloatingActionButtonSize> size { FloatingActionButtonArg::Size<FloatingActionButtonSize> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, FloatingActionButtonColor> color { FloatingActionButtonArg::ColorVariant<FloatingActionButtonColor> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, Color> container_color { FloatingActionButtonArg::ContainerColor<Color> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, Color> content_color { FloatingActionButtonArg::ContentColor<Color> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, ShapeSpec> shape { FloatingActionButtonArg::Shape<ShapeSpec> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, ButtonElevation> elevation { FloatingActionButtonArg::Elevation<ButtonElevation> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, ButtonInteractionSource> interaction_source { FloatingActionButtonArg::InteractionSource<ButtonInteractionSource> };
inline constexpr detail::ValueKeyword<FloatingActionButtonArg, ButtonIndication> indication { FloatingActionButtonArg::Indication<ButtonIndication> };
}

struct ExtendedFloatingActionButtonRequired {
    String label;
    ClickAction on_click;
};

class ExtendedFloatingActionButtonArg {
    RSTD_ENUM(ExtendedFloatingActionButtonArg,
              (Common, (FloatingActionButtonArg value;)),
              (Expanded, (bool value;)),
              (Leading, (ButtonSlot value;)),
              (Trailing, (ButtonSlot value;)),
              (Content, (ButtonSlot value;)))

    ExtendedFloatingActionButtonArg(FloatingActionButtonArg value)
        : ExtendedFloatingActionButtonArg(Common(rstd::move(value))) {}
    ExtendedFloatingActionButtonArg(option::EnabledArg value) : ExtendedFloatingActionButtonArg(FloatingActionButtonArg(value)) {}
    ExtendedFloatingActionButtonArg(option::RightToLeftArg value) : ExtendedFloatingActionButtonArg(FloatingActionButtonArg(value)) {}
    ExtendedFloatingActionButtonArg(option::ModifierArg value) : ExtendedFloatingActionButtonArg(FloatingActionButtonArg(rstd::move(value))) {}
};

namespace fab_option {
inline constexpr detail::ValueKeyword<ExtendedFloatingActionButtonArg, bool> expanded { ExtendedFloatingActionButtonArg::Expanded<bool> };
inline constexpr detail::SlotKeyword<ExtendedFloatingActionButtonArg, const ButtonContentScope &> leading { ExtendedFloatingActionButtonArg::Leading<ButtonSlot> };
inline constexpr detail::SlotKeyword<ExtendedFloatingActionButtonArg, const ButtonContentScope &> trailing { ExtendedFloatingActionButtonArg::Trailing<ButtonSlot> };
inline constexpr detail::SlotKeyword<ExtendedFloatingActionButtonArg, const ButtonContentScope &> content { ExtendedFloatingActionButtonArg::Content<ButtonSlot> };
}

auto floating_action_button(FloatingActionButtonRequired required, rstd::initializer_list<FloatingActionButtonArg> options = {},
                            source_location source = source_location::current()) -> Element;
auto extended_floating_action_button(ExtendedFloatingActionButtonRequired required,
                                     rstd::initializer_list<ExtendedFloatingActionButtonArg> options = {},
                                     source_location source = source_location::current()) -> Element;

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

struct ToggleFloatingActionButtonRequired {
    String label;
    bool checked;
    Action<void(bool)> on_change;
    ToggleFloatingActionButtonSlot content;
};

class ToggleFloatingActionButtonArg {
    RSTD_ENUM(ToggleFloatingActionButtonArg,
              (Common, (FloatingActionButtonArg value;)),
              (CheckedContainerColor, (Color value;)),
              (CheckedContentColor, (Color value;)),
              (CheckedSize, (Scalar value;)),
              (CheckedCornerRadius, (Scalar value;)),
              (CheckedIconSize, (Scalar value;)),
              (Horizontal, (Alignment value;)),
              (Vertical, (Alignment value;)))

    ToggleFloatingActionButtonArg(FloatingActionButtonArg value)
        : ToggleFloatingActionButtonArg(Common(rstd::move(value))) {}
    ToggleFloatingActionButtonArg(option::EnabledArg value) : ToggleFloatingActionButtonArg(FloatingActionButtonArg(value)) {}
    ToggleFloatingActionButtonArg(option::RightToLeftArg value) : ToggleFloatingActionButtonArg(FloatingActionButtonArg(value)) {}
    ToggleFloatingActionButtonArg(option::ModifierArg value) : ToggleFloatingActionButtonArg(FloatingActionButtonArg(rstd::move(value))) {}
};

namespace fab_option {
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Color> checked_container_color { ToggleFloatingActionButtonArg::CheckedContainerColor<Color> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Color> checked_content_color { ToggleFloatingActionButtonArg::CheckedContentColor<Color> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Scalar> checked_size { ToggleFloatingActionButtonArg::CheckedSize<Scalar> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Scalar> checked_corner_radius { ToggleFloatingActionButtonArg::CheckedCornerRadius<Scalar> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Scalar> checked_icon_size { ToggleFloatingActionButtonArg::CheckedIconSize<Scalar> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Alignment> horizontal { ToggleFloatingActionButtonArg::Horizontal<Alignment> };
inline constexpr detail::ValueKeyword<ToggleFloatingActionButtonArg, Alignment> vertical { ToggleFloatingActionButtonArg::Vertical<Alignment> };
}

auto toggle_floating_action_button(ToggleFloatingActionButtonRequired required,
                                   rstd::initializer_list<ToggleFloatingActionButtonArg> options = {},
                                   source_location source = source_location::current()) -> Element;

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
