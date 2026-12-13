module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.pickers.time_picker;
import :components.buttons.icon_button;
import :components.inputs.scroll_field;
import :components.popups.alert_dialog;
import vui.material3.tokens.components;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using vui::compose::semantics;

namespace vui::material3 {
namespace {
namespace dial_tokens = tokens::TimePickerTokens;
namespace input_tokens = tokens::TimeInputTokens;
constexpr Scalar turn = 6.283185307179586;
constexpr Scalar separator_width = 16, period_width = 56, period_gap = 8;
constexpr Scalar time_field_width = 100, time_field_height = 120, time_field_24_hour_width = 132;
constexpr Scalar inline_wheel_height = 140, wheel_item_height = 52, inline_wheel_item_height = 60;

auto hour_label(CivilTime value, bool use_24_hour) -> unsigned {
    const auto hour = unsigned(value.hour().to_primitive());
    return use_24_hour ? hour : hour % 12 == 0 ? 12
                                               : hour % 12;
}

auto make_time(unsigned hour, unsigned minute) -> CivilTime {
    return CivilTime::from_hms_nano(u8(hour), u8(minute), u8(), u32()).unwrap();
}

auto read_number(ref<str> text) -> Option<u8> {
    if (text->len() != usize(1) && text->len() != usize(2))
        return None();
    const auto parsed = rstd::from_str<u8>(text);
    if (!parsed)
        return None();
    const auto numeric = text->len() == usize(2) ? rstd::format("{:02}", *parsed) : rstd::format("{}", *parsed);
    return numeric.as_str() == text ? Some(u8(*parsed)) : None<u8>();
}

auto centered(Element element) -> Element {
    return compose::Stack { rstd::move(element) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Center).vertical(Alignment::Center).hit_self(false).build());
}

auto separator(const Theme &theme, Scalar height) -> Element {
    auto text = compose::text(":"_str)
                    .format(theme.typography.get(dial_tokens::TimeSelectorSeparatorFont).format())
                    .color(theme.colors.get(dial_tokens::TimeSelectorSeparatorColor));
    return compose::Stack { centered(rstd::move(text)) }.style(
        NodeStyleBuilder {}.width(separator_width).height(height).hit_self(false).build());
}

auto face_button(ref<str> caption, String label, ClickAction action, const Theme &theme, bool enabled, bool selected,
                 Scalar width, Scalar height, bool period = false) -> Element {
    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = width;
    style.minimum_interactive_size = 0;
    style.container_height = height;
    style.content_padding = {};
    style.radius = period && !selected ? height / 2 : theme.shapes.medium.radii.top_left;
    style.container = period && selected ? theme.colors.primary_container : theme.colors.surface_container_lowest;
    style.content =
        selected ? (period ? theme.colors.on_primary_container : theme.colors.primary) : theme.colors.on_surface;
    if (selected && !period)
        style.outline = theme.colors.primary;
    auto control =
        button(
            { .label = String::make(caption),
              .on_click = rstd::move(action),
              .enabled = enabled,
              .variant = ButtonVariant::Text,
              .style = Some(style),
              .size = Some(ButtonSize::ExtraSmall),
              .label_format = Some(TextFormatValue(
                  theme.typography.get(period ? TypographyRole::LabelLarge : TypographyRole::DisplayLargeEmphasized)
                      .format())) })
            .layout(LayoutStyle { .width = Some(width), .height = Some(height) });
    return rstd::move(control).modifier(compose::Modifier {}.then(semantics({ .label = Some(rstd::move(label)),
                                                                              .selected = Some(selected) })));
}

auto period_selector(bool afternoon, Action<void(bool)> changed, const Theme &theme, bool enabled, Scalar width,
                     Scalar height, bool horizontal = false) -> Element {
    const auto gap = horizontal ? separator_width : period_gap;
    const auto size = horizontal ? (width - gap) / 2 : width;
    const auto extent = horizontal ? height : (height - gap) / 2;
    auto am = face_button("AM"_str, "AM"_Str, ClickAction { [changed] {
                              changed(false);
                          } },
                          theme,
                          enabled,
                          !afternoon,
                          size,
                          extent,
                          true);
    auto pm = face_button("PM"_str, "PM"_Str, ClickAction { [changed] {
                              changed(true);
                          } },
                          theme,
                          enabled,
                          afternoon,
                          size,
                          extent,
                          true);
    return horizontal ? compose::Row { rstd::move(am), rstd::move(pm) }.gap(gap)
                      : compose::Column { rstd::move(am), rstd::move(pm) }.gap(gap);
}

auto unit_button(unsigned value, bool unit_is_minutes, bool minutes_selected, compose::State<bool> mode,
                 const Theme &theme, bool enabled, Scalar width) -> Element {
    auto caption = rstd::format("{:02}", value);
    auto label =
        unit_is_minutes ? rstd::format("Select minutes, {:02}", value) : rstd::format("Select hours, {:02}", value);
    return face_button(caption.as_str(), rstd::move(label), ClickAction { [mode, unit_is_minutes] {
                           (void)mode.set(unit_is_minutes);
                       } },
                       theme,
                       enabled,
                       minutes_selected == unit_is_minutes,
                       width,
                       time_field_height);
}

auto field_width(Scalar width, bool period_in_row, Scalar preferred) -> Scalar {
    const auto side = period_in_row ? period_width + period_gap : 0;
    return min(preferred, (width - separator_width - side) / 2);
}

void append_period(Vec<Element> &fields, Element period) {
    fields.push(compose::Stack {}.layout(LayoutStyle { .width = Some(Scalar(period_gap)) }).hit_self(false));
    fields.push(rstd::move(period));
}

auto clock_vector(unsigned slot, unsigned count) -> Point {
    const auto angle = f64(Scalar(slot) * turn / count);
    return { angle.sin().to_primitive(), -angle.cos().to_primitive() };
}

auto offset(Scalar x, Scalar y) -> Transform { return { 1, 0, 0, 1, x, y }; }

struct Dial {
    Scalar size;
    bool minutes, use_24_hour;

