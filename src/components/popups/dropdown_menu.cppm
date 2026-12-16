export module vui.material3:components.popups.dropdown_menu;
import :components.buttons.button;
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

enum class DismissOrder { BeforeAction,
                          AfterAction };

struct MenuItemScope {
    ClickAction dismiss;
    MenuPosition position;
    bool right_to_left {};

    auto on_select(ClickAction action, DismissOrder order = DismissOrder::AfterAction) const -> ClickAction {
        return [dismiss = dismiss, action = rstd::move(action), order] {
            if (order == DismissOrder::BeforeAction) {
                dismiss();
                action();
            } else {
                action();
                dismiss();
            }
        };
    }

    // Existing button group slots accept only the dismiss action.
    operator ClickAction() const { return dismiss; }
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
    OptionalButtonSlot leading, trailing, content;
    Option<String> supporting_text, trailing_text;
    OptionalButtonSlot selected_leading;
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

// Groups may be emitted as a fragment and are composed while the menu is present.
struct [[pmacro::derive("rstd::Clone")]] DropdownMenuArgs {
    bool expanded {};
    NodeRef anchor;
    Action<void(PopupCloseReason)> on_dismiss_request;
    DropdownMenuOptions options;
    Vec<Element> overlays;
    compose::Content content;
};

[[vui::compose]]
auto dropdown_menu(DropdownMenuArgs args) -> Element;

// Resolve hosted menus against an ancestor that spans the presentation area.
struct [[pmacro::derive("rstd::Clone")]] DropdownMenuHostArgs {
    compose::Content content;
};

[[vui::compose]]
auto dropdown_menu_host(DropdownMenuHostArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] HostedDropdownMenuArgs {
    bool expanded {};
    NodeRef anchor;
    ClickAction on_dismiss_request;
    DropdownMenuOptions options;
    Element body;
    compose::Content content;
};

[[vui::compose]]
auto hosted_dropdown_menu(HostedDropdownMenuArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuGroupArgs {
    Vec<Element> items;
    DropdownMenuGroupOptions options;
};

[[vui::compose]]
auto dropdown_menu_group(DropdownMenuGroupArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuItemArgs {
    String label;
    ClickAction on_click;
    bool enabled { true };
    bool right_to_left {};
    Option<bool> checked;
    Option<bool> selected;
    MenuPosition position;
    Option<ShapeSpec> shape;
    Option<ShapeSpec> selected_shape;
    MenuColorStyle colors { MenuColorStyle::Standard };
    Option<NodeRef> reference;
    Option<compose::FocusRequester> focus_requester;
    Option<Scalar> item_height;
    bool highlighted {};
    Option<String> supporting_text;
    Option<String> trailing_text;
    OptionalButtonSlot leading;
    OptionalButtonSlot trailing;
    OptionalButtonSlot selected_leading;
    OptionalButtonSlot content;
};

[[vui::compose]]
auto dropdown_menu_item(DropdownMenuItemArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] DropdownMenuGroupLabelArgs {
    String label;
    MenuColorStyle colors { MenuColorStyle::Standard };
    bool right_to_left { false };
};

[[vui::compose]]
auto dropdown_menu_group_label(DropdownMenuGroupLabelArgs args) -> Element;

[[vui::compose]]
auto dropdown_menu_divider() -> Element;

struct [[pmacro::derive("rstd::Clone")]] LegacyDropdownMenuArgs {
    NodeRef anchor;
    Vec<Element> items;
    Action<void(PopupCloseReason)> on_dismiss_request;
    LegacyDropdownMenuOptions options;
};

[[vui::compose]]
auto legacy_dropdown_menu(LegacyDropdownMenuArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] LegacyDropdownMenuItemArgs {
    ButtonSlots slots;
    ClickAction on_click;
    LegacyDropdownMenuItemOptions options;
};

[[vui::compose]]
auto legacy_dropdown_menu_item(LegacyDropdownMenuItemArgs args) -> Element;
}

namespace vui::material3 {
[[vui::compose]]
auto legacy_dropdown_menu_content(Vec<Element> items, LegacyDropdownMenuOptions options = {},
                                  source_location source = source_location::current()) -> Element;
}

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::dropdown_menu_item>;
