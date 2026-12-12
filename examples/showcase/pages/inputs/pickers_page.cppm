export module vui.material3.showcase:pages.inputs.pickers_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;
using rstd::time::Month;

export namespace showcase {
enum class PickerDialog {
    None,
    Date,
    DockedDate,
    Range,
    Clock,
    HorizontalClock,
    Scroll,
};

struct PickerDemoState {
    PickerDialog dialog {};
    Option<CivilDate> date, docked_date;
    DateRangeSelection range;
    CivilTime time { CivilTime::from_hms_nano(u8(9), u8(30), u8(), u32()).unwrap() };
    bool start_in_input {}, use_24_hour {};
    auto operator==(const PickerDemoState &) const -> bool = default;
};
}

namespace showcase {
namespace {
constexpr auto input_order = DateInputOrder::MonthDayYear;

auto sample_date_options() -> DatePickerOptions {
    return {
        .minimum = CivilDate::from_calendar_date(i32(1900), Month::January, u8(1)).ok(),
        .maximum = CivilDate::from_calendar_date(i32(2100), Month::December, u8(31)).ok(),
        .input_order = input_order
    };
}

auto sample_date_state(bool start_in_input) -> DatePickerStateOptions {
    return {
        .today = CivilDate::from_calendar_date(i32(2026), Month::May, u8(14)).ok(),
        .initial_mode = start_in_input ? DatePickerMode::Input : DatePickerMode::Calendar
    };
}

auto dismiss_picker(State<PickerDemoState> state) {
    return [state] {
        return state.update([](PickerDemoState next) {
            next.dialog = PickerDialog::None;
            return next;
        });
    };
}

auto open_picker(State<PickerDemoState> state, PickerDialog dialog, bool start_in_input = false) {
    return [state, dialog, start_in_input] {
        return state.update([dialog, start_in_input](PickerDemoState next) {
            next.dialog = dialog;
            next.start_in_input = start_in_input;
            return next;
        });
    };
}

auto selected_date_text(const Option<CivilDate> &date) -> String {
    return date ? format_picker_date(*date, input_order) : "Select date"_Str;
}

auto range_text(const DateRangeSelection &range) -> String {
    if (range.start && range.end)
        return rstd::format(
            "{} – {}",
            format_picker_date(*range.start, input_order),
            format_picker_date(*range.end, input_order));
    return range.start ? format_picker_date(*range.start, input_order)
                       : "Start date – End date"_Str;
}

[[vui::compose]]
auto preview(ref<str> title, String value, Vec<Element> actions, const Theme &theme, Scalar width)
    -> Element {
    return panel(
        compose::Column {
            material3::text({ .value = String::make(title), .role = TypographyRole::TitleMedium }),
            material3::text({ .value = rstd::move(value),
                              .role = TypographyRole::BodyMedium,
                              .color = Some(Color(theme.colors.on_surface_variant)) }),
            flow_row(rstd::move(actions), { .column_spacing = 8, .row_spacing = 8 }),
        }
            .gap(10),
        theme,
        width,
        16);
}

auto launch(
    ref<str> label, State<PickerDemoState> state, PickerDialog dialog, bool start_in_input = false)
    -> Element {
    return button({ .label = String::make(label),
                    .on_click = open_picker(state, dialog, start_in_input),
                    .variant = ButtonVariant::FilledTonal });
}

[[vui::compose]]
auto docked_field(
    Option<CivilDate> selected, State<PickerDemoState> state, compose::NodeRef anchor, Scalar width)
    -> Element {
    const Serial key =
        selected
            ? Serial(
                  rstd::time::days_from_calendar_date(
                      selected->year(),
                      selected->month(),
                      selected->day())
                      .unwrap()
                      .to_primitive()) +
                  1
            : 0;
    auto editor = compose::remember_ref<TextEdit>(EffectKeys { compose::Key { key } }, [selected] {
        const auto value = selected ? format_picker_date(*selected, input_order) : String {};
        return TextEdit::create(value.as_str()).unwrap();
    });
    return text_field({ .model = compose::require(editor.get())->clone(),
                        .label = "Date"_Str,
                        .placeholder = "MM/DD/YYYY"_Str,
                        .variant = TextFieldVariant::Outlined,
                        .read_only = true,
                        .trailing =
                            [state](const TextFieldContentScope &) {
                                return icon_button({ .label = "Open calendar"_Str,
                                                     .on_click = open_picker(state, PickerDialog::DockedDate),
                                                     .content = button_icon_slot(symbols::calendar_today()) });
                            } })
        .width(width)
        .reference(anchor);
}

[[vui::compose]]
auto inline_time_card(TimePickerState state, bool use_24_hour, Scalar width, const Theme &theme)
    -> Element {
    const auto picker_width = min(Scalar(280), width - 32);
    auto body = time_picker({ .state = state,
                              .options = {
                                  .width = picker_width,
                                  .use_24_hour = use_24_hour,
                                  .inline_layout = true,
                              } });
    auto mode = time_picker_mode_toggle({ .state = state });
    auto picker =
        use_24_hour
            ? compose::Row { rstd::move(body), rstd::move(mode) }.gap(8)
            : compose::Stack {
                  rstd::move(body),
                  rstd::move(mode)
                      .width(56)
                      .height(44)
                      .align_x(Alignment::End)
                      .align_y(Alignment::End),
              }
                  .width(picker_width);
    return panel(
        compose::Column {
            material3::text({ .value = "Inline"_Str, .role = TypographyRole::TitleMedium }),
            rstd::move(picker),
        }
            .gap(8),
        theme,
        width,
        16);
}

auto confirm_date(State<PickerDemoState> state, Option<CivilDate> PickerDemoState::*selected) {
    return [state, selected](CivilDate date) {
        return state.update([selected, date](PickerDemoState next) {
            next.*selected = Some(CivilDate(date));
            next.dialog = PickerDialog::None;
            return next;
        });
    };
}

[[vui::compose]]
auto date_dialog(State<PickerDemoState> state, Option<CivilDate> date, bool start_in_input)
    -> Element {
    auto picker = remember_date_picker_state(date, sample_date_state(start_in_input));
    return date_picker_dialog({ .state = picker,
                                .on_confirm = confirm_date(state, &PickerDemoState::date),
                                .on_dismiss_request = dismiss_picker(state),
                                .options = sample_date_options() });
}

[[vui::compose]]
auto date_range_dialog(State<PickerDemoState> state, DateRangeSelection range, bool start_in_input)
    -> Element {
    auto picker = remember_date_range_picker_state(range, sample_date_state(start_in_input));
    return date_range_picker_dialog({ .state = picker,
                                      .on_confirm =
                                          [state](DateRangeSelection selected) {
                                              return state.update([selected](PickerDemoState next) {
                                                  next.range = selected;
                                                  next.dialog = PickerDialog::None;
                                                  return next;
                                              });
                                          },
                                      .on_dismiss_request = dismiss_picker(state),
                                      .options = sample_date_options() });
}

[[vui::compose]]
auto docked_dialog(State<PickerDemoState> state, Option<CivilDate> date, compose::NodeRef anchor)
    -> Element {
    auto picker = remember_date_picker_state(date, sample_date_state(false));
    return docked_date_picker({ .anchor = anchor,
                                .state = picker,
                                .on_confirm = confirm_date(state, &PickerDemoState::docked_date),
                                .on_dismiss_request = dismiss_picker(state),
                                .options = sample_date_options() });
}

[[vui::compose]]
auto time_dialog(
    State<PickerDemoState> state, CivilTime time, TimePickerMode mode, TimePickerOptions options)
    -> Element {
    auto picker = remember_time_picker_state(time, mode);
    return time_picker_dialog({ .state = picker,
                                .on_confirm =
                                    [state](CivilTime selected) {
                                        return state.update([selected](PickerDemoState next) {
                                            next.time = selected;
                                            next.dialog = PickerDialog::None;
                                            return next;
                                        });
                                    },
                                .on_dismiss_request = dismiss_picker(state),
                                .options = options });
}
}
}

