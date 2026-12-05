module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.styles.motion_timing;
import :shared.style;
import vui.material3.tokens.foundation;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace tokens::MotionTokens;
using rstd::cmp::min;
using rstd::cmp::max;
using rstd::rc::Rc;
using rstd::rc::make_rc;

namespace showcase {
namespace {
struct EasingChoice {
    MotionEasing value;
    ref<str> name, caption;
};

using enum MotionEasing;
constexpr EasingChoice easings[][3] {
    { { Emphasized, "Emphasized"_str, "Base"_str },
      { EmphasizedAccelerate, "Emphasized accelerate"_str, "Accelerate"_str },
      { EmphasizedDecelerate, "Emphasized decelerate"_str, "Decelerate"_str } },
    { { Standard, "Standard"_str, "Base"_str },
      { StandardAccelerate, "Standard accelerate"_str, "Accelerate"_str },
      { StandardDecelerate, "Standard decelerate"_str, "Decelerate"_str } },
};
constexpr EasingChoice linear { Linear, "Linear"_str, "Linear"_str };

struct DurationChoice {
    ref<str> name;
    Serial milliseconds;
};
constexpr DurationChoice durations[][4] {
    { { "Short 1"_str, Serial(DurationShort1) },
      { "Short 2"_str, Serial(DurationShort2) },
      { "Short 3"_str, Serial(DurationShort3) },
      { "Short 4"_str, Serial(DurationShort4) } },
    { { "Medium 1"_str, Serial(DurationMedium1) },
      { "Medium 2"_str, Serial(DurationMedium2) },
      { "Medium 3"_str, Serial(DurationMedium3) },
      { "Medium 4"_str, Serial(DurationMedium4) } },
    { { "Long 1"_str, Serial(DurationLong1) },
      { "Long 2"_str, Serial(DurationLong2) },
      { "Long 3"_str, Serial(DurationLong3) },
      { "Long 4"_str, Serial(DurationLong4) } },
    { { "Extra long 1"_str, Serial(DurationExtraLong1) },
      { "Extra long 2"_str, Serial(DurationExtraLong2) },
      { "Extra long 3"_str, Serial(DurationExtraLong3) },
      { "Extra long 4"_str, Serial(DurationExtraLong4) } },
};
constexpr ref<str> duration_groups[] { "Short"_str, "Medium"_str, "Long"_str, "Extra long"_str };

auto easing_name(MotionEasing value) -> ref<str> {
    for (const auto &group : easings)
        for (const auto &choice : group)
            if (choice.value == value)
                return choice.name;
    return linear.name;
}
} // namespace

export struct TimingSelection {
    MotionEasing easing { MotionEasing::Standard };
    Index duration_row { 1 }, duration_column { 1 };

    auto duration() const -> Serial { return durations[duration_row][duration_column].milliseconds; }
    friend auto operator==(const TimingSelection &, const TimingSelection &) -> bool = default;
};

export struct TimingPreview {
    TimingSelection selection;
    NodeRef plot;
    Scalar progress {};
    Option<Serial> started;
    bool playing {};

    void reset() {
        progress = 0;
        started = None();
        playing = false;
    }

    void play() {
        reset();
        playing = true;
    }

    void select(TimingSelection value) {
        selection = value;
        reset();
    }

