module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.combo_box;
import :components.inputs.outlined_field;
import :components.buttons.icon_button;
import :components.popups.dropdown_menu;
import :components.popups.tooltip_host;
import :icons.vector_icons;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace vui::material3 {
namespace {
constexpr Scalar field_height = 40, field_inset = 10, field_min_width = 64, indicator_size = 20;
constexpr Scalar menu_gap = 5;

auto input_error(InputError cause) -> ComposeError {
    auto error = ComposeError(ComposeStage::Input);
    error.input = Some(cause);
    return error;
}

struct ComboModel {
    Vec<ComboBoxItem> items;
    Option<compose::Key> selected;
    Action<void(compose::Key)> choose;
    ComboBoxOptions options;
    bool editable {};

    auto index() const -> Option<usize> {
        if (selected)
            for (usize i {}; i < items.len(); ++i)
                if (items[i].key == *selected)
                    return Some(usize(i));
        return None();
    }

    auto has_choices() const -> bool {
        for (const auto &item : items)
            if (item.enabled)
                return true;
        return false;
    }

    bool same_menu(const ComboModel &other) const {
        if (editable != other.editable || options.enabled != other.options.enabled ||
            options.right_to_left != other.options.right_to_left ||
            options.max_popup_width != other.options.max_popup_width ||
            options.max_popup_height != other.options.max_popup_height || selected != other.selected ||
            items.len() != other.items.len())
            return false;
        for (usize i {}; i < items.len(); ++i)
            if (items[i].key != other.items[i].key || items[i].text.as_str() != other.items[i].text.as_str() ||
                items[i].enabled != other.items[i].enabled)
                return false;
        return true;
    }
};

struct ComboRowTarget {
    compose::Key key;
    NodeRef node;
};

struct ComboControl {
    NodeRef anchor;
    compose::State<bool> open;
    Rc<ComboModel> model;
    NodeRef menu;
    Option<compose::Key> highlighted;
    Rc<Vec<ComboRowTarget>> rows;

    auto contains_focus(UiDocument &ui, const EventRouter &input) const -> bool {
        const auto focused = input.focused();
        if (!focused)
            return false;
        const auto anchor_id = anchor.id();
        if (anchor_id.is_ok() && ui.is_descendant(*anchor_id, *focused).unwrap_or(false))
            return true;
        const auto menu_id = menu.id();
        return menu_id.is_ok() && ui.is_descendant(*menu_id, *focused).unwrap_or(false);
    }
};

struct ComboOverlay {
    compose::State<Serial> revision;
    Serial change {}, activation {};
    Weak<ComboControl> previous;
    Rc<ComboControl> active;

    void invalidate() { (void)revision.set(++change); }

    void close(const ComboControl *owner) {
        if (!active || active.get() != owner)
            return;
        previous = active.downgrade();
        (void)active->open.set(false);
        active = {};
        invalidate();
    }

    void close_activation(Serial id) {
        if (id == activation && active)
            close(active.get());
    }

    void open(const Rc<ComboControl> &owner) {
        if (active.get() == owner.get() || !owner->model || !owner->model->options.enabled ||
            (!owner->model->editable && !owner->model->has_choices()))
            return;
        if (active)
            (void)active->open.set(false);
        previous = {};
        active = owner.clone();
        active.get()->highlighted = None();
        ++activation;
        (void)owner->open.set(true);
        invalidate();
    }

    void toggle(const Rc<ComboControl> &owner) {
        if (active.get() == owner.get())
            close(owner.get());
        else
            open(owner);
    }

    void choose(Serial id, const compose::Key &key) {
        if (id != activation || !active || !active->model->options.enabled)
            return;
        const auto model = active->model.clone();
        for (const auto &item : model->items) {
            if (item.key != key || !item.enabled)
                continue;
            close(active.get());
            model->choose(compose::Key(key));
            break;
        }
    }
};

struct ComboEnvironment {
    Rc<ComboOverlay> overlay;
    auto operator==(const ComboEnvironment &other) const -> bool { return overlay.get() == other.overlay.get(); }
};

const CompositionLocal<StableValue<ComboEnvironment>> local_combo_host { StableValue { ComboEnvironment {} } };

auto navigation_key(const InputEvent &event) -> bool {
    const auto key = event.key;
    return !event.modifiers.control && !event.modifiers.alt && !event.modifiers.meta &&
           (key == vui::Key::Up || key == vui::Key::Down || key == vui::Key::Home || key == vui::Key::End);
}

auto next_index(vui::Key key, Option<usize> selected, usize count, auto available) -> Option<usize> {
    const bool backwards = key == vui::Key::Up || key == vui::Key::End;
    if (key == vui::Key::Home || key == vui::Key::End)
        selected = None();
    if (backwards) {
        for (auto i = selected.unwrap_or(count); i > usize();) {
            --i;
            if (available(i))
                return Some(usize(i));
        }
    } else {
        for (auto i = selected ? *selected + usize(1) : usize(); i < count; ++i)
            if (available(i))
                return Some(usize(i));
    }
    return None();
}

void publish_model(const Rc<ComboControl> &owner, const Rc<ComboOverlay> &overlay, const Rc<ComboModel> &model) {
    const auto changed = !owner->model || !owner->model->same_menu(*model);
    auto control = owner.clone();
    auto host = overlay.clone();
    control.get()->model = model.clone();
    if (!model->options.enabled || (!model->editable && !model->has_choices())) {
        host.get()->close(control.get());
    } else if (changed && host->active.get() == control.get()) {
        if (control->highlighted) {
            bool available {};
            for (const auto &item : model->items)
                available |= item.enabled && item.key == *control->highlighted;
            if (!available)
                control.get()->highlighted = None();
        }
        host.get()->invalidate();
    }
}

struct ComboAnchor {
    struct Node {
        Rc<ComboOverlay> overlay;
        Rc<ComboControl> owner;
        compose::State<bool> hovered;

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            auto lease = context.document().bindings().make();
            const auto guard = lease.guard();
            auto &input = context.session().input();
            for (const auto type : { EventType::PointerEnter, EventType::PointerLeave })
                rstd_try(input.on(context.target(), type, guard, [hovered = hovered](EventContext &, const RoutedEvent &event) {
                    if (event.input.pointer_kind != PointerKind::Touch)
                        (void)hovered.set(event.input.type == EventType::PointerEnter);
                }),
                         Err(input_error(_e)));
            rstd_try(input.on(context.target(), EventType::FocusLost, guard, [owner = owner.clone(), overlay = overlay.clone(), &input, &ui = context.document()](EventContext &, const RoutedEvent &) mutable {
                if (!owner->contains_focus(ui, input))
                    overlay.get()->close(owner.get());
            }),
                     Err(input_error(_e)));
            rstd_try(input.on(context.target(), EventType::KeyDown, guard, [owner = owner.clone(), overlay = overlay.clone()](EventContext &context, const RoutedEvent &event) mutable {
                if (context.default_prevented() || !owner->model || !owner->model->options.enabled)
                    return;
                if (overlay->active.get() == owner.get()) {
                    if (!event.input.repeat && (event.input.key == vui::Key::Escape ||
                                                event.input.key == vui::Key::Cancel)) {
                        context.prevent_default();
                        context.stop_propagation();
                        overlay.get()->close(owner.get());
                    }
                    return;
                }
                if (!navigation_key(event.input))
                    return;
                const auto model = owner->model.clone();
                const auto current = model->index();
                const auto next = next_index(event.input.key, current, model->items.len(), [&](usize index) {
                    return model->items[index].enabled;
                });
                context.prevent_default();
                context.stop_propagation();
                if (next && next != current)
                    model->choose(compose::Key(model->items[*next].key));
            }),
                     Err(input_error(_e)));
            return Ok(EffectLease([lease = rstd::move(lease), owner = owner.clone(), overlay = overlay.clone()]() mutable {
                overlay.get()->close(owner.get());
                lease.disconnect();
            }));
        }
    };
    Rc<ComboOverlay> overlay;
    Rc<ComboControl> owner;
    Rc<ComboModel> model;
    compose::State<bool> hovered;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { overlay.clone(), owner.clone(), hovered });
    }

    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> {
        publish_model(owner, overlay, model);
        return Ok(empty {});
    }
};

