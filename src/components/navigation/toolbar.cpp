module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.navigation.toolbar;
import :components.popups.dropdown_menu;
import :components.popups.popup_surface;
import vui.material3.tokens.components;

using namespace rstd::literals;
using namespace rstd::prelude;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::make_rc;

namespace vui::material3 {
namespace {
using namespace tokens;
using namespace tokens::DockedToolbarTokens;

struct ToolbarMenu {
    NodeRef anchor;
    Content entries;
    ClickAction dismiss;
    bool right_to_left;
};

struct ToolbarMenus {
    compose::State<Serial> revision;
    Serial version{}, activation{};
    Rc<ToolbarMenu> active;

    void refresh() { (void)revision.set(++version); }

    void open(Rc<ToolbarMenu> menu) {
        if (active.get() == menu.get())
            return;
        if (active)
            active->dismiss();
        active = rstd::move(menu);
        ++activation;
        refresh();
    }

    void close(const ToolbarMenu *menu) {
        if (active.get() != menu)
            return;
        active = {};
        refresh();
    }
};

struct ToolbarEnvironment {
    Rc<ToolbarMenus> menus;
    auto operator==(const ToolbarEnvironment &other) const -> bool { return menus.get() == other.menus.get(); }
};

const CompositionLocal<StableValue<ToolbarEnvironment>> local_toolbar_host{StableValue{ToolbarEnvironment{}}};

[[vui::compose]]
auto present_overflow(Element row, Rc<ToolbarMenus> menus, NodeRef anchor, Content entries, ClickAction dismiss,
                      bool open, bool rtl) -> Element {
    auto item = require(remember<Rc<ToolbarMenu>>([anchor, entries, dismiss, rtl] {
                            return make_rc<ToolbarMenu>(anchor, entries, dismiss, rtl);
                        }).get())
                    ->clone();
    compose::on_commit([menus = menus.clone(), item = item.clone(), anchor, entries, dismiss, rtl](
                           CommittedContext &) mutable -> ComposeResult<empty> {
        const auto changed = !item->entries.same_instance(entries) || item->right_to_left != rtl;
        *item.get() = ToolbarMenu{anchor, entries, dismiss, rtl};
        if (changed && menus->active.get() == item.get())
            menus.get()->refresh();
        return Ok(empty{});
    });
    compose::effect({compose::Key{Serial(open)}},
                    [open, menus = rstd::move(menus), item = rstd::move(item)]() mutable -> EffectLease {
        if (!open)
            return {};
        menus.get()->open(item.clone());
        return EffectLease([menus = menus.clone(), item = item.clone()]() mutable {
            menus.get()->close(item.get());
        });
    });
    return row;
}

struct ToolbarLayout {
    Insets insets;
    Scalar minimum_cross{}, gap{};
    bool horizontal{}, reverse{}, fill{};
    Option<usize> flexible;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }

    auto size(Scalar main, Scalar cross) const -> Size { return horizontal ? Size{main, cross} : Size{cross, main}; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto outer_main = horizontal ? limits.max_width : limits.max_height;
        const auto outer_cross = horizontal ? limits.max_height : limits.max_width;
        const auto padding_main = horizontal ? insets.left + insets.right : insets.top + insets.bottom;
        const auto padding_cross = horizontal ? insets.top + insets.bottom : insets.left + insets.right;
        const auto limit = [](Option<Scalar> outer, Scalar used) -> Option<Scalar> {
            return outer ? Some(max(Scalar(0), *outer - used)) : None<Scalar>();
        };
        const auto cross_limit = limit(outer_cross, padding_cross);
        const auto count = context.child_count();
        const auto total_spacing = count > usize(1) ? Scalar((count - usize(1)).to_primitive()) * gap : 0;
        Scalar used{}, cross{};
        auto measure_part = [&](usize i) -> Result<empty, UiError> {
            const auto main_limit = limit(outer_main, padding_main + total_spacing + used);
            const auto child =
                rstd_try(context.measure_child(i, horizontal ? LayoutConstraints{main_limit, cross_limit}
                                                             : LayoutConstraints{cross_limit, main_limit}));
            used += horizontal ? child.width : child.height;
            cross = max(cross, horizontal ? child.height : child.width);
            return Ok(empty{});
        };
        for (usize i{}; i < count; ++i)
            if (flexible != Some(usize(i)))
                rstd_try(measure_part(i));
        if (flexible)
            rstd_try(measure_part(*flexible));
        const auto main = fill && outer_main ? *outer_main : used + padding_main + total_spacing;
        return Ok(size(main, max(minimum_cross, cross + padding_cross)));
    }

