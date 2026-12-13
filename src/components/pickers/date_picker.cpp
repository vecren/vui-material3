module vui.material3;
import :components.pickers.date_picker;
import :components.basics.divider;
import :components.buttons.button;
import :components.buttons.icon_button;
import :components.inputs.text_field;
import :components.popups.alert_dialog;
import :components.popups.popup_surface;
import :styles.text;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::time::Month;
using rstd::time::OffsetDateTime;
using rstd::rc::Rc;
using vui::compose::semantics;

namespace vui::material3 {
namespace {
constexpr ref<str> month_labels[] { "January"_str, "February"_str, "March"_str, "April"_str, "May"_str, "June"_str, "July"_str, "August"_str, "September"_str, "October"_str, "November"_str, "December"_str };
constexpr ref<str> weekdays[] { "Sun"_str, "Mon"_str, "Tue"_str, "Wed"_str, "Thu"_str, "Fri"_str, "Sat"_str };
namespace date_tokens = tokens::DatePickerModalTokens;
constexpr Scalar month_button_width = 48, docked_step_width = 28;
constexpr Scalar day_row_height = 48, weekdays_height = 24, range_weekdays_height = 36;
constexpr unsigned week_rows = 6;

enum class CalendarView { Days,
                          Months,
                          Years };

auto month_index(CivilDate month) -> int {
    return month.year().to_primitive() * 12 + int(month.month().number().to_primitive()) - 1;
}

auto indexed_month(int index) -> CivilDate {
    const auto year = index / 12;
    return CivilDate::from_calendar_date(i32(year), Month::from_number(u8(index % 12 + 1)).unwrap(), u8(1)).unwrap();
}

auto lower_month(const DatePickerOptions &options) -> int {
    return options.minimum ? max(0, month_index(*options.minimum)) : 0;
}

auto upper_month(const DatePickerOptions &options) -> int {
    return options.maximum ? min(119999, month_index(*options.maximum)) : 119999;
}

auto visible_month(CivilDate month, const DatePickerOptions &options) -> CivilDate {
    return indexed_month(min(max(month_index(month), lower_month(options)), upper_month(options)));
}

auto month_day(CivilDate month, unsigned day) -> CivilDate {
    return CivilDate::from_calendar_date(month.year(), month.month(), u8(day)).unwrap();
}

auto month_offset(CivilDate month, int direction) -> Option<CivilDate> {
    const auto index = month_index(month) + direction;
    return index >= 0 && index <= 119999 ? Some(indexed_month(index)) : None<CivilDate>();
}

auto weekday_of(CivilDate date) -> unsigned {
    const auto epoch = rstd::time::days_from_calendar_date(date.year(), date.month(), date.day()).unwrap();
    const auto days = (epoch.to_primitive() + 4) % 7;
    return static_cast<unsigned>(days < 0 ? days + 7 : days);
}

auto days_in_month(CivilDate month) -> unsigned {
    for (auto day : { 31u, 30u, 29u, 28u })
        if (CivilDate::from_calendar_date(month.year(), month.month(), u8(day)).is_ok())
            return day;
    return 0;
}

auto within_limits(CivilDate day, const DatePickerOptions &options) -> bool {
    return (!options.minimum || day >= *options.minimum) && (!options.maximum || day <= *options.maximum);
}

auto selectable(CivilDate day, const DatePickerOptions &options) -> bool {
    return within_limits(day, options) && (!options.selectable || (*options.selectable)(day));
}

auto month_available(CivilDate first, const DatePickerOptions &options) -> bool {
    return (!options.minimum || month_day(first, days_in_month(first)) >= *options.minimum) &&
           (!options.maximum || first <= *options.maximum);
}

auto box(Scalar width, Scalar height) -> NodeStyle {
    return NodeStyleBuilder {}.width(width).height(height).hit_self(false).build();
}

auto centered_text(ref<str> value, const Theme &theme, TypographyRole role, Color color, Scalar width, Scalar height)
    -> Element {
    auto caption = compose::text(value).format(theme.typography.get(role).format()).color(color);
    return compose::Stack {
        rstd::move(caption).style(NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).build())
    }
        .style(box(width, height));
}

auto navigation_button(ref<str> caption, ref<str> label, ClickAction action, Scalar width, bool enabled,
                       const Theme &theme, Option<bool> expanded = {}) -> Element {
    const bool menu = expanded.is_some();
    const auto role = menu ? TypographyRole::LabelLarge : TypographyRole::TitleLarge;
    auto appearance = button_style(theme, ButtonVariant::Text);
    appearance.content = theme.colors.on_surface_variant;
    appearance.content_padding = {};
    appearance.minimum_interactive_size = 0;
    appearance.minimum_width = width;
    appearance.container_height = 40;
    auto control = button({ .label = menu ? rstd::format("{}  ▾", caption) : String::make(caption),
                            .on_click = rstd::move(action),
                            .enabled = enabled,
                            .variant = ButtonVariant::Text,
                            .style = Some(appearance),
                            .label_format = Some(TextFormatValue(theme.typography.get(role).format())) });
    return rstd::move(control)
        .layout(LayoutStyle { .width = Some(width), .height = Some(Scalar(40)) })
        .modifier(compose::Modifier {}.then(semantics({ .label = Some(String::make(label)), .expanded = expanded })));
}

auto step_period(bool next, CivilDate month, const DatePickerOptions &options, const Theme &theme, int step = 1,
                 Scalar width = month_button_width) -> Element {
    const auto destination = month_offset(month, next ? step : -step);
    const auto label =
        step == 1 ? (next ? "Next month"_str : "Previous month"_str) : (next ? "Next year"_str : "Previous year"_str);
    const bool forward_arrow = next != options.right_to_left;
    return navigation_button(
        forward_arrow ? "›"_str : "‹"_str,
        label,
        ClickAction { [destination, changed = options.month_changed] {
            if (destination && changed)
                (*changed)(*destination);
        } },
        width,
        options.enabled && options.month_changed && destination && month_available(*destination, options),
        theme);
}

auto date_cell(CivilDate day, const DateRangeSelection &selected, const Theme &theme, const DatePickerOptions &options,
               const DateMonthAction &picked, Scalar cell) -> Element {
    const bool is_start = selected.start && day == *selected.start;
    const bool is_end = selected.end && day == *selected.end;
    const bool fills_before = selected.start && selected.end && *selected.start < day && day <= *selected.end;
    const bool fills_after = selected.start && selected.end && *selected.start <= day && day < *selected.end;
    const bool today = options.today && day == *options.today;
    const auto variant = is_start || is_end ? ButtonVariant::Filled
                         : today            ? ButtonVariant::Outlined
                                            : ButtonVariant::Text;
    auto appearance = button_style(theme, variant);
    const auto extent = min(cell, date_tokens::DateContainerWidth);
    appearance.minimum_width = extent;
    appearance.minimum_interactive_size = extent;
    appearance.container_height = extent;
    appearance.content_padding = {};
    appearance.radius = extent / 2;
    appearance.content = theme.colors.get(is_start || is_end ? date_tokens::DateSelectedLabelTextColor
                                                             : date_tokens::DateUnselectedLabelTextColor);
    if (fills_before && fills_after)
        appearance.content = theme.colors.get(date_tokens::SelectionDateInRangeRangeLabelTextColor);
    if (today && !is_start && !is_end) {
        appearance.content = theme.colors.get(date_tokens::DateTodayLabelTextColor);
        appearance.outline = theme.colors.get(date_tokens::DateTodayContainerOutlineColor);
    }
    auto control = button({ .label = rstd::format("{}", day.day()),
                            .on_click = [picked, day] {
                                picked(day);
                            },
                            .enabled = options.enabled && selectable(day, options),
                            .variant = variant,
                            .style = Some(appearance),
                            .size = Some(ButtonSize::ExtraSmall),
                            .label_format = Some(TextFormatValue(theme.typography.get(date_tokens::DateLabelTextFont).format())) })
                       .layout(LayoutStyle { .width = Some(Scalar(extent)), .horizontal = Alignment::Center, .vertical = Alignment::Center });
    auto description = semantics({ .label = Some(format_picker_date(day)), .selected = Some(is_start || is_end) });
    Vec<Element> layers;
    if (fills_before || fills_after) {
        const auto align_right = fills_after != options.right_to_left;
        const auto band_height = min(extent, date_tokens::RangeSelectionActiveIndicatorContainerHeight);
        layers.push(
            compose::native(LayoutKind::Leaf)
                .style(NodeStyleBuilder {}
                           .width(fills_before && fills_after ? cell : cell / 2)
                           .height(band_height)
                           .horizontal(align_right ? Alignment::End : Alignment::Start)
                           .vertical(Alignment::Center)
                           .background(theme.colors.get(date_tokens::RangeSelectionActiveIndicatorContainerColor))
                           .hit_test_visible(false)
                           .build()));
    }
    layers.push(rstd::move(control).modifier(compose::Modifier {}.then(rstd::move(description))));
    const auto ordinal = rstd::time::days_from_calendar_date(day.year(), day.month(), day.day()).unwrap();
    return compose::Stack { rstd::move(layers) }
        .style(box(cell, day_row_height))
        .key(compose::Key { Serial(ordinal.to_primitive()) });
}

auto weekday_row(const Theme &theme, const DatePickerOptions &options, Scalar height = weekdays_height) -> Element {
    Vec<Element> names;
    for (unsigned column = 0; column < 7; ++column) {
        const auto index = options.right_to_left ? 6 - column : column;
        const auto name = weekdays[(options.first_weekday + index) % 7];
        names.push(centered_text(name->get(usize(), usize(1)).unwrap(), theme, TypographyRole::BodyMedium, theme.colors.get(date_tokens::WeekdaysLabelTextColor), options.width / 7, weekdays_height));
    }
    return compose::Row { rstd::move(names) };
}

auto month_title(CivilDate month) -> String {
    return rstd::format("{} {}", month_labels[month.month().number().to_primitive() - 1], month.year());
}

auto month_grid(CivilDate month, const DateRangeSelection &selected, const Theme &theme,
                const DatePickerOptions &options, const DateMonthAction &picked, bool show_adjacent) -> Element {
    const auto cell = options.width / 7;
    const auto first = weekday_of(month_day(month, 1));
    const auto start = (first + 7 - options.first_weekday) % 7;
    const auto count = days_in_month(month);
    const auto previous = month_offset(month, -1);
    const auto next = month_offset(month, 1);
    Vec<Element> children;
    for (unsigned row = 0; row < week_rows; ++row) {
        Vec<Element> dates;
        for (unsigned column = 0; column < 7; ++column) {
            const auto index = row * 7 + (options.right_to_left ? 6 - column : column);
            if (index >= start && index < start + count) {
                dates.push(date_cell(month_day(month, index - start + 1), selected, theme, options, picked, cell));
            } else if (show_adjacent && (index < start ? previous.is_some() : next.is_some())) {
                const auto day =
                    index < start ? days_in_month(*previous) - (start - index) + 1 : index - start - count + 1;
                const auto label = rstd::format("{}", day);
                dates.push(centered_text(label.as_str(), theme, TypographyRole::BodyLarge, theme.colors.on_surface_variant.modulate({ .38f, .38f, .38f, .38f }), cell, day_row_height));
            } else {
                dates.push(compose::Stack {}.style(box(cell, day_row_height)));
            }
        }
        children.push(compose::Row { rstd::move(dates) });
    }
    return compose::Column { rstd::move(children) };
}

auto browse_button(ref<str> label, bool selected, bool enabled, Scalar width, ClickAction action, const Theme &theme,
                   bool docked) -> Element {
    const auto variant = selected ? ButtonVariant::Filled : ButtonVariant::Text;
    auto appearance = button_style(theme, variant);
    const auto extent = docked ? width : min(width, date_tokens::YearContainerWidth);
    appearance.minimum_width = extent;
    appearance.minimum_interactive_size = 0;
    appearance.container_height = docked ? 44 : date_tokens::YearContainerHeight;
    appearance.content_padding = {};
    appearance.radius = docked ? 4 : date_tokens::YearContainerHeight / 2;
    if (!selected)
        appearance.content = theme.colors.on_surface_variant;
    if (docked && selected) {
        appearance.container = theme.colors.secondary_container;
        appearance.content = theme.colors.on_secondary_container;
    }
    auto control = button(
        { .label = String::make(label),
          .on_click = rstd::move(action),
          .enabled = enabled,
          .variant = variant,
          .style = Some(appearance),
          .label_format = Some(TextFormatValue(theme.typography.get(date_tokens::YearLabelTextFont).format())) });
    auto item = rstd::move(control)
                    .layout(LayoutStyle { .width = Some(Scalar(extent)), .horizontal = Alignment::Center, .vertical = Alignment::Center })
                    .modifier(compose::Modifier {}.then(semantics({ .label = Some(String::make(label)), .selected = Some(selected) })));
    return compose::Stack { rstd::move(item) }.style(box(width, 48));
}

[[vui::compose]]
auto calendar_menu(CivilDate month, const Theme &theme, const DatePickerOptions &options, CalendarView view,
                   DateMonthAction navigate, bool docked) -> Element {
    const auto low = lower_month(options);
    const auto high = upper_month(options);
    const auto year = month.year().to_primitive();
    const auto current = month.month().number().to_primitive() - 1;
    const auto first = view == CalendarView::Months ? 0 : low / 12;
    const auto last = view == CalendarView::Months ? 11 : high / 12;
    const auto at = view == CalendarView::Months ? int(current) : year;
    const Index columns = docked ? 1 : 3;
    constexpr Scalar row_extent = 48;
    const auto width = options.width;
    auto state = compose::remember([at, first, columns] {
        const auto row = Index(at - first) / columns;
        return compose::LazyState::restore({ row > 2 ? row - 2 : Index {}, 0 }).unwrap();
    });
    auto content = compose::lazy_content([&](compose::LazyListScope &list) {
        list.items(
            Index(last - first) / columns + 1,
            [=, enabled = options.enabled, rtl = options.right_to_left](Index row) -> Element {
                Vec<Element> items;
                for (Index column = 0; column < columns; ++column) {
                    const auto physical = rtl ? columns - 1 - column : column;
                    const auto item = first + int(row * columns + physical);
                    if (item > last) {
                        items.push(compose::Stack {}.style(box(width / Scalar(columns), row_extent)));
                        continue;
                    }
                    const auto label =
                        view == CalendarView::Months ? String::make(month_labels[item]) : rstd::format("{}", item);
                    const auto index = view == CalendarView::Months ? year * 12 + item
                                                                    : min(max(item * 12 + int(current), low), high);
                    items.push(browse_button(label.as_str(),
                                             item == at,
                                             enabled && index >= low && index <= high,
                                             width / Scalar(columns),
                                             ClickAction { [navigate, index] {
                                                 navigate(indexed_month(index));
                                             } },
                                             theme,
                                             docked));
                }
                return compose::Row { rstd::move(items) }.layout(
                    LayoutStyle { .height = Some(Scalar(row_extent)) });
            });
    });
    return compose::lazy_column({ .state = state, .estimated_extent = row_extent }, rstd::move(content))
        .style(NodeStyleBuilder {}.width(width).height(row_extent * week_rows).build());
}

[[vui::compose]]
auto calendar(CivilDate month, const DateRangeSelection &selected, const Theme &theme, const DatePickerOptions &options,
              DateMonthAction picked, bool docked = false) -> Element {
    auto view = compose::state(CalendarView::Days);
    const auto mode = compose::read(view.value());
    const auto toggle = [view, mode](CalendarView next) {
        return ClickAction { [view, mode, next] {
            (void)view.set(mode == next ? CalendarView::Days : next);
        } };
    };
    const auto title = month_title(month);
    const auto month_name = month_labels[month.month().number().to_primitive() - 1];
    const auto year_name = rstd::format("{}", month.year());
    const bool can_navigate = options.enabled && options.month_changed.is_some();
    const auto year_width = docked ? options.width / 2 - 2 * docked_step_width : min(Scalar(132), options.width - 96);
    auto years = navigation_button(
        docked ? year_name.as_str() : title.as_str(),
        "Choose year"_str,
        toggle(CalendarView::Years),
        year_width,
        can_navigate && mode != CalendarView::Months,
        theme,
        Some(mode == CalendarView::Years));
    Vec<Element> header;
    auto spacer = [] {
        return compose::Stack {}.layout(LayoutStyle { .weight = 1 }).hit_self(false);
    };
    if (docked) {
        const auto month_short = month_name->get(usize(), usize(3)).unwrap();
        auto months =
            navigation_button(month_short, "Choose month"_str, toggle(CalendarView::Months), year_width, can_navigate && mode != CalendarView::Years, theme, Some(mode == CalendarView::Months));
        const auto steps = [&](Element menu, int units) -> Element {
            auto arrow = [&](bool next) {
                return mode == CalendarView::Days ? step_period(next, month, options, theme, units, docked_step_width)
                                                  : compose::Stack {}.style(box(docked_step_width, 40));
            };
            return compose::Row { arrow(options.right_to_left), rstd::move(menu), arrow(!options.right_to_left) };
        };
        auto month_controls = steps(rstd::move(months), 1);
        auto year_controls = steps(rstd::move(years), 12);
        header.push(options.right_to_left ? rstd::move(year_controls) : rstd::move(month_controls));
        header.push(options.right_to_left ? rstd::move(month_controls) : rstd::move(year_controls));
    } else {
        const auto arrows = mode == CalendarView::Days
                                ? compose::Row { step_period(options.right_to_left, month, options, theme),
                                                 step_period(!options.right_to_left, month, options, theme) }
                                : compose::Row {};
        if (options.right_to_left)
            header = compose::elements({ Element(arrows), spacer(), rstd::move(years) });
        else
            header = compose::elements({ rstd::move(years), spacer(), Element(arrows) });
    }
    auto heading = compose::Row { rstd::move(header) }.layout(
        LayoutStyle { .width = Some(Scalar(options.width)), .height = Some(Scalar(40)) });
    if (mode == CalendarView::Days)
        return compose::Column { rstd::move(heading), weekday_row(theme, options), month_grid(month, selected, theme, options, picked, docked) };
    auto menu = calendar_menu(month, theme, options, mode, DateMonthAction { [view, changed = options.month_changed](CivilDate selected) {
                                  (void)view.set(CalendarView::Days);
                                  if (changed)
                                      (*changed)(selected);
                              } },
                              docked)
                    .key(compose::Key { Serial(mode) });
    return compose::Column { rstd::move(heading), rstd::move(menu) };
}

struct RangePosition {
    int input, shown;
};

[[vui::compose]]
auto range_calendar(CivilDate month, DateRangeSelection selected, const Theme &theme, const DatePickerOptions &options,
                    DateMonthAction picked) -> Element {
    const auto first = lower_month(options);
    const auto last = upper_month(options);
    const auto target = month_index(month);
    auto bounds = compose::group(compose::Key { Serial(first * 120000LL + last) });
    auto state = compose::remember(
        [first, target] {
            return compose::LazyState::restore({ Index(target - first), 0 }).unwrap();
        });
    auto position =
        compose::remember([target] {
            return rstd::rc::make_rc<RangePosition>(RangePosition { target, target });
        });
    const auto shown = compose::read(state.first_visible_index_value().unwrap());
    compose::on_commit([state, position, target, shown, first, changed = options.month_changed](
                           compose::CommittedContext &) mutable -> compose::ComposeResult<empty> {
        if (target != position->input) {
            position.get()->input = target;
            if (target != position->shown) {
                position.get()->shown = target;
                (void)state.request_scroll_to_item(Index(target - first));
            }
        } else if (state.current_layout_info() && state.scroll_position().index == shown) {
            const auto actual = first + int(shown);
            if (actual != position->shown) {
                position.get()->shown = actual;
                if (changed)
                    (*changed)(indexed_month(actual));
            }
        }
        return Ok(empty {});
    });
    const auto extent = 40 + day_row_height * week_rows;
    auto content = compose::lazy_content([&](compose::LazyListScope &list) {
        list.items(Index(last - first + 1), [=](Index index) -> Element {
            const auto displayed = indexed_month(first + int(index));
            const auto title = month_title(displayed);
            auto heading =
                compose::Stack { compose::text(title.as_str())
                                     .format(theme.typography.get(TypographyRole::LabelLarge).format())
                                     .color(theme.colors.get(date_tokens::RangeSelectionMonthSubheadColor))
                                     .layout(LayoutStyle { .horizontal = options.right_to_left ? Alignment::End
                                                                                               : Alignment::Start,
                                                           .vertical = Alignment::Center }) }
                    .style(NodeStyleBuilder {}.width(options.width).height(40).padding(12).hit_self(false).build());
            return compose::Column { rstd::move(heading),
                                     month_grid(displayed, selected, theme, options, picked, false) };
        });
    });
    auto months = compose::lazy_column({ .state = state, .estimated_extent = extent }, rstd::move(content))
                      .layout(LayoutStyle { .width = Some(Scalar(options.width)), .weight = 1 });
    return compose::Column { weekday_row(theme, options, range_weekdays_height), rstd::move(months) }.style(
        NodeStyleBuilder {}
            .width(options.width)
            .max_height(options.range_viewport_height + range_weekdays_height)
            .build());
}

constexpr usize date_digits_count { 8 };

auto date_digits(ref<str> value) -> bool {
    for (const auto byte : value->as_bytes()) {
        if (byte < u8('0') || byte > u8('9'))
            return false;
    }
    return true;
}

auto date_separators(const TextBoundaries &value, DateInputOrder order) -> Vec<TextOutputInsertion> {
    const auto size = value.text()->len();
    const bool iso = order == DateInputOrder::Iso;
    const Index first = iso ? 4 : 2;
    const auto separator = iso ? "-"_str : "/"_str;
    Vec<TextOutputInsertion> insertions;
    for (auto index : { first, first + 2 }) {
        if (size > usize(index))
            insertions.push({ index, String::make(separator) });
    }
    return insertions;
}

auto make_date_editor(Option<CivilDate> initial, DateInputOrder order) -> TextEdit {
    String text;
    if (initial) {
        const auto date = *initial;
        text = order == DateInputOrder::Iso
                   ? rstd::format("{:04}{:02}{:02}", date.year(), date.month().number(), date.day())
                   : rstd::format("{:02}{:02}{:04}", date.month().number(), date.day(), date.year());
    }
    const auto transform =
        order == DateInputOrder::Iso
            ? +[](const TextBoundaries &text) {
                  return date_separators(text, DateInputOrder::Iso);
              }
            : +[](const TextBoundaries &text) {
                  return date_separators(text, DateInputOrder::MonthDayYear);
              };
    return TextEdit::create(text.as_str(), { .max_graphemes = Index(date_digits_count.to_primitive()), .input_filter = date_digits, .output_transform = transform })
        .unwrap();
}

auto permitted_date(ref<str> text, const DatePickerOptions &options) -> Option<CivilDate> {
    if (text->len() != date_digits_count)
        return None();
    const bool iso = options.input_order == DateInputOrder::Iso;
    const auto first = usize(iso ? 4 : 2);
    const auto formatted = rstd::format("{}{}{}{}{}", text->get(usize(), first).unwrap(), iso ? "-"_str : "/"_str, text->get(first, first + usize(2)).unwrap(), iso ? "-"_str : "/"_str, text->get(first + usize(2), date_digits_count).unwrap());
    auto value = parse_picker_date(formatted.as_str(), options.input_order);
    return value && selectable(*value, options) ? value : None<CivilDate>();
}

auto date_field(ref<str> label, const TextEdit &edit, const DatePickerOptions &options, ref<str> error, Scalar width,
                compose::TextFieldEditedAction changed) -> Element {
    return text_field(
               { .model = edit.clone(),
                 .label = String::make(label),
                 .placeholder = options.input_order == DateInputOrder::Iso ? "YYYY-MM-DD"_Str : "MM/DD/YYYY"_Str,
                 .error = String::make(error),
                 .on_submit = compose::TextFieldSubmitAction(changed),
                 .on_edit = rstd::move(changed),
                 .variant = TextFieldVariant::Outlined,
                 .enabled = options.enabled,
                 .right_to_left = options.right_to_left,
                 .is_error = !error->is_empty(),
                 .size = TextFieldSize::Small })
        .layout(LayoutStyle { .width = Some(width) });
}

void check_options(const DatePickerOptions &options, source_location source) {
    compose::require(finite(options.width) && options.width >= 196 && options.first_weekday < 7 &&
                         finite(options.range_viewport_height) && options.range_viewport_height > 0 &&
                         finite(options.docked_viewport_height) && options.docked_viewport_height > 0 &&
                         lower_month(options) <= upper_month(options) &&
                         (!options.minimum || !options.maximum || *options.minimum <= *options.maximum),
                     "invalid date picker bounds"_str,
                     source);
}
}