struct EditableComboAnchor {
    struct Node {
        Rc<ComboOverlay> overlay;
        Rc<ComboControl> owner;
        TextEdit editor;
        FocusRequester focus;

        static void highlight(ComboControl &control, ComboOverlay &host, vui::Key key, EventRouter &input, UiDocument &ui) {
            const auto &items = control.model->items;
            Option<usize> current;
            if (control.highlighted)
                for (usize i {}; i < items.len(); ++i)
                    if (items[i].key == *control.highlighted) {
                        current = Some(usize(i));
                        break;
                    }
            const auto next = next_index(key, current, items.len(), [&](usize i) {
                return items[i].enabled;
            });
            if (!next)
                return;
            control.highlighted = Some(compose::Key(items[*next].key));
            if (control.rows)
                for (const auto &row : *control.rows)
                    if (row.key == *control.highlighted) {
                        const auto id = row.node.id();
                        const auto snapshot = input.snapshot();
                        if (id && snapshot)
                            (void)ui.bring_into_view(*snapshot, *id);
                        break;
                    }
            host.invalidate();
        }

        auto attach(BehaviorContext &context, Weak<Node>) -> ComposeResult<EffectLease> {
            auto &input = context.session().input();
            auto &ui = context.document();
            auto lease = ui.bindings().make();
            rstd_try(input.on(
                         context.target(),
                         EventType::KeyDown,
                         lease.guard(),
                         [owner = owner.clone(), overlay = overlay.clone(), editor = editor.clone(), focus = focus, &input, &ui](EventContext &context, const RoutedEvent &event) mutable {
                             if (context.default_prevented() || !owner->model || !owner->model->options.enabled ||
                                 focus.target() != Some(UiId(event.target)))
                                 return;
                             auto state = editor.state();
                             if (state.is_err() || state->composing)
                                 return;
                             const auto &key = event.input;
                             if (key.modifiers.control || key.modifiers.alt || key.modifiers.meta || key.modifiers.shift)
                                 return;
                             const bool expanded = overlay->active.get() == owner.get();
                             if (key.key == vui::Key::Up || key.key == vui::Key::Down) {
                                 overlay.get()->open(owner);
                                 if (overlay->active.get() == owner.get())
                                     highlight(*owner.get(), *overlay.get(), key.key, input, ui);
                             } else if (expanded && (key.key == vui::Key::Escape || key.key == vui::Key::Cancel)) {
                                 if (!key.repeat)
                                     overlay.get()->close(owner.get());
                             } else if (expanded && key.key == vui::Key::Enter && owner->highlighted) {
                                 if (!key.repeat)
                                     overlay.get()->choose(overlay->activation, compose::Key(*owner->highlighted));
                             } else {
                                 return;
                             }
                             context.prevent_default();
                             context.stop_propagation();
                         },
                         RoutePhase::Capture),
                     Err(input_error(_e)));
            auto focus_changed =
                rstd_try(input.on_focus_changed(context.target(),
                                                [owner = owner.downgrade(), overlay = overlay.downgrade(), &input, &ui](const FocusState &state) {
                                                    if (state.has_focus)
                                                        return;
                                                    auto control = owner.upgrade();
                                                    auto host = overlay.upgrade();
                                                    if (control && host && !(*control)->contains_focus(ui, input))
                                                        host->get()->close(control->get());
                                                }),
                         Err(input_error(_e)));
            return Ok(EffectLease([lease = rstd::move(lease), focus_changed = rstd::move(focus_changed), owner = owner.clone(), overlay = overlay.clone()]() mutable {
                overlay.get()->close(owner.get());
                focus_changed.disconnect();
                lease.disconnect();
            }));
        }
    };
    Rc<ComboOverlay> overlay;
    Rc<ComboControl> owner;
    Rc<ComboModel> model;
    TextEdit editor;
    FocusRequester focus;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { overlay.clone(), owner.clone(), editor.clone(), focus });
    }

    auto update(Node &, BehaviorContext &) const -> ComposeResult<empty> {
        publish_model(owner, overlay, model);
        return Ok(empty {});
    }
};

