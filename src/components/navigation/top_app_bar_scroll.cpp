module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.top_app_bar_scroll;
import vui.controls;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
auto effect_error(UiError error) -> ComposeError { return ComposeError(ComposeStage::Effect, Some(error)); }

auto motion_error(MotionError error) -> ComposeError {
    switch (error) {
    case MotionError::Limit:
        return effect_error(UiError::Limit);
    case MotionError::Unavailable:
        return effect_error(UiError::Cancelled);
    case MotionError::Reentrant:
        return effect_error(UiError::Routing);
    default:
        return effect_error(UiError::InvalidValue);
    }
}

auto bounded(Scalar value, Scalar limit) -> Scalar { return min(limit, max(Scalar(0), value)); }

auto fraction(Scalar value, Scalar distance) -> Scalar {
    return distance > 0 ? bounded(value, distance) / distance : (value > 0 ? 1 : 0);
}

auto same_progress(TopAppBarScrollProgress a, TopAppBarScrollProgress b) -> bool {
    return a.collapsed_fraction == b.collapsed_fraction && a.overlap_fraction == b.overlap_fraction;
}
}

namespace detail {
struct TopAppBarScrollConnection;

struct TopAppBarScrollData {
    TopAppBarScrollProgress progress;
    Weak<TopAppBarScrollConnection> owner;
};

struct TopAppBarScrollConfiguration {
    NodeRef scroll;
    Rc<TopAppBarScrollData> data;
    ClickAction changed;
    TopAppBarScrollOptions options;
};

struct TopAppBarScrollConnection {
    Option<TopAppBarScrollConfiguration> pending;
    Rc<TopAppBarScrollData> data;
    Weak<TopAppBarScrollConnection> receiver;
    UiSession *session {};
    UiId ancestor;
    Option<UiId> scroll;
    TopAppBarScrollOptions options;
    Option<ClickAction> changed;
    Binding metrics;
    Option<ScrollNestedBinding> nested;
    MotionRegistration motion;
    Option<Scalar> offset;
    TopAppBarScrollProgress notified;
    bool notification_pending {};

    enum class Settle { Idle,
                        AwaitRelease,
                        Released,
                        Decay,
                        Snap } settle { Settle::Idle };
    Scalar release_velocity {};
    Serial decay_started {};
    vui::Decay decay;
    SpringTransition snap { 0, .1, 1 };

    auto attach(BehaviorContext &context, Weak<TopAppBarScrollConnection> weak) -> ComposeResult<EffectLease>;
    auto configure(const NodeRef &reference, const Rc<TopAppBarScrollData> &next_data,
                   TopAppBarScrollOptions next_options, const ClickAction &next_changed) -> ComposeResult<empty>;
    void disconnect_scroll();
    void detach();
    void publish(TopAppBarScrollProgress value);
    void observe(ViewportMetrics value);
    auto offer(ScrollNestedPhase phase, const ScrollNestedOffer &offer) -> Point;
    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError>;

    auto distance() const -> Scalar {
        return options.behavior == TopAppBarScrollBehavior::Pinned ? 0 : options.collapse_distance;
    }
    auto collapsed() const -> Scalar { return data->progress.collapsed_fraction * distance(); }
    auto partial() const -> bool {
        return data->progress.collapsed_fraction > 0 && data->progress.collapsed_fraction < 1;
    }
    void set_collapsed(Scalar amount) { publish({ fraction(amount, distance()), data->progress.overlap_fraction }); }
    void reset() {
        settle = Settle::Idle;
        publish({});
    }
};
}
}

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::detail::TopAppBarScrollConnection>
    : ImplBase<vui::material3::detail::TopAppBarScrollConnection> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
