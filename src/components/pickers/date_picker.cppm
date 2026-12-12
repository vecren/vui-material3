export module vui.material3:components.pickers.date_picker;
import :styles.theme;
import rstd;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ComposeResult;
using vui::compose::Element;

export namespace vui::material3 {
using CivilDate = rstd::time::Date;

enum class DatePickerMode { Calendar,
                            Input };
enum class DateInputOrder { Iso,
                            MonthDayYear };

struct DateRangeSelection {
    Option<CivilDate> start, end;
    auto operator==(const DateRangeSelection &) const -> bool = default;
};

struct DatePickerStateOptions {
    Option<CivilDate> initial_month, today;
    DatePickerMode initial_mode { DatePickerMode::Calendar };
};

struct DatePickerValue {
    Option<CivilDate> selection;
    CivilDate displayed_month, today;
    DatePickerMode mode;
    auto operator==(const DatePickerValue &) const -> bool = default;
};

struct DateRangePickerValue {
    DateRangeSelection selection;
    CivilDate displayed_month, today;
    DatePickerMode mode;
    auto operator==(const DateRangePickerValue &) const -> bool = default;
};

using DatePickerState = compose::State<DatePickerValue>;
using DateRangePickerState = compose::State<DateRangePickerValue>;
using DateSelectionAction = Action<void(Option<CivilDate>)>;
using DateRangeSelectionAction = Action<void(DateRangeSelection)>;
using DateMonthAction = Action<void(CivilDate)>;
using DatePickerConfirmAction = Action<ComposeResult<empty>(CivilDate)>;
using DateRangePickerConfirmAction = Action<ComposeResult<empty>(DateRangeSelection)>;

struct DatePickerOptions {
    Scalar width { 336 };
    DatePickerMode mode { DatePickerMode::Calendar };
    Option<CivilDate> minimum, maximum, today;
    compose::OptionalAction<void(CivilDate)> month_changed;
    compose::OptionalAction<bool(CivilDate)> selectable;
    unsigned first_weekday {}; // Sunday is zero.
    bool enabled { true }, right_to_left {};
    DateInputOrder input_order {};
    Scalar range_viewport_height { 320 }, docked_viewport_height { 380 };
};

auto parse_picker_date(ref<str> value, DateInputOrder order = DateInputOrder::Iso) -> Option<CivilDate>;
auto format_picker_date(CivilDate value, DateInputOrder order = DateInputOrder::Iso) -> String;
auto format_picker_date_label(CivilDate value, bool show_weekday = false) -> String;

// An earlier date or a third selection starts a new range.
auto select_date_range(DateRangeSelection selection, CivilDate day) -> DateRangeSelection;

[[vui::compose]]
auto remember_date_picker_state(Option<CivilDate> initial = {}, DatePickerStateOptions options = {})
    -> DatePickerState;
[[vui::compose]]
auto remember_date_range_picker_state(DateRangeSelection initial = {}, DatePickerStateOptions options = {}) -> DateRangePickerState;

// `month` selects the visible month in calendar mode. Its day is ignored.
struct ControlledDatePickerArgs {
    CivilDate month;
    Option<CivilDate> selected;
    DateSelectionAction on_change;
    DatePickerOptions options;
};

[[vui::compose]]
auto controlled_date_picker(ControlledDatePickerArgs args) -> Element;

struct ControlledDateRangePickerArgs {
    CivilDate month;
    DateRangeSelection selected;
    DateRangeSelectionAction on_change;
    DatePickerOptions options;
};

[[vui::compose]]
auto controlled_date_range_picker(ControlledDateRangePickerArgs args) -> Element;

// Mount in a popup host. The caller owns the draft date and the confirmation actions.
struct ControlledDockedDatePickerArgs {
    compose::NodeRef anchor;
    CivilDate month;
    Option<CivilDate> selected;
    DateSelectionAction on_change;
    Action<void(PopupCloseReason)> on_dismiss_request;
    DatePickerOptions options;
    compose::Content actions;
};

[[vui::compose]]
auto controlled_docked_date_picker(ControlledDockedDatePickerArgs args) -> Element;

struct DatePickerArgs {
    DatePickerState state;
    DatePickerOptions options;
};

[[vui::compose]]
auto date_picker(DatePickerArgs args) -> Element;

struct DateRangePickerArgs {
    DateRangePickerState state;
    DatePickerOptions options;
};

[[vui::compose]]
auto date_range_picker(DateRangePickerArgs args) -> Element;

// Mount in a window popup host. The callbacks own publishing the selection and removing the dialog.
struct DatePickerDialogArgs {
    DatePickerState state;
    DatePickerConfirmAction on_confirm;
    Action<ComposeResult<empty>()> on_dismiss_request;
    DatePickerOptions options;
};

[[vui::compose]]
auto date_picker_dialog(DatePickerDialogArgs args) -> Element;

struct DateRangePickerDialogArgs {
    DateRangePickerState state;
    DateRangePickerConfirmAction on_confirm;
    Action<ComposeResult<empty>()> on_dismiss_request;
    DatePickerOptions options;
};

[[vui::compose]]
auto date_range_picker_dialog(DateRangePickerDialogArgs args) -> Element;

struct DockedDatePickerArgs {
    compose::NodeRef anchor;
    DatePickerState state;
    DatePickerConfirmAction on_confirm;
    Action<ComposeResult<empty>()> on_dismiss_request;
    DatePickerOptions options;
};

[[vui::compose]]
auto docked_date_picker(DockedDatePickerArgs args) -> Element;

}