struct ComboGeometry {
    Scalar notch_left {}, notch_right {};
};

struct ComboLayout {
    Rc<ComboGeometry> geometry;
    bool floating, rtl;
    Scalar height;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        constexpr auto reserved = field_inset * 2 + indicator_size;
        const auto text_width = limits.max_width ? Some(max(Scalar(0), *limits.max_width - reserved)) : None<Scalar>();
        const auto value = rstd_try(context.measure_child(usize(0), { text_width, limits.max_height }));
        const auto label = rstd_try(context.measure_child(usize(1), { text_width, limits.max_height }));
        const auto width = max(max(field_min_width, limits.min_width), max(value.width, label.width) + reserved);
        const auto desired_height = max(height, limits.min_height);
        return Ok(Size { min(width, limits.max_width.unwrap_or(width)), min(desired_height, limits.max_height.unwrap_or(desired_height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto start = min(field_inset, size.width / 3);
        const auto available = max(Scalar(0), size.width - 2 * start - indicator_size);
        auto position = [&](usize index, bool float_label) -> Result<Rect, UiError> {
            const auto text = rstd_try(context.desired_child(index));
            const auto width = min(available, text.width);
            const auto x = rtl ? size.width - start - width : start;
            return Ok(Rect { x, ((float_label ? 0 : size.height) - text.height) / 2, width, text.height });
        };
        const auto value = rstd_try(position(usize(0), false));
        const auto label = rstd_try(position(usize(1), floating));
        rstd_try(context.arrange_child(usize(0), value));
        rstd_try(context.arrange_child(usize(1), label));
        const auto left = floating && label.width > 0 ? label.x - field_notch_padding : 0;
        const auto right = floating && label.width > 0 ? label.x + label.width + field_notch_padding : 0;
        if (geometry->notch_left != left || geometry->notch_right != right) {
            *geometry.get() = { left, right };
            context.request_paint();
        }
        return Ok(empty {});
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto combo_text(ref<str> value, TextFormat format, Color color) -> Element {
    format.wrap = TextWrap::None;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    return compose::text(value).format(format).color(color).hit_test_visible(false);
}

auto item_tooltip(Element target, ref<str> tooltip, source_location source) -> Element {
    if (tooltip->is_empty()) return target;
    return tooltip_box(rstd::move(target), TooltipContent {
        [label = String::make(tooltip)](const TooltipScope &) { return plain_tooltip(label.clone()); }
    }, { .passive_hover = true }, source);
}
} // namespace

struct ComboDecoration {
    using Node = ComboDecoration;
    Rc<ComboGeometry> geometry;
    ShapeSpec shape;
    Color outline, arrow;
    Scalar stroke;
    bool rtl;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { geometry.clone(), shape, outline, arrow, stroke, rtl });
    }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = { geometry.clone(), shape, outline, arrow, stroke, rtl };
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        rstd_try(draw_field_outline(paint.canvas(), shape.resolve({ 0, 0, size.width, size.height }, rtl).normalized(), stroke, outline, geometry->notch_left, geometry->notch_right));
        const auto inset = min(field_inset, size.width / 3) + indicator_size / 2;
        const auto x = rtl ? inset : size.width - inset, y = size.height / 2;
        if (size.width >= indicator_size + 2 * field_inset) {
            const PathCommand commands[] { { PathVerb::Move, { x - 4, y - 2 } },
                                           { PathVerb::Line, { x + 4, y - 2 } },
                                           { PathVerb::Line, { x, y + 2 } },
                                           { PathVerb::Close } };
            const auto marker = rstd_try(Path::create(slice<PathCommand>::from_array(commands)), Err(UiError::InvalidValue));
            paint.canvas().fill_path(marker, arrow);
        }
        return context.draw_content();
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::DrawModifier, vui::material3::ComboDecoration>
    : ImplBase<vui::material3::ComboDecoration> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
}

namespace vui::material3 {
namespace {
struct ComboMenuKeys {
    using Node = ComboMenuKeys;
    Rc<Vec<NodeRef>> rows;
    Weak<ComboControl> control;
    Weak<ComboOverlay> overlay;
    Serial generation;

    auto create() const -> ComposeResult<Node> {
        return Ok(Node { rows.clone(), control, overlay, generation });
    }

    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state.rows = rows.clone();
        return Ok(empty {});
    }

    auto attach(BehaviorContext &context, Weak<Node> weak) -> ComposeResult<EffectLease> {
        auto lease = context.document().bindings().make();
        auto &input = context.session().input();
        rstd_try(input.on(
                     context.target(),
                     EventType::PointerDown,
                     lease.guard(),
                     [control = control, &input, &ui = context.document()](EventContext &context, const RoutedEvent &) {
                         // Menu items do not take focus on press. Keep the popup alive until the item activates.
                         if (auto owner = control.upgrade(); owner && (*owner)->contains_focus(ui, input))
                             context.retain_focus_on_pointer_press();
                     },
                     RoutePhase::Capture),
                 Err(input_error(_e)));
        rstd_try(input.on(context.target(), EventType::KeyDown, lease.guard(), [weak, &input](EventContext &context, const RoutedEvent &event) {
            if (context.default_prevented() || !navigation_key(event.input))
                return;
            auto live = weak.upgrade();
            if (!live)
                return;
            const auto &rows = live->get()->rows;
            Option<usize> focused;
            for (usize i {}; i < rows->len(); ++i) {
                const auto id = (*rows)[i].id();
                if (id.is_ok() && input.focused() == Some(UiId(*id))) {
                    focused = Some(usize(i));
                    break;
                }
            }
            const auto next = next_index(event.input.key, focused, rows->len(), [&](usize i) {
                return (*rows)[i].id().is_ok();
            });
            context.prevent_default();
            context.stop_propagation();
            if (next)
                (void)input.request_focus(Some(UiId((*rows)[*next].id().unwrap())));
        },
                          RoutePhase::Capture),
                 Err(input_error(_e)));
        auto focus = rstd_try(input.on_focus_changed(context.target(),
                                                     [control = control, overlay = overlay, generation = generation, &input, &ui = context.document()](const FocusState &state) {
                                                         auto owner = control.upgrade();
                                                         if (state.has_focus || !owner || owner->get()->contains_focus(ui, input))
                                                             return;
                                                         if (auto host = overlay.upgrade())
                                                             host->get()->close_activation(generation);
                                                     }),
                              Err(input_error(_e)));
        return Ok(EffectLease([lease = rstd::move(lease), focus = rstd::move(focus)]() mutable {
            focus.disconnect();
            lease.disconnect();
        }));
    }
};

auto check_icon() -> ButtonSlot {
    return ButtonSlot { [](const ButtonContentScope &scope) {
        static constexpr PathCommand check[] { { PathVerb::Move, { 9.55, 18 } }, { PathVerb::Line, { 3.85, 12.3 } }, { PathVerb::Line, { 5.275, 10.875 } }, { PathVerb::Line, { 9.55, 15.15 } }, { PathVerb::Line, { 18.725, 5.975 } }, { PathVerb::Line, { 20.15, 7.4 } }, { PathVerb::Close } };
        static constexpr IconPathSegment segments[] { { 0, slice<PathCommand>::from_array(check), {} } };
        return symbol(VectorIcon { slice<IconPathSegment>::from_array(segments) }, scope.icon_size, scope.color).unwrap();
    } };
}

[[vui::compose]]
auto combo_menu(Rc<ComboOverlay> overlay, Rc<ComboControl> control, bool expanded, source_location source) -> Element {
    const auto &model = *control->model;
    const auto generation = overlay->activation;
    const auto rtl = model.options.right_to_left;
    const auto current = model.index();
    if (model.editable && model.items.is_empty())
        return fragment();
    const auto theme = require(current_theme(), source);
    Vec<Element> entries;
    Vec<NodeRef> enabled;
    Vec<ComboRowTarget> targets;
    Option<NodeRef> chosen;
    for (usize i {}; i < model.items.len(); ++i) {
        const auto &item = model.items[i];
        auto group = compose::group(item.key);
        auto row = compose::node();
        const auto selected = current == Some(usize(i));
        if (item.enabled) {
            enabled.push(NodeRef(row));
            if (model.editable)
                targets.push({ compose::Key(item.key), row });
            if (selected)
                chosen = Some(NodeRef(row));
        }
        auto entry = dropdown_menu_item(
                { .label = item.text.clone(), .selected_leading = selected ? Some(check_icon()) : None<ButtonSlot>() },
                ClickAction { [overlay = overlay.downgrade(), generation, key = compose::Key(item.key)] {
                    if (auto live = overlay.upgrade())
                        live->get()->choose(generation, key);
                } },
                { .enabled = item.enabled,
                  .right_to_left = rtl,
                  .selected = Some(bool(selected)),
                  .shape = Some(ShapeSpec::rounded(12)),
                  .selected_shape = Some(ShapeSpec::rounded(12)),
                  .reference = Some(NodeRef(row)),
                  .item_height = Some(Scalar(48)),
                  .highlighted = model.editable && control->highlighted == Some(compose::Key(item.key)) },
                source);
        entries.push(item_tooltip(rstd::move(entry), item.tooltip.as_str(), source).key(item.key));
    }
    if (!chosen && !enabled.is_empty())
        chosen = Some(NodeRef(enabled[usize(0)]));
    auto group = dropdown_menu_group(rstd::move(entries),
                                     { .shape = Some(ShapeSpec::rounded(16)), .inactive_shape = Some(ShapeSpec::rounded(16)), .container_color = Some(Color(theme.colors.surface_container)), .vertical_padding = Some(Scalar(8)) },
                                     source);
    auto menu = compose::node();
    compose::on_commit([control = control.clone(), menu, rows = make_rc<Vec<ComboRowTarget>>(rstd::move(targets))](
                           CommittedContext &) mutable -> ComposeResult<empty> {
        control.get()->menu = menu;
        control.get()->rows = rows.clone();
        return Ok(empty {});
    });
    group = rstd::move(group).reference(menu).behavior(
                                                       ComboMenuKeys { make_rc<Vec<NodeRef>>(rstd::move(enabled)), control.downgrade(), overlay.downgrade(), generation });
    return dropdown_menu(
        expanded,
        control->anchor,
        elements({ rstd::move(group) }),
        Action<void(PopupCloseReason)> { [overlay = overlay.downgrade(), generation](PopupCloseReason) {
            if (auto live = overlay.upgrade())
                live->get()->close_activation(generation);
        } },
        { .offset = { 0, menu_gap },
          .right_to_left = rtl,
          .escape = model.editable ? EscapePolicy::Ignore : EscapePolicy::RequestClose,
          .max_height = model.options.max_popup_height,
          .initial_focus = model.editable ? None<NodeRef>() : rstd::move(chosen),
          .max_width = model.options.max_popup_width,
          .modal = !model.editable,
          .outside_press_anchor_inside = true,
          .input = { .focus = Some(FocusBoundary::Unrestricted), .pointer = Some(PointerBoundary::Unrestricted) },
          .match_anchor_width = true },
        source);
}
} // namespace

auto combo_box_host(Content body, source_location source) -> Element {
    return combo_box_host(rstd::move(body), ComboBoxHostContent { [source](Element panel, Vec<Element> overlays) {
                              return window_popup_host(rstd::move(panel), rstd::move(overlays), source);
                          } },
                          source);
}

auto combo_box_host(Content body, ComboBoxHostContent host, source_location source) -> Element {
    auto revision = compose::state(Serial(0));
    (void)compose::read(revision.value());
    auto overlay = require(remember<Rc<ComboOverlay>>([revision] {
                               return make_rc<ComboOverlay>(revision);
                           }).get(),
                           source)
                       ->clone();
    Vec<Element> layers;
    if (auto control = overlay->active ? overlay->active.clone() : overlay->previous.upgrade().unwrap_or(Rc<ComboControl> {})) {
        auto menu_instance = compose::group(compose::Key { overlay->activation });
        layers.push(combo_menu(overlay.clone(), rstd::move(control), bool(overlay->active), source)
                        .key(compose::Key { overlay->activation }));
    }
    auto panel = provide({ local_combo_host.provides(StableValue { ComboEnvironment { overlay.clone() } }) },
                         rstd::move(body),
                         source);
    return host.compose(compose::Key { "combo-box-owner"_str }, rstd::move(panel), rstd::move(layers), source);
}

auto combo_box(String label, Vec<ComboBoxItem> items, Option<compose::Key> selected, Action<void(compose::Key)> on_selected,
               ComboBoxOptions options, source_location source) -> Element {
    require((!options.max_popup_width || (finite(*options.max_popup_width) && *options.max_popup_width > 0)) &&
                (!options.max_popup_height || (finite(*options.max_popup_height) && *options.max_popup_height > 0)),
            "invalid combo box popup size"_str,
            source);
    auto overlay = compose::read(local_combo_host).value().value.overlay.clone();
    require(bool(overlay), "combo box requires combo_box_host"_str, source);
    const auto theme = require(current_theme(), source);
    auto anchor = compose::node();
    const auto open = compose::state(false);
    const auto focused = compose::state(false);
    const auto hovered = compose::state(false);
    auto owner = require(remember<Rc<ComboControl>>([anchor, open] {
                             return make_rc<ComboControl>(anchor, open);
                         }).get(),
                         source)
                     ->clone();
    auto model = make_rc<ComboModel>(rstd::move(items), rstd::move(selected), rstd::move(on_selected), options);
    const auto index = model->index();
    const auto value = index ? model->items[*index].text.as_str() : ""_str;
    const bool expanded = compose::read(open.value()).value();
    const bool active = options.enabled && (expanded || compose::read(focused.value()).value());
    const bool hot = options.enabled && compose::read(hovered.value()).value();
    const bool floating = options.show_label && (active || !value->is_empty());
    const auto &colors = theme.colors;
    auto opacity = [](Color color, float amount) {
        return color.modulate({ amount, amount, amount, amount });
    };
    const auto outline = !options.enabled ? opacity(colors.on_surface, .12f)
                         : active         ? colors.primary
                         : hot            ? colors.on_surface
                                          : colors.outline;
    const auto foreground = options.enabled ? colors.on_surface : opacity(colors.on_surface, .38f);
    const auto caption = !options.enabled ? foreground : active ? colors.primary
                                                                : colors.on_surface_variant;
    const auto text_format = theme.typography.get(TypographyRole::BodyMedium).format();
    auto caption_format = text_format;
    if (floating) {
        caption_format.size = 11;
        caption_format.line_height = Some(Scalar(16));
    }
    auto geometry = require(remember<Rc<ComboGeometry>>([] {
                                return make_rc<ComboGeometry>();
                            }).get(),
                            source)
                        ->clone();
    const auto height = options.size == TextFieldSize::ExtraSmall ? Scalar(32)
                        : options.size == TextFieldSize::Small ? field_height
                        : options.size == TextFieldSize::Large ? Scalar(64)
                        : options.size == TextFieldSize::ExtraLarge ? Scalar(72) : Scalar(56);
    auto face = element(ComboLayout { geometry.clone(), floating, options.right_to_left, height },
                        elements({ combo_text(value, text_format, foreground),
                                   combo_text(options.show_label ? label.as_str() : ""_str, caption_format, caption) }),
                        source)
                    .style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).hit_test_visible(false).build())
                    .behavior(
                              ComboDecoration { rstd::move(geometry),
                                                theme.shapes.get(tokens::OutlinedTextFieldTokens::ContainerShape),
                                                outline,
                                                foreground,
                                                active ? Scalar(2) : Scalar(1),
                                                options.right_to_left });
    auto element = pressable(rstd::move(face), ClickAction { [overlay = overlay.clone(), owner = owner.clone()]() mutable {
                                 overlay.get()->toggle(owner);
                             } },
                             { .focus_on_press = true, .second_key = vui::Key::Unknown },
                             source)
                       .style(NodeStyleBuilder {}.enabled(options.enabled).build())
                       .reference(anchor);
    element = on_focus_changed(rstd::move(element), FocusChangedAction { [focused](FocusState state) {
                                   (void)focused.set(state.is_focused);
                               } });
    auto description = semantics({ .role = Some(SemanticsRole::ComboBox), .label = Some(rstd::move(label)),
                                   .value = Some(String::make(value)), .expanded = Some(bool(expanded)) });
    auto target = rstd::move(element)
        .behavior(ComboAnchor { rstd::move(overlay), rstd::move(owner), model.clone(), hovered })
        .modifier(compose::Modifier {}.then(rstd::move(description)));
    return index ? item_tooltip(rstd::move(target), model->items[*index].tooltip.as_str(), source)
                 : rstd::move(target);
}

