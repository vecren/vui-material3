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
};

struct IconButtonMetrics {
    Size container;
    Scalar icon_size, outline_width;
    Insets content_padding;
    IconButtonShapes shapes;
};

struct [[pmacro::derive("rstd::Clone")]] IconButtonOptions {
    IconButtonVariant variant { IconButtonVariant::Standard };
    bool enabled { true };
    ButtonSize size { ButtonSize::Small };
    IconButtonWidth width { IconButtonWidth::Uniform };
    IconButtonShape shape { IconButtonShape::Round };
    Option<ButtonStyle> style, checked_style;
    Option<IconButtonShapes> shapes;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication { .focus = ButtonFocusIndication::InsetRing };
    bool right_to_left {};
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
auto icon_button(String label, ButtonSlot content, ClickAction clicked, IconButtonOptions options = {},
                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto icon_button(String label, ButtonSlot content, ClickResultAction clicked, IconButtonOptions options = {},
                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto icon_toggle_button(String label, ButtonSlot content, bool checked, Action<void(bool)> on_change,
                        IconButtonOptions options = {}, source_location source = source_location::current()) -> Element;
}
