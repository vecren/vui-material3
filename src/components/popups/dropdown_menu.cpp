module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.popups.dropdown_menu;
import :components.popups.dropdown_menu_motion;
import :components.buttons.button_surface;
import :components.options;
import :components.popups.popup_surface;
import rstd;
import vui.material3.tokens.components;
import vui.material3.tokens.foundation;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::make_rc;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
struct HostedMenu {
    NodeRef anchor;
    Content groups;
    ClickAction dismiss;
    DropdownMenuOptions options;

    auto copy() const -> HostedMenu {
        return { anchor, groups, dismiss, rstd::as<rstd::clone::Clone>(options).clone() };
    }
};

struct HostedMenus {
    State<Serial> revision;
    Serial version {}, activation {};
    Rc<HostedMenu> active;

    void refresh() { (void)revision.set(++version); }

    void open(Rc<HostedMenu> item) {
        if (active.get() == item.get())
            return;
        if (active)
            active->dismiss();
        active = rstd::move(item);
        ++activation;
        refresh();
    }

    void close(const HostedMenu *item) {
        if (active.get() != item)
            return;
        active = {};
        refresh();
    }
};

struct MenuHostEnvironment {
    Rc<HostedMenus> menus;
    auto operator==(const MenuHostEnvironment &other) const -> bool { return menus.get() == other.menus.get(); }
};

const CompositionLocal<StableValue<MenuHostEnvironment>> local_menu_host { StableValue { MenuHostEnvironment {} } };

auto same_options(const DropdownMenuOptions &left, const DropdownMenuOptions &right) -> bool {
    const auto same_focus = left.initial_focus && right.initial_focus
                                ? left.initial_focus->link().get() == right.initial_focus->link().get()
                                : bool(left.initial_focus) == bool(right.initial_focus);
    return left.offset == right.offset && left.right_to_left == right.right_to_left &&
           left.escape == right.escape && left.outside_press == right.outside_press &&
           left.max_height == right.max_height && left.submenu == right.submenu && same_focus &&
           left.anchor_position == right.anchor_position && left.min_width == right.min_width &&
           left.max_width == right.max_width && left.modal == right.modal &&
           left.outside_press_anchor_inside == right.outside_press_anchor_inside &&
           left.input == right.input && left.match_anchor_width == right.match_anchor_width &&
           left.presentation == right.presentation;
}
} // namespace

auto has_dropdown_menu_host() -> bool {
    return bool(compose::read(local_menu_host).value().value.menus);
}

auto dropdown_menu_host(Content body, source_location source) -> Element {
    auto revision = compose::state<Serial>(0);
    (void)compose::read(revision.value());
    auto menus = require(remember<Rc<HostedMenus>>([revision] {
                             return make_rc<HostedMenus>(HostedMenus { revision, 0, 0, {} });
                         }).get(),
                         source)
                     ->clone();
    Vec<Element> overlays;
    if (const auto &item = menus->active) {
        const auto scope = compose::group(compose::Key { menus->activation });
        overlays.push(dropdown_menu(true, item->anchor, item->groups, Action<void(PopupCloseReason)> { [dismiss = item->dismiss](PopupCloseReason) {
                                        dismiss();
                                    } },
                                    rstd::as<rstd::clone::Clone>(item->options).clone(),
                                    source)
                          .key(compose::Key { menus->activation }));
    }
    return window_popup_host(provide({ local_menu_host.provides(StableValue { MenuHostEnvironment { menus.clone() } }) },
                                     rstd::move(body),
                                     source),
                             rstd::move(overlays),
                             source);
}

auto hosted_dropdown_menu(Element body, bool expanded, NodeRef anchor, Content groups, ClickAction dismiss,
                          DropdownMenuOptions options, source_location source) -> Element {
    auto menus = compose::read(local_menu_host).value().value.menus.clone();
    if (!menus)
        return window_popup_host(rstd::move(body), { dropdown_menu(expanded, anchor, rstd::move(groups), Action<void(PopupCloseReason)> { [dismiss](PopupCloseReason) {
                                                                       dismiss();
                                                                   } },
                                                                   rstd::move(options),
                                                                   source) },
                                 source);

    auto args = make_rc<HostedMenu>(HostedMenu { anchor, groups, dismiss, rstd::move(options) });
    auto item = require(remember<Rc<HostedMenu>>([args] {
                            return make_rc<HostedMenu>(args->copy());
                        }).get(),
                        source)
                    ->clone();
    on_commit([menus, item, args](CommittedContext &) mutable -> ComposeResult<empty> {
        const auto changed = !item->groups.same_instance(args->groups) ||
                             item->anchor.link().get() != args->anchor.link().get() ||
                             !same_options(item->options, args->options);
        *item.get() = args->copy();
        if (changed && menus->active.get() == item.get())
            menus.get()->refresh();
        return Ok(empty {});
    });
    effect({ compose::Key { Serial(expanded) } }, [expanded, menus = rstd::move(menus), item = rstd::move(item)]() mutable {
        if (!expanded)
            return EffectLease {};
        menus.get()->open(item.clone());
        return EffectLease { [menus, item]() mutable {
            menus.get()->close(item.get());
        } };
    });
    return body;
}

