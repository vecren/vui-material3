export module vui.material3:components.buttons.button;
import :icons.vector_icons;
export import :components.popups.tooltip;
export import :styles.surface;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class ButtonVariant { Filled,
                           Outlined,
                           FilledTonal,
                           Text,
                           Elevated };
enum class ButtonSize { ExtraSmall,
                        Small,
                        Medium,
                        Large,
                        ExtraLarge };

using ButtonShape = ShapeSpec;

struct ButtonShapes {
    ButtonShape normal;
    ButtonShape pressed { ButtonShape::rounded(8) };
    Option<ButtonShape> hovered {};
    Option<ButtonShape> focused {};
    friend auto operator==(const ButtonShapes &, const ButtonShapes &) -> bool = default;
};

using ButtonTypography = TypographyStyle;

struct ButtonMetrics {
    Scalar height, icon_size, icon_spacing, outline_width;
    Insets padding;
    ButtonTypography typography;
    ButtonShape square;
    ButtonShapes shapes;
};

auto button_metrics(ButtonSize size, bool leading_icon = false, bool trailing_icon = false,
                    bool precision_pointer = false) -> ButtonMetrics;
auto button_metrics(const Theme &theme, ButtonSize size, bool leading_icon = false, bool trailing_icon = false,
                    bool precision_pointer = false) -> ButtonMetrics;
auto button_metrics_for(Scalar height, bool leading_icon = false, bool trailing_icon = false,
                        bool precision_pointer = false) -> ButtonMetrics;
auto button_metrics_for(const Theme &theme, Scalar height, bool leading_icon = false, bool trailing_icon = false,
                        bool precision_pointer = false) -> ButtonMetrics;
auto button_shapes_for(Scalar height, bool precision_pointer = false) -> ButtonShapes;
auto button_shapes_for(const Theme &theme, Scalar height, bool precision_pointer = false) -> ButtonShapes;

struct ButtonElevation {
    Scalar normal {}, pressed {}, focused {}, hovered {}, disabled {};

    friend auto operator==(const ButtonElevation &, const ButtonElevation &) -> bool = default;
};

struct ButtonStyle {
    Color container, content, outline, focus, disabled_container, disabled_content;
    Scalar radius { 24 };
    Insets content_padding { 24, 8, 24, 8 };
    Scalar outline_width { 1 };
    Option<Color> disabled_outline;
    ButtonElevation elevation;
    Color shadow_color { 0, 0, 0, .24f };
    Scalar minimum_width { 58 }, container_height { 40 };
    Scalar minimum_interactive_size { Theme::default_minimum_interactive_size };
    Option<Color> focus_inner;

    friend auto operator==(const ButtonStyle &, const ButtonStyle &) -> bool = default;
};

enum class ButtonFocusIndication { StateLayer,
                                   InsetRing,
                                   None };
struct ButtonIndication {
    bool press { true }, hover { true };
    ButtonFocusIndication focus { ButtonFocusIndication::StateLayer };
    friend auto operator==(const ButtonIndication &, const ButtonIndication &) -> bool = default;
};

class ButtonInteractionSource {
    using Events = Signal<void(UiDocument &, const ButtonInteraction &)>;
    rstd::rc::Rc<Events> events_ { rstd::rc::make_rc<Events>() };

  public:
    auto same_instance(const ButtonInteractionSource &other) const -> bool {
        return events_.get() == other.events_.get();
    }
    friend auto operator==(const ButtonInteractionSource &a, const ButtonInteractionSource &b) -> bool {
        return a.same_instance(b);
    }
    template <class F>
    auto subscribe(UiDocument &document, F callback) const -> Result<Binding, SignalError> {
        auto events = events_;
        return events.get()->connect(document.bindings(), rstd::move(callback));
    }
    auto emit(UiDocument &document, const ButtonInteraction &interaction) const -> Result<empty, SignalError>;
};

using ClickAction = Action<void()>;
using ClickResultAction = Action<ComposeResult<empty>()>;
inline auto label_tooltip(TooltipOptions options = {}) -> Option<TooltipOptions> {
    return Some(rstd::move(options));
}

struct ButtonIconOptions {
    Option<Scalar> size;
    Option<Color> color;
    Scalar fill {};
};
struct ButtonContentScope {
    Color color;
    TextFormatValue text_style;
    Scalar icon_size, icon_spacing;

    auto text(ref<str> label, source_location source = source_location::current()) const -> Element;
    auto icon(VectorIcon icon, ButtonIconOptions options = {}) const -> Element;
    auto operator==(const ButtonContentScope &) const -> bool = default;
};
using ButtonSlot = ContentFor<const ButtonContentScope &>;
using OptionalButtonSlot = compose::OptionalContentFor<const ButtonContentScope &>;
auto button_icon_slot(VectorIcon icon, ButtonIconOptions options = {}) -> ButtonSlot;

struct [[pmacro::derive("rstd::Clone")]] ButtonSlots {
    String label;
    OptionalButtonSlot leading, trailing, content;
};

struct BusyButtonState {
    bool busy {};
    // An empty value while busy displays indeterminate progress; otherwise the value is normalized to [0, 1].
    Option<Scalar> progress;
    friend auto operator==(const BusyButtonState &, const BusyButtonState &) -> bool = default;
};

auto button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled) -> ButtonStyle;
using ButtonBorder = BorderStroke;
auto outlined_button_border(const Theme &theme, bool enabled = true, ButtonSize size = ButtonSize::Small)
    -> ButtonBorder;

struct [[pmacro::derive("rstd::Clone")]] ButtonArgs {
    String label;
    ClickResultAction on_click;
    bool enabled { true };
    ButtonVariant variant { ButtonVariant::Filled };
    Option<ButtonStyle> style {};
    Option<ButtonSize> size {};
    Option<ButtonShapes> shapes {};
    Option<TextFormatValue> label_format {};
    Option<ButtonInteractionSource> interaction_source {};
    ButtonIndication indication {};
    bool precision_pointer {}, right_to_left {};
    compose::Modifier modifier {};
    Option<TooltipOptions> tooltip {};
    OptionalButtonSlot leading {}, trailing {}, content {};

    friend auto operator==(const ButtonArgs &, const ButtonArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] BusyButtonArgs {
    String label;
    ClickResultAction on_click;
    BusyButtonState state;
    bool enabled { true };
    ButtonVariant variant { ButtonVariant::Filled };
    Option<ButtonStyle> style;
    Option<ButtonSize> size;
    Option<ButtonShapes> shapes;
    Option<TextFormatValue> label_format;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool precision_pointer {}, right_to_left {};
    compose::Modifier modifier;
    Option<TooltipOptions> tooltip;
    OptionalButtonSlot leading, trailing, content;

    friend auto operator==(const BusyButtonArgs &, const BusyButtonArgs &) -> bool = default;
};

[[vui::compose]]
auto button(ButtonArgs args) -> Element;
[[vui::compose]]
auto busy_button(BusyButtonArgs args) -> Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ButtonContentScope> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ButtonArgs> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::BusyButtonArgs> = true;

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::button>;
