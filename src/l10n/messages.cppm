export module vui.material3:l10n.messages;

#ifdef LITO_FEAT_L10N
export import vui.material3.l10n.controls;
#else
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;

export namespace vui::material3::l10n {
inline auto loading_indicator_label() -> String { return "Loading"_Str; }
inline auto progress_indicator_label() -> String { return "Progress"_Str; }
inline auto search_bar_placeholder() -> String { return "Search"_Str; }
inline auto search_clear_label() -> String { return "Clear search"_Str; }
inline auto dialog_label() -> String { return "Dialog"_Str; }
inline auto navigation_menu_label() -> String { return "Navigation menu"_Str; }
inline auto snackbar_dismiss_label() -> String { return "Dismiss"_Str; }
inline auto window_minimize_label() -> String { return "Minimize window"_Str; }
inline auto window_maximize_label() -> String { return "Maximize window"_Str; }
inline auto window_restore_label() -> String { return "Restore window"_Str; }
inline auto window_close_label() -> String { return "Close window"_Str; }
}
#endif
