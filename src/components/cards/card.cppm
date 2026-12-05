export module vui.material3:components.cards.card;
import :components.buttons.button;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class CardVariant { Filled,
                         Elevated,
                         Outlined };

struct CardColors {
    Color container, content, disabled_container, disabled_content;
};

struct CardElevation {
    Scalar resting {}, pressed {}, focused {}, hovered {}, dragged {}, disabled {};
};

struct CardBorder {
    Color color, disabled_color;
    Scalar width { 1 };
};

struct CardStyle {
    CardColors colors;
    ShapeSpec shape;
    CardElevation elevation;
    Option<CardBorder> border;
};

struct CardOptions {
    CardVariant variant { CardVariant::Filled };
    bool enabled { true }, right_to_left {}, dragged {}, show_checked_icon { true };
    Option<CardStyle> style;
};

struct CardContentScope {
    Color color;
    bool enabled;
    Option<bool> checked;
};

using CardContent = ContentFor<const CardContentScope &>;

auto card_style(const Theme &theme, CardVariant variant = CardVariant::Filled) -> CardStyle;

[[vui::compose]]
auto card(Element content, CardOptions options = {}, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto card(CardContent content, CardOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto card(Element content, ClickAction clicked, CardOptions options = {},
          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto card(CardContent content, ClickAction clicked, CardOptions options = {},
          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto toggleable_card(Element content, bool checked, Action<void(bool)> changed, CardOptions options = {},
                     source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto toggleable_card(CardContent content, bool checked, Action<void(bool)> changed, CardOptions options = {},
                     source_location source = source_location::current()) -> Element;
}