    auto sample(UiDocument &document, Serial now) -> Result<empty, UiError> {
        if (!playing)
            return Ok(empty {});
        if (!started)
            started = Some(Serial(now));
        progress =
            max(progress, min(Scalar(1), Scalar(now - min(*started, now)) / Scalar(selection.duration() * 1'000'000)));
        if (progress == 1)
            playing = false;
        if (auto id = plot.id())
            return document.invalidate_paint(*id);
        return Ok(empty {});
    }
};

namespace {
void draw_curve(Canvas &canvas, Rect bounds, MotionEasing easing, Color ink) {
    Point from { bounds.x, bounds.y + bounds.height };
    constexpr unsigned samples = 32;
    for (unsigned i = 1; i <= samples; ++i) {
        const auto time = Scalar(i) / samples;
        const Point to { bounds.x + bounds.width * time, bounds.y + bounds.height * (1 - motion_easing(easing, time)) };
        const auto dx = to.x - from.x, dy = to.y - from.y;
        const auto length = f64(dx).hypot(f64(dy)).to_primitive();
        canvas.save();
        canvas.transform({ dx / length, dy / length, -dy / length, dx / length, from.x, from.y });
        canvas.rect({ 0, -.75, length + .25, 1.5 }, ink, .75);
        canvas.restore();
        from = to;
    }
}

struct CurveThumbnail {
    using Node = CurveThumbnail;
    MotionEasing easing;
    Color ink;

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        if (state.easing == easing && state.ink == ink)
            return Ok(ModifierChange::None);
        state = *this;
        return Ok(ModifierChange::Draw);
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (size.width > 4 && size.height > 4)
            draw_curve(paint.canvas(), { 2, 2, size.width - 4, size.height - 4 }, easing, ink);
        return context.draw_content();
    }
};

struct TimingPlot {
    using Node = TimingPlot;
    Rc<TimingPreview> preview;
    Color axis, ink;
    bool artwork {};

    auto create() const -> ComposeResult<Node> { return Ok(Node { preview.clone(), axis, ink, artwork }); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        state = rstd_try(create());
        return Ok(ModifierChange::Draw);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const bool wide = !artwork && size.width >= 400;
        const auto easing = artwork ? MotionEasing::Emphasized : preview->selection.easing;
        const auto left = Scalar(14), right = wide ? size.width * .42 : size.width - left;
        const auto top = Scalar(12), bottom = size.height - (artwork || wide ? 12 : 45);
        const auto span = right - left, rise = bottom - top;
        if (span <= 0 || rise <= 0)
            return Ok(empty {});
        canvas.rect({ left, bottom, span, 1 }, axis);
        canvas.rect({ left, top, 1, rise }, axis);
        auto point = [&](Scalar time, Scalar value) {
            return Point { left + span * time, bottom - rise * value };
        };
        draw_curve(canvas, { left, top, span, rise }, easing, ink);
        if (artwork)
            return Ok(empty {});
        const auto t = preview->progress;
        const auto value = motion_easing(easing, t);
        canvas.fill(Shape::circle(point(t, value), 4), ink);
        const auto start = wide ? right + 28 : left;
        const auto end = size.width - left;
        const auto y = wide ? size.height / 2 : size.height - 20;
        canvas.rect({ start, y - 1, end - start, 2 }, axis, 1);
        canvas.fill(Shape::circle({ start, y }, 3), axis);
        canvas.fill(Shape::circle({ end, y }, 3), axis);
        canvas.fill(Shape::circle({ start + (end - start) * value, y }, 8), ink);
        return Ok(empty {});
    }
};

auto plot(const Theme &theme, Scalar width, Scalar height, const Rc<TimingPreview> &preview, bool artwork) -> Element {
    auto canvas =
        native(LayoutKind::Leaf)
            .style(NodeStyleBuilder {}
                       .width(width)
                       .height(height)
                       .radius(14)
                       .background(theme.colors.surface_container)
                       .hit_test_visible(false)
                       .build())
            .behavior(compose::Key { "timing-plot"_str },
                      TimingPlot { preview.clone(), theme.colors.outline_variant, theme.colors.primary, artwork });
    if (!artwork)
        return rstd::move(canvas).reference(preview->plot);
    return canvas;
}

auto caption(String name, const Theme &theme) -> ButtonSlot {
    return ButtonSlot { [name = rstd::move(name),
                         style = theme.typography.get(TypographyRole::LabelMedium)](const ButtonContentScope &scope) {
        return compose::text(name.as_str())
            .format(style.format())
            .color(scope.color)
            .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build());
    } };
}