namespace detail {
auto TopAppBarScrollConnection::attach(BehaviorContext &context, Weak<TopAppBarScrollConnection> weak)
    -> ComposeResult<EffectLease> {
    receiver = weak;
    session = &context.session();
    ancestor = context.target();
    auto ready = configure(pending->scroll, pending->data, pending->options, pending->changed);
    if (ready.is_err()) {
        detach();
        return Err(ready.unwrap_err());
    }
    pending = None();
    return Ok(EffectLease([weak] {
        if (auto owner = weak.upgrade(); owner)
            owner->get()->detach();
    }));
}

void TopAppBarScrollConnection::publish(TopAppBarScrollProgress value) {
    data.get()->progress = value;
    if (notification_pending || same_progress(value, notified))
        return;
    auto queued = session->document().defer([receiver = receiver](UiDocument &) -> Result<empty, UiError> {
        if (auto live = receiver.upgrade(); live && live->get()->session) {
            auto &state = *live->get();
            state.notification_pending = false;
            const auto value = state.data->progress;
            if (!same_progress(value, state.notified)) {
                state.notified = value;
                (*state.changed)();
            }
        }
        return Ok(empty {});
    });
    notification_pending = queued.is_ok();
}

void TopAppBarScrollConnection::disconnect_scroll() {
    metrics.disconnect();
    nested = None();
    motion.binding.disconnect();
    scroll = None();
    offset = None();
    settle = Settle::Idle;
}

void TopAppBarScrollConnection::detach() {
    disconnect_scroll();
    if (data)
        data.get()->owner = {};
    session = nullptr;
    notification_pending = false;
}

auto TopAppBarScrollConnection::configure(const NodeRef &reference, const Rc<TopAppBarScrollData> &next_data,
                                          TopAppBarScrollOptions next_options, const ClickAction &next_changed)
    -> ComposeResult<empty> {
    const auto id = reference.id();
    const auto target = id.is_ok() ? Some(UiId(*id)) : None<UiId>();
    auto &document = session->document();
    const bool target_changed = target != scroll || (target && !metrics.alive());
    const bool data_changed = data.get() != next_data.get();
    if (target && target_changed) {
        auto descendant = document.is_descendant(ancestor, *target);
        if (descendant.is_err() || !*descendant || *target == ancestor) {
            disconnect_scroll();
            if (data)
                publish({});
            return Err(effect_error(descendant.is_err() ? descendant.unwrap_err() : UiError::InvalidValue));
        }
    }
    if (data_changed) {
        if (auto owner = next_data->owner.upgrade(); owner && owner->get() != this)
            return Err(effect_error(UiError::PropertyOwned));
        if (data)
            data.get()->owner = {};
        data = next_data;
        data.get()->owner = receiver;
        notified = data->progress;
    }
    changed = Some(ClickAction(next_changed));
    if (target_changed || data_changed)
        disconnect_scroll();
    if (options.behavior != next_options.behavior || options.collapse_distance != next_options.collapse_distance)
        settle = Settle::Idle;
    options = next_options;
    if (!target) {
        publish({});
        return Ok(empty {});
    }
    if (!metrics.alive()) {
        metrics = rstd_try(ScrollView::on_metrics_changed(document, *target, [weak = receiver](ViewportMetrics value) {
                               if (auto owner = weak.upgrade(); owner)
                                   owner->get()->observe(value);
                           }),
                           Err(effect_error(_e)));
        scroll = target;
    }
    if (distance() <= 0) {
        motion.binding.disconnect();
        nested = None();
    } else if (!nested) {
        auto connection =
            rstd_try(ScrollView::on_nested_scroll(
                         document,
                         ancestor,
                         [weak = receiver](ScrollNestedPhase phase, const ScrollNestedOffer &offer) -> Point {
                             if (auto owner = weak.upgrade(); owner)
                                 return owner->get()->offer(phase, offer);
                             return {};
                         }),
                     Err(effect_error(_e)));
        motion = rstd_try(session->motion().bind(receiver), Err(motion_error(_e)));
        nested = Some(rstd::move(connection));
    }
    if (!offset) {
        if (auto value = ScrollView::metrics(document, *target); value.is_ok())
            observe(*value);
        else
            publish({});
    } else {
        publish({ distance() > 0 ? data->progress.collapsed_fraction : 0, fraction(*offset, options.overlap_distance) });
    }
    return Ok(empty {});
}

void TopAppBarScrollConnection::observe(ViewportMetrics value) {
    const auto next = bounded(value.offset.y, value.maximum.y);
    Scalar amount = collapsed();
    if (distance() > 0) {
        if (!offset) {
            amount = next;
        } else if (settle == Settle::Idle || settle == Settle::AwaitRelease) {
            // A smaller viewport range can clamp the old position when the bar changes height.
            const auto delta = next - bounded(*offset, value.maximum.y);
            const auto status = ScrollView::status(session->document(), *scroll);
            if (status.is_ok() && !status->dragging) {
                if (delta < 0 && next == 0 && settle == Settle::Idle)
                    amount = 0;
                else if (delta > 0 || options.behavior == TopAppBarScrollBehavior::EnterAlways)
                    amount += delta;
            }
        }
    }
    offset = Some(Scalar(next));
    publish({ fraction(amount, distance()), fraction(next, options.overlap_distance) });
}

auto TopAppBarScrollConnection::offer(ScrollNestedPhase phase, const ScrollNestedOffer &offer) -> Point {
    if (!scroll || offer.source != *scroll)
        return {};
    const auto delta = offer.available.y;
    const auto before = collapsed();
    const auto limit = distance();
    if (phase == ScrollNestedPhase::PostFling) {
        if (settle != Settle::AwaitRelease || !partial())
            return {};
        settle = Settle::Released;
        release_velocity = delta;
        if (f64(delta).abs().to_primitive() <= 1)
            return {};
        const auto capacity = (delta > 0 ? limit - before : before) * decay.drag;
        return { 0, delta > 0 ? min(delta, capacity) : max(delta, -capacity) };
    }
    if (delta == 0)
        return {};
    if (phase == ScrollNestedPhase::PreScroll && settle != Settle::AwaitRelease) {
        settle = Settle::AwaitRelease;
        (void)session->motion().request(motion.id);
    }
    const bool enter_always = options.behavior == TopAppBarScrollBehavior::EnterAlways;
    if ((phase == ScrollNestedPhase::PreScroll && (delta > 0 || enter_always)) ||
        (phase == ScrollNestedPhase::PostScroll && delta < 0 && !enter_always)) {
        const auto after = bounded(before + delta, limit);
        set_collapsed(after);
        return { 0, delta > 0 ? min(delta, after - before) : max(delta, after - before) };
    }
    return {};
}

auto TopAppBarScrollConnection::sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
    const auto now = context.now_ns();
    const auto tick = [&]() -> Result<MotionStatus, MotionError> {
        rstd_try(context.request_tick(now + min(Serial(8'333'333), ~Serial {} - now)));
        return Ok(MotionStatus::Running);
    };
    if (settle == Settle::AwaitRelease) {
        // Vui only emits fling offers when the viewport has release velocity.
        const auto status = ScrollView::status(session->document(), *scroll);
        if (status.is_ok() && (status->dragging || status->moving))
            return tick();
        release_velocity = 0;
        settle = Settle::Released;
    }
    if (settle == Settle::Released) {
        if (!partial())
            settle = Settle::Idle;
        else {
            decay.initial = { collapsed(), release_velocity };
            decay_started = now;
            settle = Settle::Decay;
        }
    }
    if (settle == Settle::Decay) {
        const auto value = decay.sample(now >= decay_started ? now - decay_started : 0);
        set_collapsed(bounded(value.value, distance()));
        if (!partial())
            settle = Settle::Idle;
        else if (f64(value.velocity).abs().to_primitive() > 1)
            return tick();
        else {
            snap.snap(collapsed(), now);
            snap.retarget(data->progress.collapsed_fraction < .5 ? 0 : distance(), now, SpringSpec {});
            settle = Settle::Snap;
        }
    }
    if (settle == Settle::Snap) {
        if (snap.running(now)) {
            set_collapsed(bounded(snap.sample(now).value, distance()));
            return tick();
        }
        set_collapsed(snap.target());
        settle = Settle::Idle;
    }
    return Ok(MotionStatus::Idle);
}
}

