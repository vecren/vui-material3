export module vui.material3:components.popups.side_sheet;
export import :components.popups.sheet_modal;
import :components.buttons.button;

using namespace rstd::prelude;
using vui::compose::Content;
using vui::compose::Element;

export namespace vui::material3 {
enum class SideSheetEdge { Start,
                           End,
                           Left,
                           Right };
enum class SideSheetLayout { Overlay,
                             Coplanar };

struct SideSheetOptions {
    SideSheetEdge edge { SideSheetEdge::End };
    SideSheetLayout layout { SideSheetLayout::Overlay };
    bool right_to_left {}, detached {}, gestures_enabled { true };
    Scalar width { 256 };
    Option<Color> container_color;
    Option<ShapeSpec> shape;
};

[[vui::compose]]
auto modal_side_sheet(bool open, Content sheet, ClickAction on_dismiss_request, SideSheetOptions options = {},
                      const SheetModalOptions &modal = {}, source_location source = source_location::current())
    -> Element;
[[vui::compose]]
auto standard_side_sheet(Element body, bool open, Content sheet, ClickAction on_close_request,
                         SideSheetOptions options = {}, source_location source = source_location::current()) -> Element;
}