auto parse_picker_date(ref<str> value, DateInputOrder order) -> Option<CivilDate> {
    if (value->len() != usize(10))
        return None();
    const auto bytes = value->as_bytes();
    const bool iso = order == DateInputOrder::Iso;
    const auto separator = iso ? u8('-') : u8('/');
    for (usize index; index < bytes.len(); ++index) {
        const auto byte = bytes[index];
        const auto is_separator = index == usize(iso ? 4 : 2) || index == usize(iso ? 7 : 5);
        if (is_separator ? byte != separator : byte < u8('0') || byte > u8('9'))
            return None();
    }
    const auto year_text = iso ? value->get(usize(), usize(4)).unwrap() : value->get(usize(6), usize(10)).unwrap();
    const auto month_text = iso ? value->get(usize(5), usize(7)).unwrap() : value->get(usize(), usize(2)).unwrap();
    const auto day_text = iso ? value->get(usize(8), usize(10)).unwrap() : value->get(usize(3), usize(5)).unwrap();
    const auto year = rstd::from_str<u16>(year_text);
    const auto number = rstd::from_str<u8>(month_text);
    const auto day = rstd::from_str<u8>(day_text);
    if (!year || !number || !day)
        return None();
    const auto month = Month::from_number(*number);
    return month ? CivilDate::from_calendar_date(i32(year->to_primitive()), *month, *day).ok() : None<CivilDate>();
}

