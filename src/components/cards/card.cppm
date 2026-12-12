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
    friend auto operator==(const CardColors &, const CardColors &) -> bool = default;
};

struct CardElevation {
    Scalar resting {}, pressed {}, focused {}, hovered {}, dragged {}, disabled {};
    friend auto operator==(const CardElevation &, const CardElevation &) -> bool = default;
};

struct CardBorder {
    Color color, disabled_color;
    Scalar width { 1 };
    friend auto operator==(const CardBorder &, const CardBorder &) -> bool = default;
};

struct CardStyle {
    CardColors colors;
    ShapeSpec shape;
    CardElevation elevation;
    Option<CardBorder> border;
    friend auto operator==(const CardStyle &, const CardStyle &) -> bool = default;
};

struct CardContentScope {
    Color color;
    bool enabled;
    Option<bool> checked;
};

using CardContent = ContentFor<const CardContentScope &>;

auto card_style(const Theme &theme, CardVariant variant = CardVariant::Filled) -> CardStyle;

struct CardArgs {
    compose::OptionalAction<void()> on_click;
    bool enabled { true };
    CardVariant variant { CardVariant::Filled };
    bool right_to_left {}, dragged {}, show_checked_icon { true };
    Option<CardStyle> style;
    CardContent content;
    friend auto operator==(const CardArgs &, const CardArgs &) -> bool = default;
};

struct ToggleableCardArgs {
    bool checked;
    Action<void(bool)> on_change;
    bool enabled { true };
    CardVariant variant { CardVariant::Filled };
    bool right_to_left {}, dragged {}, show_checked_icon { true };
    Option<CardStyle> style;
    CardContent content;
    friend auto operator==(const ToggleableCardArgs &, const ToggleableCardArgs &) -> bool = default;
};

[[vui::compose]]
auto card(CardArgs args) -> Element;
[[vui::compose]]
auto toggleable_card(ToggleableCardArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::CardArgs> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ToggleableCardArgs> = true;
