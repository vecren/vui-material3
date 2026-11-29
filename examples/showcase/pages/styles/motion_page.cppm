module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.styles.motion_page;
import :shared.style;
import :icons;
import :pages.styles.motion_timing;
import vui.controls;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace showcase {
namespace {
constexpr Scalar card_height = 92;
constexpr Scalar stage_height = 168;

auto card_transform(MotionTransitionSample value, Scalar width) -> Transform {
    return {value.scale,
            0,
            0,
            value.scale,
            value.offset.x + (1 - value.scale) * width / 2,
            value.offset.y + (1 - value.scale) * card_height / 2};
}

struct MotionPreview {
    UiSession *session{};
    MotionId motion;
    NodeRef rails, cards[2], slider;
    Rc<TimingPreview> timing = make_rc<TimingPreview>();
    Scalar card_width{};
    SpringTransition standard{0}, expressive{0};
    Scalar standard_position{}, expressive_position{};
    bool spring_end{}, spring_requested{}, saw_spring{}, reversed_while_moving{};

    MotionTransition kind{MotionTransition::Fade};
    Scalar progress{1}, progress_target{1};
    bool to_details{}, playing{};
    Option<Serial> sampled;
    unsigned played{};

    auto spring_in_flight() const -> bool {
        return (standard_position > 0 && standard_position < 1) || (expressive_position > 0 && expressive_position < 1);
    }

    auto scene_spec() const -> MotionTransitionSpec { return {.kind = kind, .forward = to_details}; }
    auto duration(MotionTransitionSpec spec) const -> Serial { return max(spec.duration(true), spec.duration(false)); }
    auto card_sample(bool details) const -> MotionTransitionSample {
        const auto spec = scene_spec();
        return spec.sample(details == to_details, Serial(progress * Scalar(duration(spec))));
    }

    auto apply_cards() -> Result<empty, UiError> {
        if (!session)
            return Ok(empty{});
        auto &ui = session->document();
        for (unsigned i{}; i < 2; ++i) {
            auto id = cards[i].id();
            if (id.is_err())
                continue;
            const auto value = card_sample(i != 0);
            rstd_try(ui.set_transform(*id, card_transform(value, card_width)));
            rstd_try(ui.set_opacity(*id, value.opacity));
            rstd_try(ui.set_visible(*id, value.opacity != 0));
        }
        return Ok(empty{});
    }

    auto apply_transition() -> Result<empty, UiError> {
        rstd_try(apply_cards());
        if (session)
            if (auto id = slider.id())
                return vui::Slider::set_value(session->document(), *id, progress);
        return Ok(empty{});
    }

    void wake() {
        if (session)
            session->motion().request(motion).unwrap();
    }

    void move_springs(bool end) {
        reversed_while_moving |= spring_in_flight();
        spring_end = end;
        spring_requested = true;
        wake();
    }

    void select(MotionTransition value) {
        if (kind == value)
            return;
        const bool details = progress >= .5 ? to_details : !to_details;
        kind = value;
        to_details = details;
        playing = false;
        sampled = None();
        progress = 1;
        apply_transition().unwrap();
    }

    void swap() {
        if (progress >= 1) {
            to_details = !to_details;
            progress = 0;
        }
        progress_target = playing && progress_target == 1 ? 0 : 1;
        playing = true;
        sampled = None();
        apply_transition().unwrap();
        wake();
    }

    void scrub(Scalar value) {
        playing = false;
        sampled = None();
        progress = value;
        apply_cards().unwrap();
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        if (spring_requested) {
            const auto target = spring_end ? Scalar(1) : Scalar(0);
            standard.retarget(target, now, MotionScheme::standard().fast_spatial);
            expressive.retarget(target, now, MotionScheme::expressive().fast_spatial);
            spring_requested = false;
        }
        const auto standard_value = standard.sample(now).value;
        const auto expressive_value = expressive.sample(now).value;
        if (standard_value != standard_position || expressive_value != expressive_position) {
            standard_position = standard_value;
            expressive_position = expressive_value;
            saw_spring |= spring_in_flight();
            if (auto id = rails.id())
                rstd_try(session->document().invalidate_paint(*id), Err(MotionError::Unavailable));
        }

        if (playing) {
            const auto previous = sampled.unwrap_or(now);
            sampled = Some(max(now, previous));
            const auto dt = Scalar(*sampled - previous) / Scalar(duration(scene_spec()));
            if (progress_target == 1)
                progress = min(Scalar(1), progress + dt);
            else
                progress = max(Scalar(0), progress - dt);
            rstd_try(apply_transition(), Err(MotionError::Unavailable));
            if (progress == progress_target) {
                played |= 1u << unsigned(kind);
                playing = false;
            }
        }

        rstd_try(timing.get()->sample(session->document(), now), Err(MotionError::Unavailable));
        if (!playing && !timing->playing && !standard.running(now) && !expressive.running(now))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 8'333'333;
        rstd_try(context.request_tick(now + min(interval, ~Serial{} - now)));
        return Ok(MotionStatus::Running);
    }

    auto passed() const -> bool {
        constexpr unsigned transitions = (1u << unsigned(MotionTransition::Fade)) |
                                         (1u << unsigned(MotionTransition::FadeThrough)) |
                                         (1u << unsigned(MotionTransition::SharedAxisY));
        return saw_spring && reversed_while_moving && (played & transitions) == transitions && timing->played &&
               timing->selection.easing == MotionEasing::EmphasizedDecelerate && timing->selection.duration_row == 3 &&
               timing->selection.duration_column == 3;
    }
};

struct PlaybackEffect {
    struct State {
        Rc<MotionPreview> preview;
        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            return preview.get()->sample(context);
        }
    };

    Rc<MotionPreview> preview;
    auto create() const -> State { return {preview.clone()}; }
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto registration = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        auto &model = *state.preview.get();
        model.session = &context.session();
        model.motion = registration.id;
        return Ok(EffectLease([preview = state.preview.clone(), binding = rstd::move(registration.binding)]() mutable {
            binding.disconnect();
            preview.get()->session = nullptr;
        }));
    }
};