auto format_picker_date(CivilDate value, DateInputOrder order) -> String {
    if (order == DateInputOrder::MonthDayYear)
        return rstd::format("{:02}/{:02}/{:04}", value.month().number(), value.day(), value.year());
    return rstd::format("{:04}-{:02}-{:02}", value.year(), value.month().number(), value.day());
}

auto format_picker_date_label(CivilDate value, bool show_weekday) -> String {
    const auto name = month_labels[value.month().number().to_primitive() - 1];
    const auto short_month = name->get(usize(), usize(3)).unwrap();
    if (show_weekday)
        return rstd::format("{}, {} {}", weekdays[weekday_of(value)], short_month, value.day());
    return rstd::format("{} {}", short_month, value.day());
}

auto select_date_range(DateRangeSelection selection, CivilDate day) -> DateRangeSelection {
    if (!selection.start || selection.end || day < *selection.start)
        return { Some(day), {} };
    return { selection.start, Some(day) };
}

namespace {
auto picker_today(const DatePickerStateOptions &options) -> CivilDate {
    if (options.today)
        return *options.today;
    const auto local = OffsetDateTime::now_local();
    return local ? local->date() : OffsetDateTime::now_utc().date();
}

auto first_picker_month(Option<CivilDate> selection, const DatePickerStateOptions &options, CivilDate today)
    -> CivilDate {
    return visible_month(options.initial_month ? *options.initial_month : selection.unwrap_or(today), {});
}
} // namespace

