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
};

struct ChipColors {
    ChipStateColors normal, selected, disabled, disabled_selected;
};

struct ChipShapes {
    ShapeSpec normal, selected, pressed;
};

struct ChipContentScope {
    Color color;
    TextFormatValue text_style;
    Scalar icon_size;
    bool selected, enabled;
};

using ChipSlot = compose::ContentFor<const ChipContentScope &>;

struct [[pmacro::derive("rstd::Clone")]] ChipSlots {
    String label;
    Option<ChipSlot> leading, trailing, content, avatar;
};

struct [[pmacro::derive("rstd::Clone")]] ChipDismiss {
    String label;
    ClickAction clicked;
};

struct [[pmacro::derive("rstd::Clone")]] ChipOptions {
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
};

auto chip_colors(const Theme &theme, ChipVariant variant) -> ChipColors;
auto chip_shapes(const Theme &theme) -> ChipShapes;

[[vui::compose]]
auto assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto elevated_assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto elevated_filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                          source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto input_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                Option<ChipDismiss> dismiss = {}, source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                     source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto elevated_suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                              source_location source = source_location::current()) -> Element;
}