    auto outer() const -> Scalar { return size / 2 - 24; }
    auto inner() const -> Scalar { return outer() * .62; }

    auto value_at(Point point, bool minute_marks = false) const -> unsigned {
        const auto x = point.x - size / 2;
        const auto y = point.y - size / 2;
        const auto count = minutes && !minute_marks ? 60u : 12u;
        const auto angle = f64(x).atan2(f64(-y)).to_primitive();
        const auto raw = int(f64(angle * count / turn).round().to_primitive());
        const auto mark = unsigned((raw + int(count)) % int(count));
        const auto pivot = (outer() + inner()) / 2;
        const auto second_ring = !minutes && use_24_hour && x * x + y * y < pivot * pivot;
        if (minutes)
            return minute_marks ? mark * 5 : mark;
        if (use_24_hour)
            return mark + (second_ring ? 12 : 0);
        return mark ? mark : 12;
    }
};

using DialAction = Action<void(unsigned, bool)>;

struct DialPointer {
    struct Node {
        Dial dial;
        DialAction picked;
        bool enabled;
        Option<PointerKey> pointer;
        Point origin;
        bool dragging {};

        void route(EventContext &context, const RoutedEvent &event) {
            const auto &input = event.input;
            const PointerKey key { input.device, input.pointer };
            if (input.type == EventType::PointerDown) {
                if (!enabled || pointer ||
                    (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary) ||
                    context.capture_pointer().is_err())
                    return;
                pointer = Some(PointerKey(key));
                origin = event.local;
                dragging = false;
                context.retain_focus_on_pointer_press();
            } else if (!pointer || *pointer != key) {
                return;
            } else if (input.type == EventType::PointerMove && enabled) {
                const auto dx = event.local.x - origin.x;
                const auto dy = event.local.y - origin.y;
                dragging |= dx * dx + dy * dy > 16;
                if (dragging)
                    picked(dial.value_at(event.local), false);
            } else if (input.type == EventType::PointerUp && enabled) {
                if (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary)
                    return;
                pointer = None();
                (void)context.release_pointer();
                picked(dial.value_at(event.local, !dragging), true);
            } else {
                pointer = None();
            }
            context.prevent_default();
            context.stop_propagation();
        }

        auto attach(compose::BehaviorContext &context, rstd::rc::Weak<Node> receiver)
            -> compose::ComposeResult<compose::EffectLease> {
            auto &input = context.session().input();
            Vec<Binding> bindings;
            auto connect = [&](EventType type, RoutePhase phase) -> compose::ComposeResult<empty> {
                auto binding = rstd_try(
                    input.bind_on(
                        context.target(),
                        type,
                        receiver.clone(),
                        [](Node &state, EventContext &context, const RoutedEvent &event) {
                            state.route(context, event);
                        },
                        phase),
                    [&](InputError error) {
                        auto result = compose::ComposeError(compose::ComposeStage::Input);
                        result.input = Some(error);
                        return Err(rstd::move(result));
                    });
                bindings.push(rstd::move(binding));
                return Ok(empty {});
            };
            rstd_try(connect(EventType::PointerDown, RoutePhase::Capture));
            for (auto type : { EventType::PointerDown, EventType::PointerMove, EventType::PointerUp, EventType::PointerCancel, EventType::CaptureLost })
                rstd_try(connect(type, RoutePhase::Target));
            return Ok(compose::EffectLease([bindings = rstd::move(bindings)]() mutable {
                for (auto &binding : bindings)
                    binding.disconnect();
            }));
        }
    };

    Dial dial;
    DialAction picked;
    bool enabled;

    auto create() const -> compose::ComposeResult<Node> { return Ok(Node { dial, picked, enabled }); }

