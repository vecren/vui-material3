export module vui.material3:button;
import :theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class ButtonVariant { Filled, Outlined, FilledTonal, Text, Elevated };

struct ButtonElevation {
    Scalar normal{}, pressed{}, focused{}, hovered{}, disabled{};

    friend auto operator==(const ButtonElevation &, const ButtonElevation &) -> bool = default;
};

struct ButtonStyle {
    Color container, content, outline, focus, disabled_container, disabled_content;
    Scalar radius{24};
    Insets content_padding{24, 8, 24, 8};
    Scalar outline_width{1};
    Option<Color> disabled_outline;
    ButtonElevation elevation;
    Color shadow_color{0, 0, 0, .24f};

    friend auto operator==(const ButtonStyle &, const ButtonStyle &) -> bool = default;
};

struct ButtonOptions {
    ButtonVariant variant{ButtonVariant::Filled};
    bool enabled{true};
    Option<ButtonStyle> style;
};

using ClickAction = Action<void()>;
using ButtonContent = Action<Element(Color)>;

auto button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled) -> ButtonStyle;
auto button(Element content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto button(ButtonContent content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto button(ref<str> label, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
}