struct SpringRails {
    using State = SpringRails;
    Rc<MotionPreview> preview;
    Color guide, standard, expressive;

    auto create() const -> State { return {preview.clone(), guide, standard, expressive}; }
    void update(State &state, BehaviorContext &context) const {
        if (state.guide == guide && state.standard == standard && state.expressive == expressive)
            return;
        state = create();
        context.document().invalidate_paint(context.target()).unwrap();
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto width = paint.size().width, height = paint.size().height;
        const auto start = width * .11, end = width * .89;
        const auto y = height * .27, bottom = height - y;
        auto rail = [&](Scalar line, Scalar value, Color fill, Scalar radius) {
            canvas.rect({start, line - 1, end - start, 2}, guide, 1);
            canvas.fill(Shape::circle({start, line}, 3), guide);
            canvas.fill(Shape::circle({end, line}, 3), guide);
            const auto x = max(Scalar(8), min(width - 8, start + (end - start) * value));
            canvas.rect({x - 8, line - 8, 16, 16}, fill, radius);
        };
        rail(y, preview->standard_position, standard, 3);
        rail(bottom, preview->expressive_position, expressive, 8);
        return Ok(empty{});
    }
};

[[vui::compose]]
auto spring_panel(const Theme &theme, Scalar width, const Rc<MotionPreview> &preview) -> Element {
    auto target = compose::state(false);
    const auto at_end = compose::read(target.value()).value();
    constexpr Scalar pad = 16, track_height = 108, label_column = 88;
    const auto available = width - pad * 2;
    auto rails =
        native(LayoutKind::Leaf)
            .style(
                NodeStyleBuilder{}.width(available - label_column).height(track_height).hit_test_visible(false).build())
            .reference(preview->rails)
            .behavior(compose::Key{"spring-rails"_str}, SpringRails{preview.clone(), theme.colors.outline_variant,
                                                                    theme.colors.primary, theme.colors.tertiary});
    auto track_label = [&](ref<str> name) {
        return stack({center_in_row(label(name, theme, TypographyRole::LabelLarge))})
            .style(NodeStyleBuilder{}.height(track_height / 2).hit_self(false).build());
    };
    auto titles = column({track_label("Standard"_str), track_label("Expressive"_str)})
                      .style(NodeStyleBuilder{}.width(label_column).hit_self(false).build());
    auto move = button(at_end ? "Reverse springs"_Str : "Move springs"_Str,
                       ClickAction{[preview = preview.clone(), target]() mutable {
                           const auto end = !preview->spring_end;
                           target.set(end).unwrap();
                           preview.get()->move_springs(end);
                       }});
    return panel(column({row({rstd::move(titles), rstd::move(rails)}), rstd::move(move)}).gap(4), theme, width, pad);
}