    auto update(Node &state, compose::BehaviorContext &) const -> compose::ComposeResult<empty> {
        state.dial = dial;
        state.picked = picked;
        state.enabled = enabled;
        return Ok(empty {});
    }
};

auto mark(unsigned value, bool active, Point center, const Dial &dial, const Theme &theme, const DialAction &pick,
          bool enabled) -> Element {
    const auto inner = dial.use_24_hour && !dial.minutes && value >= 12;
    constexpr Scalar chord_at_one_twelfth = .517638;
    const auto spacing = (inner ? dial.inner() : dial.outer()) * chord_at_one_twelfth;
    const auto dimension = min(inner ? Scalar(34) : dial_tokens::ClockDialSelectorHandleContainerSize, spacing - 2);
    const auto variant = active ? ButtonVariant::Filled : ButtonVariant::Text;
    auto style = button_style(theme, variant);
    style.minimum_interactive_size = 0;
    style.minimum_width = dimension;
    style.container_height = dimension;
    style.content_padding = {};
    style.radius = dimension / 2;
    style.content = theme.colors.get(active ? dial_tokens::ClockDialSelectedLabelTextColor
                                            : dial_tokens::ClockDialUnselectedLabelTextColor);
    auto caption =
        dial.minutes || (dial.use_24_hour && value == 0) ? rstd::format("{:02}", value) : rstd::format("{}", value);
    auto item = button({ .label = rstd::move(caption),
                         .on_click = [pick, value] {
                             pick(value, true);
                         },
                         .enabled = enabled,
                         .variant = variant,
                         .style = Some(style),
                         .size = Some(ButtonSize::ExtraSmall) })
                    .layout(LayoutStyle { .width = Some(Scalar(dimension)), .height = Some(Scalar(dimension)) });
    auto description = semantics({ .label = Some(dial.minutes ? rstd::format("{} minutes", value)
                                                              : rstd::format("{} hours", value)),
                                   .selected = Some(active) });
    return compose::Stack { rstd::move(item).modifier(compose::Modifier {}.then(rstd::move(description))) }
        .style(NodeStyleBuilder {}
                   .width(dimension)
                   .height(dimension)
                   .transform(offset(center.x - dimension / 2, center.y - dimension / 2))
                   .hit_self(false)
                   .build())
        .key(compose::Key { Serial(value + (dial.minutes ? 100 : 0)) });
}

auto clock(CivilTime time, const Dial &dial, const Theme &theme, DialAction picked, bool enabled) -> Element {
    Vec<Element> children;
    const auto center = dial.size / 2;
    auto face = compose::native(LayoutKind::Leaf)
                    .style(NodeStyleBuilder {}
                               .width(dial.size)
                               .height(dial.size)
                               .radius(center)
                               .background(theme.colors.surface_container_lowest)
                               .build());
    children.push(rstd::move(face));

    const auto value = dial.minutes ? unsigned(time.minute().to_primitive()) : hour_label(time, dial.use_24_hour);
    const auto inner = dial.use_24_hour && !dial.minutes && value >= 12;
    const auto radius = inner ? dial.inner() : dial.outer();
    const auto position = clock_vector(value, dial.minutes ? 60u : 12u);
    const auto accent = enabled ? theme.colors.primary : theme.colors.on_surface_variant;
    children.push(compose::native(LayoutKind::Leaf)
                      .style(NodeStyleBuilder {}
                                 .width(radius)
                                 .height(2)
                                 .background(accent)
                                 .transform({ position.x, position.y, -position.y, position.x, center, center })
                                 .hit_test_visible(false)
                                 .build()));
    children.push(compose::native(LayoutKind::Leaf)
                      .style(NodeStyleBuilder {}
                                 .width(8)
                                 .height(8)
                                 .radius(4)
                                 .background(accent)
                                 .transform(offset(center - 4, center - 4))
                                 .hit_test_visible(false)
                                 .build()));
    if (dial.minutes && value % 5)
        children.push(
            compose::native(LayoutKind::Leaf)
                .style(NodeStyleBuilder {}
                           .width(10)
                           .height(10)
                           .radius(5)
                           .background(accent)
                           .transform(offset(center + position.x * radius - 5, center + position.y * radius - 5))
                           .hit_test_visible(false)
                           .build()));

    const auto clock_marks = [&](bool inner) {
        const auto distance = inner ? dial.inner() : dial.outer();
        for (unsigned i = 0; i < 12; ++i) {
            const auto position = clock_vector(i, 12);
            const auto number = dial.minutes ? i * 5 : inner               ? i + 12
                                                   : dial.use_24_hour || i ? i
                                                                           : 12;
            children.push(mark(number, number == value, { center + position.x * distance, center + position.y * distance }, dial, theme, picked, enabled));
        }
    };
    clock_marks(false);
    if (!dial.minutes && dial.use_24_hour)
        clock_marks(true);
    return compose::Stack { rstd::move(children) }
        .style(NodeStyleBuilder {}.width(dial.size).height(dial.size).enabled(enabled).build())
        .behavior(DialPointer { dial, picked, enabled });
}

auto digits_only(ref<str> text) -> bool {
    for (const auto byte : text->as_bytes()) {
        if (byte < u8('0') || byte > u8('9'))
            return false;
    }
    return true;
}

[[vui::compose]]
auto entry(ref<str> label, const TextEdit &edit, const Theme &theme, bool enabled, bool invalid,
           compose::TextFieldEditedAction changed, Scalar width, Scalar height,
           Option<compose::FocusRequester> focus = {}, bool autofocus = false) -> Element {
    auto focused = compose::state(false);
    const auto has_focus = compose::read(focused.value());
    auto format = theme.typography.get(TypographyRole::DisplayLargeEmphasized).format();
    format.wrap = TextWrap::None;
    format.alignment = TextAlignment::Center;
    const auto accent = invalid ? theme.colors.error : theme.colors.primary;
    const auto color = enabled && has_focus ? theme.colors.primary
                       : enabled            ? theme.colors.on_surface
                                            : theme.colors.on_surface_variant;
    const auto radius = theme.shapes.medium.radii.top_left;
    const Scalar outline = invalid || has_focus ? 2 : 0;
    auto field = compose::basic_text_field(edit, { .appearance = { .format = format, .text = color, .selection = theme.colors.primary_container, .caret = accent, .composition = accent, .caret_width = 2, .caret_blink_rate = 1 }, .semantic_label = String::make(label), .max_lines = 1, .select_all_on_focus = true, .propagate_escape = true, .edited = Some(rstd::move(changed)) });
    if (focus)
        field = compose::focus_requester(rstd::move(field), *focus);
    auto focus_changed = compose::FocusChangedAction { [focused](FocusState state) {
        (void)focused.set(state.is_focused);
    } };
    field = compose::on_focus_changed(rstd::move(field), rstd::move(focus_changed));
    if (autofocus) {
        auto node = compose::node();
        field = rstd::move(field).reference(node);
        compose::effect({}, [node](compose::CommittedContext &context) -> ComposeResult<compose::EffectLease> {
            const auto target = rstd_try(context.resolve(node));
            auto &session = context.session();
            auto lifetime = session.document().bindings().make();
            rstd_try(session.input().focus_when_ready(target, None<ScopeId>(), lifetime.guard()),
                     [&](InputError cause) {
                         compose::ComposeError error(compose::ComposeStage::Effect);
                         error.input = Some(InputError(cause));
                         return Err(rstd::move(error));
                     });
            return Ok(compose::EffectLease([lifetime = rstd::move(lifetime)]() mutable {
                lifetime.disconnect();
            }));
        });
    }
    auto capsule =
        compose::Stack { field.style(NodeStyleBuilder {}.width(width - 2 * outline).height(height - 2 * outline).build()) }
            .style(NodeStyleBuilder {}
                       .width(width - 2 * outline)
                       .height(height - 2 * outline)
                       .horizontal(Alignment::Center)
                       .vertical(Alignment::Center)
                       .radius(radius - outline)
                       .background(theme.colors.surface_container_lowest)
                       .build());
    auto surface = compose::Stack { rstd::move(capsule) }.style(
        NodeStyleBuilder {}
            .width(width)
            .height(height)
            .radius(radius)
            .background(outline ? accent : theme.colors.surface_container_lowest)
            .enabled(enabled)
            .build());
    return compose::column([&](compose::Children &children) {
               children.add(rstd::move(surface));
               if (invalid) {
                   const auto message = label == "Hour"_str ? "Invalid hour"_str : "Invalid minute"_str;
                   children.add(compose::text(message)
                                    .format(theme.typography.get(input_tokens::TimeFieldSupportingTextFont).format())
                                    .color(theme.colors.error));
               }
           })
        .gap(4);
}

auto hour_option(CivilTime time, bool is_24_hour) -> Index {
    const auto hour = Index(time.hour().to_primitive());
    return is_24_hour ? hour : (hour + 11) % 12;
}

auto hour_from_option(Index option, bool is_24_hour, bool afternoon) -> unsigned {
    return is_24_hour ? unsigned(option) : unsigned((option + 1) % 12) + (afternoon ? 12 : 0);
}

struct TimeScrollSync {
    CivilTime input, published;
};

auto clock_label(Index index, bool minutes, bool is_24_hour) -> String {
    const auto value = minutes || is_24_hour ? index : index + 1;
    return minutes ? rstd::format("{} minutes", value) : rstd::format("{} hours", value);
}

}

