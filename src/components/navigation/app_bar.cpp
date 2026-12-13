module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.app_bar;
import :components.buttons.icon_button;
import :components.buttons.overflow;
import :components.popups.dropdown_menu;
import :components.popups.tooltip_host;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;

namespace vui::material3 {
namespace {
struct AppBarActionsLayout {
    bool vertical, right_to_left;
    Index max_item_count;
    Scalar gap {};
    Rc<Vec<detail::ToolbarItemSize>> toolbar;
    usize shown {};

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node = previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }

    auto main(Size size) const -> Scalar { return vertical ? size.height : size.width; }
    auto cross(Size size) const -> Scalar { return vertical ? size.width : size.height; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints constraints) -> Result<Size, UiError> {
        const auto count = context.child_count() - usize(1);
        const auto loose = LayoutConstraints { constraints.max_width, constraints.max_height };
        const auto available = vertical ? constraints.max_height : constraints.max_width;
        const auto indicator = rstd_try(context.measure_child(count, loose));
        Vec<Size> visible;
        Scalar used {}, breadth {}, weight {};
        usize visited {};
        for (usize i {}; i < count; ++i) {
            const auto last = i + usize(1) == count;
            if (!last && i + usize(1) == usize(max_item_count))
                break;
            auto limits = loose;
            if (toolbar) {
                const auto preferred = (*toolbar)[i].preferred_width;
                limits.min_width = preferred;
                limits.max_width = preferred > 0 ? Some(Scalar(preferred)) : None<Scalar>();
            }
            const auto child = rstd_try(context.measure_child(i, limits));
            ++visited;
            const auto next = used + (i > usize() ? gap : 0) + main(child);
            const auto reserve = last ? 0 : gap + main(indicator);
            if (available && next + reserve > *available)
                break;
            visible.push(Size(child));
            used = next;
            breadth = max(breadth, cross(child));
            if (toolbar)
                weight += (*toolbar)[i].weight;
        }

        if (visible.len() < count) {
            used += main(indicator) + (visible.is_empty() ? 0 : gap);
            breadth = max(breadth, cross(indicator));
        }
        if (!context.measuring_intrinsics()) {
            if (weight > 0) {
                const auto spare = max(Scalar(0), (available ? *available : constraints.min_width) - used);
                for (usize i {}; i < visible.len() && spare > 0; ++i) {
                    const auto extra = spare * ((*toolbar)[i].weight / weight);
                    if (extra == 0)
                        continue;
                    const auto width = visible[i].width + extra;
                    visible[i] = rstd_try(context.measure_child(i, { Some(Scalar(width)), constraints.max_height, width }));
                    breadth = max(breadth, visible[i].height);
                    used += extra;
                }
            }
            // Only the accepted prefix is published. The trigger is separate from the action list.
            rstd_try(context.subcompose_measurements({ constraints, rstd::move(visible) }));
        }
        for (usize i = visited; i < count; ++i) {
            if (context.measuring_intrinsics() && i < shown)
                rstd_try(context.measure_child(i, loose));
            else
                rstd_try(context.skip_hidden_child(i));
        }
        return Ok(vertical ? Size { breadth, used } : Size { used, breadth });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto count = context.child_count() - usize(1);
        Scalar cursor {};
        for (usize i {}; i <= count; ++i) {
            const auto visible = i == count ? shown < count : i < shown;
            if (!visible) {
                rstd_try(context.skip_hidden_child(i));
                continue;
            }
            const auto child = rstd_try(context.desired_child(i));
            const auto start = vertical ? 0 : cursor;
            const auto x = right_to_left ? size.width - start - child.width : start;
            const auto y = vertical ? cursor : toolbar ? (size.height - child.height) / 2
                                                       : 0;
            rstd_try(context.arrange_child(i, { x, y, child.width, child.height }));
            cursor += main(child) + gap;
        }
        return Ok(empty {});
    }
};

[[vui::compose]]
auto with_tooltip(Element button, String label, bool right_to_left) -> Element {
    return tooltip_box({
        .anchor = rstd::move(button),
        .options = { .right_to_left = right_to_left },
        .content = [label = rstd::move(label), right_to_left] {
            return plain_tooltip({ .label = label.clone(), .style = { .right_to_left = right_to_left } });
        },
    });
}

auto item_menu(String label, ClickAction on_click, bool enabled) -> ContentFor<const AppBarMenuItemScope &> {
    return [label = rstd::move(label), on_click, enabled](const AppBarMenuItemScope &scope) {
        return dropdown_menu_item({
            .label = label.clone(),
            .on_click = [on_click, dismiss = scope.dismiss] {
                on_click();
                dismiss();
            },
            .enabled = enabled,
            .right_to_left = scope.right_to_left,
            .position = scope.position,
        });
    };
}

[[vui::compose]]
auto menu_items(const Vec<AppBarItem> &entries, usize first, ClickAction dismiss, bool right_to_left) -> Element {
    Vec<Element> items;
    const auto count = Index((entries.len() - first).to_primitive());
    for (usize i = first; i < entries.len(); ++i) {
        const auto &entry = entries[i];
        auto group = compose::group(entry.key);
        const MenuPosition position { Index((i - first).to_primitive()), count };
        items.push(entry.overflow.compose(entry.key, { dismiss, position, right_to_left }).key(entry.key));
    }
    return dropdown_menu_group({ .items = rstd::move(items) });
}

[[vui::compose]]
auto app_bar(AppBarArgs args, AppBarActionsLayout layout) -> Element {
    const auto trigger_key = compose::Key { "app-bar-overflow"_str };
    const auto count = args.items.len();
    if (args.max_item_count == 0 || count > usize(~Index {}))
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    for (usize i {}; i < count; ++i) {
        if (args.items[i].key == trigger_key)
            fail(ComposeError(ComposeStage::Key));
        for (usize j {}; j < i; ++j)
            if (args.items[i].key == args.items[j].key)
                fail(ComposeError(ComposeStage::Key));
    }

    auto group = compose::group(args.key);
    auto &context = *compose::compiler::context();
    const auto feedback = vui::compose::require(layout_measurements(context, compose::Key { "measurements"_str }));
    const auto &measurement = feedback.measured();
    layout.shown = measurement ? min(measurement->children().len(), count) : count;
    const auto hidden = layout.shown < count;
    auto menu = detail::overflow_menu(context, hidden);
    const auto rtl = args.right_to_left;
    Vec<Element> children;
    for (usize i {}; i < count; ++i) {
        const auto &item = args.items[i];
        auto child = item.content.compose(compose::Key { "content"_str }, { rtl });
        children.push(detail::overflow_item(rstd::move(child), item.key, i < layout.shown));
    }

    auto anchor = compose::node();
    Element trigger;
    if (args.overflow_indicator) {
        trigger = args.overflow_indicator->compose(compose::Key { "trigger"_str }, menu.show);
    } else {
        auto label = rstd::move(args.overflow_label).unwrap_or("More actions"_Str);
        auto button = detail::overflow_button(IconButtonVariant::Standard, label.clone(), menu.expanded ? menu.dismiss : menu.show);
        trigger = with_tooltip(rstd::move(button), rstd::move(label), rtl);
    }
    children.push(detail::overflow_item(rstd::move(trigger), trigger_key, hidden).reference(anchor));
    auto strip = feedback.bind(element(layout, rstd::move(children)).hit_self(false));
    const auto slots = Index(layout.shown.to_primitive() + hidden);
    SemanticsProperties semantics;
    semantics.collection = Some(SemanticsCollection { Some(Index(layout.vertical ? slots : 1)),
                                                      Some(Index(layout.vertical ? 1 : slots)),
                                                      true });
    auto body = with_semantics(rstd::move(strip), rstd::move(semantics)).key(compose::Key { "items"_str });

    return hosted_dropdown_menu({
                                    .expanded = menu.expanded,
                                    .anchor = rstd::move(anchor),
                                    .on_dismiss_request = menu.dismiss,
                                    .options = { .offset = { 0, 4 },
                                                 .right_to_left = rtl,
                                                 .max_height = Some(Scalar(320)),
                                                 .min_width = Some(Scalar(144)),
                                                 .max_width = Some(Scalar(280)) },
                                    .body = rstd::move(body),
                                    .content = [entries = rstd::rc::make_rc<Vec<AppBarItem>>(rstd::move(args.items)),
                                                first = layout.shown,
                                                dismiss = menu.dismiss,
                                                rtl] {
                                        return menu_items(*entries, first, dismiss, rtl);
                                    },
                                })
        .key(rstd::move(args.key));
}
}

