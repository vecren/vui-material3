export module vui.material3:components.buttons.icon_button;
export import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Action;

export namespace vui::material3 {
enum class IconButtonVariant { Standard,
                               Filled,
                               FilledTonal,
                               Outlined };
enum class IconButtonWidth { Narrow,
                             Uniform,
                             Wide };
enum class IconButtonShape { Round,
                             Square };

struct IconButtonShapes {
    ButtonShape normal, pressed, checked;
    friend auto operator==(const IconButtonShapes &, const IconButtonShapes &) -> bool = default;
};

struct IconButtonMetrics {
    Size container;
    Scalar icon_size, outline_width;
    Insets content_padding;
    IconButtonShapes shapes;
};

struct [[pmacro::derive("rstd::Clone")]] IconButtonArgs {
    String label;
    ClickResultAction on_click;
    bool enabled { true };
    IconButtonVariant variant { IconButtonVariant::Standard };
    ButtonSize size { ButtonSize::Small };
    IconButtonWidth width { IconButtonWidth::Uniform };
    IconButtonShape shape { IconButtonShape::Round };
    Option<ButtonStyle> style, checked_style;
    Option<IconButtonShapes> shapes;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication { .focus = ButtonFocusIndication::InsetRing };
    bool right_to_left {};
    compose::Modifier modifier;
    Option<compose::NodeRef> reference;
    Option<compose::FocusRequester> focus_requester;
    Option<TooltipOptions> tooltip;
    ButtonSlot content;

    friend auto operator==(const IconButtonArgs &, const IconButtonArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] IconToggleButtonArgs {
    String label;
    bool checked;
    Action<void(bool)> on_change;
    bool enabled { true };
    IconButtonVariant variant { IconButtonVariant::Standard };
    ButtonSize size { ButtonSize::Small };
    IconButtonWidth width { IconButtonWidth::Uniform };
    IconButtonShape shape { IconButtonShape::Round };
    Option<ButtonStyle> style, checked_style;
    Option<IconButtonShapes> shapes;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication { .focus = ButtonFocusIndication::InsetRing };
    bool right_to_left {};
    compose::Modifier modifier;
    Option<compose::NodeRef> reference;
    Option<compose::FocusRequester> focus_requester;
    Option<TooltipOptions> tooltip;
    ButtonSlot content;

    friend auto operator==(const IconToggleButtonArgs &, const IconToggleButtonArgs &) -> bool = default;
};

auto icon_button_metrics(const Theme &theme, ButtonSize size = ButtonSize::Small,
                         IconButtonWidth width = IconButtonWidth::Uniform,
                         IconButtonShape shape = IconButtonShape::Round) -> IconButtonMetrics;
auto icon_button_style(const Theme &theme, IconButtonVariant variant = IconButtonVariant::Standard,
                       ButtonSize size = ButtonSize::Small, IconButtonWidth width = IconButtonWidth::Uniform)
    -> ButtonStyle;
auto icon_toggle_button_style(const Theme &theme, IconButtonVariant variant, bool checked,
                              ButtonSize size = ButtonSize::Small, IconButtonWidth width = IconButtonWidth::Uniform)
    -> ButtonStyle;

[[vui::compose]]
auto icon_button(IconButtonArgs args) -> Element;
[[vui::compose]]
auto icon_toggle_button(IconToggleButtonArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::IconButtonArgs> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::IconToggleButtonArgs> = true;

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::icon_button>;
