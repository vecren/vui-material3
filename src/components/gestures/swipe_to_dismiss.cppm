export module vui.material3:components.gestures.swipe_to_dismiss;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
enum class SwipeDismissDirection { StartToEnd,
                                   EndToStart };

struct SwipeDismissOptions {
    bool enabled { true }, start_to_end { true }, end_to_start { true }, right_to_left {};
    Scalar threshold { 56 }, velocity_threshold { 400 };
};

// The caller owns removal. An item retained after on_dismiss returns to its resting position.
[[vui::compose]]
auto swipe_to_dismiss(Element content, Element background, Action<void(SwipeDismissDirection)> on_dismiss,
                      SwipeDismissOptions options = {}, source_location source = source_location::current()) -> Element;
}
