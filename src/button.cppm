export module vui.material3:button;
import :theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
enum class ButtonVariant { Filled, Outlined, FilledTonal, Text, Elevated };
enum class ButtonSize { ExtraSmall, Small, Medium, Large, ExtraLarge };

struct ButtonShape {
    ShapeKind kind{ShapeKind::RoundedRectangle};
    CornerRadii radii;
    bool full_round{true};

    static constexpr auto rounded(CornerRadii corners) -> ButtonShape {
        return {ShapeKind::RoundedRectangle, corners, false};
    }
    static constexpr auto rounded(Scalar radius) -> ButtonShape {
        return rounded({radius, radius, radius, radius});
    }
    auto resolve(Rect bounds) const -> Shape;
    friend auto operator==(const ButtonShape &, const ButtonShape &) -> bool = default;
};

struct ButtonShapes {
    ButtonShape normal;
    ButtonShape pressed{ButtonShape::rounded(8)};
    friend auto operator==(const ButtonShapes &, const ButtonShapes &) -> bool = default;
};

struct ButtonTypography {
    Scalar size{14}, line_height{20}, tracking{.1};
    unsigned weight{500};
    auto format() const -> TextFormat;
};

struct ButtonMetrics {
    Scalar height, icon_size, icon_spacing, outline_width;
    Insets padding;
    ButtonTypography typography;
    ButtonShape square;
    ButtonShapes shapes;
};

auto button_metrics(ButtonSize size, bool leading_icon = false, bool trailing_icon = false,
                    bool precision_pointer = false) -> ButtonMetrics;
auto button_metrics_for(Scalar height, bool leading_icon = false, bool trailing_icon = false,
                        bool precision_pointer = false) -> ButtonMetrics;
auto button_shapes_for(Scalar height, bool precision_pointer = false) -> ButtonShapes;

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
    Scalar minimum_width{58}, container_height{40}, minimum_interactive_size{48};
    Option<Color> focus_inner;

    friend auto operator==(const ButtonStyle &, const ButtonStyle &) -> bool = default;
};

enum class ButtonFocusIndication { StateLayer, InsetRing, None };
struct ButtonIndication {
    bool press{true}, hover{true};
    ButtonFocusIndication focus{ButtonFocusIndication::StateLayer};
    friend auto operator==(const ButtonIndication &, const ButtonIndication &) -> bool = default;
};

class ButtonInteractionSource {
    using Events = Signal<void(UiDocument &, const ButtonInteraction &)>;
    rstd::rc::Rc<Events> events_{rstd::rc::make_rc<Events>()};

  public:
    auto same_instance(const ButtonInteractionSource &other) const -> bool {
        return events_.get() == other.events_.get();
    }
    template <class F>
    auto subscribe(UiDocument &document, F callback) const -> Result<Binding, SignalError> {
        auto events = events_;
        return events.get()->connect(document.bindings(), rstd::move(callback));
    }
    auto emit(UiDocument &document, const ButtonInteraction &interaction) const -> Result<empty, SignalError>;
};

struct ButtonOptions {
    ButtonVariant variant{ButtonVariant::Filled};
    bool enabled{true};
    Option<ButtonStyle> style;
    Option<ButtonSize> size;
    Option<ButtonShapes> shapes;
    Option<TextFormat> label_format;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool precision_pointer{}, right_to_left{};
};

using ClickAction = Action<void()>;
using ButtonContent = Action<Element(Color)>;
struct ButtonContentScope {
    Color color;
    TextFormat text_style;
    Scalar icon_size, icon_spacing;
};
using ButtonSlot = Action<Element(const ButtonContentScope &)>;
struct ButtonSlots {
    ref<str> label;
    Option<ButtonSlot> leading, trailing, content;
};

auto button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled) -> ButtonStyle;
struct ButtonBorder { Color color; Scalar width; };
auto outlined_button_border(const Theme &theme, bool enabled = true, ButtonSize size = ButtonSize::Small)
    -> ButtonBorder;
auto button(Element content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto button(ButtonContent content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto button(ref<str> label, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
auto button(ButtonSlots slots, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> ComposeResult<Element>;
}
