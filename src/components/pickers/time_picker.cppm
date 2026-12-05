export module vui.material3:components.pickers.time_picker;
import :styles.theme;
import rstd;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::CallSite;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
using CivilTime = rstd::time::Time;
using TimeSelectionAction = Action<void(CivilTime)>;
using TimeInputAction = Action<void(Option<CivilTime>)>;

enum class TimePickerLayout { Vertical,
                              Horizontal };

struct TimePickerOptions {
    Scalar width { 288 };
    bool use_24_hour {}, enabled { true };
    TimePickerLayout layout {};
    bool auto_advance { true };
    bool focus_input {}, inline_layout {};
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

enum class TimePickerMode { Dial,
                            Scroll,
                            Input };

struct TimePickerValue {
    CivilTime time;
    TimePickerMode mode, picker_mode;
    bool input_valid { true };
    auto operator==(const TimePickerValue &) const -> bool = default;
};

class TimePickerState {
    compose::State<TimePickerValue> state_;
    explicit TimePickerState(compose::State<TimePickerValue> state) : state_(state) {}

    friend auto remember_time_picker_state(CivilTime, TimePickerMode, CallSite) -> TimePickerState;
    friend auto time_picker(TimePickerState, TimePickerOptions, source_location) -> Element;

    auto edit(Option<CivilTime> value) const -> ComposeResult<empty>;
    auto reset_input_valid() const -> ComposeResult<empty>;

  public:
    [[clang::annotate("vui.compose.hook.v2")]]
    auto read(CallSite site = {}) const -> vui::state::ValueSnapshot<TimePickerValue> {
        return compose::read(state_, site);
    }

    auto current() const -> ComposeResult<TimePickerValue>;
    auto set_mode(TimePickerMode mode) const -> ComposeResult<empty>;
};

[[clang::annotate("vui.compose.hook.v2")]]
inline auto remember_time_picker_state(CivilTime initial, TimePickerMode initial_mode = TimePickerMode::Dial,
                                       CallSite site = {}) -> TimePickerState {
    const auto picker = initial_mode == TimePickerMode::Scroll ? TimePickerMode::Scroll : TimePickerMode::Dial;
    return TimePickerState(compose::state(TimePickerValue { initial, initial_mode, picker }, site));
}

[[vui::compose]]
auto time_picker(TimePickerState state, TimePickerOptions options = {},
                 source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto time_picker_mode_toggle(TimePickerState state, bool enabled = true,
                             source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto time_picker_dialog(TimePickerState state, Action<ComposeResult<empty>(CivilTime)> on_confirm,
                        Action<ComposeResult<empty>()> on_dismiss, TimePickerOptions options = {},
                        source_location source = source_location::current()) -> Element;
}
