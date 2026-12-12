module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.snackbar_host;
import :styles.theme;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Serial animation_interval = 8'333'333;
constexpr Scalar hidden_scale = .8;

auto after(Serial now, Serial delay) -> Serial { return now + min(delay, ~Serial {} - now); }

auto timeout_ns(const SnackbarRequest &request) -> Option<Serial> {
    if (request.timeout_ns)
        return request.timeout_ns;
    const auto duration = request.duration       ? *request.duration
                          : request.has_action() ? SnackbarDuration::Indefinite
                                                 : SnackbarDuration::Short;
    switch (duration) {
    case SnackbarDuration::Short:
        return Some(Serial(4'000'000'000));
    case SnackbarDuration::Long:
        return Some(Serial(10'000'000'000));
    case SnackbarDuration::Indefinite:
        return None();
    }
    return None();
}

auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }

struct SnackbarDisplay {
    Option<SnackbarData> item;
    bool exiting {};
    Serial revision {};
};
} // namespace

struct SnackbarHostConnection;

struct SnackbarHostState::Data {
    struct Item {
        SnackbarId id;
        SnackbarRequest request;
        Option<Action<void(SnackbarResult)>> on_finished;
    };
    Vec<Item> queue;
    SnackbarId next { 1 };
    Weak<SnackbarHostConnection> owner;
    SnackbarPresentation presentation { SnackbarPresentation::Queue };

    auto front() const -> const Item * { return queue.is_empty() ? nullptr : &queue[usize()]; }
    void notify();

    auto finish(SnackbarId id, SnackbarResult result) -> bool {
        for (usize index {}; index < queue.len(); ++index) {
            if (queue[index].id != id)
                continue;
            if (result == SnackbarResult::ActionPerformed && (index != usize {} || !queue[index].request.has_action()))
                return false;
            auto finished = rstd::move(queue[index].on_finished);
            queue.remove(index);
            if (index == usize {})
                notify();
            if (finished)
                (*finished)(result);
            return true;
        }
        return false;
    }
};

struct SnackbarHostAccess {
    using Queue = SnackbarHostState::Data;
    static auto share(const SnackbarHostState &state) -> Rc<Queue> { return state.data_.clone(); }
};

struct SnackbarHostConnection {
    auto attach(BehaviorContext &context, Weak<SnackbarHostConnection> weak) -> ComposeResult<EffectLease>;

    Rc<SnackbarHostAccess::Queue> queue;
    Rc<SnackbarHostAccess::Queue> requested_queue;
    Rc<SnackbarDisplay> display;
    State<Serial> revision;
    Weak<SnackbarHostConnection> receiver;
    UiSession *session {};
    UiId host, target;
    Size size;
    bool animate { true }, ready {}, timer_started {};
    MotionScheme motion;
    Option<Action<Serial(Serial, bool)>> recommended_timeout;
    MotionRegistration driver;
    Binding geometry;
    PresentationLease presentation;
    SpringTransition opacity { 0 }, scale { hidden_scale };
    Option<Serial> deadline;
    Option<NodeRef> item;

    auto configure() -> ComposeResult<empty> {
        if (queue.get() != requested_queue.get())
            return use_queue(requested_queue.clone());
        return use_target(item ? rstd_try(item->id()) : UiId {});
    }

    auto is_current(SnackbarId id) const -> bool {
        const auto current = queue ? queue->front() : nullptr;
        return current && current->id == id && display->item && display->item->id == id && !display->exiting;
    }

    void invalidate() { (void)revision.set(++display.get()->revision); }

    void wake() {
        if (driver.binding.alive())
            (void)session->motion().request(driver.id);
    }

    void reset_target() {
        geometry.disconnect();
        presentation = {};
        target = {};
        size = {};
        ready = timer_started = false;
        deadline = None();
    }

    void sync() {
        const auto current = queue->front();
        if (display->item && current && display->item->id == current->id && !display->exiting)
            return;
        if (display->item && animate && target.valid()) {
            if (!display->exiting) {
                display.get()->exiting = true;
                invalidate();
                wake();
            }
            return;
        }
        if (!display->item && !current)
            return;
        reset_target();
        display.get()->item = None();
        display.get()->exiting = false;
        if (current) {
            const auto id = current->id;
            const auto action = [weak = receiver.clone(), id](SnackbarResult result) {
                if (auto live = weak.upgrade(); live && live->get()->is_current(id)) {
                    auto queue = live->get()->queue.clone();
                    (void)queue.get()->finish(id, result);
                }
            };
            display.get()->item =
                Some(SnackbarData { id, rstd::as<rstd::clone::Clone>(current->request).clone(), Action<void()> { [action] {
                                        action(SnackbarResult::ActionPerformed);
                                    } },
                                    Action<void()> { [action] {
                                        action(SnackbarResult::Dismissed);
                                    } } });
        }
        invalidate();
    }

    auto use_queue(Rc<SnackbarHostAccess::Queue> next) -> ComposeResult<empty> {
        if (next->owner.upgrade())
            return Err(effect_error(UiError::InvalidValue));
        if (queue)
            queue.get()->owner = {};
        queue = rstd::move(next);
        queue.get()->owner = receiver.clone();
        const auto had_item = display->item.is_some();
        display.get()->item = None();
        display.get()->exiting = false;
        reset_target();
        sync();
        if (had_item && !display->item)
            invalidate();
        return Ok(empty {});
    }

    void detach() {
        if (queue)
            queue.get()->owner = {};
        queue = {};
        reset_target();
        driver.binding.disconnect();
        display.get()->item = None();
        display.get()->exiting = false;
        session = nullptr;
    }

    auto use_target(UiId node) -> ComposeResult<empty> {
        if (target == node)
            return Ok(empty {});
        reset_target();
        target = node;
        if (!target.valid())
            return Ok(empty {});
        auto &document = session->document();
        const PropertyKey properties[] { { target, PresentationProperty::Transform },
                                         { target, PresentationProperty::Opacity } };
        presentation =
            rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                     Err(effect_error(_e)));
        geometry = rstd_try(document.on_geometry_changed(target, target, [weak = receiver.clone()](const auto &relative) {
            if (auto live = weak.upgrade(); live && relative) {
                auto &state = *live->get();
                const auto bounds = Size { relative->bounds.width,
                                           relative->bounds.height };
                if (state.size != bounds) {
                    state.size = bounds;
                    state.wake();
                }
            }
        }),
                            Err(effect_error(_e)));
        wake();
        return Ok(empty {});
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!target.valid() || !display->item)
            return Ok(MotionStatus::Idle);
        const auto now = context.now_ns();
        const auto exiting = display->exiting;
        if (!ready) {
            opacity.snap(0, now);
            scale.snap(hidden_scale, now);
            ready = true;
        }
        const auto alpha_target = exiting ? Scalar(0) : Scalar(1);
        const auto scale_target = exiting ? hidden_scale : Scalar(1);
        if (animate) {
            opacity.retarget(alpha_target, now, motion.fast_effects);
            scale.retarget(scale_target, now, motion.fast_spatial);
        } else {
            opacity.snap(alpha_target, now);
            scale.snap(scale_target, now);
        }
        const auto alpha = min(Scalar(1), rstd::cmp::max(Scalar(0), opacity.sample(now).value));
        const auto factor = scale.sample(now).value;
        PresentationBatch appearance;
        appearance.opacity(target, alpha);
        appearance.transform(target,
                             { factor, 0, 0, factor, (1 - factor) * size.width / 2, (1 - factor) * size.height / 2 });
        rstd_try(context.write(presentation, appearance));
        if (opacity.running(now) || scale.running(now)) {
            rstd_try(context.request_tick(after(now, animation_interval)));
            return Ok(MotionStatus::Running);
        }
        const auto id = display->item->id;
        if (!exiting && !timer_started) {
            auto duration = timeout_ns(display->item->request);
            if (duration && recommended_timeout) {
                const auto &request = display->item->request;
                *duration =
                    (*recommended_timeout)(*duration, request.has_action() || request.with_dismiss_action);
                if (!is_current(id)) {
                    if (!display->exiting)
                        return Ok(MotionStatus::Idle);
                    rstd_try(context.request_tick(after(now, animation_interval)));
                    return Ok(MotionStatus::Running);
                }
            }
            deadline = duration ? Some(after(now, *duration)) : None<Serial>();
            timer_started = true;
        }
        if (!exiting && (!deadline || now < *deadline)) {
            if (deadline)
                rstd_try(context.request_tick(*deadline));
            return Ok(deadline ? MotionStatus::Running : MotionStatus::Idle);
        }

        rstd_try(session->document().defer(
                     host,
                     driver.binding.guard(),
                     receiver.clone(),
                     [id, exiting](SnackbarHostConnection &state, UiDocument &) -> Result<empty, UiError> {
                         if (!state.display->item || state.display->item->id != id)
                             return Ok(empty {});
                         if (exiting && state.display->exiting) {
                             state.reset_target();
                             state.display.get()->item = None();
                             state.display.get()->exiting = false;
                             state.sync();
                             if (!state.display->item)
                                 state.invalidate();
                         } else if (!exiting && state.is_current(id)) {
                             auto queue = state.queue.clone();
                             (void)queue.get()->finish(id, SnackbarResult::Dismissed);
                         }
                         return Ok(empty {});
                     }),
                 Err(MotionError::Unavailable));
        return Ok(MotionStatus::Idle);
    }
};

