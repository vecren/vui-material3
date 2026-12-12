module vui.material3;
import :components.popups.dropdown_menu_cascade;
import :components.popups.dropdown_menu_input;
import :icons.vector_icons;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
DropdownMenuCascadeItem::DropdownMenuCascadeItem(Serial key, DropdownMenuItemSlots slots, ClickAction selected,
                                                 DropdownMenuItemOptions options)
    : key(key), slots(rstd::move(slots)), options(rstd::move(options)), selected(Some(rstd::move(selected))) {}

DropdownMenuCascadeItem::DropdownMenuCascadeItem(Serial key, DropdownMenuItemSlots slots,
                                                 Vec<DropdownMenuCascadeItem> children, DropdownMenuItemOptions options)
    : key(key), slots(rstd::move(slots)), options(rstd::move(options)), children(rstd::move(children)) {}

DropdownMenuCascadeItem::DropdownMenuCascadeItem(const DropdownMenuCascadeItem &other)
    : key(other.key), slots(rstd::as<rstd::clone::Clone>(other.slots).clone()),
      options(rstd::as<rstd::clone::Clone>(other.options).clone()), selected(other.selected.clone()) {
    for (const auto &child : other.children.as_slice())
        children.push(DropdownMenuCascadeItem(child));
}

namespace {
constexpr PathCommand right_arrow[] {
    { PathVerb::Move, { 10, 7 } }, { PathVerb::Line, { 15, 12 } }, { PathVerb::Line, { 10, 17 } }, { PathVerb::Close }
};
constexpr PathCommand left_arrow[] {
    { PathVerb::Move, { 14, 7 } }, { PathVerb::Line, { 9, 12 } }, { PathVerb::Line, { 14, 17 } }, { PathVerb::Close }
};
constexpr IconPathSegment right_icon[] { { 0, slice<PathCommand>::from_array(right_arrow), {} } };
constexpr IconPathSegment left_icon[] { { 0, slice<PathCommand>::from_array(left_arrow), {} } };

auto submenu_arrow(bool rtl) -> ButtonSlot {
    const VectorIcon icon { rtl ? slice<IconPathSegment>::from_array(left_icon)
                                : slice<IconPathSegment>::from_array(right_icon) };
    return ButtonSlot {
        [icon](const ButtonContentScope &style) {
            return symbol(icon, style.icon_size, style.color).unwrap();
        }
    };
}

struct OpenSubmenu {
    Option<Serial> key;
    bool focus {};
    auto operator==(const OpenSubmenu &) const -> bool = default;
};

struct CascadeTarget {
    NodeRef anchor;
    FocusRequester focus;
};

[[vui::compose]]
auto cascade_level(bool expanded, NodeRef anchor, Vec<DropdownMenuCascadeItem> items,
                   Action<void(PopupCloseReason)> dismiss, DropdownMenuOptions options, Serial hover_delay,
                   bool focus_first, Option<ClickAction> back, source_location source) -> Element {
    const auto open = compose::state(OpenSubmenu {});
    const auto selected = open.get();
    const auto rtl = options.right_to_left;
    const auto forward_key = rtl ? vui::Key::Left : vui::Key::Right;
    const auto back_key = rtl ? vui::Key::Right : vui::Key::Left;
    Vec<Element> rows, overlays;

    for (auto &entry : items) {
        const auto is_submenu = !entry.children.is_empty();
        // The popup retires its row references at the end of its exit animation.
        const auto target =
            compose::remember_ref<CascadeTarget>(compose::Key { entry.key }, EffectKeys { compose::Key { Serial(expanded) } }, [] {
                return CascadeTarget {};
            });
        const auto *links = require(target.get());
        auto &item_options = entry.options;
        item_options.right_to_left = rtl;
        if (!item_options.reference)
            item_options.reference = Some(NodeRef(links->anchor));
        if (!item_options.focus_requester)
            item_options.focus_requester = Some(FocusRequester(links->focus));
        const auto item_anchor = NodeRef(*item_options.reference);
        const auto item_focus = FocusRequester(*item_options.focus_requester);
        if (focus_first && item_options.enabled && !options.initial_focus)
            options.initial_focus = Some(NodeRef(item_anchor));

        const auto key = entry.key;
        const auto enabled = item_options.enabled;
        if (is_submenu && !entry.slots.trailing)
            entry.slots.trailing = submenu_arrow(rtl);
        auto enter = ClickAction { [open, key] {
            (void)open.set({ Some(Serial(key)), true });
        } };
        auto choose = is_submenu       ? ClickAction(enter)
                      : entry.selected ? ClickAction(*entry.selected)
                                       : ClickAction { [] {} };
        auto row = dropdown_menu_item({
            .label = rstd::move(entry.slots.label),
            .on_click = rstd::move(choose),
            .enabled = item_options.enabled,
            .right_to_left = item_options.right_to_left,
            .checked = item_options.checked,
            .selected = item_options.selected,
            .position = item_options.position,
            .shape = item_options.shape,
            .selected_shape = item_options.selected_shape,
            .colors = item_options.colors,
            .reference = rstd::move(item_options.reference),
            .focus_requester = rstd::move(item_options.focus_requester),
            .item_height = item_options.item_height,
            .highlighted = item_options.highlighted,
            .supporting_text = rstd::move(entry.slots.supporting_text),
            .trailing_text = rstd::move(entry.slots.trailing_text),
            .leading = rstd::move(entry.slots.leading),
            .trailing = rstd::move(entry.slots.trailing),
            .selected_leading = rstd::move(entry.slots.selected_leading),
            .content = rstd::move(entry.slots.content),
        });
        row = rstd::move(row).key(compose::Key { key });
        if (enabled) {
            auto hover = ClickAction { [open, key, is_submenu] {
                (void)open.update([key, is_submenu](const OpenSubmenu &previous) {
                    if (!is_submenu)
                        return OpenSubmenu {};
                    if (previous.key == Some(Serial(key)))
                        return previous;
                    return OpenSubmenu { Some(Serial(key)), false };
                });
            } };
            row = dropdown_menu_input(rstd::move(row),
                                      { .hover = rstd::move(hover),
                                        .navigate = is_submenu ? Some(rstd::move(enter)) : None(),
                                        .navigation_key = forward_key,
                                        .hover_delay_ns = hover_delay });
        }
        rows.push(rstd::move(row));

        if (!expanded || !enabled || !is_submenu || selected.key != Some(Serial(key)))
            continue;
        auto close = ClickAction { [open, item_focus] {
            (void)open.set({});
            (void)item_focus.request_focus_when_ready();
        } };
        auto child = Content {
            [items = rstd::move(entry.children), item_anchor, rtl, hover_delay, focus = selected.focus, close, source] {
                DropdownMenuOptions child_options { .right_to_left = rtl,
                                                    .escape = EscapePolicy::Ignore,
                                                    .outside_press = OutsidePressPolicy::Ignore,
                                                    .submenu = true };
                return cascade_level(true, item_anchor, items.clone(), Action<void(PopupCloseReason)> { [](PopupCloseReason) {} }, rstd::move(child_options), hover_delay, focus, Some(ClickAction(close)), source);
            }
        };
        overlays.push(child.compose(compose::Key { key }, source));
    }
    if (selected.key && overlays.is_empty())
        compose::on_commit([open](CommittedContext &) {
            return open.set({});
        });

    auto group = dropdown_menu_group({ .items = rstd::move(rows) });
    if (back)
        group = dropdown_menu_back(rstd::move(group), rstd::move(*back), back_key);
    return dropdown_menu({
        .expanded = expanded,
        .anchor = rstd::move(anchor),
        .on_dismiss_request = rstd::move(dismiss),
        .options = rstd::move(options),
        .overlays = rstd::move(overlays),
        .content = [group] {
            return group;
        },
    });
}
}

auto cascading_dropdown_menu(CascadingDropdownMenuArgs args) -> Element {
    const auto source = compose::compiler::context()->source();
    return cascade_level(args.expanded,
                         rstd::move(args.anchor),
                         rstd::move(args.items),
                         rstd::move(args.on_dismiss_request),
                         rstd::move(args.options.menu),
                         args.options.hover_delay_ns,
                         false,
                         {},
                         source);
}
}