auto remember_date_picker_state(Option<CivilDate> initial, DatePickerStateOptions options) -> DatePickerState {
    const auto today = picker_today(options);
    return compose::state(
        DatePickerValue { initial, first_picker_month(initial, options, today), today, options.initial_mode });
}

auto remember_date_range_picker_state(DateRangeSelection initial, DatePickerStateOptions options)
    -> DateRangePickerState {
    const auto today = picker_today(options);
    return compose::state(DateRangePickerValue { initial,
                                                 first_picker_month(initial.start, options, today),
                                                 today,
                                                 options.initial_mode });
}

auto controlled_date_picker(ControlledDatePickerArgs args) -> Element {
    auto [month, selected, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    check_options(options, source);
    if (options.mode == DatePickerMode::Input) {
        auto editor = compose::remember_ref<TextEdit>(
            [selected, order = options.input_order] {
                return make_date_editor(selected, order);
            });
        const auto &edit = *compose::require(editor.get(), source);
        const auto state = compose::snapshot(edit.value());
        const auto value = state.value().text.text();
        return date_field("Date"_str,
                          edit,
                          options,
                          value->len() == date_digits_count && !permitted_date(value, options)
                              ? "Enter an available date"_str
                              : ""_str,
                          options.width,
                          compose::TextFieldEditedAction { [options, changed](const TextEditState &state) {
                              changed(permitted_date(state.text.text(), options));
                          } });
    }
    const auto theme = current_theme();
    return calendar(visible_month(month, options), { selected, {} }, theme, options, DateMonthAction { [changed](CivilDate value) {
                        changed(Some(value));
                    } });
}

auto controlled_date_range_picker(ControlledDateRangePickerArgs args) -> Element {
    auto [month, selected, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    check_options(options, source);
    if (options.mode == DatePickerMode::Input) {
        auto first_editor = compose::remember_ref<TextEdit>(
            [selected, order = options.input_order] {
                return make_date_editor(selected.start, order);
            });
        auto last_editor = compose::remember_ref<TextEdit>(
            [selected, order = options.input_order] {
                return make_date_editor(selected.end, order);
            });
        const auto &from = *compose::require(first_editor.get(), source);
        const auto &to = *compose::require(last_editor.get(), source);
        const auto from_state = compose::snapshot(from.value());
        const auto to_state = compose::snapshot(to.value());
        const auto first = from_state.value().text.text();
        const auto last = to_state.value().text.text();
        const auto first_day = permitted_date(first, options);
        const auto last_day = permitted_date(last, options);
        auto publish = compose::TextFieldEditedAction { [from = from.clone(), to = to.clone(), options, changed](
                                                            const TextEditState &) {
            const auto start = from.state();
            const auto end = to.state();
            if (!start || !end)
                return;
            auto first = permitted_date(start->text.text(), options);
            auto last = permitted_date(end->text.text(), options);
            if (!first || (last && *last < *first))
                last = None();
            changed({ first, last });
        } };
        const auto start_error =
            first->len() == date_digits_count && !first_day ? "Enter an available date"_str : ""_str;
        const auto end_error = last->len() != date_digits_count      ? ""_str
                               : !last_day                           ? "Enter an available date"_str
                               : first_day && *last_day < *first_day ? "End must follow start"_str
                                                                     : ""_str;
        const bool wide = options.width >= 300;
        const auto width = wide ? (options.width - 8) / 2 : options.width;
        auto start = date_field("Start date"_str, from, options, start_error, width, publish);
        auto end = date_field("End date"_str, to, options, end_error, width, publish);
        if (!wide)
            return compose::Column { rstd::move(start), rstd::move(end) }.gap(12);
        if (options.right_to_left)
            return compose::Row { rstd::move(end), rstd::move(start) }.gap(8);
        return compose::Row { rstd::move(start), rstd::move(end) }.gap(8);
    }
    const auto theme = current_theme();
    return range_calendar(
        visible_month(month, options),
        selected,
        theme,
        options,
        DateMonthAction { [selected, changed](CivilDate day) {
            changed(select_date_range(selected, day));
        } });
}

namespace {
using CloseAction = Action<ComposeResult<empty>(PopupCloseReason)>;

[[vui::compose]]
auto docked_picker(compose::NodeRef anchor, CivilDate month, Option<CivilDate> selected, DateSelectionAction changed,
                   Element actions, CloseAction dismiss, DatePickerOptions options, source_location source) -> Element {
    check_options(options, source);
    const auto theme = current_theme();
    auto grid = calendar(visible_month(month, options), { selected, {} }, theme, options, DateMonthAction { [changed](CivilDate next) {
                             changed(Some(next));
                         } },
                         true);
    auto viewport =
        compose::scroll_view(rstd::move(grid),
                             { .motion = { .enabled = true }, .viewport_layout = { .fit_width = true, .fit_height = true } })
            .style(NodeStyleBuilder {}.width(options.width).max_height(options.docked_viewport_height).build());
    auto pane = compose::Column { rstd::move(viewport), rstd::move(actions) }.padding(12).gap(8);
    auto content = popup_surface(rstd::move(pane), theme.shapes.large, theme.colors.surface_container_high, tokens::ElevationTokens::Level3);
    compose::PopupOptions placement;
    placement.backdrop = { 0, 0, 0, 0 };
    placement.content_insets = { 8, 8, 8, 8 };
    placement.placement = Some(compose::PopupPlacement {
        rstd::move(anchor),
        Action<Point(Rect, Rect, Size)> { [](Rect anchor, Rect available, Size size) {
            const auto right = max(available.x, available.x + available.width - size.width);
            const auto bottom = max(available.y, available.y + available.height - size.height);
            const auto below = anchor.y + anchor.height + 4;
            const auto above = anchor.y - size.height - 4;
            const auto y = below <= bottom || above < available.y ? below : above;
            return Point { min(max(anchor.x, available.x), right), min(max(y, available.y), bottom) };
        } } });
    return compose::popup(rstd::move(content), rstd::move(dismiss), placement);
}

template <class T>
void picker_options(compose::State<T> state, const T &value, DatePickerOptions &options) {
    options.mode = value.mode;
    if (!options.today)
        options.today = Some(CivilDate(value.today));
    options.month_changed = [state, changed = options.month_changed](CivilDate month) {
        auto result = state.update([month](T next) {
            next.displayed_month = month;
            return next;
        });
        if (result.is_ok() && changed)
            (*changed)(month);
    };
}

auto date_selection(DatePickerState state) -> DateSelectionAction {
    return DateSelectionAction { [state](Option<CivilDate> selection) {
        (void)state.update([selection](DatePickerValue next) {
            next.selection = selection;
            if (next.mode == DatePickerMode::Input && selection)
                next.displayed_month = visible_month(*selection, {});
            return next;
        });
    } };
}

auto range_selection(DateRangePickerState state) -> DateRangeSelectionAction {
    return DateRangeSelectionAction { [state](DateRangeSelection selection) {
        (void)state.update([selection](DateRangePickerValue next) {
            next.selection = selection;
            if (next.mode == DatePickerMode::Input && selection.start)
                next.displayed_month = visible_month(*selection.start, {});
            return next;
        });
    } };
}

auto ready(Option<CivilDate> value, const DatePickerOptions &options) -> bool {
    return options.enabled && value && selectable(*value, options);
}

auto ready(const DateRangeSelection &range, const DatePickerOptions &options) -> bool {
    return ready(range.start, options) && ready(range.end, options) && *range.start <= *range.end;
}

template <class T, class Confirm>
auto confirm_selection(compose::State<T> state, Confirm confirm, const DatePickerOptions &options)
    -> Action<ComposeResult<empty>()> {
    return [state, confirm, options]() -> ComposeResult<empty> {
        auto current = vui::state::read(state.value());
        if (current.is_err())
            return Err(compose::state_error(current.unwrap_err()));
        const auto &selection = current->value().selection;
        if (!ready(selection, options))
            return Ok(empty {});
        if constexpr (rstd::mtp::same_as<T, DatePickerValue>)
            return confirm(*selection);
        else
            return confirm(selection);
    };
}

[[vui::compose]]
auto date_actions(Action<ComposeResult<empty>()> confirm, Action<ComposeResult<empty>()> dismiss, bool enabled,
                  bool right_to_left) -> Element {
    auto cancel =
        button({ .label = "Cancel"_Str, .on_click = rstd::move(dismiss), .variant = ButtonVariant::Text });
    auto accept = button(
        { .label = "OK"_Str, .on_click = rstd::move(confirm), .enabled = enabled, .variant = ButtonVariant::Text });
    auto actions = right_to_left ? compose::Row { rstd::move(accept), rstd::move(cancel) }
                                 : compose::Row { rstd::move(cancel), rstd::move(accept) };
    return rstd::move(actions).gap(8).align_x(right_to_left ? Alignment::Start : Alignment::End);
}

auto date_mode_icon(bool calendar) -> ButtonSlot {
    return ButtonSlot { [calendar](const ButtonContentScope &scope) {
        static constexpr PathCommand calendar_path[] {
            { PathVerb::Move, { 19, 3 } },
            { PathVerb::Line, { 18, 3 } },
            { PathVerb::Line, { 18, 1 } },
            { PathVerb::Line, { 16, 1 } },
            { PathVerb::Line, { 16, 3 } },
            { PathVerb::Line, { 8, 3 } },
            { PathVerb::Line, { 8, 1 } },
            { PathVerb::Line, { 6, 1 } },
            { PathVerb::Line, { 6, 3 } },
            { PathVerb::Line, { 5, 3 } },
            { PathVerb::Quadratic, { 3, 5 }, { 3, 3 } },
            { PathVerb::Line, { 3, 20 } },
            { PathVerb::Quadratic, { 5, 22 }, { 3, 22 } },
            { PathVerb::Line, { 19, 22 } },
            { PathVerb::Quadratic, { 21, 20 }, { 21, 22 } },
            { PathVerb::Line, { 21, 5 } },
            { PathVerb::Quadratic, { 19, 3 }, { 21, 3 } },
            { PathVerb::Close },
            { PathVerb::Move, { 5, 9 } },
            { PathVerb::Line, { 19, 9 } },
            { PathVerb::Line, { 19, 20 } },
            { PathVerb::Line, { 5, 20 } },
            { PathVerb::Close },
            { PathVerb::Move, { 7, 11 } },
            { PathVerb::Line, { 12, 11 } },
            { PathVerb::Line, { 12, 16 } },
            { PathVerb::Line, { 7, 16 } },
            { PathVerb::Close },
        };
        static constexpr PathCommand edit_path[] {
            { PathVerb::Move, { 3, 17.25 } },
            { PathVerb::Line, { 3, 21 } },
            { PathVerb::Line, { 6.75, 21 } },
            { PathVerb::Line, { 17.81, 9.94 } },
            { PathVerb::Line, { 14.06, 6.19 } },
            { PathVerb::Close },
            { PathVerb::Move, { 20.71, 7.04 } },
            { PathVerb::Quadratic, { 20.71, 6.3 }, { 21.1, 6.65 } },
            { PathVerb::Line, { 17.7, 3.29 } },
            { PathVerb::Quadratic, { 16.96, 3.29 }, { 17.35, 2.9 } },
            { PathVerb::Line, { 15.13, 5.12 } },
            { PathVerb::Line, { 18.88, 8.87 } },
            { PathVerb::Close },
        };
        static constexpr IconPathSegment calendar_icon[] { { 0, slice<PathCommand>::from_array(calendar_path), {} } };
        static constexpr IconPathSegment edit_icon[] { { 0, slice<PathCommand>::from_array(edit_path), {} } };
        const auto segments = calendar ? slice<IconPathSegment>::from_array(calendar_icon)
                                       : slice<IconPathSegment>::from_array(edit_icon);
        return scope.icon(VectorIcon { segments });
    } };
}

template <class T>
auto mode_action(compose::State<T> state) -> ClickResultAction {
    return [state] {
        return state.update([](T current) {
            current.mode = current.mode == DatePickerMode::Calendar ? DatePickerMode::Input : DatePickerMode::Calendar;
            return current;
        });
    };
}

[[vui::compose]]
auto date_dialog_heading(bool range, DatePickerMode mode, String headline, ClickResultAction change_mode, bool enabled,
                         bool right_to_left) -> Element {
    const auto theme = current_theme();
    const bool input = mode == DatePickerMode::Input;
    const auto padding = range || input ? Scalar(12) : Scalar(8);
    auto caption = text({ .value = range ? "Select date range"_Str : "Select date"_Str,
                          .role = TypographyRole::LabelMedium,
                          .color = Some(Color(theme.colors.on_surface_variant)) });
    auto title = text({ .value = rstd::move(headline),
                        .role = range ? TypographyRole::TitleLarge : TypographyRole::HeadlineLarge })
                     .align_y(Alignment::Center)
                     .weight(1);
    auto toggle = icon_button({ .label = input ? "Show calendar"_Str : "Type date"_Str,
                                .on_click = rstd::move(change_mode),
                                .enabled = enabled,
                                .content = date_mode_icon(input) });
    auto row = right_to_left ? compose::Row { rstd::move(toggle), rstd::move(title) }
                             : compose::Row { rstd::move(title), rstd::move(toggle) };
    return compose::Column { rstd::move(caption), rstd::move(row).gap(8) }.gap(padding).padding(padding);
}

auto range_headline(const DateRangeSelection &selection) -> String {
    if (selection.start && selection.end)
        return rstd::format("{} – {}", format_picker_date_label(*selection.start), format_picker_date_label(*selection.end));
    return selection.start ? format_picker_date_label(*selection.start) : "Start date – End date"_Str;
}

auto dialog_editor_width(const DatePickerOptions &options, LayoutConstraints limits) -> Scalar {
    return max(Scalar(196), limits.max_width.unwrap_or(options.width + 24) - 24);
}

[[vui::compose]]
auto date_dialog_pane(Element heading, Element body, Element actions, Scalar width, Scalar spacing) -> Element {
    const auto theme = current_theme();
    auto divider = horizontal_divider({ .color = Some(Color(theme.colors.outline_variant)) });
    return compose::Column { rstd::move(heading), rstd::move(divider), rstd::move(body), rstd::move(actions) }.style(
        NodeStyleBuilder {}
            .width(width + 24)
            .padding(12)
            .gap(spacing)
            .radius(theme.shapes.extra_large.radii.top_left)
            .background(theme.colors.surface_container_high)
            .build());
}

auto date_dialog_scroll(Element body, Scalar width, LayoutConstraints limits, bool input) -> Element {
    if (input)
        body = compose::Stack { rstd::move(body) }.padding(12);
    return compose::scroll_view(rstd::move(body),
                                { .motion = { .enabled = true },
                                  .viewport_layout = { .fit_width = true, .fit_height = true, .clip_when_fits = false } })
        .width(width)
        .max_height(max(Scalar(124), limits.max_height.unwrap_or(592) - 184));
}
} // namespace

auto controlled_docked_date_picker(ControlledDockedDatePickerArgs args) -> Element {
    auto [anchor, month, selected, changed, dismiss, options, action_slot] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    auto actions = action_slot();
    return docked_picker(
        rstd::move(anchor),
        month,
        selected,
        rstd::move(changed),
        rstd::move(actions),
        [dismiss](PopupCloseReason reason) {
            dismiss(reason);
        },
        rstd::move(options),
        source);
}

auto date_picker(DatePickerArgs args) -> Element {
    auto [state, options] = rstd::move(args);
    const auto current = compose::snapshot(state);
    picker_options(state, current.value(), options);
    return controlled_date_picker({ .month = current->displayed_month,
                                    .selected = current->selection,
                                    .on_change = date_selection(state),
                                    .options = rstd::move(options) });
}

auto date_range_picker(DateRangePickerArgs args) -> Element {
    auto [state, options] = rstd::move(args);
    const auto current = compose::snapshot(state);
    picker_options(state, current.value(), options);
    return controlled_date_range_picker({ .month = current->displayed_month,
                                          .selected = current->selection,
                                          .on_change = range_selection(state),
                                          .options = rstd::move(options) });
}

auto date_picker_dialog(DatePickerDialogArgs args) -> Element {
    auto [state, confirm, dismiss, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    check_options(options, source);
    const auto preferred_width = options.width + 24;
    auto pane = compose::with_constraints(
        compose::Key { "date-picker-dialog"_str },
        [state, confirm, dismiss, options = rstd::move(options)](compose::CompositionContext &,
                                                                 LayoutConstraints limits) {
            const auto current = compose::snapshot(state);
            const auto width = dialog_editor_width(options, limits);
            const bool input = current->mode == DatePickerMode::Input;
            auto editor_options = options;
            editor_options.width = input ? max(Scalar(196), width - 24) : width;
            picker_options(state, current.value(), editor_options);
            auto heading =
                date_dialog_heading(false, current->mode, input ? "Enter date"_Str : current->selection ? format_picker_date_label(*current->selection, true)
                                                                                                        : "Choose a date"_Str,
                                    mode_action(state),
                                    options.enabled,
                                    options.right_to_left);
            auto editor = controlled_date_picker({ .month = current->displayed_month,
                                                   .selected = current->selection,
                                                   .on_change = date_selection(state),
                                                   .options = rstd::move(editor_options) });
            auto body = date_dialog_scroll(rstd::move(editor), width, limits, input);
            auto actions = date_actions(confirm_selection(state, confirm, options), dismiss, ready(current->selection, options), options.right_to_left);
            return date_dialog_pane(rstd::move(heading), rstd::move(body), rstd::move(actions), width, input ? 8 : 4);
        });
    return basic_alert_dialog(
        { .on_dismiss_request = [dismiss](PopupCloseReason) {
             return dismiss();
         },
          .options = { .width = Some(Scalar(preferred_width)) },
          .content = [pane = rstd::move(pane)] {
              return pane;
          } });
}

auto date_range_picker_dialog(DateRangePickerDialogArgs args) -> Element {
    auto [state, confirm, dismiss, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    check_options(options, source);
    const auto preferred_width = options.width + 24;
    auto pane = compose::with_constraints(
        compose::Key { "date-range-picker-dialog"_str },
        [state, confirm, dismiss, options = rstd::move(options)](compose::CompositionContext &,
                                                                 LayoutConstraints limits) {
            const auto current = compose::snapshot(state);
            const auto width = dialog_editor_width(options, limits);
            const bool input = current->mode == DatePickerMode::Input;
            auto editor_options = options;
            editor_options.width = input ? max(Scalar(196), width - 24) : width;
            editor_options.range_viewport_height =
                max(Scalar(1), limits.max_height.unwrap_or(options.range_viewport_height));
            picker_options(state, current.value(), editor_options);
            auto heading =
                date_dialog_heading(true, current->mode, input ? "Enter dates"_Str : range_headline(current->selection), mode_action(state), options.enabled, options.right_to_left);
            auto body = controlled_date_range_picker({ .month = current->displayed_month,
                                                       .selected = current->selection,
                                                       .on_change = range_selection(state),
                                                       .options = rstd::move(editor_options) });
            body = input ? date_dialog_scroll(rstd::move(body), width, limits, true) : rstd::move(body).weight(1);
            auto actions = date_actions(confirm_selection(state, confirm, options), dismiss, ready(current->selection, options), options.right_to_left);
            return date_dialog_pane(rstd::move(heading), rstd::move(body), rstd::move(actions), width, 8);
        });
    return basic_alert_dialog(
        { .on_dismiss_request = [dismiss](PopupCloseReason) {
             return dismiss();
         },
          .options = { .width = Some(Scalar(preferred_width)) },
          .content = [pane = rstd::move(pane)] {
              return pane;
          } });
}

auto docked_date_picker(DockedDatePickerArgs args) -> Element {
    auto [anchor, state, confirm, dismiss, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    const auto current = compose::snapshot(state);
    auto actions = date_actions(confirm_selection(state, confirm, options), dismiss, ready(current->selection, options), options.right_to_left);
    picker_options(state, current.value(), options);
    return docked_picker(rstd::move(anchor), current->displayed_month, current->selection, date_selection(state), rstd::move(actions), CloseAction { [dismiss](PopupCloseReason) {
                             return dismiss();
                         } },
                         rstd::move(options),
                         source);
}
} // namespace vui::material3