    auto arrange(LayoutArrangeContext &context, Size extent) -> Result<empty, UiError> {
        const auto cross_start = horizontal ? insets.top : insets.left;
        const auto cross_size =
            horizontal ? extent.height - insets.top - insets.bottom : extent.width - insets.left - insets.right;
        Scalar start = horizontal ? (reverse ? extent.width - insets.right : insets.left) : insets.top;
        for (usize i{}; i < context.child_count(); ++i) {
            const auto desired = rstd_try(context.desired_child(i));
            const auto main = horizontal ? desired.width : desired.height;
            const auto cross = min(max(Scalar(0), cross_size), horizontal ? desired.height : desired.width);
            const auto centered = cross_start + max(Scalar(0), cross_size - cross) / 2;
            if (reverse)
                start -= main;
            rstd_try(context.arrange_child(i, horizontal ? Rect{start, centered, main, cross}
                                                         : Rect{centered, start, cross, main}));
            start += reverse ? -gap : main + gap;
        }
        return Ok(empty{});
    }
};

auto colors(const Theme &theme, ToolbarColor mode) -> ToolbarScope {
    const auto &scheme = theme.colors;
    if (mode == ToolbarColor::Vibrant)
        return {scheme.get(VibrantToolbarTokens::ContainerColor), scheme.get(VibrantToolbarTokens::IconColor),
                scheme.get(FloatingToolbarFabTokens::VibrantContainerColor),
                scheme.get(FloatingToolbarFabTokens::VibrantIconColor)};
    return {scheme.get(StandardToolbarTokens::ContainerColor), scheme.get(StandardToolbarTokens::IconColor),
            scheme.get(FloatingToolbarFabTokens::StandardContainerColor),
            scheme.get(FloatingToolbarFabTokens::StandardIconColor)};
}

auto toolbar(ToolbarSlots slots, ToolbarOptions options, bool floating, source_location source) -> Element {
    if (!options.insets.valid())
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)), source);
    const auto theme = require(current_theme(), source);
    const auto palette = colors(theme, options.color);
    const bool horizontal = !floating || options.orientation == ToolbarOrientation::Horizontal;
    const bool rtl = horizontal && options.right_to_left;
    const bool expanded = !floating || options.expanded;
    const auto append = [&](Vec<Element> &items, const ToolbarContent &content, ref<str> name) {
        const auto key = compose::Key{name};
        items.push(content.compose(key, palette, source).key(key));
    };
    Vec<Element> contents;
    if (expanded && slots.leading)
        append(contents, *slots.leading, "leading"_str);
    Option<usize> main;
    if (expanded || !slots.floating_action) {
        main = Some(contents.len());
        append(contents, slots.content, "content"_str);
    }
    if (expanded && slots.trailing)
        append(contents, *slots.trailing, "trailing"_str);
    const auto spacer = floating ? FloatingToolbarTokens::ContainerLeadingSpace : ContainerLeadingSpace;
    const auto gap = floating ? FloatingToolbarTokens::ContainerBetweenSpace : ContainerMinSpacing;
    const auto shape = theme.shapes.get(floating ? FloatingToolbarTokens::ContainerShape : ContainerShape);
    const auto cross = !floating    ? ContainerHeight
                       : horizontal ? FloatingToolbarTokens::HorizontalContainerHeight
                                    : FloatingToolbarTokens::VerticalContainerWidth;
    const auto inner = horizontal ? Insets{spacer, 0, spacer, 0} : Insets{0, spacer, 0, spacer};
    Vec<Element> parts;
    if (slots.floating_action && options.action_position == ToolbarActionPosition::Start)
        append(parts, *slots.floating_action, "floating-action"_str);
    Option<usize> surface;
    if (!contents.is_empty()) {
        surface = Some(parts.len());
        auto content =
            element(ToolbarLayout{inner, cross, gap, horizontal, rtl, !floating, main}, rstd::move(contents), source)
                .hit_self(false);
        const auto depth = floating ? FloatingToolbarTokens::ContainerElevation : 0;
        auto container = popup_surface(rstd::move(content), shape, palette.container, depth, {}, options.right_to_left)
                             .key(compose::Key{"surface"_str});
        if (!floating)
            container =
                rstd::move(container).style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).hit_self(false).build());
        parts.push(rstd::move(container));
    }
    if (slots.floating_action && options.action_position == ToolbarActionPosition::End)
        append(parts, *slots.floating_action, "floating-action"_str);
    return element(ToolbarLayout{options.insets, 0, FloatingToolbarFabTokens::BetweenSpace, horizontal, rtl, !floating,
                                 surface},
                   rstd::move(parts), source)
        .hit_self(false);
}
}