namespace {
using namespace tokens;
struct NamedDropdownMenuItem {};
constexpr Scalar menu_min_width = 112;
constexpr Scalar menu_max_width = 280;
constexpr Scalar expressive_menu_horizontal_margin = 8;
constexpr Scalar menu_vertical_margin = 48;
constexpr Scalar menu_vertical_padding = 8;
constexpr Scalar item_height = 48;
constexpr Scalar item_padding = 12;
constexpr Scalar group_vertical_padding = 2;
constexpr Scalar expressive_item_inset = 4;
constexpr Scalar expressive_item_icon_spacing = 8;

namespace standard = StandardMenuTokens;
namespace vibrant = VibrantMenuTokens;

struct MenuItemRoles {
    ColorRole container, label, leading, trailing, supporting, trailing_text;
};

struct MenuPalette {
    MenuItemRoles normal, selected, disabled;
    float disabled_opacity;
};

constexpr MenuPalette standard_palette {
    { standard::ContainerColor, standard::ItemLabelTextColor, standard::ItemLeadingIconColor, standard::ItemTrailingIconColor, standard::ItemSupportingTextColor, standard::ItemTrailingSupportingTextColor },
    { standard::ItemSelectedContainerColor, standard::ItemSelectedLabelTextColor, standard::ItemSelectedLeadingIconColor, standard::ItemSelectedTrailingIconColor, standard::ItemSelectedSupportingTextColor, standard::ItemSelectedTrailingSupportingTextColor },
    { standard::ContainerColor, standard::ItemDisabledLabelTextColor, standard::ItemDisabledLeadingIconColor, standard::ItemDisabledTrailingIconColor, standard::ItemDisabledSupportingTextColor, standard::ItemDisabledTrailingSupportingTextColor },
    standard::ItemDisabledLabelTextOpacity,
};

constexpr MenuPalette vibrant_palette {
    { vibrant::ContainerColor, vibrant::ItemLabelTextColor, vibrant::ItemLeadingIconColor, vibrant::ItemTrailingIconColor, vibrant::ItemSupportingTextColor, vibrant::ItemTrailingSupportingTextColor },
    { vibrant::ItemSelectedContainerColor, vibrant::ItemSelectedLabelTextColor, vibrant::ItemSelectedLeadingIconColor, vibrant::ItemSelectedTrailingIconColor, vibrant::ItemSelectedSupportingTextColor, vibrant::ItemSelectedTrailingSupportingTextColor },
    { vibrant::ContainerColor, vibrant::ItemDisabledLabelTextColor, vibrant::ItemDisabledLeadingIconColor, vibrant::ItemDisabledTrailingIconColor, vibrant::ItemDisabledSupportingTextColor, vibrant::ItemDisabledTrailingSupportingTextColor },
    vibrant::ItemDisabledLabelTextOpacity,
};

auto menu_palette(MenuColorStyle style) -> const MenuPalette & {
    return style == MenuColorStyle::Vibrant ? vibrant_palette : standard_palette;
}

auto menu_coordinate(slice<Scalar> candidates, Scalar start, Scalar extent, Scalar size, Scalar margin, Scalar offset)
    -> Scalar {
    const auto space = extent - size;
    if (space < 2 * margin)
        return start + space / 2;
    const auto low = start + margin;
    const auto high = start + space - margin;
    for (auto candidate : candidates)
        if (const auto origin = candidate + offset; origin >= low && origin <= high)
            return origin;
    return min(high, max(low, candidates[candidates.len() - usize(1)] + offset));
}

auto submenu_position(Rect anchor, Rect area, Size content, Point offset, bool rtl) -> Point {
    const auto dx = rtl ? -offset.x : offset.x;
    const auto left = anchor.x - content.width + dx;
    const auto right = anchor.x + anchor.width + dx;
    const auto preferred = rtl ? left : right;
    const auto alternate = rtl ? right : left;
    const auto edge = area.x + area.width;
    const auto y = anchor.y + offset.y;
    if (preferred >= area.x && preferred <= edge - content.width)
        return { preferred, y };
    const auto visible_width = [&](Scalar x) {
        return max(Scalar(0), min(x + content.width, edge) - max(x, area.x));
    };
    return { visible_width(alternate) > visible_width(preferred) ? alternate : preferred, y };
}

struct MenuPlacement {
    Point offset;
    bool right_to_left {}, align_end {};
    MenuAnchorPosition anchor_position { MenuAnchorPosition::Below };
    Scalar horizontal_margin {};
    bool submenu {};

