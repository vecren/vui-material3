export module vui.material3:chip;
import :button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class ChipVariant { Assist, ElevatedAssist, Filter, ElevatedFilter, Input, Suggestion, ElevatedSuggestion };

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
    TextFormat text_style;
    Scalar icon_size;
    bool selected, enabled;
};

using ChipSlot = compose::Action<Element(const ChipContentScope &)>;

struct ChipSlots {
    ref<str> label;
    Option<ChipSlot> leading, trailing, content, avatar;
};

struct ChipDismiss {
    ref<str> label;
    ClickAction clicked;
};

struct ChipOptions {
    bool enabled{true}, right_to_left{};
    Option<ChipColors> colors;
    Option<ChipShapes> shapes;
    Option<Insets> content_padding;
    Option<Scalar> spacing;
    Option<ButtonElevation> elevation;
    Option<ButtonInteractionSource> interaction_source;
};

auto chip_colors(const Theme &theme, ChipVariant variant) -> ChipColors;
auto chip_shapes(const Theme &theme) -> ChipShapes;

auto assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                 source_location source = source_location::current()) -> ComposeResult<Element>;
auto elevated_assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                          source_location source = source_location::current()) -> ComposeResult<Element>;
auto filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                 source_location source = source_location::current()) -> ComposeResult<Element>;
auto elevated_filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                          source_location source = source_location::current()) -> ComposeResult<Element>;
auto input_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options = {},
                Option<ChipDismiss> dismiss = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
auto suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                     source_location source = source_location::current()) -> ComposeResult<Element>;
auto elevated_suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options = {},
                              source_location source = source_location::current()) -> ComposeResult<Element>;
}