namespace {
struct ConnectTopAppBarScroll {
    using Node = detail::TopAppBarScrollConnection;
    detail::TopAppBarScrollConfiguration configuration;

    auto create() const -> ComposeResult<Node> { return Ok(Node {}); }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<ModifierChange> {
        if (state.session)
            rstd_try(state.configure(configuration.scroll, configuration.data, configuration.options, configuration.changed));
        else
            state.pending = Some(detail::TopAppBarScrollConfiguration(configuration));
        return Ok(ModifierChange::None);
    }
};
}

TopAppBarScrollState::TopAppBarScrollState() : data_(rstd::rc::make_rc<detail::TopAppBarScrollData>()) {}
TopAppBarScrollState::TopAppBarScrollState(const TopAppBarScrollState &) = default;
TopAppBarScrollState::TopAppBarScrollState(TopAppBarScrollState &&) noexcept = default;
auto TopAppBarScrollState::operator=(const TopAppBarScrollState &) -> TopAppBarScrollState & = default;
auto TopAppBarScrollState::operator=(TopAppBarScrollState &&) noexcept -> TopAppBarScrollState & = default;
TopAppBarScrollState::~TopAppBarScrollState() = default;

auto TopAppBarScrollState::progress() const -> TopAppBarScrollProgress {
    return data_ ? data_->progress : TopAppBarScrollProgress {};
}

void TopAppBarScrollState::reset() {
    if (!data_)
        return;
    if (auto owner = data_->owner.upgrade(); owner)
        owner->get()->reset();
    else
        data_.get()->progress = {};
}

auto with_top_app_bar_scroll(Element content, NodeRef scroll_view, TopAppBarScrollState state, ClickAction changed,
                             TopAppBarScrollOptions options, source_location source) -> Element {
    if (!state.data_ || !finite(options.collapse_distance) || options.collapse_distance < 0 ||
        !finite(options.overlap_distance) || options.overlap_distance < 0 ||
        unsigned(options.behavior) > unsigned(TopAppBarScrollBehavior::ExitUntilCollapsed))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    return compose::Stack { { rstd::move(content) }, source }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
        .behavior(
            compose::Key { "top-app-bar-scroll"_str },
            ConnectTopAppBarScroll { { rstd::move(scroll_view), rstd::move(state.data_), rstd::move(changed), options } });
}
}