auto toolbar_host(Content body, source_location source) -> Element {
    auto revision = compose::state<Serial>(0);
    (void)compose::read(revision.value());
    auto menus = require(remember<Rc<ToolbarMenus>>([revision] { return make_rc<ToolbarMenus>(revision); }).get(), source)
                     ->clone();
    Vec<Element> overlays;
    if (menus->active) {
        const auto &item = *menus->active;
        auto group = compose::group(compose::Key{menus->activation});
        overlays.push(dropdown_menu(true, item.anchor, item.entries,
                                     Action<void(PopupCloseReason)>{[dismiss = item.dismiss](PopupCloseReason) {
                                         dismiss();
                                     }}, {.offset = {0, 4}, .right_to_left = item.right_to_left, .max_height = Some(Scalar(320)),
                                           .min_width = Some(Scalar(144)), .max_width = Some(Scalar(280))},
                                     source)
                           .key(compose::Key{menus->activation}));
    }
    auto content = provide({local_toolbar_host.provides(StableValue{ToolbarEnvironment{menus.clone()}})},
                           rstd::move(body), source);
    return window_popup_host(rstd::move(content), rstd::move(overlays), source);
}

auto toolbar_actions(compose::Key key, Vec<ButtonGroupItem> actions, bool right_to_left, source_location source)
    -> Element {
    auto host = compose::read(local_toolbar_host).value().value.menus.clone();
    Option<ButtonGroupOverflowPresentation> popup;
    if (host)
        popup = Some(ButtonGroupOverflowPresentation{
            [host = rstd::move(host), right_to_left] [[vui::compose]] (Element row, NodeRef anchor, Content entries,
                                                                    ClickAction dismiss, bool open) -> Element {
                return present_overflow(rstd::move(row), host.clone(), rstd::move(anchor), rstd::move(entries),
                                        rstd::move(dismiss), open, right_to_left);
            }});
    return button_group(rstd::move(key), rstd::move(actions),
                        {.right_to_left = right_to_left,
                         .gap = Some(Scalar(DockedToolbarTokens::ContainerMinSpacing)),
                         .expanded_ratio = 0,
                         .overflow_presentation = rstd::move(popup)},
                        source);
}

auto docked_toolbar(ToolbarSlots slots, ToolbarOptions options, source_location source) -> Element {
    return toolbar(rstd::move(slots), options, false, source);
}

auto floating_toolbar(ToolbarSlots slots, ToolbarOptions options, source_location source) -> Element {
    return toolbar(rstd::move(slots), options, true, source);
}

auto with_floating_toolbar_scroll(Element content, NodeRef scrolling, TopAppBarScrollState scroll,
                                  Action<void(bool)> expanded, Scalar collapse_distance, source_location source)
    -> Element {
    auto changed = ClickAction{[scroll, expanded] { expanded(scroll.progress().collapsed_fraction < .5); }};
    return with_top_app_bar_scroll(rstd::move(content), rstd::move(scrolling), rstd::move(scroll), rstd::move(changed),
                                   {.behavior = TopAppBarScrollBehavior::EnterAlways,
                                    .collapse_distance = collapse_distance,
                                    .overlap_distance = collapse_distance},
                                   source);
}
}
