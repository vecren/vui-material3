export module vui.material3:components.pickers.time_picker;
import :styles.theme;
import rstd;

using namespace rstd::prelude;
using vui::compose::Action;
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

struct TimeDialArgs {
    CivilTime value;
    TimeSelectionAction on_change;
    TimePickerOptions options;
};

[[vui::compose]]
auto time_dial(TimeDialArgs args) -> Element;

// The input keeps the user's draft until unmounted. It emits no value while either field is invalid.
struct TimeInputArgs {
    CivilTime initial;
    TimeInputAction on_change;
    TimePickerOptions options;
};

[[vui::compose]]
auto time_input(TimeInputArgs args) -> Element;

struct TimeScrollArgs {
    CivilTime value;
    TimeSelectionAction on_change;
    TimePickerOptions options;
};

[[vui::compose]]
auto time_scroll(TimeScrollArgs args) -> Element;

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

    friend auto remember_time_picker_state(CivilTime, TimePickerMode) -> TimePickerState;
    friend auto time_picker(struct TimePickerArgs) -> Element;

    auto edit(Option<CivilTime> value) const -> ComposeResult<empty>;
    auto reset_input_valid() const -> ComposeResult<empty>;

  public:
    auto value() const -> vui::state::Value<TimePickerValue> { return state_.value(); }

    auto current() const -> ComposeResult<TimePickerValue>;
    auto set_mode(TimePickerMode mode) const -> ComposeResult<empty>;
};

[[vui::compose]]
auto remember_time_picker_state(CivilTime initial, TimePickerMode initial_mode = TimePickerMode::Dial) -> TimePickerState;

struct TimePickerArgs {
    TimePickerState state;
    TimePickerOptions options;
};

[[vui::compose]]
auto time_picker(TimePickerArgs args) -> Element;

struct TimePickerModeToggleArgs {
    TimePickerState state;
    bool enabled { true };
};

[[vui::compose]]
auto time_picker_mode_toggle(TimePickerModeToggleArgs args) -> Element;

struct TimePickerDialogArgs {
    TimePickerState state;
    Action<ComposeResult<empty>(CivilTime)> on_confirm;
    Action<ComposeResult<empty>()> on_dismiss_request;
    TimePickerOptions options;
};

[[vui::compose]]
auto time_picker_dialog(TimePickerDialogArgs args) -> Element;
}
