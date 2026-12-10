module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.search.search_view;
import :components.search.search_header;
import :components.search.search_input;
import :components.buttons.icon_button;
import :components.options;
import :components.popups.sheet_motion;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;

namespace vui::material3 {
namespace {
namespace Bar = tokens::SearchBarTokens;
namespace View = tokens::SearchViewTokens;

struct NamedSearchViewTag {};

constexpr Scalar minimum_docked_height = 240;
constexpr Scalar maximum_docked_height_ratio = Scalar(2) / 3;
constexpr Scalar divider_height = 1;
constexpr Color transparent { 0, 0, 0, 0 };

auto mix(Scalar start, Scalar end, Scalar fraction) -> Scalar { return start + (end - start) * fraction; }

auto fraction(Scalar progress) -> Scalar { return min(Scalar(1), max(Scalar(0), progress)); }

auto stretch() -> NodeStyleBuilder {
    return NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch);
}

template <class Layout>
struct SearchLayoutNode {
    Layout layout;

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, layout);
        return Ok(node);
    }
};

struct SearchBounds {
    Option<Rect> anchor;
    Shape surface;
};

auto collapsed_bounds(const SearchBounds &bounds, Size space) -> Rect {
    const auto default_width = min(space.width, search_bar_default_width);
    const auto anchor = bounds.anchor ? *bounds.anchor
                                      : Rect { (space.width - default_width) / 2, 0, default_width, Bar::ContainerHeight };
    const auto width = min(anchor.width, space.width);
    const auto height = min(anchor.height, space.height);
    return { min(max(Scalar(0), anchor.x), space.width - width), min(max(Scalar(0), anchor.y), space.height - height), width, height };
}

auto docked_height_limit(Size space, Rect anchor) -> Scalar {
    const auto limit = max(anchor.height, space.height * maximum_docked_height_ratio);
    return min(limit, max(min(minimum_docked_height, limit), space.height - anchor.y));
}

struct SearchStage {
    Rc<SearchBounds> bounds;
    Rc<SheetMotionFrame> motion;
    SearchViewMode mode;
    ShapeSpec shape;
    bool rtl;

    auto full_screen() const -> bool { return mode == SearchViewMode::FullScreen; }

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const Size space { limits.max_width.unwrap_or(max(limits.min_width, search_bar_default_width)),
                           limits.max_height.unwrap_or(max(limits.min_height, minimum_docked_height)) };
        if (full_screen()) {
            rstd_try(context.measure_child(
                usize(),
                { Some(Scalar(space.width)), Some(Scalar(space.height)), space.width, space.height }));
        } else {
            const auto anchor = collapsed_bounds(*bounds, space);
            const auto max_height = docked_height_limit(space, anchor);
            rstd_try(context.measure_child(usize(), { Some(Scalar(anchor.width)), Some(Scalar(max_height)), anchor.width, min(minimum_docked_height, max_height) }));
        }
        return Ok(space);
    }

    auto arrange(LayoutArrangeContext &context, Size space) -> Result<empty, UiError> {
        const auto collapsed = collapsed_bounds(*bounds, space);
        Rect expanded { 0, 0, space.width, space.height };
        if (!full_screen()) {
            const auto desired = rstd_try(context.desired_child(usize()));
            const auto height = min(desired.height, docked_height_limit(space, collapsed));
            expanded = { collapsed.x, min(collapsed.y, space.height - height), collapsed.width, height };
        }
        const auto progress = fraction(motion->value);
        const Rect frame { mix(collapsed.x, expanded.x, progress), mix(collapsed.y, expanded.y, progress), mix(collapsed.width, expanded.width, progress), mix(collapsed.height, expanded.height, progress) };
        const auto radius = min(collapsed.width, collapsed.height) / 2;
        const auto target = shape.resolve(frame, rtl).radii;
        const auto surface =
            Shape::rounded_rect(frame,
                                { mix(radius, target.top_left, progress), mix(radius, target.top_right, progress), mix(radius, target.bottom_right, progress), mix(radius, target.bottom_left, progress) })
                .normalized();
        if (surface != bounds->surface) {
            bounds.get()->surface = surface;
            context.request_paint();
        }
        return context.place_child(usize(), { frame, { frame.width, frame.height }, {} });
    }
};

