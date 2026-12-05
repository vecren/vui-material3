export module vui.material3.showcase:pages.inputs.pickers_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::time::Month;

export namespace showcase {
enum class PickerDialog { None, Date, DockedDate, Range, Clock, HorizontalClock, Scroll };

struct PickerDemoState {
    PickerDialog dialog{};
    CivilDate month{CivilDate::from_calendar_date(i32(2026), Month::May, u8(1)).unwrap()};
    Option<CivilDate> date, docked_date, draft_date;
    DateRangeSelection range, draft_range;
    CivilTime time{CivilTime::from_hms_nano(u8(9), u8(30), u8(), u32()).unwrap()};
    CivilTime inline_time{time}, last_time{time};
    Option<CivilTime> draft_time;
    bool typed{}, inline_typed{}, use_24_hour{};
    auto operator==(const PickerDemoState &) const -> bool = default;
};
}

namespace showcase {
namespace {
constexpr auto input_order = DateInputOrder::MonthDayYear;

auto is_time(PickerDialog dialog) -> bool {
    return dialog == PickerDialog::Clock || dialog == PickerDialog::HorizontalClock || dialog == PickerDialog::Scroll;
}

auto close_picker(State<PickerDemoState> state) -> ClickAction {
    return ClickAction{[state] {
        (void)state.update([](PickerDemoState next) {
            next.dialog = PickerDialog::None;
            return next;
        });
    }};
}

auto open_picker(State<PickerDemoState> state, PickerDialog picker, bool typed = false) -> ClickAction {
    return ClickAction{[state, picker, typed] {
        (void)state.update([picker, typed](PickerDemoState next) {
            next.dialog = picker;
            next.typed = typed;
            if (is_time(picker)) {
                next.draft_time = Some(CivilTime(next.time));
                next.last_time = next.time;
            } else {
                next.draft_date = picker == PickerDialog::DockedDate ? next.docked_date : next.date;
                next.draft_range = next.range;
                auto date = picker == PickerDialog::Range ? next.range.start : next.draft_date;
                next.month = date.unwrap_or(CivilDate::from_calendar_date(i32(2026), Month::May, u8(1)).unwrap());
            }
            return next;
        });
    }};
}

auto commit_picker(State<PickerDemoState> state) -> ClickAction {
    return ClickAction{[state] {
        (void)state.update([](PickerDemoState next) {
            if (next.dialog == PickerDialog::Date)
                next.date = next.draft_date;
            else if (next.dialog == PickerDialog::DockedDate)
                next.docked_date = next.draft_date;
            else if (next.dialog == PickerDialog::Range)
                next.range = next.draft_range;
            else if (is_time(next.dialog) && next.draft_time)
                next.time = *next.draft_time;
            next.dialog = PickerDialog::None;
            return next;
        });
    }};
}

auto toggle_mode(State<PickerDemoState> state) -> ClickAction {
    return ClickAction{[state] {
        (void)state.update([](PickerDemoState next) {
            next.typed = !next.typed;
            if (!next.typed && is_time(next.dialog) && !next.draft_time)
                next.draft_time = Some(CivilTime(next.last_time));
            return next;
        });
    }};
}

auto ready(const PickerDemoState &settings) -> bool {
    if (is_time(settings.dialog))
        return settings.draft_time.is_some();
    return settings.dialog == PickerDialog::Range ? bool(settings.draft_range.start && settings.draft_range.end)
                                                  : settings.draft_date.is_some();
}

auto preview(ref<str> title, String value, Vec<Element> actions, const Theme &theme, Scalar width) -> Element {
    return panel(
        compose::Column{
            label(title, theme, TypographyRole::TitleMedium),
            label(value.as_str(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
            flow_row(rstd::move(actions), {.column_spacing = 8, .row_spacing = 8}),
        }
            .gap(10),
        theme, width, 16);
}

auto launch(ref<str> label, State<PickerDemoState> state, PickerDialog picker, bool typed = false) -> Element {
    return button(String::make(label), open_picker(state, picker, typed), {.variant = ButtonVariant::FilledTonal});
}

auto action_icon(ref<str> name, VectorIcon icon, ClickAction action) -> Element {
    return icon_button(String::make(name), button_icon_slot(icon), rstd::move(action));
}

auto range_text(const DateRangeSelection &range) -> String {
    if (range.start && range.end)
        return rstd::format("{} – {}", format_picker_date(*range.start, input_order),
                            format_picker_date(*range.end, input_order));
    return range.start ? format_picker_date(*range.start, input_order) : "Start date – End date"_Str;
}

auto date_options(const PickerDemoState &settings, State<PickerDemoState> state, Scalar width, Scalar height)
    -> DatePickerOptions {
    return {
        .width = width,
        .mode = settings.typed ? DatePickerMode::Input : DatePickerMode::Calendar,
        .minimum = CivilDate::from_calendar_date(i32(1900), Month::January, u8(1)).ok(),
        .maximum = CivilDate::from_calendar_date(i32(2100), Month::December, u8(31)).ok(),
        .today = CivilDate::from_calendar_date(i32(2026), Month::May, u8(14)).ok(),
        .month_changed = Some(DateMonthAction{[state](CivilDate month) {
            (void)state.update([month](PickerDemoState next) {
                next.month = month;
                return next;
            });
        }}),
        .input_order = input_order,
        .range_viewport_height = height,
        .docked_viewport_height = height,
    };
}

auto date_changed(State<PickerDemoState> state) -> DateSelectionAction {
    return DateSelectionAction{[state](Option<CivilDate> date) {
        (void)state.update([date](PickerDemoState next) {
            next.draft_date = date;
            if (next.typed && date)
                next.month = *date;
            return next;
        });
    }};
}

auto range_changed(State<PickerDemoState> state) -> DateRangeSelectionAction {
    return DateRangeSelectionAction{[state](DateRangeSelection range) {
        (void)state.update([range](PickerDemoState next) {
            next.draft_range = range;
            if (next.typed && range.start)
                next.month = *range.start;
            return next;
        });
    }};
}

auto time_changed(State<PickerDemoState> state) -> TimeInputAction {
    return TimeInputAction{[state](Option<CivilTime> value) {
        (void)state.update([value](PickerDemoState next) {
            next.draft_time = value;
            if (value)
                next.last_time = *value;
            return next;
        });
    }};
}

[[vui::compose]]
auto time_editor(PickerDemoState settings, State<PickerDemoState> state, Scalar width) -> Element {
    const auto options = TimePickerOptions{
        .width = width,
        .use_24_hour = settings.use_24_hour,
        .layout = settings.dialog == PickerDialog::HorizontalClock ? TimePickerLayout::Horizontal
                                                                   : TimePickerLayout::Vertical,
        .focus_input = settings.typed,
    };
    auto edited = time_changed(state);
    if (settings.typed)
        return time_input(settings.last_time, rstd::move(edited), options);
    auto select = TimeSelectionAction{[edited](CivilTime time) { edited(Some(time)); }};
    if (settings.dialog == PickerDialog::Scroll)
        return time_scroll(settings.last_time, rstd::move(select), options);
    return time_picker(settings.last_time, rstd::move(select), options);
}

[[vui::compose]]
auto docked_field(const PickerDemoState &settings, State<PickerDemoState> state, compose::NodeRef anchor, Scalar width)
    -> Element {
    const Serial key =
        settings.docked_date
            ? Serial(rstd::time::days_from_calendar_date(settings.docked_date->year(), settings.docked_date->month(),
                                                         settings.docked_date->day())
                         .unwrap()
                         .to_primitive()) +
                  1
            : 0;
    auto editor = compose::remember<TextEdit>(EffectKeys{compose::Key{key}}, [date = settings.docked_date] {
        auto value = date ? format_picker_date(*date, input_order) : String{};
        return TextEdit::create(value.as_str()).unwrap();
    });
    return text_field(*compose::require(editor.get()),
                      {.label = "Date"_Str,
                       .placeholder = "MM/DD/YYYY"_Str,
                       .trailing = Some(TextFieldContent{[state](const TextFieldContentScope &) {
                           return action_icon("Open calendar"_str, symbols::calendar_today(),
                                              open_picker(state, PickerDialog::DockedDate));
                       }})},
                      {.variant = TextFieldVariant::Outlined, .read_only = true})
        .layout(LayoutStyle{.width = Some(width)})
        .reference(anchor);
}

[[vui::compose]]
auto inline_time(const PickerDemoState &settings, State<PickerDemoState> state, Scalar width, const Theme &theme)
    -> Element {
    auto edited = TimeInputAction{[state](Option<CivilTime> value) {
        if (value)
            (void)state.update([value](PickerDemoState next) {
                next.inline_time = *value;
                return next;
            });
    }};
    auto options = TimePickerOptions{
        .width = min(Scalar(280), width - 32), .use_24_hour = settings.use_24_hour, .inline_layout = true};
    auto body = settings.inline_typed
                    ? time_input(settings.inline_time, edited, options)
                    : time_scroll(settings.inline_time,
                                  TimeSelectionAction{[edited](CivilTime time) { edited(Some(time)); }}, options);
    auto mode = action_icon(settings.inline_typed ? "Use scroll picker"_str : "Type time"_str,
                            settings.inline_typed ? symbols::schedule() : symbols::keyboard(), ClickAction{[state] {
                                (void)state.update([](PickerDemoState next) {
                                    next.inline_typed = !next.inline_typed;
                                    return next;
                                });
                            }});
    auto picker =
        settings.use_24_hour
            ? compose::Row{rstd::move(body), rstd::move(mode)}.gap(8)
            : compose::Stack{rstd::move(body), rstd::move(mode).layout(LayoutStyle{.width = Some(Scalar(56)),
                                                                                   .height = Some(Scalar(44)),
                                                                                   .horizontal = Alignment::End,
                                                                                   .vertical = Alignment::End})}
                  .layout(LayoutStyle{.width = Some(Scalar(options.width))});
    return panel(compose::Column{label("Inline"_str, theme, TypographyRole::TitleMedium), rstd::move(picker)}.gap(8),
                 theme, width, 16);
}
}
}

export namespace showcase {
[[vui::compose]]
auto date_pickers_page(const Theme &theme, Scalar width, State<PickerDemoState> state, compose::NodeRef anchor)
    -> Element {
    const auto settings = compose::read(state.value()).value();
    auto single =
        preview("Modal"_str, settings.date ? format_picker_date(*settings.date, input_order) : "Select date"_Str,
                elements({launch("Edit date"_str, state, PickerDialog::Date),
                          launch("Type date"_str, state, PickerDialog::Date, true)}),
                theme, width);
    auto docked = panel(compose::Column{label("Docked"_str, theme, TypographyRole::TitleMedium),
                                        docked_field(settings, state, anchor, min(Scalar(336), width - 32))}
                            .gap(12),
                        theme, width, 16);
    auto range = preview("Date range"_str, range_text(settings.range),
                         elements({launch("Edit date range"_str, state, PickerDialog::Range),
                                   launch("Type date range"_str, state, PickerDialog::Range, true)}),
                         theme, width);
    return compose::Column{rstd::move(docked), rstd::move(single), rstd::move(range)}.gap(12);
}

[[vui::compose]]
auto time_pickers_page(const Theme &theme, Scalar width, State<PickerDemoState> state) -> Element {
    const auto settings = compose::read(state.value()).value();
    auto format = switch_control("24-hour format"_Str, settings.use_24_hour, Action<void(bool)>{[state](bool value) {
                                     (void)state.update([value](PickerDemoState next) {
                                         next.use_24_hour = value;
                                         return next;
                                     });
                                 }});
    auto analog = preview("Dial"_str, format_picker_time(settings.time, settings.use_24_hour),
                          elements({launch("Edit time"_str, state, PickerDialog::Clock),
                                    launch("Horizontal dial"_str, state, PickerDialog::HorizontalClock)}),
                          theme, width);
    auto digital = preview("Modal"_str, format_picker_time(settings.time, settings.use_24_hour),
                           elements({launch("Scroll time"_str, state, PickerDialog::Scroll),
                                     launch("Enter time"_str, state, PickerDialog::Clock, true)}),
                           theme, width);
    auto format_row = compose::Row{rstd::move(format), label("24-hour format"_str, theme, TypographyRole::BodyMedium)
                                                           .layout(LayoutStyle{.vertical = Alignment::Center})}
                          .gap(10);
    return compose::Column{rstd::move(format_row), rstd::move(analog), rstd::move(digital),
                           inline_time(settings, state, width, theme)}
        .gap(12);
}

[[vui::compose]]
auto picker_overlays(const Theme &theme, State<PickerDemoState> state, Size size, compose::NodeRef anchor) -> Element {
    const auto settings = compose::read(state.value()).value();
    if (settings.dialog == PickerDialog::None)
        return fragment({});
    const auto dismiss = close_picker(state);
    const auto on_dismiss = Action<void(PopupCloseReason)>{[dismiss](PopupCloseReason) { dismiss(); }};
    auto confirm = button("OK"_Str, commit_picker(state), {.variant = ButtonVariant::Text, .enabled = ready(settings)});
    auto cancel = button("Cancel"_Str, dismiss, {.variant = ButtonVariant::Text});
    if (settings.dialog == PickerDialog::DockedDate) {
        const auto width = max(Scalar(196), min(Scalar(336), size.width - 40));
        return docked_date_picker(anchor, settings.month, settings.draft_date, date_changed(state),
                                  compose::Row{rstd::move(cancel), rstd::move(confirm)}.gap(8).layout(
                                      LayoutStyle{.horizontal = Alignment::End}),
                                  on_dismiss,
                                  date_options(settings, state, width, max(Scalar(124), size.height - 112)));
    }

    const bool time = is_time(settings.dialog);
    const bool range = settings.dialog == PickerDialog::Range;
    const bool horizontal = settings.dialog == PickerDialog::HorizontalClock && !settings.typed;
    const Scalar preferred = time ? horizontal ? 572 : 304 : 360;
    const auto width = max(Scalar(220), min(preferred, size.width - 32));
    const auto padding = horizontal ? Scalar(24) : Scalar(12);
    const auto body_width = width - 2 * padding;
    auto mode = action_icon(settings.typed ? (time ? "Use time picker"_str : "Show calendar"_str)
                                           : (time ? "Type time"_str : "Type date"_str),
                            settings.typed ? (time ? symbols::schedule() : symbols::calendar_today())
                                           : (time ? symbols::keyboard() : symbols::edit()),
                            toggle_mode(state));
    const bool single_calendar = !time && !range && !settings.typed;
    Vec<Element> sections;
    if (!time) {
        const auto caption = range ? "Select date range"_str : "Select date"_str;
        String headline;
        if (settings.typed)
            headline = range ? "Enter dates"_Str : "Enter date"_Str;
        else if (range) {
            const auto &draft = settings.draft_range;
            headline = draft.start && draft.end ? rstd::format("{} – {}", format_picker_date_label(*draft.start),
                                                               format_picker_date_label(*draft.end))
                       : draft.start            ? format_picker_date_label(*draft.start)
                                                : "Start date – End date"_Str;
        } else
            headline = settings.draft_date ? format_picker_date_label(*settings.draft_date, true) : "Choose a date"_Str;

        auto headline_text =
            label(headline.as_str(), theme, range ? TypographyRole::TitleLarge : TypographyRole::HeadlineLarge)
                .layout(LayoutStyle{.vertical = Alignment::Center, .weight = 1});
        sections.push(compose::Column{
            label(caption, theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant),
            compose::Row{rstd::move(headline_text), rstd::move(mode)}.gap(8),
        }
                          .gap(single_calendar ? 8 : 12)
                          .padding(single_calendar ? 8 : 12));
        sections.push(horizontal_divider({.color = Some(Color(theme.colors.outline_variant))}));
    }

    if (range && !settings.typed) {
        sections.push(date_range_picker(settings.month, settings.draft_range, range_changed(state),
                                        date_options(settings, state, body_width, size.height))
                          .layout(LayoutStyle{.weight = 1}));
    } else {
        const auto editor_width = !time && settings.typed ? body_width - 24 : body_width;
        auto content = time    ? time_editor(settings, state, editor_width)
                       : range ? date_range_picker(settings.month, settings.draft_range, range_changed(state),
                                                   date_options(settings, state, editor_width, 320))
                               : date_picker(settings.month, settings.draft_date, date_changed(state),
                                             date_options(settings, state, editor_width, 320));
        if (!time && settings.typed)
            content = compose::Stack{rstd::move(content)}.padding(12);
        sections.push(scroll_view(rstd::move(content),
                                  {.motion = {.enabled = true},
                                   .viewport_layout = {.fit_width = true, .fit_height = true, .clip_when_fits = false}})
                          .style(NodeStyleBuilder{}
                                     .width(body_width)
                                     .max_height(max(Scalar(124), size.height - (time ? 144 : 216)))
                                     .build()));
    }

    Vec<Element> footer;
    if (time)
        footer.push(rstd::move(mode));
    footer.push(compose::Stack{}.layout(LayoutStyle{.weight = 1}).hit_self(false));
    footer.push(rstd::move(cancel));
    footer.push(rstd::move(confirm));
    sections.push(compose::Row{rstd::move(footer)}.gap(8));
    const auto shape = theme.shapes.extra_large;
    auto pane = compose::Column{rstd::move(sections)}.style(
        NodeStyleBuilder{}
            .width(width)
            .padding(padding)
            .gap(time              ? 12
                 : single_calendar ? 4
                                   : 8)
            .radius(shape.radii.top_left)
            .background(time ? theme.colors.surface_container_low : theme.colors.surface_container_high)
            .build());
    return basic_alert_dialog(rstd::move(pane), on_dismiss, {.width = Some(Scalar(width))});
}
}
