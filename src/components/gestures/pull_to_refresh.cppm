export module vui.material3:components.gestures.pull_to_refresh;
import :components.buttons.button;
import :components.indicators.progress_indicator;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
struct PullToRefreshIndicatorScope {
    state::Value<ProgressValue> progress;
    bool refreshing;
};

using PullToRefreshIndicator = ContentFor<const PullToRefreshIndicatorScope &>;

struct [[pmacro::derive("rstd::Clone")]] PullToRefreshOptions {
    bool enabled { true };
    Scalar threshold { 80 };
    Option<PullToRefreshIndicator> indicator;
};

// A descendant ScrollView hands off unconsumed drag at its start edge.
[[vui::compose]]
auto pull_to_refresh(Element content, bool refreshing, ClickAction on_refresh, PullToRefreshOptions options = {},
                     source_location source = source_location::current()) -> Element;
}
