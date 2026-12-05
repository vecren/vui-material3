module;
#include <rstd/enum.hpp>

export module vui.material3:components.buttons.button;
import :components.options;
import :icons.vector_icons;
import :styles.theme;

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
    Scalar minimum_width { 58 }, container_height { 40 }, minimum_interactive_size { 48 };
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
    template <class F>
    auto subscribe(UiDocument &document, F callback) const -> Result<Binding, SignalError> {
        auto events = events_;
        return events.get()->connect(document.bindings(), rstd::move(callback));
    }
    auto emit(UiDocument &document, const ButtonInteraction &interaction) const -> Result<empty, SignalError>;
};

struct [[pmacro::derive("rstd::Clone")]] ButtonOptions {
    ButtonVariant variant { ButtonVariant::Filled };
    bool enabled { true };
    Option<ButtonStyle> style;
    Option<ButtonSize> size;
    Option<ButtonShapes> shapes;
    Option<TextFormatValue> label_format;
    Option<ButtonInteractionSource> interaction_source;
    ButtonIndication indication;
    bool precision_pointer {}, right_to_left {};
    compose::Modifier modifier;
};

using ClickAction = Action<void()>;
using ClickResultAction = Action<ComposeResult<empty>()>;
using ButtonContent = ContentFor<Color>;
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
};
using ButtonSlot = ContentFor<const ButtonContentScope &>;
auto button_icon_slot(VectorIcon icon, ButtonIconOptions options = {}) -> ButtonSlot;

struct [[pmacro::derive("rstd::Clone")]] ButtonSlots {
    String label;
    Option<ButtonSlot> leading, trailing, content;
};

struct ButtonRequired {
    String label;
    ClickResultAction on_click;
};

class ButtonArg {
    RSTD_ENUM(ButtonArg,
              (Enabled, (bool value;)),
              (Variant, (ButtonVariant value;)),
              (Size, (ButtonSize value;)),
              (Leading, (ButtonSlot value;)),
              (Trailing, (ButtonSlot value;)),
              (Content, (ButtonSlot value;)),
              (Modifier, (compose::Modifier value;)))

    ButtonArg(option::EnabledArg option) : ButtonArg(Enabled(option.value)) {}
};

auto button(ButtonRequired required, rstd::initializer_list<ButtonArg> options = {},
            source_location source = source_location::current()) -> Element;

struct BusyButtonState {
    bool busy {};
    // An empty value while busy displays indeterminate progress; otherwise the value is normalized to [0, 1].
    Option<Scalar> progress;
};

auto button_style(const Theme &theme, ButtonVariant variant = ButtonVariant::Filled) -> ButtonStyle;
struct ButtonBorder {
    Color color;
    Scalar width;
};
auto outlined_button_border(const Theme &theme, bool enabled = true, ButtonSize size = ButtonSize::Small)
    -> ButtonBorder;
[[vui::compose]]
auto button(Element content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(ButtonContent content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(String label, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(ButtonSlots slots, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(String label, ButtonSlot content, ClickAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(String label, ClickResultAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(ButtonSlots slots, ClickResultAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto button(String label, ButtonSlot content, ClickResultAction clicked, ButtonOptions options = {},
            source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto busy_button(String label, ClickAction clicked, BusyButtonState state = {}, ButtonOptions options = {},
                 source_location source = source_location::current()) -> Element;
[[vui::compose]]
auto busy_button(ButtonSlots slots, ClickAction clicked, BusyButtonState state = {}, ButtonOptions options = {},
                 source_location source = source_location::current()) -> Element;

namespace detail {
template <class F>
concept ButtonSlotBody = requires(F &content, const ButtonContentScope &scope) {
    { content(scope) } -> rstd::mtp::convertible_to<Element>;
} || requires(F &content, compose::CompositionContext &context, const ButtonContentScope &scope) {
    { content(context, scope) } -> rstd::mtp::convertible_to<Element>;
};

struct ButtonSlotKeyword {
    ButtonArg (*make)(ButtonSlot &&);

    auto operator=(ButtonSlot slot) const -> ButtonArg { return make(rstd::move(slot)); }

    template <ButtonSlotBody F>
    auto operator=([[clang::annotate("vui.compose.content.v2"), clang::annotate("vui.compose.deferred.v2")]] F content) const -> ButtonArg {
        return make(ButtonSlot { rstd::move(content) });
    }
};
}

namespace button_option {
struct VariantKeyword {
    constexpr auto operator=(ButtonVariant value) const -> ButtonArg { return ButtonArg::Variant(value); }
};

struct SizeKeyword {
    constexpr auto operator=(ButtonSize value) const -> ButtonArg { return ButtonArg::Size(value); }
};
struct ModifierKeyword {
    auto operator=(compose::Modifier value) const -> ButtonArg { return ButtonArg::Modifier(rstd::move(value)); }
};

inline constexpr VariantKeyword variant {};
inline constexpr SizeKeyword size {};
inline constexpr ModifierKeyword modifier {};
inline constexpr detail::ButtonSlotKeyword leading { ButtonArg::Leading<ButtonSlot> };
inline constexpr detail::ButtonSlotKeyword trailing { ButtonArg::Trailing<ButtonSlot> };
inline constexpr detail::ButtonSlotKeyword content { ButtonArg::Content<ButtonSlot> };
}

template <detail::ButtonSlotBody F>
auto button(String label,
            [[clang::annotate("vui.compose.content.v2"), clang::annotate("vui.compose.deferred.v2")]] F content,
            ClickAction clicked, ButtonOptions options = {}, source_location source = source_location::current())
    -> Element {
    return button(rstd::move(label), ButtonSlot { rstd::move(content) }, rstd::move(clicked), rstd::move(options), source);
}

template <detail::ButtonSlotBody F>
auto button(String label,
            [[clang::annotate("vui.compose.content.v2"), clang::annotate("vui.compose.deferred.v2")]] F content,
            ClickResultAction clicked, ButtonOptions options = {}, source_location source = source_location::current())
    -> Element {
    return button(rstd::move(label), ButtonSlot { rstd::move(content) }, rstd::move(clicked), rstd::move(options), source);
}
}
