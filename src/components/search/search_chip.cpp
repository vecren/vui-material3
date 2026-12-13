module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.search.search_chip;
import :components.search.search_header;
import :components.search.search_input;
import :components.buttons.button_surface;
import :l10n.messages;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace vui::material3 {
struct SearchChipEditState {
    UiSession *session {};
    MotionRegistration timer;
    Option<TextEdit> model;
    Option<SearchChipEditAction> action;
    Option<String> pending;
    Option<Serial> deadline;
    Serial idle {};

    void cancel() {
        pending = None();
        deadline = None();
    }

    void edit(ref<str> text) {
        if (!session || !action)
            return;
        pending = Some(String::make(text));
        deadline = None();
        (void)session->motion().request(timer.id);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!pending || !action || !model)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!deadline)
            deadline = Some(now + min(idle, ~Serial {} - now));
        if (now < *deadline) {
            rstd_try(context.request_tick(*deadline));
            return Ok(MotionStatus::Running);
        }
        const auto text = pending.take().unwrap();
        deadline = None();
        const auto state = model->state();
        if (state && state->text.text() == text.as_str())
            (*action)(text.as_str());
        return Ok(MotionStatus::Idle);
    }
};
}

template <>
struct rstd::Impl<vui::MotionDriver, vui::material3::SearchChipEditState>
    : ImplBase<vui::material3::SearchChipEditState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};

namespace vui::material3 {
namespace {
namespace chip = tokens::InputChipTokens;

constexpr Scalar search_glyph = 16;
constexpr Scalar clear_extent = 22;
constexpr Scalar clear_glyph = 14;

auto faded(Color color, float alpha) -> Color { return color.modulate({ alpha, alpha, alpha, alpha }); }

struct SearchChipEditTimer {
    struct Node {
        Rc<SearchChipEditState> value;

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            auto &timer = *value.get();
            timer.timer = rstd_try(context.session().motion().bind(value.downgrade()),
                                   Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            timer.session = &context.session();
            return Ok(EffectLease([weak = value.downgrade()] {
                if (auto live = weak.upgrade()) {
                    auto &timer = *live->get();
                    timer.timer.binding.disconnect();
                    timer.cancel();
                    timer.session = nullptr;
                    timer.action = None();
                    timer.model = None();
                }
            }));
        }
    };

    Rc<SearchChipEditState> value;
    TextEdit model;
    SearchChipEditAction action;
    Serial idle;

    auto create() const -> ComposeResult<Node> { return Ok(Node { value.clone() }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        configure(*state.value.get());
        return Ok(empty {});
    }

    void configure(SearchChipEditState &state) const {
        if (!state.model || !state.model->same_instance(model) || state.idle != idle)
            state.cancel();
        state.model = Some(model.clone());
        state.action = Some(SearchChipEditAction(action));
        state.idle = idle;
    }
};

struct SearchChipFrame {
    using Node = SearchChipFrame;
    static constexpr bool auto_invalidate = false;
    FocusRequester focus;
    compose::State<bool> hovered;
    ShapeSpec shape;
    Color outline, layer, focus_outer, focus_inner;
    bool enabled, focused;

    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto repaint = shape != state.shape || outline != state.outline || layer != state.layer ||
                             focused != state.focused || focus_outer != state.focus_outer ||
                             focus_inner != state.focus_inner;
        state = *this;
        if (repaint)
            context.invalidate_draw();
        return Ok(empty {});
    }

