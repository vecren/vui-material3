export module vui.material3:components.navigation.toolbar;
import :components.buttons.button_group;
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

struct ToolbarSlots {
    ToolbarContent content;
    Option<ToolbarContent> leading, trailing, floating_action;

    auto clone() const -> ToolbarSlots {
        const auto copy = [](const Option<ToolbarContent> &slot) {
            return slot ? Some(ToolbarContent(*slot)) : None<ToolbarContent>();
        };
        return { content, copy(leading), copy(trailing), copy(floating_action) };
    }
};

struct ToolbarOptions {
    ToolbarColor color { ToolbarColor::Standard };
    ToolbarOrientation orientation { ToolbarOrientation::Horizontal };
    ToolbarActionPosition action_position { ToolbarActionPosition::End };
    Insets insets;
    // A collapsed floating toolbar keeps its main content or, when present, only its floating action.
    bool expanded { true }, right_to_left {};
};

// Place around the window or modal body to keep toolbar menus outside clipped rows.
[[vui::compose]]
auto toolbar_host(compose::Content body, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto toolbar_actions(compose::Key key, Vec<ButtonGroupItem> actions, bool right_to_left = false,
                     source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto docked_toolbar(ToolbarSlots slots, ToolbarOptions options = {},
                    source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto floating_toolbar(ToolbarSlots slots, ToolbarOptions options = {},
                      source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto with_floating_toolbar_scroll(Element content, compose::NodeRef scrolling, TopAppBarScrollState scroll,
                                  compose::Action<void(bool)> expanded, Scalar collapse_distance = 64,
                                  source_location source = source_location::current()) -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::ToolbarSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::ToolbarSlots> {
    auto clone() const -> vui::material3::ToolbarSlots { return self().clone(); }
};
