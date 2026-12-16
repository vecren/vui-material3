export module vui.material3:components.navigation.toolbar;
import :components.buttons.button_group;
import :components.buttons.icon_button;
import :components.popups.dropdown_menu;
import :components.navigation.top_app_bar_scroll;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class ToolbarColor { Standard,
                          Vibrant };
enum class ToolbarOrientation { Horizontal,
                                Vertical };
enum class ToolbarActionPosition { Start,
                                   End };

struct ToolbarScope {
    Color container, content, primary_action, on_primary_action;
    friend auto operator==(const ToolbarScope &, const ToolbarScope &) -> bool = default;
};
using ToolbarContent = ContentFor<const ToolbarScope &>;

struct ToolbarOptions {
    ToolbarColor color { ToolbarColor::Standard };
    ToolbarOrientation orientation { ToolbarOrientation::Horizontal };
    ToolbarActionPosition action_position { ToolbarActionPosition::End };
    Insets insets;
    // A collapsed floating toolbar keeps its main content or, when present, only its floating action.
    bool expanded { true }, right_to_left {};
};

// Place around the window or modal body to keep toolbar menus outside clipped rows.
struct [[pmacro::derive("rstd::Clone")]] ToolbarHostArgs {
    compose::Content content;
};

[[vui::compose]]
auto toolbar_host(ToolbarHostArgs args) -> Element;

struct ToolbarActionArgs {
    compose::Key key;
    String label;
    ButtonSlot icon;
    ClickAction on_click;
    bool enabled { true };
    IconButtonVariant variant { IconButtonVariant::Standard };
    Option<bool> checked;
    // A selected menu entry can open a panel without toggling the toolbar button.
    Option<bool> selected;
    OptionalButtonSlot menu_icon;
    Option<TooltipOptions> tooltip;
    DismissOrder dismiss_order { DismissOrder::AfterAction };
    Scalar preferred_width {}, weight {};
};

auto toolbar_action(ToolbarActionArgs args) -> ButtonGroupItem;

struct [[pmacro::derive("rstd::Clone")]] ToolbarActionsArgs {
    compose::Key key;
    Vec<ButtonGroupItem> actions;
    bool right_to_left { false };
    compose::OptionalContentFor<ClickAction> overflow_indicator;
    Option<String> overflow_label;
    Index max_item_count { ~Index {} };
};

[[vui::compose]]
auto toolbar_actions(ToolbarActionsArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] ToolbarArgs {
    ToolbarOptions options;
    compose::OptionalContentFor<const ToolbarScope &> leading;
    compose::OptionalContentFor<const ToolbarScope &> trailing;
    compose::OptionalContentFor<const ToolbarScope &> floating_action;
    ToolbarContent content;
};

[[vui::compose]]
auto docked_toolbar(ToolbarArgs args) -> Element;

[[vui::compose]]
auto floating_toolbar(ToolbarArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] FloatingToolbarScrollArgs {
    compose::NodeRef scrolling;
    TopAppBarScrollState scroll;
    compose::Action<void(bool)> on_expanded_change;
    Scalar collapse_distance { 64 };
    Element content;
};

[[vui::compose]]
auto with_floating_toolbar_scroll(FloatingToolbarScrollArgs args) -> Element;
}
