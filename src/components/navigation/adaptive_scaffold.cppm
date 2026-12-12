export module vui.material3:components.navigation.adaptive_scaffold;
import :components.navigation.scaffold;
import :components.navigation.navigation_bar;
import :components.inputs.split_view;
import vui.material3.adaptive;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
enum class NavigationSuiteType { Bar,
                                 Rail,
                                 Hidden };

struct [[pmacro::derive("rstd::Clone")]] NavigationDestination {
    compose::Key id;
    String label;
    ButtonSlot icon;
    bool enabled { true };
};

struct NavigationSuiteOptions {
    Insets content_insets;
    Option<NavigationSuiteType> type;
    Scalar rail_threshold { adaptive::MediumWidthLowerBound };
    bool right_to_left {};
};

struct NavigationSuiteScope {
    NavigationSuiteType type;
    ScaffoldScope body;
    friend auto operator==(const NavigationSuiteScope &, const NavigationSuiteScope &) -> bool = default;
};
using NavigationSuiteBody = compose::ContentFor<const NavigationSuiteScope &>;

struct [[pmacro::derive("rstd::Clone")]] NavigationSuiteScaffoldArgs {
    compose::Key key;
    Vec<NavigationDestination> destinations;
    Option<compose::Key> selected;
    Action<void(compose::Key)> on_select;
    NavigationSuiteOptions options;
    NavigationSuiteBody content;
};

[[vui::compose]]
auto navigation_suite_scaffold(NavigationSuiteScaffoldArgs args) -> Element;

enum class AdaptivePane { Primary,
                          Secondary,
                          Extra };

struct AdaptivePaneMinimumWidths {
    Scalar primary {}, secondary {}, extra {};
};

struct AdaptivePaneOptions {
    Scalar two_pane_threshold { adaptive::MediumWidthLowerBound };
    Scalar three_pane_threshold { adaptive::ExpandedWidthLowerBound };
    Scalar list_width { 248 }, supporting_width { 280 };
    bool animate { true };
    AdaptivePaneMinimumWidths minimum_widths;
};

struct [[pmacro::derive("rstd::Clone")]] AdaptivePaneArgs {
    compose::Key key;
    AdaptivePane narrow_pane {};
    AdaptivePaneOptions options;
    Content primary;
    Content secondary;
    compose::OptionalContent extra;
};

[[vui::compose]]
auto list_detail_pane_scaffold(AdaptivePaneArgs args) -> Element;

[[vui::compose]]
auto supporting_pane_scaffold(AdaptivePaneArgs args) -> Element;
}
