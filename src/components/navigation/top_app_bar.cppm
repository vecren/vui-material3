export module vui.material3:components.navigation.top_app_bar;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class TopAppBarVariant { Small, Medium, Large, MediumFlexible, LargeFlexible, Search };
enum class TopAppBarAlignment { Start, Center };

struct [[pmacro::derive("rstd::Clone")]] TopAppBarSlots {
    String title{}, subtitle{};
    Option<ButtonSlot> navigation, actions;
    // Custom titles and subtitles can be composed in both rows of a collapsible bar.
    Option<ButtonSlot> title_content, subtitle_content;
    // The search slot supplies its own activation and focus behavior.
    Option<ButtonSlot> search_content;
};

struct TopAppBarOptions {
    TopAppBarVariant variant{TopAppBarVariant::Small};
    TopAppBarAlignment alignment{TopAppBarAlignment::Start};
    Insets insets;
    Option<Scalar> collapsed_height, expanded_height;
    Scalar collapse_fraction{}, overlap_fraction{};
    bool right_to_left{};
    Option<Color> container_color, scrolled_container_color;
    Option<Color> navigation_color, action_color, title_color, subtitle_color;
    Option<Color> search_container_color, scrolled_search_container_color, search_content_color;
};

// Preferred heights include the supplied insets. Flexible expanded rows can grow to fit their content.
auto top_app_bar_collapsed_height(TopAppBarOptions options = {}) -> Scalar;
auto top_app_bar_expanded_height(TopAppBarOptions options = {}, bool has_subtitle = false) -> Scalar;
auto top_app_bar_container_color(const ColorScheme &scheme, Scalar scroll_fraction, Option<Color> flat = {},
                                 Option<Color> scrolled = {}) -> Color;
[[vui::compose]]
auto top_app_bar(TopAppBarSlots slots, TopAppBarOptions options = {},
                 source_location source = source_location::current()) -> ComposeResult<Element>;
}
