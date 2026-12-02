module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.dropdown_menu_input;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
struct MenuInputState {
    DropdownMenuInputOptions options;
    UiSession *session{};
    Binding events, availability;
    MotionRegistration timer;
    Option<Serial> deadline;
    bool pending{};

    void cancel() {
        pending = false;
        deadline = None();
    }

    void hover(bool entered) {
        if (!entered) {
            cancel();
            return;
        }
        if (!options.hover)
            return;
        if (!options.hover_delay_ns) {
            (*options.hover)();
            return;
        }
        pending = true;
        deadline = None();
        (void)session->motion().request(timer.id);
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!pending || !options.hover)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        if (!deadline)
            deadline = Some(now + min(options.hover_delay_ns, ~Serial{} - now));
        if (now < *deadline) {
            rstd_try(context.request_tick(*deadline));
            return Ok(MotionStatus::Running);
        }
        cancel();
        (*options.hover)();
        return Ok(MotionStatus::Idle);
    }

    void detach() {
        cancel();
        events.disconnect();
        availability.disconnect();
        timer.binding.disconnect();
    }
};
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::MenuInputState>
    : ImplBase<vui::material3::MenuInputState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace {
auto effect_error(InputError cause) -> ComposeError {
    auto failure = ComposeError(ComposeStage::Effect);
    failure.input = Some(cause);
    return failure;
}

struct MenuInput {
    using State = MenuInputState;
    DropdownMenuInputOptions options;
    bool dismiss_keys{};

    auto copy_options() const -> DropdownMenuInputOptions {
        return {options.hover.clone(), options.navigate.clone(), options.navigation_key, options.hover_delay_ns};
    }

    auto create() const -> State { return {.options = copy_options()}; }

    void update(State &state, BehaviorContext &) const {
        if (!options.hover || options.hover_delay_ns != state.options.hover_delay_ns)
            state.cancel();
        state.options = copy_options();
    }

    auto attach(State &state, BehaviorContext &context, Weak<State> weak) const -> ComposeResult<EffectLease> {
        const auto target = context.target();
        auto &input = context.session().input();
        auto lease = EffectLease([weak = weak.clone()] {
            if (auto live = weak.upgrade())
                live->get()->detach();
        });
        state.session = &context.session();
        state.events = context.document().bindings().make();
        const auto guard = state.events.guard();
        state.timer = rstd_try(context.session().motion().bind(weak.clone()),
                               Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        for (auto type : {EventType::PointerEnter, EventType::PointerLeave})
            rstd_try(input.on(target, type, guard,
                              [weak = weak.clone()](EventContext &, const RoutedEvent &event) {
                                  if (event.input.pointer_kind == PointerKind::Touch)
                                      return;
                                  if (auto live = weak.upgrade())
                                      live->get()->hover(event.input.type == EventType::PointerEnter);
                              }),
                     Err(effect_error(_e)));
        state.availability =
            rstd_try(input.on_pointer_availability_changed(target,
                                                           [weak = weak.clone()](bool available) {
                                                               if (auto live = weak.upgrade(); live && !available)
                                                                   live->get()->cancel();
                                                           }),
                     Err(effect_error(_e)));
        for (auto phase : {RoutePhase::Target, RoutePhase::Bubble})
            rstd_try(input.on(
                         target, EventType::KeyDown, guard,
                         [weak = weak.clone(), dismiss_keys = dismiss_keys](EventContext &context,
                                                                          const RoutedEvent &event) {
                             const auto &key = event.input;
                             if (context.default_prevented() || key.repeat || key.modifiers.alt ||
                                 key.modifiers.control || key.modifiers.meta || key.modifiers.shift)
                                 return;
                             auto live = weak.upgrade();
                             if (!live || !live->get()->options.navigate)
                                 return;
                             if (key.key != live->get()->options.navigation_key &&
                                 !(dismiss_keys && (key.key == Key::Escape || key.key == Key::Cancel)))
                                 return;
                             context.prevent_default();
                             context.stop_propagation();
                             live->get()->cancel();
                             (*live->get()->options.navigate)();
                         },
                         phase),
                     Err(effect_error(_e)));
        return Ok(rstd::move(lease));
    }
};
}

auto dropdown_menu_input(Element item, DropdownMenuInputOptions options) -> Element {
    return rstd::move(item).behavior(compose::Key{"dropdown-menu-input"_str}, MenuInput{rstd::move(options)});
}

auto dropdown_menu_back(Element menu, ClickAction close, Key back_key) -> Element {
    return rstd::move(menu).behavior(compose::Key{"dropdown-menu-back"_str},
                                    MenuInput{{.navigate = Some(rstd::move(close)), .navigation_key = back_key}, true});
}
}