auto editable_combo_box(const TextEdit &editor, String label, Vec<ComboBoxItem> items, Option<compose::Key> selected,
                        Action<void(compose::Key)> on_selected, EditableComboBoxOptions options, source_location source)
    -> Element {
    require(editor.options().single_line, "editable combo box requires a single-line editor"_str, source);
    auto &config = options.combo;
    require((!config.max_popup_width || (finite(*config.max_popup_width) && *config.max_popup_width > 0)) &&
                (!config.max_popup_height || (finite(*config.max_popup_height) && *config.max_popup_height > 0)),
            "invalid combo box popup size"_str,
            source);
    auto overlay = compose::read(local_combo_host).value().value.overlay.clone();
    require(bool(overlay), "editable combo box requires combo_box_host"_str, source);
    const auto anchor = compose::node();
    const auto open = compose::state(false);
    const auto focus = *require(remember<FocusRequester>([] {
                                    return FocusRequester {};
                                }).get(),
                                source);
    auto owner =
        require(remember<Rc<ComboControl>>([anchor, open] {
                    return make_rc<ComboControl>(anchor, open);
                }).get(),
                source)
            ->clone();
    const bool expanded = compose::read(open.value()).value() && !items.is_empty();
    auto model = make_rc<ComboModel>(rstd::move(items), rstd::move(selected), rstd::move(on_selected), config, true);
    auto toggle = ClickAction { [overlay = overlay.clone(), owner = owner.clone(), focus]() mutable {
        (void)focus.request_focus();
        overlay.get()->toggle(owner);
    } };
    auto trailing = TextFieldContent {
        [toggle, expanded, label = options.toggle_label.is_empty() ? label.clone() : rstd::move(options.toggle_label)](
            const TextFieldContentScope &scope) -> Element {
            auto icon = ButtonSlot { [expanded](const ButtonContentScope &face) {
                const auto y = expanded ? Scalar(1) : Scalar(-1);
                const PathCommand commands[] { { PathVerb::Move, { 7, 12 + y * 2 } },
                                               { PathVerb::Line, { 17, 12 + y * 2 } },
                                               { PathVerb::Line, { 12, 12 - y * 3 } },
                                               { PathVerb::Close } };
                const IconPathSegment segments[] { { 0, slice<PathCommand>::from_array(commands), {} } };
                return symbol(VectorIcon { slice<IconPathSegment>::from_array(segments) }, face.icon_size, face.color)
                    .unwrap();
            } };
            auto button = icon_button(label.clone(), rstd::move(icon), toggle, { .enabled = scope.enabled });
            return rstd::move(button).modifier(compose::Modifier {}.then(semantics({ .expanded = Some(bool(expanded)) })));
        }
    };
    auto field = text_field(editor,
                            { .label = config.show_label ? label.clone() : String {},
                              .placeholder = rstd::move(options.placeholder),
                              .trailing = Some(rstd::move(trailing)),
                              .semantic_label = rstd::move(label) },
                            { .variant = options.variant,
                              .enabled = config.enabled,
                              .right_to_left = config.right_to_left,
                              .submitted = rstd::move(options.submitted),
                              .input = { .propagate_escape = true },
                              .focus_requester = Some(FocusRequester(focus)),
                              .size = config.size,
                              .edited = Some(TextFieldEditedAction {
                                  [overlay = overlay.clone(), owner = owner.clone()](const TextEditState &) mutable {
                                      overlay.get()->open(owner);
                                      if (owner->highlighted) {
                                          owner.get()->highlighted = None();
                                          overlay.get()->invalidate();
                                      }
                                  } }) },
                            source);
    return focus_properties(rstd::move(field), { .retain_on_pointer_press_inside = true })
        .reference(anchor)
        .behavior(
            EditableComboAnchor { rstd::move(overlay), rstd::move(owner), rstd::move(model), editor.clone(), focus });
}
} // namespace vui::material3
