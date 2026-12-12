export module vui.material3:l10n.messages;

#ifdef LITO_FEAT_L10N
export import vui.material3.l10n.controls;
#else
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3::l10n {
[[vui::compose]] inline auto loading_indicator_label() -> String { return "Loading"_Str; }
[[vui::compose]] inline auto progress_indicator_label() -> String { return "Progress"_Str; }
[[vui::compose]] inline auto search_bar_placeholder() -> String { return "Search"_Str; }
[[vui::compose]] inline auto search_clear_label() -> String { return "Clear search"_Str; }
[[vui::compose]] inline auto dialog_label() -> String { return "Dialog"_Str; }
[[vui::compose]] inline auto navigation_menu_label() -> String { return "Navigation menu"_Str; }
[[vui::compose]] inline auto snackbar_dismiss_label() -> String { return "Dismiss"_Str; }
[[vui::compose]] inline auto window_minimize_label() -> String { return "Minimize window"_Str; }
[[vui::compose]] inline auto window_maximize_label() -> String { return "Maximize window"_Str; }
[[vui::compose]] inline auto window_restore_label() -> String { return "Restore window"_Str; }
[[vui::compose]] inline auto window_close_label() -> String { return "Close window"_Str; }
}
#endif
