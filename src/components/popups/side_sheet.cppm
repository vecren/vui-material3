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

struct [[pmacro::derive("rstd::Clone")]] ModalSideSheetArgs {
    bool open {};
    ClickAction on_dismiss_request;
    SideSheetOptions options;
    SheetModalOptions modal;
    Content sheet;
};

[[vui::compose]]
auto modal_side_sheet(ModalSideSheetArgs args) -> Element;

struct [[pmacro::derive("rstd::Clone")]] StandardSideSheetArgs {
    bool open {};
    ClickAction on_close_request;
    SideSheetOptions options;
    Content sheet;
    Element body;
};

[[vui::compose]]
auto standard_side_sheet(StandardSideSheetArgs args) -> Element;
}
