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

struct NavigationDestination {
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
    ScaffoldBodyScope body;
    friend auto operator==(const NavigationSuiteScope &, const NavigationSuiteScope &) -> bool = default;
};
using NavigationSuiteBody = compose::ContentFor<const NavigationSuiteScope &>;

[[vui::compose]]
auto navigation_suite_scaffold(compose::Key key, Vec<NavigationDestination> destinations, Option<compose::Key> selected,
                               Action<void(compose::Key)> on_select, NavigationSuiteBody body,
                               NavigationSuiteOptions options = {}, source_location source = source_location::current())
    -> Element;

enum class AdaptivePane { Primary,
                          Secondary,
                          Extra };

struct AdaptivePaneSlots {
    Content primary, secondary;
    Option<Content> extra;

    auto clone() const -> AdaptivePaneSlots {
        return { primary, secondary, extra ? Some(Content(*extra)) : None<Content>() };
    }
};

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

[[vui::compose]]
auto list_detail_pane_scaffold(compose::Key key, AdaptivePaneSlots slots, AdaptivePane narrow_pane,
                               AdaptivePaneOptions options = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto supporting_pane_scaffold(compose::Key key, AdaptivePaneSlots slots, AdaptivePane narrow_pane,
                              AdaptivePaneOptions options = {}, source_location source = source_location::current())
    -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::AdaptivePaneSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::AdaptivePaneSlots> {
    auto clone() const -> vui::material3::AdaptivePaneSlots { return self().clone(); }
};

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::NavigationDestination>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::NavigationDestination> {
    auto clone() const -> vui::material3::NavigationDestination {
        const auto &value = self();
        return { value.id, value.label.clone(), value.icon, value.enabled };
    }
};