auto app_bar_item(compose::Key key, String label, ButtonSlot icon, ClickAction on_click, bool enabled) -> AppBarItem {
    return { rstd::move(key),
             [label = label.clone(), icon, on_click, enabled](const AppBarItemScope &scope) {
                 auto button = icon_button({ .label = label.clone(),
                                             .on_click = on_click,
                                             .enabled = enabled,
                                             .right_to_left = scope.right_to_left,
                                             .content = icon });
                 return with_tooltip(rstd::move(button), label.clone(), scope.right_to_left);
             },
             item_menu(rstd::move(label), on_click, enabled) };
}

auto app_bar_item(compose::Key key, String label, ButtonSlot icon, bool checked, Action<void(bool)> on_change,
                  bool enabled) -> AppBarItem {
    return { rstd::move(key),
             [label = label.clone(), icon, checked, on_change, enabled](const AppBarItemScope &scope) {
                 auto button = icon_toggle_button({ .label = label.clone(),
                                                    .checked = checked,
                                                    .on_change = on_change,
                                                    .enabled = enabled,
                                                    .right_to_left = scope.right_to_left,
                                                    .content = icon });
                 return with_tooltip(rstd::move(button), label.clone(), scope.right_to_left);
             },
             item_menu(rstd::move(label), [checked, on_change] {
                 on_change(!checked);
             },
                       enabled) };
}

auto app_bar_row(AppBarArgs args) -> Element {
    const AppBarActionsLayout layout { false, args.right_to_left, args.max_item_count };
    return app_bar(rstd::move(args), layout);
}

auto app_bar_column(AppBarArgs args) -> Element {
    const AppBarActionsLayout layout { true, args.right_to_left, args.max_item_count };
    return app_bar(rstd::move(args), layout);
}

auto detail::toolbar_row(AppBarArgs args, Vec<ToolbarItemSize> sizes, Scalar gap) -> Element {
    const AppBarActionsLayout layout { false, args.right_to_left, args.max_item_count, gap, rstd::rc::make_rc<Vec<ToolbarItemSize>>(rstd::move(sizes)) };
    return app_bar(rstd::move(args), layout);
}
}
