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

struct ScaffoldBodyScope {
    Insets padding;

    auto pad(Element body, source_location source = source_location::current()) const -> Element;
    friend auto operator==(const ScaffoldBodyScope &, const ScaffoldBodyScope &) -> bool = default;
};

struct ScaffoldSlots {
    ContentFor<const ScaffoldBodyScope &> body;
    Option<Element> top_bar, bottom_bar, floating_action, snackbar;

    auto clone() const -> ScaffoldSlots {
        const auto copy = [](const Option<Element> &child) {
            return child ? Some(Element(*child)) : None<Element>();
        };
        return { body, copy(top_bar), copy(bottom_bar), copy(floating_action), copy(snackbar) };
    }
};

struct ScaffoldOptions {
    // Physical window insets left after any ancestor's layout. Supplied bars handle their own top or bottom insets.
    Insets content_insets;
    Option<Color> container_color;
    FabPosition fab_position { FabPosition::End };
    bool right_to_left {};
    Scalar floating_margin { 16 };
};

[[vui::compose]]
auto scaffold(ScaffoldSlots slots, ScaffoldOptions options = {}, source_location source = source_location::current())
    -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::ScaffoldSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::ScaffoldSlots> {
    auto clone() const -> vui::material3::ScaffoldSlots { return self().clone(); }
};
