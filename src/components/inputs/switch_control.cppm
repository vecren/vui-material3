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
};

struct SwitchThumbScope {
    Color color;
    Scalar size;
    bool checked, enabled;
};

using SwitchThumbContent = compose::ContentFor<const SwitchThumbScope &>;

struct [[pmacro::derive("rstd::Clone")]] SwitchOptions {
    bool enabled{true}, right_to_left{};
    Option<SwitchColors> colors;
    // A supplied slot reserves icon space in both switch states.
    Option<SwitchThumbContent> thumb_content;
};

auto switch_colors(const Theme &theme) -> SwitchColors;
[[vui::compose]]
auto switch_control(String label, bool checked, compose::Action<void(bool)> on_change, SwitchOptions options = {},
                    source_location source = source_location::current()) -> ComposeResult<Element>;
[[vui::compose]]
auto switch_control(bool checked, SwitchOptions options = {}, source_location source = source_location::current())
    -> ComposeResult<Element>;
}
