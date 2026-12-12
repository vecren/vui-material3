module;
#include <rstd/macro.hpp>

module vui.material3;
import :styles.surface_context;
import :components.popups.page_dialog;
import :components.popups.dialog_motion;
import :components.popups.popup_surface;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
auto valid_insets(Insets insets) -> bool {
    return insets.valid() && finite(insets.left + insets.right) && finite(insets.top + insets.bottom);
}

auto valid_extent(Option<Scalar> value) -> bool { return !value || (finite(*value) && *value >= 0); }

auto remaining(Scalar extent, Scalar used) -> Scalar { return max(Scalar(0), extent - used); }

auto remaining(Option<Scalar> extent, Scalar used) -> Option<Scalar> {
    return extent ? Some(remaining(*extent, used)) : None<Scalar>();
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
    ShapeSpec shape;
    bool has_app_bar, right_to_left;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const bool fill = presentation == PageDialogPresentation::FillContent;
        limit_extent(limits.max_width, limits.min_width, width, max_width, fill);
        limit_extent(limits.max_height, limits.min_height, height, max_height, fill);
        Size bar;
        if (has_app_bar)
            bar = rstd_try(context.measure_child(usize(), { limits.max_width, limits.max_height, limits.min_width }));
        const auto horizontal = insets.left + insets.right;
        const auto vertical = insets.top + insets.bottom;
        const LayoutConstraints body_limits {
            remaining(limits.max_width, horizontal),
            remaining(remaining(limits.max_height, bar.height), vertical),
            remaining(limits.min_width, horizontal),
            remaining(remaining(limits.min_height, bar.height), vertical)
        };
        const auto body = rstd_try(context.measure_child(usize(has_app_bar ? 1 : 0), body_limits));
        const auto width = max(limits.min_width, max(bar.width, body.width + horizontal));
        const auto height = max(limits.min_height, bar.height + body.height + vertical);
        return Ok(
            Size { min(width, limits.max_width.unwrap_or(width)), min(height, limits.max_height.unwrap_or(height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        rstd_try(context.set_clip({ true, shape.resolve({ 0, 0, size.width, size.height }, right_to_left) }));
        Scalar bar_height {};
        if (has_app_bar) {
            const auto bar = rstd_try(context.desired_child(usize()));
            bar_height = min(size.height, bar.height);
            rstd_try(context.arrange_child(usize(), { 0, 0, size.width, bar_height }));
        }
        const auto left = min(insets.left, size.width);
        const auto top = min(insets.top, size.height - bar_height);
        return context.arrange_child(usize(has_app_bar ? 1 : 0),
                                     { left, bar_height + top, remaining(size.width - left, insets.right), remaining(size.height - bar_height - top, insets.bottom) });
    }
};

auto slot_box(Element content, ref<str> key) -> Element {
    return compose::Stack { rstd::move(content) }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
        .key(compose::Key { key });
}
}

auto page_dialog(PageDialogArgs slots) -> Element {
    auto &context = *compose::compiler::context();
    const auto source = context.source();
    const auto &options = slots.options;
    const bool centered = options.presentation == PageDialogPresentation::Centered;
    require((centered || options.presentation == PageDialogPresentation::FillContent) &&
                valid_insets(options.window_insets) && valid_insets(options.content_insets) &&
                valid_extent(options.width) && valid_extent(options.height) && valid_extent(options.max_width) &&
                valid_extent(options.max_height) && (!options.scrim || options.scrim->valid()) &&
                (!options.container_color || options.container_color->valid()),
            "invalid page dialog options"_str,
            source);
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
        element(PageDialogPane { options.presentation, options.content_insets, options.width, options.height, options.max_width, options.max_height, shape, has_app_bar, options.right_to_left },
                rstd::move(children),
                source);
    auto surface = popup_surface(colors.provide(rstd::move(pane)), shape, colors.background, 0, {}, options.right_to_left)
                       .style(NodeStyleBuilder {}.hit_self(false).build());
    auto panel = with_semantics(
        focus_properties(focus_group(rstd::move(surface)), { .retain_on_pointer_press_inside = true }),
        { .role = SemanticsRole::Dialog, .label = options.label ? options.label->clone() : l10n::dialog_label() });

    compose::PopupOptions popup_options;
    popup_options.modal = options.modal;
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
        options.open,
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
