export module vui.material3:floating_action_button;
import :button;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class FloatingActionButtonSize { Small, Regular, Medium, Large };
enum class FloatingActionButtonColor {
    PrimaryContainer, Primary, SecondaryContainer, Secondary, TertiaryContainer, Tertiary
};

struct FloatingActionButtonOptions {
    FloatingActionButtonSize size{FloatingActionButtonSize::Regular};
    FloatingActionButtonColor color{FloatingActionButtonColor::PrimaryContainer};
    bool enabled{true}, right_to_left{};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
};

auto floating_action_button(ref<str> label, ButtonSlot content, ClickAction clicked,
                            FloatingActionButtonOptions options = {},
                            source_location source = source_location::current()) -> ComposeResult<Element>;
auto extended_floating_action_button(ButtonSlots slots, ClickAction clicked, bool expanded = true,
                                     FloatingActionButtonOptions options = {},
                                     source_location source = source_location::current()) -> ComposeResult<Element>;

struct ToggleFloatingActionButtonScope {
    ButtonContentScope content;
    Scalar checked_progress;
};

using ToggleFloatingActionButtonSlot = Action<Element(const ToggleFloatingActionButtonScope &)>;

struct ToggleFloatingActionButtonOptions {
    FloatingActionButtonOptions button;
    Option<Color> checked_container_color, checked_content_color;
    Option<Scalar> checked_size, checked_corner_radius, checked_icon_size;
    Alignment horizontal{Alignment::End}, vertical{Alignment::Start};
};

auto toggle_floating_action_button(ref<str> label, bool checked, Action<void(bool)> changed,
                                   ToggleFloatingActionButtonSlot content,
                                   ToggleFloatingActionButtonOptions options = {},
                                   source_location source = source_location::current()) -> ComposeResult<Element>;

struct FloatingActionButtonMenuItemOptions {
    FloatingActionButtonColor color{FloatingActionButtonColor::PrimaryContainer};
    bool enabled{true}, right_to_left{};
    Option<Color> container_color, content_color;
    Option<ShapeSpec> shape;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
};

auto floating_action_button_menu_item(ButtonSlots slots, ClickAction clicked,
                                      FloatingActionButtonMenuItemOptions options = {},
                                      source_location source = source_location::current()) -> ComposeResult<Element>;

struct FloatingActionButtonMenuOptions {
    Alignment horizontal{Alignment::End};
    Option<Scalar> max_items_height;
};

auto floating_action_button_menu(Element trigger, bool expanded, ClickAction dismiss, Vec<Element> items,
                                 FloatingActionButtonMenuOptions options = {},
                                 source_location source = source_location::current()) -> ComposeResult<Element>;
}