    auto operator()(Rect anchor, Rect area, Size content) const -> Point {
        if (submenu)
            return submenu_position(anchor, area, content, offset, right_to_left);

        const auto anchor_right = anchor.x + anchor.width;
        const auto anchor_bottom = anchor.y + anchor.height;
        const auto window_x =
            anchor.x + anchor.width / 2 < area.x + area.width / 2 ? area.x : area.x + area.width - content.width;
        const auto window_y =
            anchor.y + anchor.height / 2 < area.y + area.height / 2 ? area.y : area.y + area.height - content.height;
        const auto position = [&](slice<Scalar> horizontal, slice<Scalar> vertical) -> Point {
            return { menu_coordinate(horizontal, area.x, area.width, content.width, horizontal_margin, right_to_left ? -offset.x : offset.x),
                     menu_coordinate(vertical, area.y, area.height, content.height, menu_vertical_margin, offset.y) };
        };

        if (anchor_position == MenuAnchorPosition::Below || anchor_position == MenuAnchorPosition::Above) {
            const auto left = anchor.x;
            const auto right = anchor_right - content.width;
            const auto right_first = right_to_left != align_end;
            const Scalar horizontal[] { right_first ? right : left, right_first ? left : right, window_x };
            const auto above = anchor.y - content.height;
            const auto below_first = anchor_position == MenuAnchorPosition::Below;
            const Scalar vertical[] { below_first ? anchor_bottom : above, below_first ? above : anchor_bottom, anchor.y - content.height / 2, window_y };
            return position(slice<Scalar>::from_array(horizontal), slice<Scalar>::from_array(vertical));
        }

        const auto left = anchor.x - content.width;
        const auto right = anchor_right;
        const auto left_first =
            anchor_position == MenuAnchorPosition::Left ||
            anchor_position == (right_to_left ? MenuAnchorPosition::End : MenuAnchorPosition::Start);
        const Scalar horizontal[] { left_first ? left : right, left_first ? right : left, window_x };
        const Scalar vertical[] { anchor.y, anchor_bottom - content.height, window_y };
        return position(slice<Scalar>::from_array(horizontal), slice<Scalar>::from_array(vertical));
    }
};

struct MenuRowLayout {
    bool leading, trailing, rtl;
    Scalar gap;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        LayoutConstraints remaining { limits.max_width, limits.max_height };
        Size total;
        for (usize i(1); i < context.child_count(); ++i) {
            const auto icon = rstd_try(context.measure_child(i, remaining));
            const auto width = icon.width + gap;
            const auto used = remaining.max_width ? min(*remaining.max_width, width) : width;
            if (remaining.max_width)
                remaining.max_width = Some(Scalar(*remaining.max_width - used));
            total.width += used;
            total.height = max(total.height, icon.height);
        }
        const auto label = rstd_try(context.measure_child(usize(), remaining));
        return Ok(Size { total.width + label.width, max(total.height, label.height) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        Scalar start {}, end = size.width;
        auto place = [&](usize index, Scalar x, Scalar width) -> Result<empty, UiError> {
            return context.arrange_child(index, { rtl ? size.width - x - width : x, 0, width, size.height });
        };
        usize index(1);
        if (leading) {
            const auto icon = rstd_try(context.desired_child(index));
            const auto width = min(end, icon.width);
            rstd_try(place(index, 0, width));
            start = min(end, width + gap);
            ++index;
        }
        if (trailing) {
            const auto icon = rstd_try(context.desired_child(index));
            const auto width = min(end - start, icon.width);
            rstd_try(place(index, end - width, width));
            end = max(start, end - width - gap);
        }
        return place(usize(), start, end - start);
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto opacity(Color color, float value) -> Color { return color.modulate({ value, value, value, value }); }

auto menu_icon(const ButtonSlot &slot, ref<str> key, ButtonContentScope scope, Color color, Scalar size) -> Element {
    scope.color = color;
    scope.icon_size = size;
    return compose::Stack { slot.compose(compose::Key { key }, scope) }.style(NodeStyleBuilder {}
                                                                                  .min_width(size)
                                                                                  .min_height(size)
                                                                                  .vertical(Alignment::Center)
                                                                                  .hit_test_visible(false)
                                                                                  .build());
}

auto valid_position(MenuPosition position) -> bool { return position.index < position.count; }

auto stacked_shape(MenuPosition position, ShapeSpec single, ShapeSpec middle, Scalar outer, Scalar inner) -> ShapeSpec {
    if (position.count == 1)
        return single;
    if (position.index == 0)
        return ShapeSpec::rounded({ outer, outer, inner, inner });
    if (position.index == position.count - 1)
        return ShapeSpec::rounded({ inner, inner, outer, outer });
    return middle;
}

struct MenuItemPresentation {
    ButtonStyle style;
    ShapeSpec shape;
    Color leading_color, trailing_color, supporting_color, trailing_text_color;
    Scalar leading_size, trailing_size, icon_spacing;
    bool enabled, right_to_left;
    Option<bool> checked, selected;
    bool expressive {};
};

struct MenuInset {
    Insets padding;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto horizontal = padding.left + padding.right, vertical = padding.top + padding.bottom;
        const auto width = min(horizontal, limits.max_width.unwrap_or(horizontal));
        const auto height = min(vertical, limits.max_height.unwrap_or(vertical));
        limits.min_width = max(Scalar(0), limits.min_width - width);
        limits.min_height = max(Scalar(0), limits.min_height - height);
        if (limits.max_width)
            limits.max_width = Some(Scalar(*limits.max_width - width));
        if (limits.max_height)
            limits.max_height = Some(Scalar(*limits.max_height - height));
        auto child = rstd_try(context.measure_child(usize(), limits));
        return Ok(Size { child.width + width, child.height + height });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto x = min(padding.left, size.width), y = min(padding.top, size.height);
        return context.arrange_child(usize(), { x, y, max(Scalar(0), size.width - x - padding.right), max(Scalar(0), size.height - y - padding.bottom) });
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto menu_inset(Element content, Insets padding, source_location source) -> Element {
    return element(MenuInset { padding }, elements({ rstd::move(content) }), source)
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build());
}

auto menu_item(DropdownMenuItemSlots slots, ClickAction clicked, MenuItemPresentation appearance, const Theme &theme,
               source_location source, Option<NodeRef> reference = {}, Option<compose::FocusRequester> focus = {})
    -> Element {
    const auto label_align = appearance.right_to_left ? Alignment::End : Alignment::Start;
    const auto text_style =
        NodeStyleBuilder {}.horizontal(label_align).vertical(Alignment::Center).hit_test_visible(false).build();
    const ButtonContentScope scope { appearance.enabled ? appearance.style.content : appearance.style.disabled_content,
                                     theme.typography.get(TypographyRole::LabelLarge).format(),
                                     appearance.leading_size,
                                     appearance.icon_spacing };
    auto label = slots.content ? slots.content->compose(compose::Key { "label"_str }, scope)
                               : compose::text(slots.label).format(scope.text_style.view()).color(scope.color).style(text_style);
    auto labels = elements({ rstd::move(label) });
    if (slots.supporting_text)
        labels.push(compose::text(*slots.supporting_text)
                        .color(appearance.supporting_color)
                        .format(theme.typography.get(SegmentedMenuTokens::ItemSupportingTextFont).format())
                        .style(text_style));
    Vec<Element> parts;
    parts.push(compose::Column { rstd::move(labels) }.style(text_style).key(compose::Key { "label"_str }));
    const auto selected = appearance.checked.unwrap_or(appearance.selected.unwrap_or(false));
    const auto &leading = selected && slots.selected_leading ? slots.selected_leading : slots.leading;
    if (leading)
        parts.push(menu_icon(*leading, "leading"_str, scope, appearance.leading_color, appearance.leading_size)
                       .key(compose::Key { "leading"_str }));
    else if (slots.selected_leading)
        parts.push(native(LayoutKind::Leaf)
                       .style(NodeStyleBuilder {}.width(appearance.leading_size).hit_test_visible(false).build())
                       .key(compose::Key { "leading"_str }));
    Vec<Element> trailing;
    if (slots.trailing_text)
        trailing.push(compose::text(*slots.trailing_text)
                          .format(scope.text_style.view())
                          .color(appearance.trailing_text_color)
                          .style(text_style));
    if (slots.trailing)
        trailing.push(
            menu_icon(*slots.trailing, "trailing"_str, scope, appearance.trailing_color, appearance.trailing_size));
    const auto has_trailing = !trailing.is_empty();
    if (has_trailing)
        parts.push(compose::Row { rstd::move(trailing) }
                       .gap(appearance.icon_spacing)
                       .style(NodeStyleBuilder {}.vertical(Alignment::Center).hit_test_visible(false).build())
                       .key(compose::Key { "trailing"_str }));
    auto content =
        element(MenuRowLayout { bool(slots.leading || slots.selected_leading), has_trailing, appearance.right_to_left, appearance.icon_spacing },
                rstd::move(parts),
                source)
            .style(
                NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Center).hit_self(false).build());
    SemanticsPatch description { .label = Some(String::make(slots.label)) };
    if (slots.supporting_text)
        description.value = Some(String::make(*slots.supporting_text));
    if (appearance.checked) {
        description.role = Some(SemanticsRole::Checkbox);
        description.checked = appearance.checked;
    } else if (appearance.selected) {
        description.role = Some(SemanticsRole::RadioButton);
        description.checked = appearance.selected;
    }
    auto item = button_surface(rstd::move(content), rstd::move(clicked), appearance.style, { appearance.shape, appearance.shape }, theme.motion, { .enabled = appearance.enabled, .indication = { .focus = appearance.expressive ? ButtonFocusIndication::InsetRing : ButtonFocusIndication::StateLayer }, .right_to_left = appearance.right_to_left }, source, appearance.expressive, {}, {}, Alignment::Stretch)
                    .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).enabled(appearance.enabled).build());
    if (reference)
        item = rstd::move(item).reference(*reference);
    if (focus)
        item = focus_requester(rstd::move(item), *focus);
    auto accessible = rstd::move(item).modifier(compose::Modifier {}.then(semantics(rstd::move(description))));
    if (!appearance.expressive)
        return accessible;
    const Scalar vertical = slots.supporting_text ? 2 : 0;
    return menu_inset(rstd::move(accessible), { expressive_item_inset, vertical, expressive_item_inset, vertical }, source);
}
} // namespace