auto easing_caption(const EasingChoice &choice, const Theme &theme) -> ButtonSlot {
    return ButtonSlot { [name = String::make(choice.caption), easing = choice.value, style = theme.typography.get(TypographyRole::LabelMedium)](const ButtonContentScope &scope) {
        auto format = style.format();
        format.wrap = TextWrap::None;
        auto thumbnail = native(LayoutKind::Leaf)
                             .style(NodeStyleBuilder {}
                                        .width(34)
                                        .height(17)
                                        .horizontal(Alignment::Center)
                                        .hit_test_visible(false)
                                        .build())
                             .behavior(compose::Key { "curve-thumbnail"_str }, CurveThumbnail { easing, scope.color });
        auto caption = compose::text(name.as_str())
                           .format(format)
                           .color(scope.color)
                           .style(NodeStyleBuilder {}.horizontal(Alignment::Center).hit_test_visible(false).build());
        return compose::Column { rstd::move(thumbnail), rstd::move(caption) }.gap(2);
    } };
}

auto choice_style(const Theme &theme, bool selected, Scalar height) -> material3::ButtonStyle {
    auto style = button_style(theme, ButtonVariant::Outlined);
    style.container_height = height;
    style.container = selected ? theme.colors.secondary_container : theme.colors.surface_container_lowest;
    style.content = selected ? theme.colors.on_secondary_container : theme.colors.on_surface;
    style.outline = theme.colors.outline;
    style.content_padding = { 6, 6, 6, 6 };
    style.minimum_width = 48;
    return style;
}

auto choice_group(const Theme &theme, ref<str> title, Vec<SegmentedButtonItem> items,
                  Action<void(compose::Key)> changed, Scalar height = 40) -> Element {
    auto choices = single_choice_segmented_button_row(rstd::move(items), rstd::move(changed), {
                                                                                                  .show_default_icon = false,
                                                                                                  .selected_style = Some(choice_style(theme, true, height)),
                                                                                                  .unselected_style = Some(choice_style(theme, false, height)),
                                                                                              });
    return compose::Column { label(title, theme, TypographyRole::LabelLarge), rstd::move(choices) }.gap(2);
}

auto easing_choices(const Theme &theme, MotionEasing selected, Action<void(MotionEasing)> select) -> Element {
    Vec<Element> groups;
    for (const auto &group : easings) {
        Vec<SegmentedButtonItem> items;
        for (Index i {}; i < 3; ++i) {
            const auto &choice = group[i];
            items.push({ .key = compose::Key { Index(choice.value) },
                         .label = String::make(choice.name),
                         .selected = selected == choice.value,
                         .content = Some(easing_caption(choice, theme)) });
        }
        auto changed = Action<void(compose::Key)> { [choices = &group, select](compose::Key key) {
            for (const auto &choice : *choices) {
                if (key != compose::Key { Index(choice.value) })
                    continue;
                select(choice.value);
                return;
            }
        } };
        groups.push(choice_group(theme, group[0].name, rstd::move(items), rstd::move(changed), 54));
    }
    const SegmentedButtonItem item[] { { .key = compose::Key { Index(linear.value) },
                                         .label = String::make(linear.name),
                                         .selected = selected == linear.value,
                                         .content = Some(easing_caption(linear, theme)) } };
    groups.push(
        single_choice_segmented_button_row(Vec<SegmentedButtonItem>::from(slice<SegmentedButtonItem>::from_array(item)),
                                           Action<void(compose::Key)> { [select](compose::Key) {
                                               select(linear.value);
                                           } },
                                           { .show_default_icon = false,
                                             .selected_style = Some(choice_style(theme, true, 54)),
                                             .unselected_style = Some(choice_style(theme, false, 54)) }));
    return compose::Column { rstd::move(groups) }.gap(8);
}

