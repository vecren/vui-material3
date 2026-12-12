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

// A descendant ScrollView hands off unconsumed drag at its start edge.
struct PullToRefreshArgs {
    bool refreshing;
    ClickAction on_refresh;
    bool enabled { true };
    Scalar threshold { 80 };
    compose::OptionalContentFor<const PullToRefreshIndicatorScope &> indicator;
    compose::Content content;
};

[[vui::compose]]
auto pull_to_refresh(PullToRefreshArgs args) -> Element;
}
