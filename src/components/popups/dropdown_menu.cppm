module;
#include <rstd/enum.hpp>

export module vui.material3:components.popups.dropdown_menu;
import :components.buttons.button;
import :components.options;
import :components.popups.dropdown_menu_motion;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

export namespace vui::material3 {
enum class MenuAnchorPosition { Below,
                                Above,
                                Left,
                                Right,
                                Start,
                                End };

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuOptions {
    Point offset;
    bool right_to_left {};
    EscapePolicy escape { EscapePolicy::RequestClose };
    OutsidePressPolicy outside_press { OutsidePressPolicy::RequestClose };
    Option<Scalar> max_height;
    // A nonmodal panel placed beside an item in its parent menu's overlays.
    bool submenu {};
    Option<NodeRef> initial_focus;
    MenuAnchorPosition anchor_position { MenuAnchorPosition::Below };
    Option<Scalar> min_width, max_width;
    bool modal { true };
    bool outside_press_anchor_inside {};
    PopupInputOptions input;
    bool match_anchor_width {};
    compose::PopupPresentation presentation { compose::PopupPresentation::Inline };
};

struct MenuPosition {
    Index index {}, count { 1 };
};

enum class MenuColorStyle { Standard,
                            Vibrant };

struct DropdownMenuGroupOptions {
    MenuPosition position;
    Option<ShapeSpec> shape, inactive_shape;
    Option<Color> container_color;
    Option<Scalar> shadow_elevation;
    Option<ButtonBorder> border;
    MenuColorStyle colors { MenuColorStyle::Standard };
    Scalar item_spacing {};
    Option<Scalar> vertical_padding;
};

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuItemSlots {
    String label;
    Option<ButtonSlot> leading, trailing, content;
    Option<String> supporting_text, trailing_text;
    Option<ButtonSlot> selected_leading;
};

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuItemOptions {
    bool enabled { true }, right_to_left {};
    Option<bool> checked, selected;
    MenuPosition position;
    Option<ShapeSpec> shape, selected_shape;
    MenuColorStyle colors { MenuColorStyle::Standard };
    // Targets the interactive item rather than its surrounding inset.
    Option<NodeRef> reference;
    Option<compose::FocusRequester> focus_requester;
    Option<Scalar> item_height;
    bool highlighted {};
};

struct DropdownMenuItemRequired {
    String label;
    ClickAction on_click;
};

class DropdownMenuItemArg {
    RSTD_ENUM(DropdownMenuItemArg,
              (Leading, (ButtonSlot value;)), (Trailing, (ButtonSlot value;)), (Content, (ButtonSlot value;)),
              (SelectedLeading, (ButtonSlot value;)), (SupportingText, (String value;)),
              (TrailingText, (String value;)), (Checked, (bool value;)), (Selected, (bool value;)),
              (Position, (MenuPosition value;)), (Colors, (MenuColorStyle value;)),
              (Enabled, (bool value;)), (RightToLeft, (bool value;)))

    DropdownMenuItemArg(option::EnabledArg option) : DropdownMenuItemArg(Enabled(option.value)) {}
    DropdownMenuItemArg(option::RightToLeftArg option) : DropdownMenuItemArg(RightToLeft(option.value)) {}
};

namespace dropdown_menu_item_option {
inline constexpr detail::SlotKeyword<DropdownMenuItemArg, const ButtonContentScope &> leading {
    DropdownMenuItemArg::Leading<ButtonSlot>
};
inline constexpr detail::SlotKeyword<DropdownMenuItemArg, const ButtonContentScope &> trailing {
    DropdownMenuItemArg::Trailing<ButtonSlot>
};
inline constexpr detail::SlotKeyword<DropdownMenuItemArg, const ButtonContentScope &> content {
    DropdownMenuItemArg::Content<ButtonSlot>
};
inline constexpr detail::SlotKeyword<DropdownMenuItemArg, const ButtonContentScope &> selected_leading {
    DropdownMenuItemArg::SelectedLeading<ButtonSlot>
};
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, String> supporting_text {
    DropdownMenuItemArg::SupportingText<String>
};
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, String> trailing_text {
    DropdownMenuItemArg::TrailingText<String>
};
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, bool> checked { DropdownMenuItemArg::Checked<bool> };
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, bool> selected { DropdownMenuItemArg::Selected<bool> };
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, MenuPosition> position { DropdownMenuItemArg::Position<MenuPosition> };
inline constexpr detail::ValueKeyword<DropdownMenuItemArg, MenuColorStyle> colors { DropdownMenuItemArg::Colors<MenuColorStyle> };
}

auto dropdown_menu_item(DropdownMenuItemRequired required, rstd::initializer_list<DropdownMenuItemArg> arguments = {},
                        source_location source = source_location::current()) -> Element;

struct LegacyDropdownMenuOptions {
    Point offset;
    bool right_to_left {}, align_end {};
    EscapePolicy escape { EscapePolicy::RequestClose };
    OutsidePressPolicy outside_press { OutsidePressPolicy::RequestClose };
    Option<ShapeSpec> shape;
    Option<Color> container_color;
    Option<Scalar> shadow_elevation;
    Option<ButtonBorder> border;
    Option<Scalar> max_height;
};

struct LegacyDropdownMenuItemOptions {
    bool enabled { true }, right_to_left {};
    Option<bool> checked;
};

// Keep the element in its popup host while expanded is false so the exit animation can finish.
[[vui::compose]]
auto dropdown_menu(bool expanded, NodeRef anchor, Vec<Element> groups,
                   Action<void(PopupCloseReason)> on_dismiss_request, DropdownMenuOptions options = {},
                   source_location source = source_location::current()) -> Element;
// Groups may be emitted as a fragment and are composed while the menu is present.
[[vui::compose]]
auto dropdown_menu(bool expanded, NodeRef anchor, compose::Content groups,
                   Action<void(PopupCloseReason)> on_dismiss_request, DropdownMenuOptions options = {},
                   source_location source = source_location::current()) -> Element;
// Resolve hosted menus against an ancestor that spans the presentation area.
[[vui::compose]]
auto dropdown_menu_host(compose::Content body, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto hosted_dropdown_menu(Element body, bool expanded, NodeRef anchor, compose::Content groups,
                          ClickAction dismiss, DropdownMenuOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto dropdown_menu_with_overlays(bool expanded, NodeRef anchor, compose::Content groups, Vec<Element> overlays,
                                 Action<void(PopupCloseReason)> on_dismiss_request, DropdownMenuOptions options = {},
                                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto dropdown_menu_group(Vec<Element> items, DropdownMenuGroupOptions options = {},
                         source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto dropdown_menu_item(DropdownMenuItemSlots slots, ClickAction clicked, DropdownMenuItemOptions options = {},
                        source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto dropdown_menu_group_label(String label, MenuColorStyle colors = MenuColorStyle::Standard,
                               bool right_to_left = false, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto dropdown_menu_divider(source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto legacy_dropdown_menu(NodeRef anchor, Vec<Element> items, Action<void(PopupCloseReason)> on_dismiss_request,
                          LegacyDropdownMenuOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto legacy_dropdown_menu_item(ButtonSlots slots, ClickAction clicked, LegacyDropdownMenuItemOptions options = {},
                               source_location source = source_location::current()) -> Element;
}

namespace vui::material3 {
auto has_dropdown_menu_host() -> bool;
auto legacy_dropdown_menu_content(Vec<Element> items, LegacyDropdownMenuOptions options = {},
                                  source_location source = source_location::current()) -> Element;
}
