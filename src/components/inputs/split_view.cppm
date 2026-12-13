export module vui.material3:components.inputs.split_view;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::NodeRef;

export namespace vui::material3 {
inline constexpr Scalar SplitDividerExtent = 24;

enum class SplitHandleStyle { Grip,
                               AutoHideDivider };

struct SplitViewArgs {
    Element leading, trailing;
    compose::SplitViewOptions control { .layout = { { .divider = SplitDividerExtent } } };
    bool handle { true };
    Scalar handle_opacity { 1 };
    NodeRef view;
    SplitHandleStyle handle_style { SplitHandleStyle::Grip };
};

[[vui::compose]]
auto split_view(SplitViewArgs args) -> compose::Element;
}
