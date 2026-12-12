export module vui.material3:components.inputs.switch_control;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
struct SwitchStateColors {
    Color thumb, track, outline, icon;
    friend auto operator==(const SwitchStateColors &, const SwitchStateColors &) -> bool = default;
};

struct SwitchColors {
    SwitchStateColors checked, unchecked, disabled_checked, disabled_unchecked;
    friend auto operator==(const SwitchColors &, const SwitchColors &) -> bool = default;
};

struct SwitchThumbScope {
    Color color;
    Scalar size;
    bool checked, enabled;
    auto operator==(const SwitchThumbScope &) const -> bool = default;
};

using SwitchThumbContent = compose::ContentFor<const SwitchThumbScope &>;

struct [[pmacro::derive("rstd::Clone")]] SwitchArgs {
    String label;
    bool checked {};
    compose::OptionalAction<void(bool)> on_change;
    bool enabled { true }, right_to_left {};
    Option<SwitchColors> colors;
    // A supplied slot reserves icon space in both switch states.
    compose::OptionalContentFor<const SwitchThumbScope &> thumb_content;
    friend auto operator==(const SwitchArgs &, const SwitchArgs &) -> bool = default;
};

auto switch_colors(const Theme &theme) -> SwitchColors;
[[vui::compose]]
auto switch_control(SwitchArgs args) -> compose::Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::SwitchThumbScope> = true;
export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::SwitchArgs> = true;