struct SearchPane {
    Rc<SearchBounds> bounds;
    Rc<SheetMotionFrame> motion;
    Scalar header_height;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        const auto width = limits.max_width.unwrap_or(limits.min_width);
        const auto height = limits.max_height.unwrap_or(header_height);
        const auto header = min(height, header_height);
        const auto body_limit = max(Scalar(0), height - header - divider_height);
        rstd_try(context.measure_child(usize(0), { Some(Scalar(width)), Some(Scalar(header)), width, header }));
        rstd_try(context.measure_child(usize(1), { Some(Scalar(width)), Some(Scalar(divider_height)), width, 0 }));
        const auto results = rstd_try(context.measure_child(usize(2), { Some(Scalar(width)), Some(Scalar(body_limit)) }));
        return Ok(Size { width, max(limits.min_height, min(height, header + divider_height + results.height)) });
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto header = min(size.height, mix(Bar::ContainerHeight, header_height, fraction(motion->value)));
        const auto divider = min(divider_height, size.height - header);
        rstd_try(context.set_clip({ true, Shape::rounded_rect({ 0, 0, size.width, size.height }, bounds->surface.radii) }));
        rstd_try(context.arrange_child(usize(0), { 0, 0, size.width, header }));
        rstd_try(context.arrange_child(usize(1), { 0, header, size.width, divider }));
        return context.arrange_child(usize(2), { 0, header + divider, size.width, size.height - header - divider });
    }
};
} // namespace

struct SearchSurface {
    using Node = SearchSurface;
    Rc<SearchBounds> bounds;
    Color color;
    Scalar shadow;

    auto create() const -> ComposeResult<Node> { return Ok(Node { bounds.clone(), color, shadow }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state.color = color;
        state.shadow = shadow;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &canvas = context.paint().canvas();
        const auto surface = bounds->surface;
        if (!surface.empty()) {
            if (shadow > 0)
                canvas.shadow(surface, { .color = { 0, 0, 0, .24f }, .offset = { 0, shadow }, .sigma = .75 * shadow });
            canvas.fill(surface, color);
        }
        return context.draw_content();
    }
};
} // namespace vui::material3

