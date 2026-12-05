export module vui.material3:components.pickers.date_picker;
import :styles.theme;
import rstd;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::Element;

export namespace vui::material3 {
using CivilDate = rstd::time::Date;

enum class DatePickerMode { Calendar, Input };
enum class DateInputOrder { Iso, MonthDayYear };

struct DateRangeSelection {
    Option<CivilDate> start, end;
    auto operator==(const DateRangeSelection &) const -> bool = default;
};

using DateSelectionAction = Action<void(Option<CivilDate>)>;
using DateRangeSelectionAction = Action<void(DateRangeSelection)>;
using DateMonthAction = Action<void(CivilDate)>;

struct DatePickerOptions {
    Scalar width{336};
    DatePickerMode mode{DatePickerMode::Calendar};
    Option<CivilDate> minimum, maximum, today;
    Option<DateMonthAction> month_changed;
    Option<Action<bool(CivilDate)>> selectable;
    unsigned first_weekday{}; // Sunday is zero.
    bool enabled{true}, right_to_left{};
    DateInputOrder input_order{};
    Scalar range_viewport_height{320}, docked_viewport_height{380};

    auto clone() const -> DatePickerOptions {
        return {width,
                mode,
                minimum,
                maximum,
                today,
                month_changed ? Some(DateMonthAction(*month_changed)) : None<DateMonthAction>(),
                selectable ? Some(Action<bool(CivilDate)>(*selectable)) : None<Action<bool(CivilDate)>>(),
                first_weekday,
                enabled,
                right_to_left,
                input_order,
                range_viewport_height,
                docked_viewport_height};
    }
};

auto parse_picker_date(ref<str> value, DateInputOrder order = DateInputOrder::Iso) -> Option<CivilDate>;
auto format_picker_date(CivilDate value, DateInputOrder order = DateInputOrder::Iso) -> String;
auto format_picker_date_label(CivilDate value, bool show_weekday = false) -> String;

// An earlier date or a third selection starts a new range.
auto select_date_range(DateRangeSelection selection, CivilDate day) -> DateRangeSelection;

// `month` selects the visible month in calendar mode. Its day is ignored.
[[vui::compose]]
auto date_picker(CivilDate month, Option<CivilDate> selected, DateSelectionAction changed,
                 DatePickerOptions options = {}, source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto date_range_picker(CivilDate month, DateRangeSelection selected, DateRangeSelectionAction changed,
                       DatePickerOptions options = {}, source_location source = source_location::current()) -> Element;

// Mount in a popup host. The caller owns the draft date and the confirmation actions.
[[vui::compose]]
auto docked_date_picker(compose::NodeRef anchor, CivilDate month, Option<CivilDate> selected,
                        DateSelectionAction changed, Element actions, Action<void(PopupCloseReason)> dismiss,
                        DatePickerOptions options = {}, source_location source = source_location::current()) -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::DatePickerOptions>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::DatePickerOptions> {
    auto clone() const -> vui::material3::DatePickerOptions { return self().clone(); }
};
