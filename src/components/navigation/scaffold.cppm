export module vui.material3:components.navigation.scaffold;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class FabPosition { Start,
                         Center,
                         End,
                         EndOverlay };

struct ScaffoldScope {
    Insets content_padding;

    auto pad(Element body, source_location source = source_location::current()) const -> Element;
    friend auto operator==(const ScaffoldScope &, const ScaffoldScope &) -> bool = default;
};

struct ScaffoldOptions {
    // Physical window insets left after any ancestor's layout. Supplied bars handle their own top or bottom insets.
    Insets content_insets;
    Option<Color> container_color;
    FabPosition fab_position { FabPosition::End };
    bool right_to_left {};
    Scalar floating_margin { 16 };
};

struct [[pmacro::derive("rstd::Clone")]] ScaffoldArgs {
    ScaffoldOptions options;
    compose::OptionalContent top_bar;
    compose::OptionalContent bottom_bar;
    compose::OptionalContent floating_action;
    compose::OptionalContent snackbar;
    ContentFor<const ScaffoldScope &> content;
};

[[vui::compose]]
auto scaffold(ScaffoldArgs args) -> Element;
}