auto transition_card(const Theme &theme, const MotionPreview &preview, bool details) -> Element {
    const auto colors = theme.colors;
    const auto fill = details ? colors.tertiary_container : colors.primary_container;
    const auto ink = details ? colors.on_tertiary_container : colors.on_primary_container;
    auto art = vui::compose::require(symbol(details ? symbols::settings() : symbols::home(), 25, ink),
                                     [&](auto _e) { return ComposeError(ComposeStage::Evaluation, Some(_e)); });
    auto copy = column({
                           label(details ? "Details"_str : "Overview"_str, theme, TypographyRole::TitleMedium, ink),
                           label(details ? "Latest updates"_str : "Current activity"_str, theme,
                                 TypographyRole::BodySmall, ink),
                       })
                    .gap(2);
    auto text = row({center_in_row(rstd::move(art)), center_in_row(rstd::move(copy))}).gap(12);
    const auto value = preview.card_sample(details);
    return with_semantics(stack({center_in_row(rstd::move(text))})
                              .style(NodeStyleBuilder{}
                                         .width(preview.card_width)
                                         .height(card_height)
                                         .horizontal(Alignment::Center)
                                         .vertical(Alignment::Center)
                                         .padding(14)
                                         .radius(20)
                                         .background(fill)
                                         .opacity(value.opacity)
                                         .visible(value.opacity != 0)
                                         .transform(card_transform(value, preview.card_width))
                                         .hit_test_visible(false)
                                         .build())
                              .reference(preview.cards[details ? 1 : 0])
                              .key(compose::Key{Serial(details)}),
                          {.exclude_subtree = true});
}

auto motion_choice(const Rc<MotionPreview> &preview, slice<SegmentedButtonItem> items, MotionTransition first,
                   State<MotionTransition> selection) -> Element {
    Option<compose::Key> selected;
    for (const auto &item : items)
        if (item.selected)
            selected = Some(compose::Key(item.key));
    return single_choice_segmented_button_row(
        Vec<SegmentedButtonItem>::from(items),
        Action<void(compose::Key)>{
            [preview = preview.clone(), first, selection, selected = rstd::move(selected)](compose::Key key) mutable {
                if (selected && key == *selected)
                    return;
                for (Index i{}; i < 3; ++i) {
                    if (key == compose::Key{i}) {
                        const auto kind = MotionTransition(unsigned(first) + i);
                        selection.set(kind).unwrap();
                        preview.get()->select(kind);
                        return;
                    }
                }
            }},
        {.show_default_icon = false});
}