    auto attach(BehaviorContext &context, Weak<Node> weak) -> ComposeResult<EffectLease> {
        auto &input = context.session().input();
        auto events = context.document().bindings().make();
        const auto node = context.target();
        const auto hover = [weak](EventContext &, const RoutedEvent &event) {
            if (event.input.pointer_kind == PointerKind::Touch)
                return;
            if (auto state = weak.upgrade())
                (void)(*state)->hovered.set(event.input.type != EventType::PointerLeave);
        };
        const auto pointer = [weak](EventContext &, const RoutedEvent &event) {
            if (event.input.pointer_kind != PointerKind::Touch && event.input.button != PointerButton::Primary)
                return;
            if (auto state = weak.upgrade(); state && (*state)->enabled)
                (void)(*state)->focus.request_focus();
        };
        auto listen = [&](EventType type, auto callback, RoutePhase phase = RoutePhase::Target) -> ComposeResult<empty> {
            rstd_try(input.on(node, type, events.guard(), rstd::move(callback), phase),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Routing))));
            return Ok(empty {});
        };
        rstd_try(listen(EventType::PointerEnter, hover));
        rstd_try(listen(EventType::PointerLeave, hover));
        rstd_try(listen(EventType::PointerMove, hover, RoutePhase::Bubble));
        rstd_try(listen(EventType::PointerDown, pointer));
        return Ok(EffectLease([events = rstd::move(events)]() mutable {
            events.disconnect();
        }));
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const auto frame = shape.resolve({ 0, 0, size.width, size.height }, false);
        if (layer.a > 0)
            canvas.fill(frame, layer);
        canvas.border(frame, chip::UnselectedOutlineWidth, outline);
        if (focused) {
            const auto &r = frame.radii;
            const CornerRadii corners { r.top_left + 3, r.top_right + 3, r.bottom_right + 3, r.bottom_left + 3 };
            canvas.border(Shape::rounded_rect({ -3, -3, size.width + 6, size.height + 6 }, corners), 3, focus_inner);
            canvas.border(Shape::rounded_rect({ -4, -4, size.width + 8, size.height + 8 }, corners), 2, focus_outer);
        }
        return context.draw_content();
    }
};

[[vui::compose]]
auto clear_button(const Theme &theme, ClickAction clear, source_location source) -> Element {
    const auto icon = theme.colors.get(chip::UnselectedTrailingIconColor);
    auto style = ButtonStyle { .container = { 0, 0, 0, 0 },
                               .content = icon,
                               .focus = theme.colors.get(chip::FocusIndicatorColor),
                               .radius = clear_extent / 2,
                               .content_padding = {},
                               .outline_width = 0,
                               .minimum_width = clear_extent,
                               .container_height = clear_extent,
                               .minimum_interactive_size = clear_extent };
    auto glyph = search_symbol(SearchGlyph::Clear, clear_glyph, icon);
    auto result = button_surface(
        rstd::move(glyph),
        rstd::move(clear),
        style,
        { theme.shapes.full, theme.shapes.full },
        theme.motion,
        { .indication = { .focus = ButtonFocusIndication::InsetRing } },
        source);
    return rstd::move(result).modifier(compose::Modifier {}.then(semantics({ .label = Some(l10n::search_clear_label()) })));
}
}

