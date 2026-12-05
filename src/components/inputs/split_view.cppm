export module vui.material3:components.inputs.split_view;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::NodeRef;

export namespace vui::material3 {
inline constexpr Scalar SplitDividerExtent = 24;

struct SplitViewOptions {
    compose::SplitViewOptions control { .layout = { { .divider = SplitDividerExtent } } };
    bool handle { true };
    Scalar handle_opacity { 1 };
};

[[vui::compose]]
auto split_view(Element leading, Element trailing, SplitViewOptions options = {}, NodeRef view = {},
                source_location source = source_location::current()) -> Element;
}
