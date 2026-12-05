module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.navigation_drawer;
import :components.navigation.navigation_drawer_swipe;
import :components.popups.platform_back;
import :components.navigation.navigation_rail;
import :components.buttons.button_surface;
import :l10n.messages;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
using namespace tokens::NavigationDrawerTokens;

constexpr Scalar sheet_padding = (ContainerWidth - ActiveIndicatorWidth) / 2;
constexpr Scalar item_start_padding = 16, item_end_padding = 24, slot_gap = 12;
constexpr Scalar section_padding = 28 - sheet_padding;
constexpr float disabled_opacity = .38f;
constexpr Color transparent { 0, 0, 0, 0 };

template <class Layout>
struct DrawerLayoutNode {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

auto opacity(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

struct DrawerSheetLayout {
    Insets insets;
    ShapeSpec shape;
    Scalar preferred_width;
    bool right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width = max(limits.min_width, min(preferred_width, limits.max_width.unwrap_or(preferred_width)));
        const auto inner_width = max(Scalar(0), width - insets.left - insets.right);
        const auto vertical = insets.top + insets.bottom;
        const auto inner_height =
            limits.max_height ? Some(max(Scalar(0), *limits.max_height - vertical)) : None<Scalar>();
        const auto content =
            rstd_try(context.measure_child(usize(), { Some(Scalar(inner_width)), inner_height, inner_width }));
        return Ok(Size { width, limits.max_height.unwrap_or(max(limits.min_height, content.height + vertical)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto start = min(insets.left, size.width);
        const auto end = min(insets.right, size.width - start);
        const auto top = min(insets.top, size.height);
        const auto bottom = min(insets.bottom, size.height - top);
        rstd_try(context.set_clip({ true, shape.resolve({ 0, 0, size.width, size.height }, right_to_left) }));
        return context.arrange_child(
            usize(),
            { right_to_left ? end : start, top, size.width - start - end, size.height - top - bottom });
    }
};

struct DrawerItemLayout {
    bool icon, badge, right_to_left;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints remaining { limits.max_width, limits.max_height };
        Size accessories;
        for (usize index(1); index < context.child_count(); ++index) {
            const auto slot = rstd_try(context.measure_child(index, remaining));
            const auto width = slot.width + slot_gap;
            const auto used = min(width, remaining.max_width.unwrap_or(width));
            if (remaining.max_width)
                remaining.max_width = Some(Scalar(*remaining.max_width - used));
            accessories.width += used;
            accessories.height = max(accessories.height, slot.height);
        }
        const auto label = rstd_try(context.measure_child(usize(), remaining));
        return Ok(Size { accessories.width + label.width, max(accessories.height, label.height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto place = [&](usize index, Scalar offset, Scalar width) {
            const auto x = right_to_left ? size.width - offset - width : offset;
            return context.arrange_child(index, { x, 0, width, size.height });
        };
        Scalar start {}, end = size.width;
        usize accessory(1);
        if (icon) {
            const auto glyph = rstd_try(context.desired_child(accessory));
            const auto width = min(end, glyph.width);
            rstd_try(place(accessory, 0, width));
            start = min(end, width + slot_gap);
            ++accessory;
        }
        if (badge) {
            const auto counter = rstd_try(context.desired_child(accessory));
            const auto width = min(end - start, counter.width);
            rstd_try(place(accessory, end - width, width));
            end = max(start, end - width - slot_gap);
        }
        return place(usize(), start, end - start);
    }
};

struct DrawerSectionLayout {
    Scalar vertical_padding;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        if (limits.max_width)
            limits.max_width = Some(max(Scalar(0), *limits.max_width - 2 * section_padding));
        if (limits.max_height)
            limits.max_height = Some(max(Scalar(0), *limits.max_height - 2 * vertical_padding));
        const auto content = rstd_try(context.measure_child(usize(), { limits.max_width, limits.max_height }));
        return Ok(Size { content.width + 2 * section_padding, content.height + 2 * vertical_padding });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto horizontal = min(section_padding, size.width / 2);
        const auto vertical = min(vertical_padding, size.height / 2);
        return context.arrange_child(usize(),
                                     { horizontal, vertical, size.width - 2 * horizontal, size.height - 2 * vertical });
    }
};

auto drawer_section(Element content, Scalar vertical_padding, source_location source) -> Element {
    return element(DrawerLayoutNode { DrawerSectionLayout { vertical_padding } }, elements({ rstd::move(content) }), source)
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_test_visible(false).build());
}

struct InlineDrawerLayout {
    bool right_to_left;
    Rc<Scalar> reveal;

    auto progress() const -> Scalar { return reveal ? *reveal : Scalar(1); }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        Size sheet;
        if (context.child_count() == usize(2))
            sheet = rstd_try(context.measure_child(usize(1), { limits.max_width, limits.max_height }));
        const auto extent = sheet.width * progress();
        if (limits.max_width)
            limits.max_width = Some(max(Scalar(0), *limits.max_width - extent));
        limits.min_width = max(Scalar(0), limits.min_width - extent);
        const auto body = rstd_try(context.measure_child(usize(), limits));
        return Ok(Size { extent + limits.max_width.unwrap_or(body.width),
                         limits.max_height.unwrap_or(max(sheet.height, body.height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto amount = progress();
        rstd_try(context.set_clip(
            { context.child_count() == usize(2) && amount < 1, Shape::rectangle({ 0, 0, size.width, size.height }) }));
        if (context.child_count() == usize(1))
            return context.arrange_child(usize(), { 0, 0, size.width, size.height });
        const auto sheet = rstd_try(context.desired_child(usize(1)));
        const auto panel_width = min(size.width, sheet.width);
        const auto extent = panel_width * amount;
        const auto body_width = size.width - extent;
        const auto panel_x = right_to_left ? body_width : extent - panel_width;
        rstd_try(context.arrange_child(usize(1), { panel_x, 0, panel_width, size.height }));
        return context.arrange_child(usize(), { right_to_left ? Scalar(0) : extent, 0, body_width, size.height });
    }
};

auto inline_drawer(Element sheet, Element content, bool open, bool shown, InlineDrawerLayout layout,
                   source_location source) -> Element {
    const auto fill =
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build();
    auto parts = elements({ compose::Stack { rstd::move(content) }.style(fill) });
    if (open || shown)
        parts.push(compose::Stack { rstd::move(sheet) }.style(NodeStyleBuilder(fill).enabled(open).build()));
    return element(DrawerLayoutNode { rstd::move(layout) }, rstd::move(parts), source).style(fill);
}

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
} // namespace

enum class DrawerPhase { Hidden,
                         Presented,
                         Exited };

struct DrawerReveal {
    State<DrawerPhase> phase;
    MotionScheme motion;
    bool open, right_to_left, visible {};
    ModalNavigationDrawerReveal reveal;
    Rc<DrawerDrag> drag;
    NodeRef sheet_reference, scrim_reference;
    Scalar width { ContainerWidth }, height {};
    UiId sheet, scrim;
    MotionId driver;
    PresentationLease presentation;
    SpringTransition slide { 0 };
    bool exit_reported {}, presented {}, gesture_reveal {};

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        const bool dragging = drag->dragging;
        if (rstd::exchange(drag.get()->moved, false)) {
            slide.snap(drag->progress(), now);
            gesture_reveal = true;
        }
        if (!visible)
            slide.snap(0, now);
        else if (!dragging)
            slide.retarget(open ? 1 : 0, now, open ? motion.default_spatial : motion.fast_effects);
        const auto progress = min(Scalar(1), max(Scalar(0), slide.sample(now).value));
        const auto offset = reveal == ModalNavigationDrawerReveal::Slide
                                ? (right_to_left ? width : -width) * (1 - progress)
                                : Scalar(0);
        PresentationBatch appearance;
        appearance.transform(sheet, { 1, 0, 0, 1, offset, 0 });
        appearance.opacity(scrim, progress);
        const auto moving = slide.running(now);
        const bool clipped = gesture_reveal && reveal == ModalNavigationDrawerReveal::Expand && progress < 1;
        const auto extent = width * progress;
        appearance.clip(sheet, clipped ? Clip { true, Shape::rectangle({ right_to_left ? width - extent : 0, 0, extent, height }) } : Clip {});
        drag.get()->ready = visible && open && !moving;
        if (open && !dragging && !moving)
            gesture_reveal = false;
        rstd_try(context.write(presentation, appearance));
        if (open && drag->previewing) {
            if (drag->preview.set(false).is_err())
                return Err(MotionError::Unavailable);
            drag.get()->previewing = false;
        }
        if (dragging)
            return Ok(MotionStatus::Idle);
        if (moving) {
            constexpr Serial interval = 8'333'333;
            rstd_try(context.request_tick(now + min(interval, ~Serial {} - now)));
            return Ok(MotionStatus::Running);
        }
        if (!open && presented && !exit_reported) {
            if (phase.set(DrawerPhase::Exited).is_err())
                return Err(MotionError::Unavailable);
            exit_reported = true;
        }
        return Ok(MotionStatus::Idle);
    }

    auto attach(BehaviorContext &context, Weak<DrawerReveal> receiver) -> ComposeResult<EffectLease>;
};

struct InlineDrawerReveal {
    Rc<Scalar> progress;
    State<bool> retained;
    MotionScheme motion;
    bool open;
    SpringTransition slide;
    UiDocument *document {};
    UiId node;
    MotionId driver;

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        const auto now = context.now_ns();
        slide.retarget(open ? 1 : 0, now, open ? motion.default_spatial : motion.fast_effects);
        const auto amount = min(Scalar(1), max(Scalar(0), slide.sample(now).value));
        if (amount != *progress) {
            *progress.get() = amount;
            rstd_try(document->invalidate_layout(node), Err(MotionError::Unavailable));
        }
        if (slide.running(now)) {
            constexpr Serial interval = 8'333'333;
            rstd_try(context.request_tick(now + min(interval, ~Serial {} - now)));
            return Ok(MotionStatus::Running);
        }
        if (!open && retained.set(false).is_err())
            return Err(MotionError::Unavailable);
        return Ok(MotionStatus::Idle);
    }

    auto attach(BehaviorContext &context, Weak<InlineDrawerReveal> receiver) -> ComposeResult<EffectLease>;
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::DrawerReveal> : ImplBase<vui::material3::DrawerReveal> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
template <>
struct Impl<vui::MotionDriver, vui::material3::InlineDrawerReveal> : ImplBase<vui::material3::InlineDrawerReveal> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
auto DrawerReveal::attach(BehaviorContext &context, Weak<DrawerReveal> receiver) -> ComposeResult<EffectLease> {
    sheet = rstd_try(sheet_reference.id());
    scrim = rstd_try(scrim_reference.id());
    auto &document = context.document();
    auto &runtime = context.session().motion();
    const PropertyKey properties[] { { sheet, PresentationProperty::Transform },
                                     { scrim, PresentationProperty::Opacity },
                                     { sheet, PresentationProperty::Clip } };
    auto takeover =
        rstd_try(document.take_over(slice<PropertyKey>::from_array(properties), TakeoverPolicy::RejectOccupied),
                 Err(effect_error(_e)));
    auto registration = rstd_try(runtime.bind(receiver.clone()), Err(motion_error(_e)));
    auto geometry =
        rstd_try(document.on_geometry_changed(
                     sheet,
                     sheet,
                     [receiver = rstd::move(receiver), &runtime](const Option<RelativeGeometry> &value) {
                         auto live = receiver.upgrade();
                         if (!live)
                             return;
                         auto &state = *live->get();
                         const auto visible =
                             value && value->visible && value->bounds.width > 0 && value->bounds.height > 0;
                         const auto width = visible ? value->bounds.width : state.width;
                         const auto height = visible ? value->bounds.height : state.height;
                         if (visible == state.visible && width == state.width && height == state.height)
                             return;
                         state.visible = visible;
                         state.width = width;
                         state.height = height;
                         state.drag.get()->width = width;
                         state.drag.get()->moved |= state.drag->dragging;
                         (void)runtime.request(state.driver);
                     }),
                 Err(effect_error(_e)));
    presentation = rstd::move(takeover);
    driver = registration.id;
    drag.get()->motion = driver;
    drag.get()->session = &context.session();
    return Ok(EffectLease([driver = rstd::move(registration.binding), geometry = rstd::move(geometry), drag = drag.clone(), motion = driver]() mutable {
        if (drag->motion == motion) {
            drag.get()->motion = {};
            drag.get()->ready = false;
            drag.get()->session = nullptr;
            if (drag->back_progress) {
                drag.get()->back_progress = None();
                drag.get()->dragging = false;
            }
        }
        geometry.disconnect();
        driver.disconnect();
    }));
}

auto InlineDrawerReveal::attach(BehaviorContext &context, Weak<InlineDrawerReveal> receiver) -> ComposeResult<EffectLease> {
    document = &context.document();
    node = context.target();
    auto registration = rstd_try(context.session().motion().bind(rstd::move(receiver)), Err(motion_error(_e)));
    driver = registration.id;
    return Ok(EffectLease([binding = rstd::move(registration.binding)]() mutable {
        binding.disconnect();
    }));
}

namespace {
struct AnimateDrawer {
    using Node = DrawerReveal;
    compose::State<DrawerPhase> phase;
    MotionScheme motion;
    bool open, right_to_left;
    ModalNavigationDrawerReveal reveal;
    Rc<DrawerDrag> drag;
    NodeRef sheet, scrim;

    auto create() const -> ComposeResult<Node> {
        Node state { phase, motion, open, right_to_left, false, reveal, drag.clone(), sheet, scrim };
        state.presented = open;
        return Ok(rstd::move(state));
    }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        state.sheet_reference = sheet;
        state.scrim_reference = scrim;
        if (state.open == open && state.right_to_left == right_to_left && state.motion == motion &&
            state.reveal == reveal)
            return Ok(ModifierChange::None);
        state.drag.get()->ready = false;
        if (state.open != open && state.drag->back_progress) {
            state.drag.get()->back_progress = None();
            state.drag.get()->dragging = false;
        }
        state.open = open;
        if (open) {
            state.exit_reported = false;
            state.presented = true;
        }
        state.right_to_left = right_to_left;
        state.motion = motion;
        state.reveal = reveal;
        if (state.driver.value)
            rstd_try(context.session().motion().request(state.driver), Err(motion_error(_e)));
        return Ok(ModifierChange::None);
    }
};

struct AnimateInlineDrawer {
    using Node = InlineDrawerReveal;
    Rc<Scalar> progress;
    compose::State<bool> retained;
    MotionScheme motion;
    bool open;

    auto create() const -> ComposeResult<Node> { return Ok(Node { progress.clone(), retained, motion, open, SpringTransition(*progress) }); }

    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<ModifierChange> {
        if (state.open == open && state.motion == motion)
            return Ok(ModifierChange::None);
        state.open = open;
        state.motion = motion;
        if (state.driver.value)
            rstd_try(context.session().motion().request(state.driver), Err(motion_error(_e)));
        return Ok(ModifierChange::None);
    }
};

} // namespace

auto navigation_drawer_sheet(Vec<Element> children, NavigationDrawerSheetOptions options, source_location source)
    -> Element {
    auto insets = options.insets;
    insets.left += sheet_padding;
    insets.right += sheet_padding;
    const auto width = options.width.unwrap_or(ContainerWidth);
    if (unsigned(options.style) > unsigned(NavigationDrawerSheetStyle::Standard) || !options.insets.valid() ||
        !finite(insets.left + insets.right) || !finite(insets.top + insets.bottom) || !finite(width) || width <= 0 ||
        width > ContainerWidth || !finite(options.tonal_elevation) || options.tonal_elevation < 0 ||
        (options.container_color && !options.container_color->valid()))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    const auto theme = vui::compose::require(current_theme());
    const auto modal = options.style == NavigationDrawerSheetStyle::Modal;
    const auto shape = options.shape.unwrap_or(theme.shapes.get(modal ? ContainerShape : ShapeRole::CornerNone));
    const auto role = modal ? ModalContainerColor : StandardContainerColor;
    auto color = options.container_color.unwrap_or(theme.colors.get(role));
    if (color == theme.colors.surface)
        color = surface_color_at_elevation(theme.colors, options.tonal_elevation);
    auto entries = compose::Column { rstd::move(children) }.style(
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
    auto scrolling = scroll_view(rstd::move(entries), { .motion = { .enabled = true } })
                         .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).build());
    return element(DrawerLayoutNode { DrawerSheetLayout { insets, shape, width, options.right_to_left } },
                   elements({ rstd::move(scrolling) }),
                   source)
        .style(NodeStyleBuilder {}.background(color).vertical(Alignment::Stretch).build());
}

auto navigation_drawer_headline(String label, bool right_to_left, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    auto format = theme.typography.get(HeadlineFont).format();
    format.wrap = TextWrap::None;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    if (right_to_left)
        format.alignment = TextAlignment::Right;
    return drawer_section(compose::text(label)
                              .format(format)
                              .color(theme.colors.get(HeadlineColor))
                              .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).build()),
                          12,
                          source);
}

auto navigation_drawer_divider(source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    auto line = native(LayoutKind::Leaf)
                    .style(NodeStyleBuilder {}
                               .horizontal(Alignment::Stretch)
                               .height(tokens::DividerTokens::Thickness)
                               .background(theme.colors.get(tokens::DividerTokens::Color))
                               .hit_test_visible(false)
                               .build());
    return drawer_section(rstd::move(line), 8, source);
}

auto navigation_drawer_item(String label, bool selected, ClickAction activated, NavigationDrawerItemOptions options,
                            source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto foreground = [&](ColorRole role) {
        const auto color = theme.colors.get(role);
        return options.enabled ? color : opacity(color, disabled_opacity);
    };
    auto format = theme.typography.get(LabelTextFont).format();
    format.wrap = TextWrap::None;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    if (options.right_to_left)
        format.alignment = TextAlignment::Right;
    const auto label_color = foreground(selected ? ActiveLabelTextColor : InactiveLabelTextColor);
    const ButtonContentScope label_scope { label_color, format, IconSize, slot_gap };
    auto caption = options.label_content ? options.label_content->compose(compose::Key { "label"_str }, label_scope)
                                         : compose::text(label).format(format).color(label_color);
    const auto centered = NodeStyleBuilder {}
                              .horizontal(options.right_to_left ? Alignment::End : Alignment::Start)
                              .vertical(Alignment::Center)
                              .hit_test_visible(false)
                              .build();
    Vec<Element> parts;
    parts.push(compose::Stack { rstd::move(caption) }.style(centered).key(compose::Key { "label"_str }));
    if (options.icon) {
        const ButtonContentScope scope { foreground(selected ? ActiveIconColor : InactiveIconColor), format, IconSize, slot_gap };
        parts.push(compose::Stack { options.icon->compose(compose::Key { "icon"_str }, scope) }
                       .style(NodeStyleBuilder {}
                                  .width(IconSize)
                                  .height(IconSize)
                                  .vertical(Alignment::Center)
                                  .hit_test_visible(false)
                                  .build())
                       .key(compose::Key { "icon"_str }));
    }
    if (options.badge) {
        auto badge_format = theme.typography.get(LargeBadgeLabelFont).format();
        badge_format.alignment = format.alignment;
        const ButtonContentScope scope { label_color, badge_format, IconSize, slot_gap };
        parts.push(compose::Stack { options.badge->compose(compose::Key { "badge"_str }, scope) }.style(centered).key(
            compose::Key { "badge"_str }));
    }
    auto face =
        element(DrawerLayoutNode { DrawerItemLayout { bool(options.icon), bool(options.badge), options.right_to_left } },
                rstd::move(parts))
            .style(NodeStyleBuilder {}
                       .horizontal(Alignment::Stretch)
                       .vertical(Alignment::Center)
                       .hit_test_visible(false)
                       .build());
    face = with_semantics(rstd::move(face), { .exclude_subtree = true });

    auto style = button_style(theme, ButtonVariant::Text);
    style.minimum_width = ActiveIndicatorWidth;
    style.container_height = ActiveIndicatorHeight;
    style.minimum_interactive_size = ActiveIndicatorHeight;
    style.content = theme.colors.get(selected ? ActiveLabelTextColor : InactivePressedLabelTextColor);
    style.disabled_content = label_color;
    style.container = selected ? theme.colors.get(ActiveIndicatorColor) : transparent;
    style.disabled_container = style.container;
    style.focus = theme.colors.get(FocusIndicatorColor);
    style.content_padding = options.right_to_left ? Insets { item_end_padding, 0, item_start_padding, 0 }
                                                  : Insets { item_start_padding, 0, item_end_padding, 0 };
    const auto shape = theme.shapes.get(ActiveIndicatorShape);
    auto item = button_surface(rstd::move(face), rstd::move(activated), style, { shape, shape }, theme.motion, { .enabled = options.enabled, .indication = { .focus = ButtonFocusIndication::InsetRing }, .right_to_left = options.right_to_left }, source, true, {}, {}, Alignment::Stretch)
                    .style(NodeStyleBuilder {}.enabled(options.enabled).horizontal(Alignment::Stretch).build());
    auto semantics = Button::default_semantics();
    semantics.role = SemanticsRole::RadioButton;
    semantics.label = String::make(label);
    semantics.checked = Some(bool(selected));
    return with_semantics(rstd::move(item), rstd::move(semantics));
}

namespace {
[[vui::compose]]
auto modal_drawer(Element sheet, bool open, NodeRef viewport, ClickAction dismiss,
                  ModalNavigationDrawerOptions options, bool focus_first_item, source_location source) -> Element {
    if ((options.scrim && !options.scrim->valid()) ||
        unsigned(options.reveal) > unsigned(ModalNavigationDrawerReveal::Expand) ||
        (options.swipe && (!finite(options.swipe->edge_width) || options.swipe->edge_width <= 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto phase = compose::state(DrawerPhase::Hidden);
    const auto committed_phase = compose::read(phase.value()).value();
    const auto current =
        committed_phase == DrawerPhase::Exited && !options.on_closed ? DrawerPhase::Hidden : committed_phase;
    const auto preview = compose::state(false);
    const auto previewing = compose::read(preview.value()).value();
    auto remembered = compose::remember<Rc<DrawerDrag>>([preview] {
        return rstd::rc::make_rc<DrawerDrag>(DrawerDrag { preview, {}, ContainerWidth });
    });
    auto drag = vui::compose::require(remembered.get())->clone();
    const auto fill =
        NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build();
    Vec<Element> layers;
    if (options.swipe) {
        auto observer = native(LayoutKind::Leaf).style(NodeStyleBuilder {}.visible(false).hit_test_visible(false).build());
        layers.push(drawer_swipe(rstd::move(observer), Some(NodeRef(viewport)), options.swipe->edge_width, options.right_to_left, !open, rstd::move(options.swipe->open), drag.clone())
                        .key(compose::Key { "drawer-edge"_str }));
    }
    if (!open && !previewing && current == DrawerPhase::Hidden)
        return compose::Stack { rstd::move(layers), source }.style(fill);

    if (!open && current == DrawerPhase::Exited)
        compose::on_commit([phase, completed = rstd::move(*options.on_closed)](CommittedContext &) {
            auto hidden = phase.set(DrawerPhase::Hidden);
            if (hidden.is_ok())
                completed();
            return hidden;
        });
    else if (open && current != DrawerPhase::Presented)
        compose::on_commit([phase](CommittedContext &) {
            return phase.set(DrawerPhase::Presented);
        });

    const auto theme = vui::compose::require(current_theme());
    auto sheet_ref = compose::node();
    auto scrim_ref = compose::node();
    const auto rtl = options.right_to_left;
    const auto slide = options.reveal == ModalNavigationDrawerReveal::Slide ? (rtl ? ContainerWidth : -ContainerWidth)
                                                                            : Scalar(0);
    auto pane = focus_group(compose::Stack { sheet }
                                .style(NodeStyleBuilder {}
                                           .vertical(Alignment::Stretch)
                                           .max_width(ContainerWidth)
                                           .enabled(open)
                                           .hit_self(bool(options.swipe))
                                           .transform({ 1, 0, 0, 1, slide, 0 })
                                           .build())
                                .reference(sheet_ref));
    if (options.swipe)
        pane = drawer_swipe(rstd::move(pane), None<NodeRef>(), 0, rtl, open, dismiss, drag.clone());
    if (open && options.predictive_back)
        pane = with_platform_back(rstd::move(pane), PlatformBackHandler { [drag = drag.clone(), dismiss](const PlatformBackGesture &event) mutable {
                                      auto &state = *drag.get();
                                      if (!state.session)
                                          return false;
                                      if (event.phase == PlatformBackPhase::Begin) {
                                          if (state.dragging)
                                              return false;
                                          state.back_progress = Some(Scalar(0));
                                          state.dragging = state.from_open = true;
                                      } else if (!state.back_progress) {
                                          return false;
                                      } else if (event.phase == PlatformBackPhase::Progress) {
                                          state.back_progress = Some(Scalar(event.progress));
                                          state.moved = true;
                                      } else {
                                          state.travel = -*state.back_progress * state.width;
                                          state.back_progress = None();
                                          state.dragging = false;
                                          state.moved = true;
                                      }
                                      (void)state.session->motion().request(state.motion);
                                      if (event.phase == PlatformBackPhase::Commit)
                                          dismiss();
                                      return true;
                                  } });
    pane = with_semantics(rstd::move(pane), { .role = SemanticsRole::Dialog, .label = l10n::navigation_menu_label(), .exclude_subtree = !open && current == DrawerPhase::Hidden });
    compose::PopupOptions popup_options;
    popup_options.backdrop = transparent;
    popup_options.modal = open || current != DrawerPhase::Hidden;
    if (!popup_options.modal) {
        popup_options.escape = EscapePolicy::Ignore;
        popup_options.outside_press = OutsidePressPolicy::Ignore;
    }
    if (open && options.initial_focus)
        popup_options.initial_focus = Some(NodeRef(*options.initial_focus));
    else if (open && focus_first_item)
        popup_options.initial_focus = Some(NodeRef(sheet_ref));
    popup_options.placement =
        Some(PopupPlacement { viewport, Action<Point(Rect, Rect, Size)> { [rtl](Rect, Rect area, Size size) {
                                  return Point { rtl ? area.x + area.width - size.width : area.x, area.y };
                              } } });
    auto overlay = popup(
        rstd::move(pane),
        [open, dismiss](PopupCloseReason) {
            if (open)
                dismiss();
        },
        rstd::move(popup_options),
        source);
    const auto scrim_color = options.scrim ? *options.scrim
                                           : opacity(theme.colors.get(tokens::ScrimTokens::ContainerColor),
                                                     tokens::ScrimTokens::ContainerOpacity);
    auto scrim = native(LayoutKind::Leaf)
                     .style(NodeStyleBuilder(fill).background(scrim_color).opacity(0).hit_test_visible(false).build())
                     .reference(scrim_ref);
    layers.push(compose::Stack { { rstd::move(scrim), rstd::move(overlay) }, source }.style(fill).behavior(
                                                                                                     compose::Key { "drawer-reveal"_str },
                                                                                                     AnimateDrawer { phase, theme.motion, open, rtl, options.reveal, rstd::move(drag), rstd::move(sheet_ref), rstd::move(scrim_ref) })
                    .key(compose::Key { "drawer-layer"_str }));
    return compose::Stack { rstd::move(layers), source }.style(fill);
}
} // namespace

auto modal_navigation_drawer(Element sheet, bool open, NodeRef viewport, ClickAction dismiss,
                             ModalNavigationDrawerOptions options, source_location source) -> Element {
    return modal_drawer(rstd::move(sheet), open, rstd::move(viewport), rstd::move(dismiss), rstd::move(options), true, source);
}

auto modal_navigation_drawer(Content sheet, bool open, NodeRef viewport, ClickAction dismiss,
                             ModalNavigationDrawerOptions options, source_location source) -> Element {
    return modal_navigation_drawer(sheet.compose(compose::Key { "sheet-content"_str }), open, rstd::move(viewport), rstd::move(dismiss), rstd::move(options), source);
}

auto modal_wide_navigation_rail(Element sheet, bool expanded, NodeRef viewport, ClickAction dismiss,
                                ModalNavigationDrawerOptions options, source_location source) -> Element {
    return modal_drawer(rstd::move(sheet), expanded, rstd::move(viewport), rstd::move(dismiss), rstd::move(options), false, source);
}

auto modal_wide_navigation_rail(Content sheet, bool expanded, NodeRef viewport, ClickAction dismiss,
                                ModalNavigationDrawerOptions options, source_location source) -> Element {
    return modal_wide_navigation_rail(sheet.compose(compose::Key { "sheet-content"_str }), expanded, rstd::move(viewport), rstd::move(dismiss), rstd::move(options), source);
}

auto permanent_navigation_drawer(Element sheet, Element content, NavigationDrawerLayoutOptions options,
                                 source_location source) -> Element {
    return inline_drawer(rstd::move(sheet), rstd::move(content), true, true, { options.right_to_left }, source);
}

auto dismissible_navigation_drawer(Element sheet, Element content, bool open, NavigationDrawerLayoutOptions options,
                                   source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    auto retained = compose::state(open);
    const auto shown = compose::read(retained.value()).value();
    if (open && !shown)
        compose::on_commit([retained](CommittedContext &) {
            return retained.set(true);
        });
    auto remembered =
        compose::remember<Rc<Scalar>>([open] {
            return rstd::rc::make_rc<Scalar>(open ? Scalar(1) : Scalar(0));
        });
    auto progress = vui::compose::require(remembered.get())->clone();
    auto sheet_ref = compose::node();
    compose::effect({ compose::Key { Serial(open) } }, [open, sheet_ref](CommittedContext &context) -> ComposeResult<EffectLease> {
        if (!open)
            return Ok(EffectLease {});
        const auto target = rstd_try(context.resolve(sheet_ref));
        auto &session = context.session();
        auto guard = session.document().bindings().make();
        auto requested = session.input().focus_when_ready(target, None<ScopeId>(), guard.guard());
        if (requested.is_err()) {
            auto error = ComposeError(ComposeStage::Effect);
            error.input = Some(requested.unwrap_err());
            return Err(rstd::move(error));
        }
        return Ok(EffectLease([guard = rstd::move(guard)]() mutable {
            guard.disconnect();
        }));
    });
    auto focusable_sheet = focus_group(compose::Stack { rstd::move(sheet) }.reference(sheet_ref));
    return inline_drawer(rstd::move(focusable_sheet), rstd::move(content), open, shown, { options.right_to_left, progress.clone() }, source)
        .behavior(compose::Key { "drawer-reveal"_str },
                  AnimateInlineDrawer { rstd::move(progress), retained, theme.motion, open });
}
} // namespace vui::material3
