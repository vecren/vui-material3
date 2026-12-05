module;
#include <rstd/enum.hpp>

export module vui.material3:components.buttons.split_button;
import :components.buttons.button;
import :components.options;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct SplitButtonTrailingScope {
    ButtonContentScope content;
    bool expanded;
};
using SplitButtonTrailingSlot = compose::ContentFor<const SplitButtonTrailingScope &>;

struct [[pmacro::derive("rstd::Clone")]] SplitButtonSlots {
    ButtonSlots leading;
    String trailing_label;
    Option<SplitButtonTrailingSlot> trailing;
};

struct SplitButtonShapes {
    ButtonShapes leading, trailing;
    ButtonShape trailing_expanded;
};

struct [[pmacro::derive("rstd::Clone")]] SplitButtonOptions {
    ButtonVariant variant { ButtonVariant::Filled };
    ButtonSize size { ButtonSize::Small };
    bool leading_enabled { true }, trailing_enabled { true }, right_to_left {};
    Option<ButtonStyle> leading_style, trailing_style;
    Option<SplitButtonShapes> shapes;
    Option<ButtonInteractionSource> leading_interaction_source, trailing_interaction_source;
    ButtonIndication indication;
};

struct SplitButtonRequired {
    String label, trailing_label;
    ClickAction on_click;
    bool expanded {};
    Action<void(bool)> on_expanded_change;
};

class SplitButtonArg {
    RSTD_ENUM(SplitButtonArg,
              (Variant, (ButtonVariant value;)),
              (Size, (ButtonSize value;)),
              (LeadingEnabled, (bool value;)),
              (TrailingEnabled, (bool value;)),
              (LeadingIcon, (ButtonSlot value;)),
              (LeadingEndIcon, (ButtonSlot value;)),
              (LeadingContent, (ButtonSlot value;)),
              (TrailingContent, (SplitButtonTrailingSlot value;)),
              (LeadingStyle, (ButtonStyle value;)),
              (TrailingStyle, (ButtonStyle value;)),
              (Shapes, (SplitButtonShapes value;)),
              (LeadingInteractionSource, (ButtonInteractionSource value;)),
              (TrailingInteractionSource, (ButtonInteractionSource value;)),
              (Indication, (ButtonIndication value;)),
              (RightToLeft, (bool value;)),
              (Modifier, (compose::Modifier value;)))

    SplitButtonArg(option::RightToLeftArg option) : SplitButtonArg(RightToLeft(option.value)) {}
    SplitButtonArg(option::ModifierArg option) : SplitButtonArg(Modifier(rstd::move(option.value))) {}
};

namespace split_button_option {
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonVariant> variant { SplitButtonArg::Variant<ButtonVariant> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonSize> size { SplitButtonArg::Size<ButtonSize> };
inline constexpr detail::ValueKeyword<SplitButtonArg, bool> leading_enabled { SplitButtonArg::LeadingEnabled<bool> };
inline constexpr detail::ValueKeyword<SplitButtonArg, bool> trailing_enabled { SplitButtonArg::TrailingEnabled<bool> };
inline constexpr detail::SlotKeyword<SplitButtonArg, const ButtonContentScope &> leading_icon { SplitButtonArg::LeadingIcon<ButtonSlot> };
inline constexpr detail::SlotKeyword<SplitButtonArg, const ButtonContentScope &> leading_end_icon { SplitButtonArg::LeadingEndIcon<ButtonSlot> };
inline constexpr detail::SlotKeyword<SplitButtonArg, const ButtonContentScope &> leading_content { SplitButtonArg::LeadingContent<ButtonSlot> };
inline constexpr detail::SlotKeyword<SplitButtonArg, const SplitButtonTrailingScope &> trailing_content { SplitButtonArg::TrailingContent<SplitButtonTrailingSlot> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonStyle> leading_style { SplitButtonArg::LeadingStyle<ButtonStyle> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonStyle> trailing_style { SplitButtonArg::TrailingStyle<ButtonStyle> };
inline constexpr detail::ValueKeyword<SplitButtonArg, SplitButtonShapes> shapes { SplitButtonArg::Shapes<SplitButtonShapes> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonInteractionSource> leading_interaction_source { SplitButtonArg::LeadingInteractionSource<ButtonInteractionSource> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonInteractionSource> trailing_interaction_source { SplitButtonArg::TrailingInteractionSource<ButtonInteractionSource> };
inline constexpr detail::ValueKeyword<SplitButtonArg, ButtonIndication> indication { SplitButtonArg::Indication<ButtonIndication> };
}

auto split_button(SplitButtonRequired required, rstd::initializer_list<SplitButtonArg> options = {},
                  source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto split_button_layout(Element leading, Element trailing, Scalar spacing = 2, bool right_to_left = false,
                         source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto split_button(SplitButtonSlots slots, ClickAction on_click, bool expanded, Action<void(bool)> on_expanded_change,
                  SplitButtonOptions options = {}, source_location source = source_location::current()) -> Element;
} // namespace vui::material3
