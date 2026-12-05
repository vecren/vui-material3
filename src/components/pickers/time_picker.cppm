export module vui.material3:components.pickers.time_picker;
import :styles.theme;
import rstd;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
using CivilTime = rstd::time::Time;
using TimeSelectionAction = Action<void(CivilTime)>;
using TimeInputAction = Action<void(Option<CivilTime>)>;

enum class TimePickerLayout { Vertical, Horizontal };

struct TimePickerOptions {
    Scalar width{288};
    bool use_24_hour{}, enabled{true};
    TimePickerLayout layout{};
    bool auto_advance{true};
    bool focus_input{}, inline_layout{};
};

auto parse_picker_time(ref<str> hour, ref<str> minute, bool use_24_hour, bool afternoon) -> Option<CivilTime>;
auto format_picker_time(CivilTime value, bool use_24_hour) -> String;

[[vui::compose]]
auto time_picker(CivilTime value, TimeSelectionAction changed, TimePickerOptions options = {},
                 source_location source = source_location::current()) -> Element;

// The input keeps the user's draft until unmounted. It emits no value while either field is invalid.
[[vui::compose]]
auto time_input(CivilTime initial, TimeInputAction changed, TimePickerOptions options = {},
                source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto time_scroll(CivilTime value, TimeSelectionAction changed, TimePickerOptions options = {},
                 source_location source = source_location::current()) -> Element;
}