auto duration_choices(const Theme &theme, const TimingSelection &selected, Action<void(Index, Index)> select)
    -> Element {
    Vec<Element> groups;
    for (Index family {}; family < 4; ++family) {
        Vec<SegmentedButtonItem> items;
        for (Index i {}; i < 4; ++i) {
            const auto &choice = durations[family][i];
            items.push({ .key = compose::Key { i },
                         .label = String::make(choice.name),
                         .selected = selected.duration_row == family && selected.duration_column == i,
                         .content = Some(caption(rstd::format("{}", choice.milliseconds), theme)) });
        }
        auto changed = Action<void(compose::Key)> { [family, select](compose::Key key) {
            for (Index i {}; i < 4; ++i) {
                if (key == compose::Key { i }) {
                    select(family, i);
                    return;
                }
            }
        } };
        groups.push(choice_group(theme, duration_groups[family], rstd::move(items), rstd::move(changed)));
    }
    return compose::Column { rstd::move(groups) }.gap(8);
}
} // namespace

export namespace timing {
auto artwork(const Theme &theme, Scalar width) -> Element {
    return plot(theme, width, 56, make_rc<TimingPreview>(), true);
}

[[vui::compose]]
auto panel_content(const Theme &theme, Scalar width, const Rc<TimingPreview> &preview, ClickAction wake) -> Element {
    auto selection = compose::state(TimingSelection {});
    const auto selected = compose::read(selection.value()).value();
    constexpr Scalar padding = 16, gap = 12;
    const auto available = width - padding * 2;
    const bool wide = available >= 560;
    auto play_style = button_style(theme);
    play_style.content_padding = { 14, 8, 14, 8 };
    auto play_button = button("Play preview"_Str, ClickAction { [preview = preview.clone(), wake]() mutable {
                                  preview.get()->play();
                                  wake();
                              } },
                              { .style = Some(play_style) });
    auto duration = rstd::format("{} ms", selected.duration());
    auto current = compose::Column {
        label(easing_name(selected.easing), theme, TypographyRole::TitleSmall),
        label(duration.as_str(), theme, TypographyRole::BodyMedium, theme.colors.on_surface_variant),
    };
    auto control = compose::Row { center_in_row(rstd::move(current), Some(Scalar(available - 136))),
                                  center_in_row(rstd::move(play_button)) }
                       .gap(8);
    auto change_easing = Action<void(MotionEasing)> { [preview = preview.clone(), selection](MotionEasing value) mutable {
        auto next = preview->selection;
        if (next.easing == value)
            return;
        next.easing = value;
        selection.set(next).unwrap();
        preview.get()->select(next);
    } };
    auto change_duration =
        Action<void(Index, Index)> { [preview = preview.clone(), selection](Index row, Index column) mutable {
            auto next = preview->selection;
            if (next.duration_row == row && next.duration_column == column)
                return;
            next.duration_row = row;
            next.duration_column = column;
            selection.set(next).unwrap();
            preview.get()->select(next);
        } };
    auto easing = easing_choices(theme, selected.easing, rstd::move(change_easing));
    auto times = duration_choices(theme, selected, rstd::move(change_duration));
    const auto picker_style = NodeStyleBuilder {}.width(wide ? (available - gap) / 2 : available).gap(4).build();
    auto pickers =
        native(wide ? LayoutKind::Row : LayoutKind::Column,
               elements({
                   compose::Column { label("Easing"_str, theme, TypographyRole::TitleMedium), rstd::move(easing) }.style(
                       picker_style),
                   compose::Column { label("Duration (ms)"_str, theme, TypographyRole::TitleMedium), rstd::move(times) }
                       .style(picker_style),
               }))
            .gap(gap);
    return panel(
        compose::Column {
            rstd::move(control),
            plot(theme, available, 136, preview, false),
            rstd::move(pickers),
        }
            .gap(gap),
        theme,
        width,
        padding);
}
} // namespace timing
} // namespace showcase
