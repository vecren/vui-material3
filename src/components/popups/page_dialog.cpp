module;
#include <rstd/macro.hpp>

module vui.material3;
import :styles.surface_context;
import :components.popups.page_dialog;
import :components.popups.dialog_motion;
import :components.basics.surface_frame;
import :styles.motion;
import vui.material3.tokens.foundation;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
constexpr Serial page_duration = Serial(tokens::MotionTokens::DurationLong1) * 1'000'000;

auto wraps_height(const PageDialogOptions &options) -> bool {
    return options.presentation == PageDialogPresentation::Centered && !options.height;
}

auto page_easing(Scalar progress) -> Scalar {
    return motion_easing(MotionEasing::Emphasized, progress);
}

auto page_frame(const TransitionSample &sample, Scalar progress) -> TransitionFrame {
    const auto pose = [](Size size, Scalar opacity) -> LayerPose {
        constexpr Scalar shrunk = .92;
        const auto scale = shrunk + (1 - shrunk) * opacity;
        return { { .a = scale, .d = scale, .tx = size.width * (1 - scale) / 2, .ty = size.height * (1 - scale) / 2 }, opacity };
    };
    return { pose(sample.incoming_size, progress), pose(sample.outgoing_size, 1 - progress) };
}

auto valid_insets(Insets insets) -> bool {
    return insets.valid() && finite(insets.left + insets.right) && finite(insets.top + insets.bottom);
}

auto valid_extent(Option<Scalar> value) -> bool { return !value || (finite(*value) && *value >= 0); }

auto remaining(Scalar extent, Scalar used) -> Scalar { return max(Scalar(0), extent - used); }

auto remaining(Option<Scalar> extent, Scalar used) -> Option<Scalar> {
    return extent ? Some(remaining(*extent, used)) : None<Scalar>();
}

auto body_extent(Scalar allocated, Scalar measured, Scalar inset) -> Scalar {
    // Subtracting the insets can lose a bit and trigger another constraint subcomposition.
    return allocated == measured + inset ? measured : remaining(allocated, inset);
}

void limit_extent(Option<Scalar> &limit, Scalar &minimum, Option<Scalar> preferred, Option<Scalar> maximum, bool fill) {
    if (!fill && maximum)
        limit = Some(max(minimum, min(*maximum, limit.unwrap_or(*maximum))));
    if (!fill && preferred)
        limit = Some(max(minimum, min(*preferred, limit.unwrap_or(*preferred))));
    if (limit && (fill || preferred))
        minimum = *limit;
}