struct MenuGroupStyle {
    ShapeSpec shape, inactive_shape;
    Color fill, shadow;
    Scalar elevation;
    Option<ButtonBorder> border;
    SpringSpec motion;

    auto operator==(const MenuGroupStyle &other) const -> bool {
        return shape == other.shape && inactive_shape == other.inactive_shape && fill == other.fill &&
               shadow == other.shadow && elevation == other.elevation && motion == other.motion &&
               bool(border) == bool(other.border) &&
               (!border || (border->color == other.border->color && border->width == other.border->width));
    }
};

struct MenuGroupState {
    auto attach(BehaviorContext &context, Weak<MenuGroupState> receiver) -> ComposeResult<EffectLease>;
    MenuGroupStyle style;
    UiSession *session {};
    UiId node;
    MotionId motion;
    SpringTransition inactive;
    Serial time {};
    bool hovered {};

    void set_hovered(bool value) {
        if (value == hovered)
            return;
        hovered = value;
        if (style.shape == style.inactive_shape)
            return;
        time = max(time, session->document().animation_sample_time().unwrap_or(time));
        inactive.retarget(hovered ? 0 : 1, time, style.motion);
        (void)session->motion().request(motion);
    }

    auto outline(Rect bounds) const -> Shape {
        const auto from = style.shape.resolve(bounds);
        const auto to = style.inactive_shape.resolve(bounds);
        const auto amount = inactive.sample(time).value;
        if (from.kind != ShapeKind::RoundedRectangle || to.kind != ShapeKind::RoundedRectangle)
            return inactive.target() == 0 ? from : to;
        const auto progress = max(Scalar(0), min(Scalar(1), amount));
        const auto mix = [progress](Scalar a, Scalar b) {
            return a + (b - a) * progress;
        };
        return Shape::rounded_rect(bounds, { mix(from.radii.top_left, to.radii.top_left), mix(from.radii.top_right, to.radii.top_right), mix(from.radii.bottom_right, to.radii.bottom_right), mix(from.radii.bottom_left, to.radii.bottom_left) })
            .normalized();
    }