void SnackbarHostState::Data::notify() {
    if (auto live = owner.upgrade())
        live->get()->sync();
}

SnackbarHostState::SnackbarHostState() : data_(rstd::rc::make_rc<Data>()) {}
SnackbarHostState::SnackbarHostState(SnackbarPresentation presentation) : SnackbarHostState() {
    data_.get()->presentation = presentation;
}
SnackbarHostState::SnackbarHostState(const SnackbarHostState &) = default;
SnackbarHostState::SnackbarHostState(SnackbarHostState &&) noexcept = default;
auto SnackbarHostState::operator=(const SnackbarHostState &) -> SnackbarHostState & = default;
auto SnackbarHostState::operator=(SnackbarHostState &&) noexcept -> SnackbarHostState & = default;
SnackbarHostState::~SnackbarHostState() = default;

auto SnackbarHostState::operator==(const SnackbarHostState &other) const -> bool {
    return data_.get() == other.data_.get();
}

auto SnackbarHostState::show(SnackbarRequest request, Option<Action<void(SnackbarResult)>> on_finished) const
    -> SnackbarId {
    auto data = data_.clone();
    if (data->next == ~SnackbarId {})
        return 0;
    const auto id = data.get()->next++;
    if (data->presentation == SnackbarPresentation::ReplaceTransient) {
        Option<Action<void(SnackbarResult)>> replaced;
        if (const auto current = data->front(); current && timeout_ns(current->request)) {
            replaced = rstd::move(data.get()->queue[usize()].on_finished);
            data.get()->queue.remove(usize());
        }
        data.get()->queue.insert(usize(), { id, rstd::move(request), rstd::move(on_finished) });
        data.get()->notify();
        if (replaced)
            (*replaced)(SnackbarResult::Dismissed);
        return id;
    }
    const auto was_empty = data->queue.is_empty();
    data.get()->queue.push({ id, rstd::move(request), rstd::move(on_finished) });
    if (was_empty)
        data.get()->notify();
    return id;
}