export namespace showcase {
[[vui::compose]]
auto date_pickers_page(
    const Theme &theme, Scalar width, State<PickerDemoState> state, compose::NodeRef anchor)
    -> Element {
    const auto settings = compose::snapshot(state);
    return compose::Column {
        panel(
            compose::Column {
                material3::text({ .value = "Docked"_Str, .role = TypographyRole::TitleMedium }),
                docked_field(settings->docked_date, state, anchor, min(Scalar(336), width - 32)),
            }
                .gap(12),
            theme,
            width,
            16),
        preview("Modal"_str,
                selected_date_text(settings->date),
                elements({
                    launch("Edit date"_str, state, PickerDialog::Date),
                    launch("Type date"_str, state, PickerDialog::Date, true),
                }),
                theme,
                width),
        preview("Date range"_str,
                range_text(settings->range),
                elements({
                    launch("Edit date range"_str, state, PickerDialog::Range),
                    launch("Type date range"_str, state, PickerDialog::Range, true),
                }),
                theme,
                width),
    }
        .gap(12);
}

[[vui::compose]]
auto time_pickers_page(
    const Theme &theme, Scalar width, State<PickerDemoState> state, TimePickerState inline_time)
    -> Element {
    const auto settings = compose::snapshot(state);
    auto format = switch_control(
        { .label = "24-hour format"_Str, .checked = settings->use_24_hour, .on_change = [state](bool value) {
             (void)state.update([value](PickerDemoState next) {
                 next.use_24_hour = value;
                 return next;
             });
         } });
    return compose::Column {
        compose::Row {
            rstd::move(format),
            material3::text({ .value = "24-hour format"_Str, .role = TypographyRole::BodyMedium })
                .align_y(Alignment::Center),
        }
            .gap(10),
        preview("Dial"_str,
                format_picker_time(settings->time, settings->use_24_hour),
                elements({
                    launch("Edit time"_str, state, PickerDialog::Clock),
                    launch("Horizontal dial"_str, state, PickerDialog::HorizontalClock),
                }),
                theme,
                width),
        preview("Modal"_str,
                format_picker_time(settings->time, settings->use_24_hour),
                elements({
                    launch("Scroll time"_str, state, PickerDialog::Scroll),
                    launch("Enter time"_str, state, PickerDialog::Clock, true),
                }),
                theme,
                width),
        inline_time_card(inline_time, settings->use_24_hour, width, theme),
    }
        .gap(12);
}

[[vui::compose]]
auto picker_overlays(State<PickerDemoState> state, compose::NodeRef anchor) -> Element {
    const auto current = compose::snapshot(state);
    switch (current->dialog) {
    case PickerDialog::None:
        return fragment();
    case PickerDialog::Date:
        return date_dialog(state, current->date, current->start_in_input);
    case PickerDialog::DockedDate:
        return docked_dialog(state, current->docked_date, anchor);
    case PickerDialog::Range:
        return date_range_dialog(state, current->range, current->start_in_input);
    case PickerDialog::Clock:
        return time_dialog(
            state,
            current->time,
            current->start_in_input ? TimePickerMode::Input : TimePickerMode::Dial,
            { .use_24_hour = current->use_24_hour });
    case PickerDialog::HorizontalClock:
        return time_dialog(
            state,
            current->time,
            TimePickerMode::Dial,
            { .use_24_hour = current->use_24_hour, .layout = TimePickerLayout::Horizontal });
    case PickerDialog::Scroll:
        return time_dialog(
            state,
            current->time,
            TimePickerMode::Scroll,
            { .use_24_hour = current->use_24_hour });
    }
    return fragment();
}
}