[[vui::compose]]
auto transitions_panel(const Theme &theme, Scalar width, Rc<MotionPreview> preview) -> Element {
    auto selection = compose::state(MotionTransition::Fade);
    const auto kind = compose::read(selection.value()).value();
    constexpr Scalar pad = 16;
    const auto available = width - pad * 2;
    preview.get()->card_width = min(Scalar(304), available - 64);
    const bool shared = kind >= MotionTransition::SharedAxisX;
    SegmentedButtonItem patterns[]{
        {compose::Key{0}, "Fade"_Str, kind == MotionTransition::Fade},
        {compose::Key{1}, "Fade through"_Str, kind == MotionTransition::FadeThrough},
        {compose::Key{2}, "Shared axis"_Str, shared},
    };
    if (available < 350) {
        auto short_label = [](ref<str> name) {
            return ButtonSlot{[name = String::make(name)](const ButtonContentScope &scope) {
                return text(name.as_str())
                    .format(scope.text_style.view())
                    .color(scope.color)
                    .style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_test_visible(false).build());
            }};
        };
        patterns[1].content = Some(short_label("Through"_str));
        patterns[2].content = Some(short_label("Axis"_str));
    }
    auto choices =
        motion_choice(preview, slice<SegmentedButtonItem>::from_array(patterns), MotionTransition::Fade, selection);
    auto overview = transition_card(theme, *preview.get(), false);
    auto details = transition_card(theme, *preview.get(), true);
    auto stage = stack({rstd::move(overview), rstd::move(details)})
                     .style(NodeStyleBuilder{}
                                .width(available)
                                .height(stage_height)
                                .radius(16)
                                .background(theme.colors.surface_container)
                                .clip({true, {0, 0, available, stage_height}, 16})
                                .hit_test_visible(false)
                                .build());
    auto play =
        button("Swap content"_Str, ClickAction{[preview = preview.clone()]() mutable { preview.get()->swap(); }});
    auto style = slider_style(theme);
    style.length = available - style.thumb_size;
    auto scrub = vui::material3::slider(
        "Transition progress"_Str, preview->progress,
        ValueAction{[preview = preview.clone()](Scalar value) mutable { preview.get()->scrub(value); }},
        {.style = Some(style), .reference = Some(NodeRef(preview->slider))});
    Vec<Element> selectors;
    selectors.push(rstd::move(choices).key(compose::Key{"transition-kind"_str}));
    if (shared) {
        const SegmentedButtonItem axes[]{
            {compose::Key{0}, "X axis"_Str, kind == MotionTransition::SharedAxisX},
            {compose::Key{1}, "Y axis"_Str, kind == MotionTransition::SharedAxisY},
            {compose::Key{2}, "Z axis"_Str, kind == MotionTransition::SharedAxisZ},
        };
        selectors.push(motion_choice(preview, slice<SegmentedButtonItem>::from_array(axes),
                                     MotionTransition::SharedAxisX, selection)
                           .key(compose::Key{"transition-axis"_str}));
    }
    const bool wide = available >= 560;
    auto controls = native(wide ? LayoutKind::Row : LayoutKind::Column,
                           elements({
                               column(rstd::move(selectors)).gap(8).key(compose::Key{"transition-selectors"_str}),
                               center_in_row(rstd::move(play)).key(compose::Key{"transition-play"_str}),
                           }))
                        .gap(wide ? 12 : 8);
    return panel(column({
                            rstd::move(controls),
                            rstd::move(stage),
                            rstd::move(scrub),
                        })
                     .gap(8),
                 theme, width, pad);
}

}
}

export namespace showcase {
auto motion_artwork(const Theme &theme, Scalar width) -> Element { return timing::artwork(theme, width); }

class MotionDemo;
[[vui::compose]]
auto motion_page(const Theme &theme, Scalar width, Borrowed<MotionDemo> demo) -> Element;

class MotionDemo {
    Rc<MotionPreview> preview_ = make_rc<MotionPreview>();
    bool smoke_passed_{};
    friend auto motion_page(const Theme &, Scalar, Borrowed<MotionDemo>) -> Element;

  public:
    void leave() {
        smoke_passed_ |= preview_->passed();
        preview_ = make_rc<MotionPreview>();
    }
    auto spring_in_flight() const -> bool { return preview_->spring_in_flight(); }
    auto passed() const -> bool { return smoke_passed_; }
};

auto motion_page(const Theme &theme, Scalar width, Borrowed<MotionDemo> demo) -> Element {
    auto preview = demo->preview_.clone();
    auto springs = spring_panel(theme, width, preview);
    auto transitions = transitions_panel(theme, width, preview.clone());
    auto wake = ClickAction{[preview = preview.clone()]() mutable { preview.get()->wake(); }};
    auto timing = timing::panel_content(theme, width, preview->timing, rstd::move(wake));
    return column({
                      column({label("Easing and duration"_str, theme, TypographyRole::TitleLarge), rstd::move(timing)})
                          .gap(10),
                      column({label("Springs"_str, theme, TypographyRole::TitleLarge), rstd::move(springs)}).gap(10),
                      column({label("Transitions"_str, theme, TypographyRole::TitleLarge), rstd::move(transitions)})
                          .gap(10),
                  })
        .gap(22)
        .behavior(compose::Key{"motion-playback"_str}, PlaybackEffect{rstd::move(preview)});
}
}