struct PageDialogPane {
    PageDialogPresentation presentation;
    Insets insets;
    Option<Scalar> width, height, max_width, max_height;
    bool has_app_bar;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }

    auto body_insets(Scalar bar_height) const -> Size {
        return { insets.left + insets.right, bar_height + insets.top + insets.bottom };
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const bool fill = presentation == PageDialogPresentation::FillContent;
        limit_extent(limits.max_width, limits.min_width, width, max_width, fill);
        limit_extent(limits.max_height, limits.min_height, height, max_height, fill);
        Size bar;
        if (has_app_bar)
            bar = rstd_try(context.measure_child(usize(), { limits.max_width, limits.max_height, limits.min_width }));
        const auto inset = body_insets(bar.height);
        const LayoutConstraints body_limits {
            remaining(limits.max_width, inset.width),
            remaining(limits.max_height, inset.height),
            remaining(limits.min_width, inset.width),
            remaining(limits.min_height, inset.height)
        };
        const auto body = rstd_try(context.measure_child(usize(has_app_bar ? 1 : 0), body_limits));
        const auto width = max(limits.min_width, max(bar.width, body.width + inset.width));
        const auto height = max(limits.min_height, body.height + inset.height);
        return Ok(
            Size { min(width, limits.max_width.unwrap_or(width)), min(height, limits.max_height.unwrap_or(height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Scalar bar_height {};
        if (has_app_bar) {
            const auto bar = rstd_try(context.desired_child(usize()));
            bar_height = min(size.height, bar.height);
            rstd_try(context.arrange_child(usize(), { 0, 0, size.width, bar_height }));
        }
        const auto left = min(insets.left, size.width);
        const auto top = min(insets.top, size.height - bar_height);
        const auto index = usize(has_app_bar ? 1 : 0);
        const auto body = rstd_try(context.desired_child(index));
        const auto inset = body_insets(bar_height);
        return context.arrange_child(index, { left, bar_height + top, body_extent(size.width, body.width, inset.width), body_extent(size.height, body.height, inset.height) });
    }
};

auto slot_box(Element content, ref<str> key) -> Element {
    return compose::Stack { rstd::move(content) }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
        .key(compose::Key { key });
}
}

auto page_dialog_height_animation() -> ContentSizeAnimation {
    return { .axis = SizeAnimationAxis::Vertical,
             .duration_ns = page_duration,
             .easing = page_easing,
             .snap_on_constraints_change = true };
}

auto page_dialog_height_transform() -> SizeTransform {
    return { .sample = [](const SizeTransformSample &sample) -> Size {
        const auto t = sample.predictive ? sample.progress : page_easing(sample.progress);
        const auto from = sample.initial_size.height;
        return { sample.target_size.width, from + (sample.target_size.height - from) * t };
    } };
}

auto page_dialog_navigation_options(const PageDialogOptions &dialog, Option<SpringSpec> predictive_pop)
    -> NavDisplayOptions {
    const auto timed = [](LayerOrder order) -> TimedTransition {
        return { { [](const TransitionSample &sample) {
                      return page_frame(sample, page_easing(sample.progress));
                  },
                   order },
                 page_duration };
    };
    NavDisplayOptions options;
    options.transitions.push = Some(timed(LayerOrder::IncomingAbove));
    options.transitions.pop = Some(timed(LayerOrder::OutgoingAbove));
    options.transitions.replace = Some(timed(LayerOrder::IncomingAbove));
    if (predictive_pop)
        options.transitions.predictive_pop = Some(PredictiveTransition {
            { [](const TransitionSample &sample) {
                 return page_frame(sample, sample.progress);
             },
              LayerOrder::OutgoingAbove },
            *predictive_pop });
    if (wraps_height(dialog) && dialog.size_motion == DialogSizeMotion::None)
        options.size_transform = page_dialog_height_transform();
    return options;
}

auto page_dialog_destination(Element app_bar, Element content, DialogSizeMotion size_motion) -> Element {
    const auto source = compose::compiler::context()->source();
    const auto page = current_page();
    auto body = slot_box(rstd::move(content), "body"_str);
    if (size_motion == DialogSizeMotion::Height && page && page->phase == PagePhase::Current)
        body = rstd::move(body).modifier(Modifier {}.animate_content_size(page_dialog_height_animation()));
    return element(PageDialogPane { .presentation = PageDialogPresentation::Centered, .has_app_bar = true },
                   elements({ slot_box(rstd::move(app_bar), "app-bar"_str), rstd::move(body) }),
                   source);
}

auto page_dialog(PageDialogArgs slots) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto &options = slots.options;
    const bool centered = options.presentation == PageDialogPresentation::Centered;
    require((centered || options.presentation == PageDialogPresentation::FillContent) &&
                (options.size_motion == DialogSizeMotion::None || options.size_motion == DialogSizeMotion::Height) &&
                valid_insets(options.window_insets) && valid_insets(options.content_insets) &&
                valid_extent(options.width) && valid_extent(options.height) && valid_extent(options.max_width) &&
                valid_extent(options.max_height) && (!options.scrim || options.scrim->valid()) &&
                (!options.container_color || options.container_color->valid()),
            "invalid page dialog options"_str,
            source);
    const auto presentation = remember_dialog_presentation(options.open);
    if (!presentation)
        return {};
    const auto theme = current_theme();
    const auto shape = options.shape ? *options.shape : centered ? theme.shapes.extra_large
                                                                 : theme.shapes.none;
    const auto color = options.container_color ? *options.container_color : theme.colors.surface;
    const auto colors = detail::resolve_surface(context, theme.colors, color, 0);

    Vec<Element> children;
    const bool has_app_bar = bool(slots.app_bar);
    if (has_app_bar)
        children.push(slot_box(slots.app_bar->compose(compose::Key { "app-bar"_str }, source), "app-bar"_str));
    children.push(slot_box(slots.content.compose(compose::Key { "content"_str }, source), "body"_str));
    auto pane =
        element(PageDialogPane { options.presentation, options.content_insets, options.width, options.height, options.max_width, options.max_height, has_app_bar },
                rstd::move(children),
                source);
    if (wraps_height(options) && options.size_motion == DialogSizeMotion::Height)
        pane = rstd::move(pane).modifier(Modifier {}.animate_content_size(page_dialog_height_animation()));
    auto surface = surface_frame(colors.provide(rstd::move(pane)), shape, colors.background, 0, {}, options.right_to_left, source)
                       .style(presentation->style())
                       .reference(presentation->visual);
    auto panel = with_semantics(
        focus_properties(focus_group(rstd::move(surface)), { .retain_on_pointer_press_inside = true }),
        { .role = SemanticsRole::Dialog, .label = options.label ? options.label->clone() : l10n::dialog_label() });

    compose::PopupOptions popup_options;
    popup_options.modal = options.modal;
    popup_options.input = options.input;
    popup_options.escape = options.escape;
    popup_options.outside_press = options.outside_press;
    popup_options.content_insets = options.window_insets;
    if (options.initial_focus)
        popup_options.initial_focus = Some(NodeRef(*options.initial_focus));
    using namespace tokens::ScrimTokens;
    const auto opacity = ContainerOpacity;
    const auto default_scrim = options.modal
                                   ? theme.colors.get(ContainerColor).modulate({ opacity, opacity, opacity, opacity })
                                   : Color { 0, 0, 0, 0 };
    popup_options.backdrop = options.scrim ? *options.scrim : default_scrim;
    return animate_dialog(
        *presentation,
        centered,
        rstd::move(panel),
        {},
        [on_dismiss_request = rstd::move(slots.on_dismiss_request)](PopupCloseReason reason) -> ComposeResult<empty> {
            on_dismiss_request(reason);
            return Ok(empty {});
        },
        rstd::move(popup_options),
        source);
}
} // namespace vui::material3
