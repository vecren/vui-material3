export module vui.material3:components.inputs.chip;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class ChipVariant { Assist,
                         ElevatedAssist,
                         Filter,
                         ElevatedFilter,
                         Input,
                         Suggestion,
                         ElevatedSuggestion };

struct ChipStateColors {
    Color container, label, leading, trailing, outline;
    friend auto operator==(const ChipStateColors &, const ChipStateColors &) -> bool = default;
};

struct ChipColors {
    ChipStateColors normal, selected, disabled, disabled_selected;
    friend auto operator==(const ChipColors &, const ChipColors &) -> bool = default;
};

struct ChipShapes {
    ShapeSpec normal, selected, pressed;
    friend auto operator==(const ChipShapes &, const ChipShapes &) -> bool = default;
};

struct ChipContentScope {
    Color color;
    TextFormatValue text_style;
    Scalar icon_size;
    bool selected, enabled;
    auto operator==(const ChipContentScope &) const -> bool = default;
};

using ChipSlot = compose::ContentFor<const ChipContentScope &>;

struct [[pmacro::derive("rstd::Clone")]] ChipDismiss {
    String label;
    ClickAction on_click;
    friend auto operator==(const ChipDismiss &, const ChipDismiss &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] ChipArgs {
    String label;
    ClickAction on_click;
    bool enabled { true }, right_to_left {};
    Option<ChipColors> colors;
    Option<ChipShapes> shapes;
    Option<Insets> content_padding;
    Option<Scalar> spacing;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    Option<Scalar> minimum_interactive_size;
    compose::OptionalContentFor<const ChipContentScope &> leading, trailing, content;
    friend auto operator==(const ChipArgs &, const ChipArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] FilterChipArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    bool enabled { true }, right_to_left {};
    Option<ChipColors> colors;
    Option<ChipShapes> shapes;
    Option<Insets> content_padding;
    Option<Scalar> spacing;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    Option<Scalar> minimum_interactive_size;
    // Filter chips can show a check in place of the leading slot when selected.
    bool show_selection_indicator {};
    compose::OptionalContentFor<const ChipContentScope &> leading, trailing, content;
    friend auto operator==(const FilterChipArgs &, const FilterChipArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] InputChipArgs {
    String label;
    bool selected {};
    ClickAction on_click;
    Option<ChipDismiss> dismiss;
    bool enabled { true }, right_to_left {};
    Option<ChipColors> colors;
    Option<ChipShapes> shapes;
    Option<Insets> content_padding;
    Option<Scalar> spacing;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
    Option<Scalar> minimum_interactive_size;
    compose::OptionalContentFor<const ChipContentScope &> leading, trailing, avatar, content;
    friend auto operator==(const InputChipArgs &, const InputChipArgs &) -> bool = default;
};

auto chip_colors(const Theme &theme, ChipVariant variant) -> ChipColors;
auto chip_shapes(const Theme &theme) -> ChipShapes;

[[vui::compose]]
auto assist_chip(ChipArgs args) -> compose::Element;
[[vui::compose]]
auto elevated_assist_chip(ChipArgs args) -> compose::Element;
[[vui::compose]]
auto filter_chip(FilterChipArgs args) -> compose::Element;
[[vui::compose]]
auto elevated_filter_chip(FilterChipArgs args) -> compose::Element;
[[vui::compose]]
auto input_chip(InputChipArgs args) -> compose::Element;
[[vui::compose]]
auto suggestion_chip(ChipArgs args) -> compose::Element;
[[vui::compose]]
auto elevated_suggestion_chip(ChipArgs args) -> compose::Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ChipContentScope> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ChipArgs> = true;

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::FilterChipArgs> = true;

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::InputChipArgs> = true;