auto SnackbarHostState::dismiss(SnackbarId id) const -> bool {
    auto data = data_.clone();
    return data.get()->finish(id, SnackbarResult::Dismissed);
}

auto SnackbarHostState::perform_action(SnackbarId id) const -> bool {
    auto data = data_.clone();
    return data.get()->finish(id, SnackbarResult::ActionPerformed);
}

auto SnackbarHostState::current() const -> Option<SnackbarId> {
    const auto current = data_->front();
    return current ? Some(SnackbarId(current->id)) : None<SnackbarId>();
}
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::SnackbarHostConnection>
    : ImplBase<vui::material3::SnackbarHostConnection> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
} // namespace rstd

namespace vui::material3 {
auto SnackbarHostConnection::attach(BehaviorContext &context, Weak<SnackbarHostConnection> weak)
    -> ComposeResult<EffectLease> {
    session = &context.session();
    host = context.target();
    receiver = weak.clone();
    auto lease = EffectLease([weak = weak.clone()] {
        if (auto live = weak.upgrade())
            live->get()->detach();
    });
    driver = rstd_try(context.session().motion().bind(rstd::move(weak)), Err(effect_error(UiError::Limit)));
    rstd_try(configure());
    return Ok(rstd::move(lease));
}

namespace {
struct PresentSnackbarHost {
    using Node = SnackbarHostConnection;
    SnackbarHostState state;
    Rc<SnackbarDisplay> display;
    compose::State<Serial> revision;
    Option<NodeRef> item;
    bool animate;
    MotionScheme motion;
    Option<Action<Serial(Serial, bool)>> recommended_timeout;

    auto create() const -> ComposeResult<Node> { return Ok(Node { .display = display.clone(), .revision = revision }); }

    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node.animate = animate;
        node.motion = motion;
        node.recommended_timeout = recommended_timeout ? Some(Action<Serial(Serial, bool)>(*recommended_timeout))
                                                       : None<Action<Serial(Serial, bool)>>();
        node.requested_queue = SnackbarHostAccess::share(state);
        node.item = item ? Some(NodeRef(*item)) : None<NodeRef>();
        if (node.session)
            rstd_try(node.configure());
        return Ok(empty {});
    }
};
} // namespace

auto snackbar_host(SnackbarHostArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    auto &[host_state, options] = args;
    const auto revision = compose::state<Serial>(0);
    (void)revision.get();
    const auto display =
        remember([] {
            return rstd::rc::make_rc<SnackbarDisplay>();
        });
    const auto theme = current_theme();
    Option<NodeRef> target;
    Vec<Element> children;
    if (display->item) {
        const auto &data = *display->item;
        auto group = compose::group(compose::Key { data.id });
        auto content = options.content ? options.content->compose(compose::Key { data.id }, data, source)
                                       : snackbar_message({
                                             .data = rstd::as<rstd::clone::Clone>(data).clone(),
                                             .options = { .right_to_left = options.right_to_left },
                                         });
        NodeRef reference;
        target = Some(NodeRef(reference));
        const auto show = !display->exiting;
        auto surface = compose::Stack { { rstd::move(content) }, source }
                           .style(NodeStyleBuilder {}
                                      .horizontal(Alignment::Stretch)
                                      .hit_self(false)
                                      .opacity(options.animate ? 0 : 1)
                                      .enabled(show)
                                      .hit_test_visible(show)
                                      .build())
                           .key(compose::Key { data.id })
                           .reference(reference);
        if (!show)
            surface = with_semantics(rstd::move(surface), { .exclude_subtree = true });
        children.push(rstd::move(surface));
    }
    return compose::Stack { rstd::move(children), source }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build())
        .behavior(PresentSnackbarHost { host_state,
                                        display,
                                        revision,
                                        rstd::move(target),
                                        options.animate,
                                        theme.motion,
                                        rstd::move(options.recommended_timeout).into_option() });
}
} // namespace vui::material3