    auto sample(MotionContext &context) -> Result<MotionStatus, MotionError> {
        if (!inactive.running(time))
            return Ok(MotionStatus::Idle);
        time = max(time, context.now_ns());
        rstd_try(session->document().invalidate_paint(node), Err(MotionError::Unavailable));
        if (!inactive.running(time))
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 16'666'667;
        rstd_try(context.request_tick(min(time, ~Serial {} - interval) + interval));
        return Ok(MotionStatus::Running);
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto size = context.paint().size();
        auto &canvas = context.paint().canvas();
        const auto shape = outline({ 0, 0, size.width, size.height });
        if (style.elevation > 0) {
            canvas.shadow(
                shape,
                { .color = opacity(style.shadow, .24f), .offset = { 0, style.elevation }, .sigma = .75 * style.elevation });
        }
        canvas.fill(shape, style.fill);
        canvas.save();
        canvas.clip(shape);
        auto rendered = context.draw_content();
        canvas.restore();
        rstd_try(rstd::move(rendered));
        if (style.border && style.border->width > 0)
            canvas.border(shape, style.border->width, style.border->color);
        return Ok(empty {});
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::MotionDriver, vui::material3::MenuGroupState> : ImplBase<vui::material3::MenuGroupState> {
    auto sample(vui::MotionContext &context, vui::FrameTiming) -> Result<vui::MotionStatus, vui::MotionError> {
        return self().sample(context);
    }
};
}

namespace vui::material3 {
auto MenuGroupState::attach(BehaviorContext &context, Weak<MenuGroupState> receiver) -> ComposeResult<EffectLease> {
    session = &context.session();
    node = context.target();
    auto driver = rstd_try(session->motion().bind(receiver),
                           Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
    motion = driver.id;
    auto bind = [&](EventType type, bool entered) -> ComposeResult<Binding> {
        auto binding = session->input().bind_on(
            node,
            type,
            receiver,
            [entered](MenuGroupState &group, EventContext &, const RoutedEvent &event) {
                if (event.input.pointer_kind != PointerKind::Touch)
                    group.set_hovered(entered);
            });
        if (binding.is_err()) {
            auto error = ComposeError(ComposeStage::Input);
            error.input = Some(binding.unwrap_err());
            return Err(rstd::move(error));
        }
        return Ok(binding.unwrap());
    };
    auto entered = rstd_try(bind(EventType::PointerEnter, true));
    auto left = rstd_try(bind(EventType::PointerLeave, false));
    return Ok(EffectLease(
        [driver = rstd::move(driver.binding), entered = rstd::move(entered), left = rstd::move(left)]() mutable {
            driver.disconnect();
            entered.disconnect();
            left.disconnect();
        }));
}

namespace {
struct MenuGroup {
    using Node = MenuGroupState;
    MenuGroupStyle style;

    auto eq(const MenuGroup &other) const noexcept -> bool { return style == other.style; }
    auto ne(const MenuGroup &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node { style }); }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        const auto motion_changed = state.style.motion != style.motion;
        state.style = style;
        if (motion_changed && state.inactive.running(state.time)) {
            state.time = max(state.time, context.document().animation_sample_time().unwrap_or(state.time));
            state.inactive.retarget(state.inactive.target(), state.time, style.motion);
        }
        return Ok(empty {});
    }
};
} // namespace

auto legacy_dropdown_menu_content(Vec<Element> items, LegacyDropdownMenuOptions options, source_location source)
    -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto color = options.container_color.unwrap_or(theme.colors.get(MenuTokens::ContainerColor));
    const auto shape = options.shape.unwrap_or(theme.shapes.get(MenuTokens::ContainerShape));
    const auto elevation = options.shadow_elevation.unwrap_or(MenuTokens::ContainerElevation);
    if (!color.valid() || !finite(elevation) || elevation < 0 ||
        (options.border &&
         (!options.border->color.valid() || !finite(options.border->width) || options.border->width < 0)) ||
        (options.max_height && (!finite(*options.max_height) || *options.max_height <= 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));

    auto padding = native(LayoutKind::Leaf)
                       .style(NodeStyleBuilder {}.height(menu_vertical_padding).hit_test_visible(false).build());
    const auto fill = NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_self(false).build();
    auto entries = compose::Column { rstd::move(items) }.style(fill);
    auto content = compose::Column { padding, rstd::move(entries), rstd::move(padding) }.style(fill);
    auto scroll =
        scroll_view(rstd::move(content),
                    { .motion = { .enabled = true }, .viewport_layout = { .fit_width = true, .fit_height = true } },
                    source)
            .style(NodeStyleBuilder {}
                       .min_width(menu_min_width)
                       .max_width(menu_max_width)
                       .max_height(options.max_height)
                       .build());
    return popup_surface(rstd::move(scroll), shape, color, elevation, rstd::move(options.border));
}

namespace {
auto menu_popup_options(NodeRef anchor, MenuPlacement placement, EscapePolicy escape, OutsidePressPolicy outside_press)
    -> ComposeResult<compose::PopupOptions> {
    if (!finite(placement.offset.x) || !finite(placement.offset.y))
        return Err(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    compose::PopupOptions popup_options;
    popup_options.backdrop = { 0, 0, 0, 0 };
    popup_options.escape = escape;
    popup_options.outside_press = outside_press;
    if (placement.submenu) {
        popup_options.modal = false;
        popup_options.restore_focus = RestoreFocus::None;
    }
    popup_options.placement = Some(PopupPlacement { rstd::move(anchor), Action<Point(Rect, Rect, Size)> { placement } });
    return Ok(rstd::move(popup_options));
}

auto expressive_dropdown_menu_content(Element groups, const DropdownMenuOptions &options, source_location source)
    -> Element {
    const auto min_width = options.min_width ? *options.min_width : options.match_anchor_width ? 0
                                                                                               : menu_min_width;
    const auto max_width = options.match_anchor_width ? options.max_width
                                                      : Some(Scalar(options.max_width ? *options.max_width : menu_max_width));
    if (!finite(min_width) || min_width < 0 ||
        (max_width && (!finite(*max_width) || *max_width <= 0 || min_width > *max_width)) ||
        (options.max_height && (!finite(*options.max_height) || *options.max_height <= 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    auto entries = compose::Column { { rstd::move(groups) }, source }.style(NodeStyleBuilder {}
                                                                                .horizontal(Alignment::Stretch)
                                                                                .hit_self(false)
                                                                                .min_width(options.min_width ? min_width : 0)
                                                                                .max_width(options.max_width)
                                                                                .gap(SegmentedMenuTokens::SegmentedGap)
                                                                                .build());
    return scroll_view(rstd::move(entries),
                       { .motion = { .enabled = true },
                         .viewport_layout = { .fit_width = !options.match_anchor_width, .fit_height = true, .clip_when_fits = false } },
                       source)
        .style(NodeStyleBuilder {}
                   .horizontal(options.match_anchor_width ? Alignment::Stretch : Alignment::Start)
                   .min_width(min_width)
                   .max_width(max_width)
                   .max_height(options.max_height)
                   .build());
}
} // namespace

auto legacy_dropdown_menu(NodeRef anchor, Vec<Element> items, Action<void(PopupCloseReason)> on_dismiss_request,
                          LegacyDropdownMenuOptions options, source_location source) -> Element {
    auto popup_options = vui::compose::require(menu_popup_options(
        rstd::move(anchor),
        { .offset = options.offset, .right_to_left = options.right_to_left, .align_end = options.align_end },
        options.escape,
        options.outside_press));
    auto menu = legacy_dropdown_menu_content(rstd::move(items), rstd::move(options), source);
    return popup(rstd::move(menu), rstd::move(on_dismiss_request), rstd::move(popup_options), source);
}

auto dropdown_menu(bool expanded, NodeRef anchor, Vec<Element> groups,
                   Action<void(PopupCloseReason)> on_dismiss_request, DropdownMenuOptions options,
                   source_location source) -> Element {
    auto content = fragment(rstd::move(groups), source);
    return dropdown_menu(expanded, rstd::move(anchor), Content { [content = rstd::move(content)] {
                             return content;
                         } },
                         rstd::move(on_dismiss_request),
                         rstd::move(options),
                         source);
}

auto dropdown_menu(bool expanded, NodeRef anchor, Content groups, Action<void(PopupCloseReason)> on_dismiss_request,
                   DropdownMenuOptions options, source_location source) -> Element {
    return dropdown_menu_with_overlays(expanded, rstd::move(anchor), rstd::move(groups), {}, rstd::move(on_dismiss_request), rstd::move(options), source);
}

auto dropdown_menu_with_overlays(bool expanded, NodeRef anchor, Content groups, Vec<Element> overlays,
                                 Action<void(PopupCloseReason)> on_dismiss_request, DropdownMenuOptions options,
                                 source_location source) -> Element {
    const MenuPlacement position { .offset = options.offset,
                                   .right_to_left = options.right_to_left,
                                   .anchor_position = options.anchor_position,
                                   .horizontal_margin = expressive_menu_horizontal_margin,
                                   .submenu = options.submenu };
    auto placement =
        vui::compose::require(menu_popup_options(rstd::move(anchor), position, options.escape, options.outside_press));
    placement.modal = options.modal && !options.submenu;
    placement.input = options.input;
    placement.presentation = options.presentation;
    placement.placement->outside_press_anchor_inside = options.outside_press_anchor_inside;
    if (options.match_anchor_width)
        placement.placement->match_width = Some(PopupAnchorWidth { options.max_width });
    if (expanded)
        placement.initial_focus = rstd::move(options.initial_focus);
    auto menu = expressive_dropdown_menu_content(groups.compose(compose::Key { "groups"_str }), options, source);
    return animate_dropdown_menu(expanded, rstd::move(menu), rstd::move(overlays), rstd::move(placement), rstd::move(on_dismiss_request), source);
}

auto dropdown_menu_group(Vec<Element> items, DropdownMenuGroupOptions options, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const auto color =
        options.container_color.unwrap_or(theme.colors.get(menu_palette(options.colors).normal.container));
    const auto elevation = options.shadow_elevation.unwrap_or(SegmentedMenuTokens::ContainerElevation);
    const auto vertical_padding = options.vertical_padding ? *options.vertical_padding : group_vertical_padding;
    if (!valid_position(options.position) || !color.valid() || !finite(elevation) || elevation < 0 ||
        !finite(options.item_spacing) || options.item_spacing < 0 || !finite(vertical_padding) || vertical_padding < 0 ||
        (options.border &&
         (!options.border->color.valid() || !finite(options.border->width) || options.border->width < 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto shape =
        options.shape.unwrap_or(stacked_shape(options.position, theme.shapes.get(SegmentedMenuTokens::ContainerShape), theme.shapes.get(SegmentedMenuTokens::GroupShape), ShapeTokens::CornerValueLarge, ShapeTokens::CornerValueSmall));
    const auto inactive =
        options.inactive_shape.unwrap_or(theme.shapes.get(SegmentedMenuTokens::InactiveContainerShape));
    auto spacer = native(LayoutKind::Leaf)
                      .style(NodeStyleBuilder {}.height(vertical_padding).hit_test_visible(false).build());
    Vec<Element> content;
    content.push(Element(spacer));
    for (auto &item : items) {
        if (options.item_spacing > 0 && content.len() > usize(1))
            content.push(native(LayoutKind::Leaf).style(NodeStyleBuilder {}.height(options.item_spacing).hit_test_visible(false).build()));
        content.push(rstd::move(item));
    }
    content.push(rstd::move(spacer));
    return compose::Column { rstd::move(content), source }
        .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).build())
        .behavior(
            MenuGroup { { shape, inactive, color, theme.colors.shadow, elevation, rstd::move(options.border), theme.motion.fast_spatial } });
}

auto dropdown_menu_group_label(String label, MenuColorStyle colors, bool right_to_left, source_location source)
    -> Element {
    const auto theme = vui::compose::require(current_theme());
    auto caption = compose::text(label, source)
                       .format(theme.typography.get(TypographyRole::LabelLarge).format())
                       .color(theme.colors.get(menu_palette(colors).normal.supporting))
                       .style(NodeStyleBuilder {}
                                  .vertical(Alignment::Center)
                                  .horizontal(right_to_left ? Alignment::End : Alignment::Start)
                                  .hit_test_visible(false)
                                  .build());
    auto content = with_semantics(compose::Stack { { rstd::move(caption) }, source }.style(
                                      NodeStyleBuilder {}.min_height(32).hit_test_visible(false).build()),
                                  { .role = SemanticsRole::Text, .label = String::make(label) });
    return menu_inset(rstd::move(content), right_to_left ? Insets { 4, 0, 12, 0 } : Insets { 12, 0, 4, 0 }, source);
}

auto dropdown_menu_divider(source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    auto line = native(LayoutKind::Leaf, {}, source)
                    .style(NodeStyleBuilder {}
                               .height(1)
                               .background(theme.colors.outline_variant)
                               .horizontal(Alignment::Stretch)
                               .hit_test_visible(false)
                               .build());
    return menu_inset(rstd::move(line), { 12, 2, 12, 2 }, source);
}

auto legacy_dropdown_menu_item(ButtonSlots slots, ClickAction clicked, LegacyDropdownMenuItemOptions options,
                               source_location source) -> Element {
    using namespace ListTokens;
    const auto theme = vui::compose::require(current_theme());
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = theme.colors.get(ItemLabelTextColor);
    style.disabled_content = opacity(theme.colors.get(ItemDisabledLabelTextColor), ItemDisabledLabelTextOpacity);
    style.content_padding = { item_padding, 0, item_padding, 0 };
    style.container_height = item_height;
    style.minimum_width = menu_min_width;

    const auto leading = options.enabled
                             ? theme.colors.get(ItemLeadingIconColor)
                             : opacity(theme.colors.get(ItemDisabledLeadingIconColor), ItemDisabledLeadingIconOpacity);
    const auto trailing =
        options.enabled ? theme.colors.get(ItemTrailingIconColor)
                        : opacity(theme.colors.get(ItemDisabledTrailingIconColor), ItemDisabledTrailingIconOpacity);
    return menu_item(
        { rstd::move(slots.label), rstd::move(slots.leading), rstd::move(slots.trailing), rstd::move(slots.content) },
        rstd::move(clicked),
        { style,
          ButtonShape::rounded(0),
          leading,
          trailing,
          {},
          {},
          ItemLeadingIconSize,
          ItemTrailingIconSize,
          item_padding,
          options.enabled,
          options.right_to_left,
          options.checked,
          {} },
        theme,
        source);
}

auto dropdown_menu_item(DropdownMenuItemRequired required, rstd::initializer_list<DropdownMenuItemArg> arguments,
                        source_location source) -> Element {
    DropdownMenuItemSlots slots { .label = rstd::move(required.label) };
    DropdownMenuItemOptions options;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate DropdownMenuItem option"_str, source);
        switch (tag) {
        case DropdownMenuItemArg::Tag::Leading:
            slots.leading = Some(ButtonSlot(argument.as_Leading().value));
            break;
        case DropdownMenuItemArg::Tag::Trailing:
            slots.trailing = Some(ButtonSlot(argument.as_Trailing().value));
            break;
        case DropdownMenuItemArg::Tag::Content:
            slots.content = Some(ButtonSlot(argument.as_Content().value));
            break;
        case DropdownMenuItemArg::Tag::SelectedLeading:
            slots.selected_leading = Some(ButtonSlot(argument.as_SelectedLeading().value));
            break;
        case DropdownMenuItemArg::Tag::SupportingText:
            slots.supporting_text = Some(argument.as_SupportingText().value.clone());
            break;
        case DropdownMenuItemArg::Tag::TrailingText:
            slots.trailing_text = Some(argument.as_TrailingText().value.clone());
            break;
        case DropdownMenuItemArg::Tag::Checked:
            options.checked = Some(bool(argument.as_Checked().value));
            break;
        case DropdownMenuItemArg::Tag::Selected:
            options.selected = Some(bool(argument.as_Selected().value));
            break;
        case DropdownMenuItemArg::Tag::Position:
            options.position = argument.as_Position().value;
            break;
        case DropdownMenuItemArg::Tag::Colors:
            options.colors = argument.as_Colors().value;
            break;
        case DropdownMenuItemArg::Tag::Enabled:
            options.enabled = argument.as_Enabled().value;
            break;
        case DropdownMenuItemArg::Tag::RightToLeft:
            options.right_to_left = argument.as_RightToLeft().value;
            break;
        }
    }
    return component<NamedDropdownMenuItem>(
        detail::named_call_identity(source),
        [slots = rstd::move(slots), options = rstd::move(options), clicked = rstd::move(required.on_click), source](CompositionContext &) {
            return dropdown_menu_item(rstd::as<rstd::clone::Clone>(slots).clone(), clicked, rstd::as<rstd::clone::Clone>(options).clone(), source);
        },
        source);
}

auto dropdown_menu_item(DropdownMenuItemSlots slots, ClickAction clicked, DropdownMenuItemOptions options,
                        source_location source) -> Element {
    if (!valid_position(options.position) || (options.checked && options.selected) ||
        (options.item_height && (!finite(*options.item_height) || *options.item_height <= 0)))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    const auto theme = vui::compose::require(current_theme());
    const auto selected = options.checked.unwrap_or(options.selected.unwrap_or(false));
    const auto &palette = menu_palette(options.colors);
    const auto &roles = selected ? palette.selected : palette.normal;
    const auto &content_roles = options.enabled ? roles : palette.disabled;
    const auto content_color = [&](ColorRole role) {
        auto color = theme.colors.get(role);
        return options.enabled ? color : opacity(color, palette.disabled_opacity);
    };
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = theme.colors.get(roles.label);
    style.container = theme.colors.get(roles.container);
    if (options.highlighted && !selected)
        style.container = theme.colors.surface_container_highest;
    style.disabled_container = theme.colors.get(palette.disabled.container);
    style.disabled_content = opacity(theme.colors.get(palette.disabled.label), palette.disabled_opacity);
    style.focus = theme.colors.get(SegmentedMenuTokens::ItemFocusIndicatorColor);
    style.content_padding = { item_padding, 0, item_padding, 0 };
    style.container_height = options.item_height.unwrap_or(SegmentedMenuTokens::Item);
    style.minimum_interactive_size = style.container_height;
    style.minimum_width = menu_min_width;
    const auto middle = theme.shapes.get(SegmentedMenuTokens::ItemShape);
    const auto shape =
        selected
            ? options.selected_shape.unwrap_or(theme.shapes.get(SegmentedMenuTokens::ItemSelectedShape))
            : options.shape.unwrap_or(stacked_shape(options.position, middle, middle, ShapeTokens::CornerValueMedium, ShapeTokens::CornerValueExtraSmall));
    return menu_item(rstd::move(slots), rstd::move(clicked), { style, shape, content_color(content_roles.leading), content_color(content_roles.trailing), content_color(content_roles.supporting), content_color(content_roles.trailing_text), SegmentedMenuTokens::ItemLeadingIconSize, SegmentedMenuTokens::ItemTrailingIconSize, expressive_item_icon_spacing, options.enabled, options.right_to_left, options.checked, options.selected, true }, theme, source, rstd::move(options.reference), rstd::move(options.focus_requester));
}
} // namespace vui::material3
