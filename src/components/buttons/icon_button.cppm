module;
#include <rstd/enum.hpp>

export module vui.material3:components.buttons.icon_button;
export import :components.buttons.button;
import :components.options;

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

struct IconButtonRequired {
    String label;
    ClickResultAction on_click;
    ButtonSlot content;
};

struct IconToggleButtonRequired {
    String label;
    bool checked;
    Action<void(bool)> on_change;
    ButtonSlot content;
};

class IconButtonArg {
    RSTD_ENUM(IconButtonArg,
              (Enabled, (bool value;)),
              (Variant, (IconButtonVariant value;)),
              (Size, (ButtonSize value;)),
              (Width, (IconButtonWidth value;)),
              (Shape, (IconButtonShape value;)),
              (Shapes, (IconButtonShapes value;)),
              (Style, (ButtonStyle value;)),
              (CheckedStyle, (ButtonStyle value;)),
              (InteractionSource, (ButtonInteractionSource value;)),
              (Indication, (ButtonIndication value;)),
              (RightToLeft, (bool value;)),
              (Modifier, (compose::Modifier value;)))

    IconButtonArg(option::EnabledArg option) : IconButtonArg(Enabled(option.value)) {}
    IconButtonArg(option::RightToLeftArg option) : IconButtonArg(RightToLeft(option.value)) {}
    IconButtonArg(option::ModifierArg option) : IconButtonArg(Modifier(rstd::move(option.value))) {}
};

namespace icon_button_option {
inline constexpr detail::ValueKeyword<IconButtonArg, IconButtonVariant> variant { IconButtonArg::Variant<IconButtonVariant> };
inline constexpr detail::ValueKeyword<IconButtonArg, ButtonSize> size { IconButtonArg::Size<ButtonSize> };
inline constexpr detail::ValueKeyword<IconButtonArg, IconButtonWidth> width { IconButtonArg::Width<IconButtonWidth> };
inline constexpr detail::ValueKeyword<IconButtonArg, IconButtonShape> shape { IconButtonArg::Shape<IconButtonShape> };
inline constexpr detail::ValueKeyword<IconButtonArg, IconButtonShapes> shapes { IconButtonArg::Shapes<IconButtonShapes> };
inline constexpr detail::ValueKeyword<IconButtonArg, ButtonStyle> style { IconButtonArg::Style<ButtonStyle> };
inline constexpr detail::ValueKeyword<IconButtonArg, ButtonStyle> checked_style { IconButtonArg::CheckedStyle<ButtonStyle> };
inline constexpr detail::ValueKeyword<IconButtonArg, ButtonInteractionSource> interaction_source { IconButtonArg::InteractionSource<ButtonInteractionSource> };
inline constexpr detail::ValueKeyword<IconButtonArg, ButtonIndication> indication { IconButtonArg::Indication<ButtonIndication> };
}

auto icon_button(IconButtonRequired required, rstd::initializer_list<IconButtonArg> options = {},
                 source_location source = source_location::current()) -> Element;
auto icon_toggle_button(IconToggleButtonRequired required, rstd::initializer_list<IconButtonArg> options = {},
                        source_location source = source_location::current()) -> Element;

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