auto search_chip(SearchChipArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto &query = args.query;
    auto submitted = rstd::move(args.on_submit).into_option();
    const auto theme = current_theme();
    const auto focus = *require(remember_focus_requester().get(), source);
    const auto timer = remember([] {
        return make_rc<SearchChipEditState>();
    });
    auto focused = compose::state(false);
    auto hovered = compose::state(false);
    const auto editing = compose::read(query.value());
    const bool is_focused = args.enabled && compose::read(focused.value());
    const bool is_hovered = args.enabled && compose::read(hovered.value());
    auto placeholder = args.placeholder.is_empty() ? l10n::search_bar_placeholder() : rstd::move(args.placeholder);
    auto label = args.semantic_label.is_empty() ? placeholder.clone() : rstd::move(args.semantic_label);
    const auto format = theme.typography.get(chip::LabelTextFont).format();
    auto hint = theme.colors.get(chip::UnselectedLabelTextColor);
    const auto text = args.enabled
                          ? theme.colors.on_surface
                          : faded(theme.colors.get(chip::DisabledLabelTextColor), chip::DisabledLabelTextOpacity);
    const auto primary = theme.colors.primary;
    const bool delayed = args.enabled && args.on_edit && args.edit_idle_ns != 0;
    Option<TextFieldEditedAction> edited;
    if (args.enabled && args.on_edit)
        edited = Some(TextFieldEditedAction {
            [timer = timer.clone(), emit = *args.on_edit, delayed](const TextEditState &state) mutable {
                if (delayed)
                    timer.get()->edit(state.text.text());
                else
                    emit(state.text.text());
            } });
    if (delayed && submitted) {
        auto submit = submitted.take().unwrap();
        submitted = Some(TextFieldSubmitAction {
            [timer = timer.clone(), submit = rstd::move(submit)](const TextEditState &state) mutable {
                timer.get()->cancel();
                submit(state);
            } });
    }
    auto editor = search_editor(query,
                                { .appearance = { .format = format,
                                                  .text = text,
                                                  .placeholder = args.enabled ? hint : text,
                                                  .selection = faded(primary, .4f),
                                                  .caret = primary,
                                                  .composition = primary,
                                                  .caret_width = 1,
                                                  .caret_blink_rate = 1 },
                                  .placeholder = is_focused ? String {} : rstd::move(placeholder),
                                  .semantic_label = rstd::move(label),
                                  .submitted = rstd::move(submitted),
                                  .edited = rstd::move(edited),
                                  .blur_on_cancel = true },
                                focus,
                                args.enabled,
                                args.right_to_left,
                                source);
    editor = on_focus_changed(rstd::move(editor), FocusChangedAction { [focused](FocusState next) {
                                  (void)focused.set(next.is_focused);
                              } });
    auto leading = search_symbol(SearchGlyph::Search, search_glyph, args.enabled ? hint : text);
    Option<Element> trailing;
    if (args.enabled && !editing.text.text()->is_empty()) {
        auto clear = ClickAction { [timer = timer.clone(),
                                    notice = args.on_edit ? Some(SearchChipEditAction(*args.on_edit))
                                                          : None<SearchChipEditAction>(),
                                    cleared = rstd::move(args.on_clear)]() mutable {
            timer.get()->cancel();
            if (notice)
                (*notice)(""_str);
            if (cleared)
                (*cleared)();
        } };
        trailing = Some(clear_button(theme, clear_search_query(query, focus, Some(rstd::move(clear))), source));
    }
    auto body = search_header(rstd::move(editor), Some(rstd::move(leading)), rstd::move(trailing), { .height = chip::ContainerHeight }, args.right_to_left, source, SearchDensity::Chip)
                    .style(NodeStyleBuilder {}
                               .horizontal(Alignment::Stretch)
                               .height(chip::ContainerHeight)
                               .enabled(args.enabled)
                               .hit_self(true)
                               .build())
                    .behavior(SearchChipFrame {
                        focus,
                        hovered,
                        theme.shapes.get(chip::ContainerShape),
                        args.enabled ? theme.colors.get(chip::UnselectedOutlineColor)
                                     : faded(theme.colors.get(chip::DisabledUnselectedOutlineColor),
                                             chip::DisabledUnselectedOutlineOpacity),
                        is_hovered ? faded(hint, tokens::StateLayerTokens::HoverOpacity) : Color { 0, 0, 0, 0 },
                        theme.colors.secondary,
                        theme.colors.on_secondary,
                        args.enabled,
                        is_focused });
    if (delayed)
        body = rstd::move(body).behavior(
            SearchChipEditTimer { timer.clone(), query.clone(), rstd::move(*args.on_edit), args.edit_idle_ns });
    body = focus_properties(rstd::move(body), { .retain_on_pointer_press_inside = true });
    return compose::Stack { { rstd::move(body) }, source }.style(
        NodeStyleBuilder {}.width(search_chip_default_width).hit_self(false).build());
}
}
