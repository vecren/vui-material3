module;
#include <rstd/macro.hpp>

module vui.material3:components.gestures.presentation;
import :styles.theme;

using namespace rstd::prelude;

namespace vui::material3::detail {
struct GestureLayout {
    bool indicator;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto body = usize(indicator ? 0 : 1);
        const auto base = rstd_try(context.measure_child(body, limits));
        rstd_try(context.measure_child(usize(1) - body, { Some(Scalar(base.width)), Some(Scalar(base.height)) }));
        return Ok(base);
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        if (indicator) {
            const auto mark = rstd_try(context.desired_child(usize(1)));
            rstd_try(context.arrange_child(usize(0), { 0, 0, size.width, size.height }));
            rstd_try(context.arrange_child(usize(1), { (size.width - mark.width) / 2, 0, mark.width, mark.height }));
        } else {
            for (usize index {}; index < usize(2); ++index)
                rstd_try(context.arrange_child(index, { 0, 0, size.width, size.height }));
        }
        return context.set_clip({ true, Shape::rectangle({ 0, 0, size.width, size.height }) });
    }

    auto prepare(compose::PrepareContext &context, Option<UiId> previous, NodeStyle style)
        -> compose::ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

struct GestureOffset {
    SpringTransition curve { 0, .1, .1 };
    SpringSpec spring;
    UiSession *session {};
    UiId target;
    MotionRegistration driver;
    PresentationLease lease;
    bool indicator {};

    auto now() const -> Serial { return session->document().animation_sample_time().unwrap_or(0); }

    auto attach(UiSession &owner, UiId node, MotionRegistration registration) -> Result<empty, UiError> {
        const PropertyKey keys[] { { node, PresentationProperty::Transform }, { node, PresentationProperty::Opacity } };
        lease =
            rstd_try(owner.document().take_over(slice<PropertyKey>::from_array(keys), TakeoverPolicy::RejectOccupied));
        session = &owner;
        target = node;
        driver = rstd::move(registration);
        return Ok(empty {});
    }

    void detach() {
        driver.binding.disconnect();
        lease.revoke();
        session = nullptr;
    }

    auto publish(Scalar position, Scalar opacity = 1) -> Result<empty, UiError> {
        PresentationBatch batch;
        batch.transform(target, indicator ? Transform { .ty = position } : Transform { .tx = position });
        if (indicator)
            batch.opacity(target, opacity);
        return session->document().write_presentation(lease, batch);
    }

    void settle(Scalar value, Serial time) {
        if (curve.target() != value) {
            curve.retarget(value, time, spring);
            (void)session->motion().request(driver.id);
        }
    }
};
}
