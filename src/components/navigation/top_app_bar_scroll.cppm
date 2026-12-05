export module vui.material3:components.navigation.top_app_bar_scroll;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::ComposeResult;
using vui::compose::Element;
using vui::compose::NodeRef;

namespace vui::material3::detail {
struct TopAppBarScrollData;
}

export namespace vui::material3 {
enum class TopAppBarScrollBehavior { Pinned,
                                     EnterAlways,
                                     ExitUntilCollapsed };

struct TopAppBarScrollOptions {
    TopAppBarScrollBehavior behavior { TopAppBarScrollBehavior::Pinned };
    Scalar collapse_distance {};
    Scalar overlap_distance { 64 };
};

struct TopAppBarScrollProgress {
    Scalar collapsed_fraction {}, overlap_fraction {};
};

class TopAppBarScrollState {
    rstd::rc::Rc<detail::TopAppBarScrollData> data_;
    friend auto with_top_app_bar_scroll(Element, NodeRef, TopAppBarScrollState, ClickAction, TopAppBarScrollOptions,
                                        source_location) -> Element;

  public:
    TopAppBarScrollState();
    TopAppBarScrollState(const TopAppBarScrollState &);
    TopAppBarScrollState(TopAppBarScrollState &&) noexcept;
    auto operator=(const TopAppBarScrollState &) -> TopAppBarScrollState &;
    auto operator=(TopAppBarScrollState &&) noexcept -> TopAppBarScrollState &;
    ~TopAppBarScrollState();
    auto progress() const -> TopAppBarScrollProgress;
    void reset();
};

[[vui::compose]]
auto with_top_app_bar_scroll(Element content, NodeRef scroll_view, TopAppBarScrollState state, ClickAction changed,
                             TopAppBarScrollOptions options = {}, source_location source = source_location::current())
    -> Element;
}