namespace rstd {
template <>
struct Impl<vui::DrawModifier, vui::material3::SearchSurface> : ImplBase<vui::material3::SearchSurface> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace vui::material3 {
namespace {
[[vui::compose]]
auto search_action(SearchGlyph glyph, String label, Color color, ClickAction action, bool rtl, source_location source)
    -> Element {
    auto icon = ButtonSlot {
        [glyph, color, rtl](const ButtonContentScope &) {
            return search_symbol(glyph, Bar::IconSize, color, rtl);
        }
    };
    return icon_button(rstd::move(label), rstd::move(icon), action, { .right_to_left = rtl }, source);
}

auto search_trailing(Option<Element> clear, Option<Element> custom, bool rtl, source_location source)
    -> Option<Element> {
    if (!custom)
        return clear;
    auto action = custom.unwrap().key(compose::Key { "search-trailing-action"_str });
    Vec<Element> children;
    if (rtl)
        children.push(rstd::move(action));
    if (clear)
        children.push(clear.unwrap().key(compose::Key { "search-clear"_str }));
    if (!rtl)
        children.push(rstd::move(action));
    return Some(compose::Row { rstd::move(children), source }.style(NodeStyleBuilder {}.hit_self(false).build()));
}
} // namespace

auto search_view(SearchViewRequired required, rstd::initializer_list<SearchViewArg> arguments, source_location source)
    -> Element {
    SearchSlots slots;
    SearchViewOptions options;
    compose::Modifier modifier;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate SearchView option"_str, source);
        switch (tag) {
        case SearchViewArg::Tag::Mode:
            options.mode = argument.as_Mode().value;
            break;
        case SearchViewArg::Tag::ShowClear:
            options.show_clear = argument.as_ShowClear().value;
            break;
        case SearchViewArg::Tag::Placeholder:
            slots.placeholder = argument.as_Placeholder().value.clone();
            break;
        case SearchViewArg::Tag::SemanticLabel:
            slots.semantic_label = argument.as_SemanticLabel().value.clone();
            break;
        case SearchViewArg::Tag::Leading:
            slots.leading = Some(SearchSlot(argument.as_Leading().value));
            break;
        case SearchViewArg::Tag::Trailing:
            slots.trailing = Some(SearchSlot(argument.as_Trailing().value));
            break;
        case SearchViewArg::Tag::RightToLeft:
            options.right_to_left = argument.as_RightToLeft().value;
            break;
        case SearchViewArg::Tag::Modifier:
            modifier = argument.as_Modifier().value;
            break;
        }
    }
    return component<NamedSearchViewTag>(
               detail::named_call_identity(source),
               [expanded = required.expanded, anchor = rstd::move(required.anchor), query = required.query.clone(), content = rstd::move(required.content), dismiss = rstd::move(required.on_dismiss), submit = rstd::move(required.on_submit), slots = rstd::move(slots), options, source](CompositionContext &) {
                   return search_view(expanded, anchor, query, content, dismiss, submit, slots.clone(), options, source);
               },
               source)
        .modifier(modifier);
}

auto search_view(bool expanded, const NodeRef &anchor, const TextEdit &query, Content content, ClickAction dismiss,
                 Action<void(ref<str>)> submit, SearchSlots slots, SearchViewOptions options, source_location source)
    -> Element {
    require(query.options().single_line && unsigned(options.mode) <= unsigned(SearchViewMode::Docked),
            "search view requires a single-line query and valid mode"_str,
            source);
    const auto geometry =
        require(remember<Rc<SearchBounds>>([] {
                    return rstd::rc::make_rc<SearchBounds>();
                }).get(),
                source)
            ->clone();
    const auto focus = *require(remember_focus_requester().get(),
                                source);
    return sheet_transition(
        expanded ? 1 : 0,
        true,
        ContentFor<const SheetTransition &> { [anchor, geometry, focus, query = query.clone(), content, dismiss, submit, slots = rstd::move(slots), options, source] [[vui::compose]] (const SheetTransition &transition) -> Element {
            if (!transition.visible)
                return compose::Stack { {}, source }.style(stretch().hit_self(false).build());

            const auto editor = compose::node();
            const auto theme = require(current_theme(), source);
            const bool open = transition.target > 0;
            const bool full = options.mode == SearchViewMode::FullScreen;
            const auto rtl = options.right_to_left;
            const auto changed = compose::read(query.value()).value();
            const auto placeholder = slots.placeholder.is_empty() ? "Search"_str : slots.placeholder.as_str();
            const auto format = theme.typography.get(View::HeaderInputTextFont).format();
            const auto primary = theme.colors.primary;
            auto field =
                search_editor(
                    query,
                    { .appearance = { .format = format,
                                      .text = theme.colors.get(View::HeaderInputTextColor),
                                      .placeholder = theme.colors.get(View::HeaderSupportingTextColor),
                                      .selection = primary.modulate({ .4f, .4f, .4f, .4f }),
                                      .caret = primary,
                                      .composition = primary,
                                      .caret_width = 2,
                                      .caret_blink_rate = 1 },
                      .placeholder = String::make(placeholder),
                      .semantic_label = slots.semantic_label.is_empty() ? "Search"_Str : slots.semantic_label.clone(),
                      .propagate_escape = true,
                      .submitted = Some(Action<void(const TextEditState &)> {
                          [submit](const TextEditState &value) {
                              submit(value.text.text());
                          } }) },
                    focus,
                    true,
                    rtl,
                    source)
                    .reference(editor);
            const auto leading_color = theme.colors.get(View::HeaderLeadingIconColor);
            const auto trailing_color = theme.colors.get(View::HeaderTrailingIconColor);
            auto leading = slots.leading ? slots.leading->compose(compose::Key { "search-leading"_str },
                                                                  { leading_color, Bar::IconSize, open },
                                                                  source)
                                         : search_action(SearchGlyph::Back, "Close search"_Str, leading_color, dismiss, rtl, source);

            Option<Element> clear;
            if (options.show_clear && !changed.display.text()->is_empty()) {
                clear = Some(search_action(SearchGlyph::Clear, "Clear search"_Str, trailing_color, clear_search_query(query, focus), rtl, source));
            }
            Option<Element> trailing;
            if (slots.trailing)
                trailing = Some(slots.trailing->compose(compose::Key { "search-trailing"_str },
                                                        { trailing_color, Bar::IconSize, open },
                                                        source));
            const auto header_height = full ? View::FullScreenHeaderContainerHeight : View::DockedHeaderContainerHeight;
            auto header = search_header(rstd::move(field), Some(rstd::move(leading)), search_trailing(rstd::move(clear), rstd::move(trailing), rtl, source), header_height, rtl, source);
            auto line =
                native(LayoutKind::Leaf)
                    .style(stretch().background(theme.colors.get(View::DividerColor)).hit_test_visible(false).build());
            auto results = compose::Stack { { content.compose(compose::Key { "search-results"_str }, source) }, source }.style(
                stretch().hit_self(false).build());
            auto pane = element(SearchLayoutNode { SearchPane { geometry.clone(), transition.frame.clone(), header_height } },
                                elements({ rstd::move(header), rstd::move(line), rstd::move(results) }),
                                source)
                            .style(stretch().enabled(open).hit_test_visible(open).build());
            pane = with_semantics(rstd::move(pane),
                                  { .role = SemanticsRole::Dialog, .label = "Search"_Str, .exclude_subtree = !open });
            pane = focus_properties(rstd::move(pane), { .retain_on_pointer_press_inside = true });

            const auto shape = theme.shapes.get(full ? View::FullScreenContainerShape : View::DockedContainerShape);
            auto stage = element(SearchLayoutNode { SearchStage { geometry.clone(), transition.frame.clone(), options.mode, shape, rtl } },
                                 elements({ rstd::move(pane) }),
                                 source)
                             .style(stretch().hit_self(false).build())
                             .behavior(
                                 SearchSurface { geometry.clone(), theme.colors.get(View::ContainerColor), full ? Scalar(0) : View::ContainerElevation });
            stage = with_sheet_motion(rstd::move(stage), transition, theme.motion);
            compose::PopupOptions popup_options;
            popup_options.backdrop = transparent;
            popup_options.outside_press = full ? OutsidePressPolicy::Ignore : OutsidePressPolicy::RequestClose;
            if (open)
                popup_options.initial_focus = Some(NodeRef(editor));
            popup_options.placement = Some(PopupPlacement {
                anchor,
                Action<Point(Rect, Rect, Size)> {
                    [bounds = geometry.clone()](Rect anchor_bounds, Rect area, Size) mutable {
                        bounds.get()->anchor = Some(Rect { anchor_bounds.x - area.x, anchor_bounds.y - area.y, anchor_bounds.width, anchor_bounds.height });
                        return Point { area.x, area.y };
                    } } });
            return popup(
                rstd::move(stage),
                [open, dismiss](PopupCloseReason) {
                    if (open)
                        dismiss();
                },
                rstd::move(popup_options),
                source);
        } },
        source);
}
} // namespace vui::material3