auto parse_picker_time(ref<str> hour, ref<str> minute, bool use_24_hour, bool afternoon) -> Option<CivilTime> {
    const auto h = read_number(hour);
    const auto m = read_number(minute);
    if (!h || !m || *m >= u8(60) || (use_24_hour ? *h >= u8(24) : *h < u8(1) || *h > u8(12)))
        return None();
    const auto value = unsigned(h->to_primitive());
    return Some(make_time(use_24_hour ? value : value % 12 + (afternoon ? 12 : 0), m->to_primitive()));
}

auto format_picker_time(CivilTime value, bool use_24_hour) -> String {
    if (use_24_hour)
        return rstd::format("{:02}:{:02}", value.hour(), value.minute());
    return rstd::format("{}:{:02} {}", hour_label(value, false), value.minute(), value.hour() < u8(12) ? "AM"_str : "PM"_str);
}

auto time_dial(TimeDialArgs args) -> Element {
    auto [value, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    compose::require(finite(options.width) && options.width >= 196, "invalid time picker size"_str, source);
    auto mode = compose::state(false);
    const bool minutes = compose::read(mode.value());
    const auto theme = current_theme();
    const auto hour = unsigned(value.hour().to_primitive());
    const auto minute = unsigned(value.minute().to_primitive());
    const bool afternoon = hour >= 12;
    const auto picked = DialAction { [mode, minutes, hour, minute, changed, options](unsigned number, bool finished) {
        if (minutes)
            changed(make_time(hour, number));
        else {
            changed(make_time(options.use_24_hour ? number : number % 12 + (hour >= 12 ? 12 : 0), minute));
            if (finished && options.auto_advance)
                (void)mode.set(true);
        }
    } };
    const bool horizontal = options.layout == TimePickerLayout::Horizontal && options.width >= 416;
    const auto controls_width = horizontal ? Scalar(216) : options.width;
    const auto dial_gap = horizontal ? min(Scalar(52), max(Scalar(16), options.width - controls_width - 256)) : 0;
    const auto side = !horizontal && !options.use_24_hour;
    const auto preferred = horizontal || !options.use_24_hour ? time_field_width : time_field_24_hour_width;
    const auto width = field_width(controls_width, side, preferred);
    auto controls = compose::elements({
        unit_button(hour_label(value, options.use_24_hour), false, minutes, mode, theme, options.enabled, width),
        separator(theme, time_field_height),
        unit_button(minute, true, minutes, mode, theme, options.enabled, width),
    });
    const auto period =
        Action<void(bool)> { [hour, minute, changed](bool pm) {
            changed(make_time(hour % 12 + (pm ? 12 : 0), minute));
        } };
    if (side)
        append_period(controls,
                      period_selector(afternoon, period, theme, options.enabled, period_width, time_field_height));
    auto numbers = centered(compose::Row { rstd::move(controls) });
    const auto face_size = min(dial_tokens::ClockDialContainerSize,
                               horizontal ? options.width - controls_width - dial_gap : options.width);
    auto face = centered(clock(value, { face_size, minutes, options.use_24_hour }, theme, picked, options.enabled));
    if (!horizontal)
        return compose::Column { rstd::move(numbers), rstd::move(face) }.gap(12);
    if (!options.use_24_hour)
        numbers = centered(compose::Column {
            rstd::move(numbers),
            period_selector(afternoon, period, theme, options.enabled, controls_width, 40, true),
        }
                               .gap(16));
    return compose::Row { rstd::move(numbers), rstd::move(face) }.gap(dial_gap);
}

auto time_input(TimeInputArgs args) -> Element {
    auto [initial, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    compose::require(finite(options.width) && options.width >= 196, "invalid time picker size"_str, source);
    auto group = compose::group(compose::Key { Serial(options.use_24_hour) });
    auto hours = compose::remember_ref<TextEdit>([initial, options] {
        const auto text = rstd::format("{:02}", hour_label(initial, options.use_24_hour));
        return TextEdit::create(text.as_str(), { .max_graphemes = 2, .input_filter = digits_only }).unwrap();
    });
    auto minutes = compose::remember_ref<TextEdit>([initial] {
        const auto text = rstd::format("{:02}", initial.minute());
        return TextEdit::create(text.as_str(), { .max_graphemes = 2, .input_filter = digits_only }).unwrap();
    });
    auto &h = *compose::require(hours.get(), source);
    auto &m = *compose::require(minutes.get(), source);
    auto pm = compose::state(initial.hour() >= u8(12));
    const auto afternoon = compose::read(pm.value());
    const auto theme = current_theme();
    const auto shown_hour = read_number(compose::read(h.value()).text.text());
    const auto shown_minute = read_number(compose::read(m.value()).text.text());
    const auto publish = Action<void(bool)> { [h = h.clone(), m = m.clone(), options, changed](bool pm) {
        const auto hour = h.state();
        const auto minute = m.state();
        if (hour && minute)
            changed(parse_picker_time(hour->text.text(), minute->text.text(), options.use_24_hour, pm));
    } };
    const auto width = field_width(options.width, !options.use_24_hour, options.use_24_hour ? time_field_24_hour_width : time_field_width);
    const auto hours_invalid =
        !shown_hour || (options.use_24_hour ? *shown_hour >= u8(24) : *shown_hour < u8(1) || *shown_hour > u8(12));
    const auto minutes_invalid = !shown_minute || *shown_minute >= u8(60);
    auto minutes_request = compose::remember_focus_requester();
    const auto minutes_focus = *compose::require(minutes_request.get(), source);
    const auto height = options.inline_layout ? inline_wheel_height : time_field_height;
    auto hour =
        entry("Hour"_str, h, theme, options.enabled, hours_invalid, compose::TextFieldEditedAction { [publish, afternoon, minutes_focus, options](const TextEditState &edit) {
                  publish(afternoon);
                  const auto text = edit.text.text();
                  if (options.auto_advance && text->len() == usize(2) &&
                      parse_picker_time(text, "00"_str, options.use_24_hour, afternoon))
                      (void)minutes_focus.request_focus();
              } },
              width,
              height,
              {},
              options.focus_input && options.enabled);
    auto minute =
        entry("Minute"_str, m, theme, options.enabled, minutes_invalid, compose::TextFieldEditedAction { [publish, afternoon](const TextEditState &) {
                  publish(afternoon);
              } },
              width,
              height,
              Some(compose::FocusRequester(minutes_focus)));
    auto fields = compose::elements({ rstd::move(hour), separator(theme, height), rstd::move(minute) });
    if (!options.use_24_hour)
        append_period(fields, period_selector(afternoon, Action<void(bool)> { [pm, publish](bool next) {
                                                  (void)pm.set(next);
                                                  publish(next);
                                              } },
                                              theme,
                                              options.enabled,
                                              period_width,
                                              options.inline_layout ? Scalar(88) : time_field_height));
    return compose::Row { rstd::move(fields) };
}

auto time_scroll(TimeScrollArgs args) -> Element {
    auto [value, changed, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    compose::require(finite(options.width) && options.width >= 196, "invalid time picker size"_str, source);
    auto group = compose::group(compose::Key { Serial(options.use_24_hour) });
    const auto hour_field = compose::remember([value, options] {
        return ScrollFieldState::create(options.use_24_hour ? 24 : 12, hour_option(value, options.use_24_hour))
            .unwrap();
    });
    const auto minute_field = compose::remember(
        [value] {
            return ScrollFieldState::create(60, Index(value.minute().to_primitive())).unwrap();
        });
    auto sync =
        compose::remember([value] {
            return rstd::rc::make_rc<TimeScrollSync>(TimeScrollSync { value, value });
        });
    const auto hour_status = compose::read(hour_field.status_value());
    const auto minute_status = compose::read(minute_field.status_value());
    const auto afternoon = value.hour() >= u8(12);
    const auto is_24_hour = options.use_24_hour;
    compose::on_commit([=](compose::CommittedContext &) mutable -> compose::ComposeResult<empty> {
        if (sync->input != value) {
            sync.get()->input = value;
            if (value != sync->published) {
                sync.get()->published = value;
                if (hour_status.target_option != hour_option(value, is_24_hour))
                    (void)hour_field.scroll_to_option(hour_option(value, is_24_hour));
                if (minute_status.target_option != Index(value.minute().to_primitive()))
                    (void)minute_field.scroll_to_option(Index(value.minute().to_primitive()));
                return Ok(empty {});
            }
        }
        if (!options.enabled)
            return Ok(empty {});
        const auto next = make_time(hour_from_option(hour_status.selected_option, is_24_hour, afternoon),
                                    unsigned(minute_status.selected_option));
        if (next.hour() != sync->published.hour() || next.minute() != sync->published.minute()) {
            sync.get()->published = next;
            changed(next);
        }
        return Ok(empty {});
    });
    const auto theme = current_theme();
    const auto height = options.inline_layout ? inline_wheel_height : time_field_height;
    const auto width = field_width(options.width, !is_24_hour, time_field_width);
    const auto item_height = options.inline_layout ? inline_wheel_item_height : wheel_item_height;
    auto hour = scroll_field({
        .state = hour_field,
        .label = "Hours"_Str,
        .width = width,
        .height = height,
        .item_height = item_height,
        .enabled = options.enabled,
        .describe = [is_24_hour](Index index) {
            return clock_label(index, false, is_24_hour);
        },
        .item = [is_24_hour](const ScrollFieldItemScope &scope) {
            const auto caption = rstd::format("{:02}", is_24_hour ? scope.index : scope.index + 1);
            return compose::text(caption.as_str()).format(scope.format.view()).color(scope.color);
        },
    });
    auto minute = scroll_field({
        .state = minute_field,
        .label = "Minutes"_Str,
        .width = width,
        .height = height,
        .item_height = item_height,
        .enabled = options.enabled,
        .describe = [](Index index) {
            return clock_label(index, true, false);
        },
    });
    auto fields = compose::elements({ rstd::move(hour), separator(theme, height), rstd::move(minute) });
    if (!is_24_hour)
        append_period(
            fields,
            period_selector(
                afternoon,
                Action<void(bool)> { [changed, hour_field, minute_field](bool pm) {
                    changed(make_time(hour_from_option(hour_field.status().selected_option, false, pm),
                                      unsigned(minute_field.status().selected_option)));
                } },
                theme,
                options.enabled,
                period_width,
                options.inline_layout ? Scalar(88) : time_field_height));
    return compose::Row { rstd::move(fields) };
}

auto remember_time_picker_state(CivilTime initial, TimePickerMode initial_mode) -> TimePickerState {
    const auto picker = initial_mode == TimePickerMode::Scroll ? TimePickerMode::Scroll : TimePickerMode::Dial;
    return TimePickerState(compose::state(TimePickerValue { initial, initial_mode, picker }));
}

auto TimePickerState::current() const -> ComposeResult<TimePickerValue> {
    auto snapshot = rstd_try(vui::state::read(state_.value()), Err(compose::state_error(_e)));
    return Ok(snapshot.value());
}

auto TimePickerState::set_mode(TimePickerMode mode) const -> ComposeResult<empty> {
    return state_.update([mode](TimePickerValue current) {
        if (current.mode != mode)
            current.input_valid = true;
        current.mode = mode;
        if (mode != TimePickerMode::Input)
            current.picker_mode = mode;
        return current;
    });
}

auto TimePickerState::edit(Option<CivilTime> value) const -> ComposeResult<empty> {
    return state_.update([value](TimePickerValue current) {
        if (value)
            current.time = *value;
        current.input_valid = bool(value);
        return current;
    });
}

auto TimePickerState::reset_input_valid() const -> ComposeResult<empty> {
    return state_.update([](TimePickerValue current) {
        current.input_valid = true;
        return current;
    });
}

auto time_picker(TimePickerArgs args) -> Element {
    auto [state, options] = rstd::move(args);
    const auto current = compose::read(state.value());
    if (current.mode == TimePickerMode::Input) {
        compose::effect({ compose::Key { Serial(options.use_24_hour) } }, [state]() -> ComposeResult<compose::EffectLease> {
            rstd_try(state.reset_input_valid());
            return Ok(compose::EffectLease {});
        });
        return time_input(
            { .initial = current.time,
              .on_change = TimeInputAction { [state](Option<CivilTime> value) {
                  (void)state.edit(value);
              } },
              .options = options });
    }
    auto changed = TimeSelectionAction { [state](CivilTime value) {
        (void)state.edit(Some(value));
    } };
    if (current.mode == TimePickerMode::Scroll)
        return time_scroll({ .value = current.time, .on_change = rstd::move(changed), .options = options });
    return time_dial({ .value = current.time, .on_change = rstd::move(changed), .options = options });
}

namespace {
constexpr PathCommand keyboard_outline[] = {
    { PathVerb::Move, { 4, 5 } },
    { PathVerb::Line, { 20, 5 } },
    { PathVerb::Quadratic, { 22, 7 }, { 22, 5 } },
    { PathVerb::Line, { 22, 17 } },
    { PathVerb::Quadratic, { 20, 19 }, { 22, 19 } },
    { PathVerb::Line, { 4, 19 } },
    { PathVerb::Quadratic, { 2, 17 }, { 2, 19 } },
    { PathVerb::Line, { 2, 7 } },
    { PathVerb::Quadratic, { 4, 5 }, { 2, 5 } },
    { PathVerb::Close },
    { PathVerb::Move, { 4, 7 } },
    { PathVerb::Line, { 4, 17 } },
    { PathVerb::Line, { 20, 17 } },
    { PathVerb::Line, { 20, 7 } },
    { PathVerb::Close },
    { PathVerb::Move, { 6, 9 } },
    { PathVerb::Line, { 8, 9 } },
    { PathVerb::Line, { 8, 11 } },
    { PathVerb::Line, { 6, 11 } },
    { PathVerb::Close },
    { PathVerb::Move, { 11, 9 } },
    { PathVerb::Line, { 13, 9 } },
    { PathVerb::Line, { 13, 11 } },
    { PathVerb::Line, { 11, 11 } },
    { PathVerb::Close },
    { PathVerb::Move, { 16, 9 } },
    { PathVerb::Line, { 18, 9 } },
    { PathVerb::Line, { 18, 11 } },
    { PathVerb::Line, { 16, 11 } },
    { PathVerb::Close },
    { PathVerb::Move, { 6, 13 } },
    { PathVerb::Line, { 18, 13 } },
    { PathVerb::Line, { 18, 15 } },
    { PathVerb::Line, { 6, 15 } },
    { PathVerb::Close },
};

constexpr PathCommand clock_outline[] = {
    { PathVerb::Move, { 12, 2 } },
    { PathVerb::Cubic, { 22, 12 }, { 17.52, 2 }, { 22, 6.48 } },
    { PathVerb::Cubic, { 12, 22 }, { 22, 17.52 }, { 17.52, 22 } },
    { PathVerb::Cubic, { 2, 12 }, { 6.48, 22 }, { 2, 17.52 } },
    { PathVerb::Cubic, { 12, 2 }, { 2, 6.48 }, { 6.48, 2 } },
    { PathVerb::Close },
    { PathVerb::Move, { 12, 4 } },
    { PathVerb::Cubic, { 4, 12 }, { 7.58, 4 }, { 4, 7.58 } },
    { PathVerb::Cubic, { 12, 20 }, { 4, 16.42 }, { 7.58, 20 } },
    { PathVerb::Cubic, { 20, 12 }, { 16.42, 20 }, { 20, 16.42 } },
    { PathVerb::Cubic, { 12, 4 }, { 20, 7.58 }, { 16.42, 4 } },
    { PathVerb::Close },
    { PathVerb::Move, { 13, 7 } },
    { PathVerb::Line, { 13, 11.6 } },
    { PathVerb::Line, { 16.7, 15.3 } },
    { PathVerb::Line, { 15.3, 16.7 } },
    { PathVerb::Line, { 11, 12.4 } },
    { PathVerb::Line, { 11, 7 } },
    { PathVerb::Close },
};

constexpr IconPathSegment keyboard_icon[] = { { 0, slice<PathCommand>::from_array(keyboard_outline), {} } };
constexpr IconPathSegment clock_icon[] = { { 0, slice<PathCommand>::from_array(clock_outline), {} } };

using TimeConfirmAction = Action<ComposeResult<empty>(CivilTime)>;

[[vui::compose]]
auto time_dialog_content(TimePickerState state, TimeConfirmAction on_confirm, ClickResultAction on_dismiss,
                         TimePickerOptions options, LayoutConstraints limits, Scalar preferred_width) -> Element {
    const auto theme = current_theme();
    const auto current = compose::read(state.value());
    const auto width = limits.max_width.unwrap_or(preferred_width);
    const auto horizontal =
        current.mode == TimePickerMode::Dial && options.layout == TimePickerLayout::Horizontal && width >= 464;
    const Scalar padding = horizontal ? 24 : 12;
    const auto body_width = max(Scalar(0), width - 2 * padding);
    options.width = max(Scalar(196), body_width);
    options.layout = horizontal ? TimePickerLayout::Horizontal : TimePickerLayout::Vertical;
    options.focus_input = current.mode == TimePickerMode::Input;

    auto editor = compose::scroll_view(
                      time_picker({ .state = state, .options = options }),
                      { .motion = { .enabled = true },
                        .viewport_layout = { .fit_width = true, .fit_height = true, .clip_when_fits = false } })
                      .width(body_width);
    if (limits.max_height)
        editor = rstd::move(editor).max_height(max(Scalar(0), *limits.max_height - 48 - 2 * padding - 12));

    auto confirm = ClickResultAction { [state, on_confirm]() -> ComposeResult<empty> {
        auto latest = rstd_try(state.current());
        return latest.input_valid ? on_confirm(latest.time) : ComposeResult<empty>(Ok(empty {}));
    } };
    auto actions =
        compose::Row {
            time_picker_mode_toggle({ .state = state, .enabled = options.enabled }),
            compose::Stack {}.weight(1).hit_self(false),
            button({ .label = "Cancel"_Str, .on_click = on_dismiss, .variant = ButtonVariant::Text }),
            button({ .label = "OK"_Str,
                     .on_click = rstd::move(confirm),
                     .enabled = options.enabled && current.input_valid,
                     .variant = ButtonVariant::Text }),
        }
            .gap(8);
    return compose::Column { rstd::move(editor), rstd::move(actions) }.style(
        NodeStyleBuilder {}
            .width(width)
            .padding(padding)
            .gap(12)
            .radius(theme.shapes.extra_large.radii.top_left)
            .background(theme.colors.surface_container_low)
            .build());
}
}

auto time_picker_mode_toggle(TimePickerModeToggleArgs args) -> Element {
    auto [state, enabled] = rstd::move(args);
    const auto current = compose::read(state.value());
    const bool input = current.mode == TimePickerMode::Input;
    const auto next = input ? current.picker_mode : TimePickerMode::Input;
    const auto label = !input                           ? "Type time"_str
                       : next == TimePickerMode::Scroll ? "Use scroll picker"_str
                                                        : "Use time picker"_str;
    const auto icon = VectorIcon { input ? slice<IconPathSegment>::from_array(clock_icon)
                                         : slice<IconPathSegment>::from_array(keyboard_icon) };
    return icon_button({ .label = String::make(label),
                         .on_click = [state, next] {
                             return state.set_mode(next);
                         },
                         .enabled = enabled,
                         .content = button_icon_slot(icon) });
}

auto time_picker_dialog(TimePickerDialogArgs args) -> Element {
    auto [state, on_confirm, on_dismiss, options] = rstd::move(args);
    const auto source = compose::compiler::context()->source();
    const auto current = compose::read(state.value());
    const Scalar width =
        current.mode == TimePickerMode::Dial && options.layout == TimePickerLayout::Horizontal ? 572 : 304;
    auto content = compose::with_constraints(
        compose::Key { "time-dialog"_str },
        [state, on_confirm, on_dismiss, options, width](compose::CompositionContext &, LayoutConstraints limits) {
            return time_dialog_content(state, on_confirm, on_dismiss, options, limits, width);
        },
        source);
    return basic_alert_dialog({ .on_dismiss_request = [on_dismiss](PopupCloseReason) {
                                   return on_dismiss();
                               },
                                .options = { .width = Some(Scalar(width)) },
                                .content = [content = rstd::move(content)] {
                                    return content;
                                } });
}
}
