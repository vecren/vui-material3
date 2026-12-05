module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.split_view;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::rc::Weak;
using vui::material3::tokens::MotionTokens::DurationShort2;
using vui::material3::tokens::StateLayerTokens::FocusOpacity;
using vui::material3::tokens::StateLayerTokens::HoverOpacity;

namespace vui::material3 {
namespace {
constexpr auto resize_duration = Serial(DurationShort2 * 1'000'000);

struct HandleStyle {
    Color rest, active, layer;
    ShapeSpec full, medium;
    auto operator==(const HandleStyle &) const -> bool = default;
};

auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }
auto effect_error(ControlError error) -> ComposeError {
    auto result = ComposeError(ComposeStage::Effect, error.ui);
    result.input = error.input;
    return result;
}
}

struct SplitHandlePresentation {
    auto attach(BehaviorContext &context, Weak<SplitHandlePresentation> receiver) -> ComposeResult<EffectLease>;

    UiSession *session {};
    UiId view, visual;
    SplitViewStatus status;
    HandleStyle style;
    Binding painter, interactions, focus;
    MotionRegistration motion;
    Serial started {};
    Scalar from {}, value {}, target {};
    bool visual_focus {};
    NodeRef handle_ref;

    auto paint(PaintContext &context) -> Result<empty, UiError> {
        auto size = context.size();
        const auto thickness = 4 + 8 * value;
        const auto length = 48 + 4 * value;
        const auto vertical_bar = status.orientation == SplitOrientation::Horizontal;
        const auto width = rstd::min(size.width, vertical_bar ? thickness : length);
        const auto height = rstd::min(size.height, vertical_bar ? length : thickness);
        if (width <= 0 || height <= 0)
            return Ok(empty {});
        Rect bounds { (size.width - width) / 2, (size.height - height) / 2, width, height };
        const auto shape = (status.resizing ? style.medium : style.full).resolve(bounds);
        context.canvas().fill(shape, status.resizing ? style.active : style.rest);
        const auto layer = status.resizing ? 0.f : status.hovered ? HoverOpacity
                                               : visual_focus     ? FocusOpacity
                                                                  : 0.f;
        if (layer > 0)
            context.canvas().fill(shape, style.layer.modulate({ layer, layer, layer, layer }));
        return Ok(empty {});
    }
    auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
        if (value == target)
            return Ok(MotionStatus::Idle);
        const auto elapsed = context.now_ns() > started ? context.now_ns() - started : 0;
        if (elapsed >= resize_duration)
            value = target;
        else
            value = from + (target - from) * (Scalar(elapsed) / Scalar(resize_duration));
        rstd_try(context.invalidate_paint(visual));
        if (value == target)
            return Ok(MotionStatus::Idle);
        rstd_try(context.request_frame());
        return Ok(MotionStatus::Running);
    }
    void refresh(SplitViewStatus next) {
        const auto &input = session->input();
        const auto focused = input.focus_state(view).is_focused && input.input_mode() == InputMode::Keyboard;
        if (next.resizing != status.resizing) {
            from = value;
            target = next.resizing ? 1 : 0;
            started = session->document().animation_sample_time().unwrap_or(0);
            (void)session->motion().request(motion.id);
        }
        if (status != next || visual_focus != focused) {
            status = next;
            visual_focus = focused;
            (void)session->document().invalidate_paint(visual);
        }
    }
    void detach() {
        focus.disconnect();
        interactions.disconnect();
        painter.disconnect();
        motion.binding.disconnect();
        session = nullptr;
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::Paint, vui::material3::SplitHandlePresentation> : ImplBase<vui::material3::SplitHandlePresentation> {
    auto paint(vui::PaintContext &context) -> Result<empty, vui::UiError> { return self().paint(context); }
};
template <>
struct Impl<vui::MotionDriver, vui::material3::SplitHandlePresentation>
    : ImplBase<vui::material3::SplitHandlePresentation> {
    auto sample(vui::MotionContext &context, vui::FrameTiming timing) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context, timing);
    }
};
} // namespace rstd

namespace vui::material3 {

auto SplitHandlePresentation::attach(BehaviorContext &context, Weak<SplitHandlePresentation> receiver) -> ComposeResult<EffectLease> {
    auto &ui = context.document();
    visual = rstd_try(handle_ref.id());
    view = context.target();
    session = &context.session();
    auto lease = EffectLease([weak = receiver.clone()] {
        if (auto state = weak.upgrade())
            state->get()->detach();
    });
    painter = rstd_try(ui.bind_paint(visual, receiver.clone()), Err(effect_error(_e)));
    motion = rstd_try(session->motion().bind(receiver.clone()), Err(effect_error(UiError::Limit)));
    interactions = rstd_try(SplitView::on_status_changed(ui, view, [weak = receiver.clone()](SplitViewStatus status) {
                                      if (auto current = weak.upgrade())
                                          current->get()->refresh(status);
                                  }),
                                  Err(effect_error(_e)));
    auto observation = session->input().on_focus_changed(view, [weak = receiver.clone()](const FocusState &) {
        if (auto current = weak.upgrade()) {
            auto &state = *current->get();
            state.refresh(state.status);
        }
    });
    if (!observation) {
        auto error = ComposeError(ComposeStage::Effect);
        error.input = Some(observation.unwrap_err());
        return Err(error);
    }
    focus = rstd::move(observation).unwrap();
    refresh(rstd_try(SplitView::status(ui, view), Err(effect_error(_e))));
    return Ok(rstd::move(lease));
}

namespace {
struct PresentSplitHandle {
    using Node = SplitHandlePresentation;
    NodeRef handle;
    HandleStyle style;

    auto create() const -> ComposeResult<Node> { return Ok(Node { .style = style, .handle_ref = handle }); }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        state.handle_ref = handle;
        if (state.style != style) {
            state.style = style;
            if (state.session)
                rstd_try(context.document().invalidate_paint(state.visual), Err(effect_error(_e)));
        }
        return Ok(ModifierChange::None);
    }
};
}

auto split_view(Element leading, Element trailing, SplitViewOptions options, NodeRef view, source_location source)
    -> Element {
    auto theme = current_theme();
    if (!theme)
        fail(theme.unwrap_err());
    if (!finite(options.handle_opacity) || options.handle_opacity < 0 || options.handle_opacity > 1)
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    if (!options.handle)
        return compose::split_view(rstd::move(leading), rstd::move(trailing), {}, options.control, source)
            .reference(view);
    options.control.divider_cursors = { Some(CursorShape::Grab), Some(CursorShape::Grabbing) };
    NodeRef handle;
    auto visual = native(LayoutKind::Leaf, {}, source)
                      .style(NodeStyle { .layout = LayoutStyleBuilder {}
                                                       .horizontal(Alignment::Stretch)
                                                       .vertical(Alignment::Stretch)
                                                       .build(),
                                         .opacity = options.handle_opacity,
                                         .hit_test_visible = false,
                                         .hit_self = false })
                      .reference(handle);
    return compose::split_view(rstd::move(leading), rstd::move(trailing), Some(rstd::move(visual)), options.control, source)
        .reference(view)
        .behavior(compose::Key { "material3.split_handle"_str },
                  PresentSplitHandle { handle,
                                       { theme->colors.outline, theme->colors.on_surface, theme->colors.inverse_on_surface, theme->shapes.full, theme->shapes.medium } });
}
}
