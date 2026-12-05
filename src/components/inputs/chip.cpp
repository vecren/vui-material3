module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.chip;
import :components.buttons.button_surface;
import :icons.vector_icons;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3 {
namespace {
using namespace tokens;
namespace assist = AssistChipTokens;
namespace filter = FilterChipTokens;
namespace input = InputChipTokens;
namespace suggestion = SuggestionChipTokens;

constexpr Color clear{0, 0, 0, 0};

auto elevated(ChipVariant variant) -> bool {
    return variant == ChipVariant::ElevatedAssist || variant == ChipVariant::ElevatedFilter ||
           variant == ChipVariant::ElevatedSuggestion;
}

auto selectable(ChipVariant variant) -> bool {
    return variant == ChipVariant::Filter || variant == ChipVariant::ElevatedFilter || variant == ChipVariant::Input;
}

auto opacity(Color color, float alpha) -> Color { return color.modulate({alpha, alpha, alpha, alpha}); }

auto elevation(ChipVariant variant, bool selected) -> ButtonElevation {
    if (elevated(variant))
        return {assist::ElevatedContainerElevation, assist::ElevatedPressedContainerElevation,
                assist::ElevatedFocusContainerElevation, assist::ElevatedHoverContainerElevation,
                assist::ElevatedDisabledContainerElevation};
    if (variant == ChipVariant::Filter && selected)
        return {0, filter::FlatSelectedPressedContainerElevation, filter::FlatSelectedFocusContainerElevation,
                filter::FlatSelectedHoverContainerElevation, 0};
    return {};
}

struct ChipRow {
    Scalar leading_gap, trailing_gap;
    bool rtl;

    auto measure(LayoutMeasureContext &context, LayoutConstraints limits) -> Result<Size, UiError> {
        auto available = limits.max_width;
        auto subtract = [&](Scalar width) {
            if (available)
                available = Some(max(Scalar(0), *available - width));
        };
        const auto leading = rstd_try(context.measure_child(usize(0), {available, limits.max_height}));
        subtract(leading.width);
        const auto trailing = rstd_try(context.measure_child(usize(2), {available, limits.max_height}));
        subtract(trailing.width + leading_gap + trailing_gap);
        const auto label = rstd_try(context.measure_child(usize(1), {available, limits.max_height}));
        const auto width = leading.width + leading_gap + label.width + trailing_gap + trailing.width;
        return Ok(Size{min(width, limits.max_width.unwrap_or(width)),
                       max(label.height, max(leading.height, trailing.height))});
    }

    auto arrange(LayoutArrangeContext &context, Size size) -> Result<empty, UiError> {
        const auto leading = rstd_try(context.desired_child(usize(0)));
        const auto label = rstd_try(context.desired_child(usize(1)));
        const auto trailing = rstd_try(context.desired_child(usize(2)));
        const auto left = min(size.width, leading.width);
        const auto right = min(size.width - left, trailing.width);
        const auto start = min(size.width - right, left + leading_gap);
        const auto finish = max(start, size.width - right - trailing_gap);
        auto place = [&](usize index, Scalar x, Scalar width, Scalar height) {
            const auto extent = min(size.height, height);
            return context.arrange_child(index,
                                         {rtl ? size.width - x - width : x, (size.height - extent) / 2, width, extent});
        };
        rstd_try(place(usize(0), 0, left, leading.height));
        rstd_try(place(usize(2), size.width - right, right, trailing.height));
        return place(usize(1), start, min(label.width, finish - start), label.height);
    }

    auto prepare(PrepareContext &context, Option<UiId> previous, NodeStyle style) -> ComposeResult<UiNodeRef> {
        const auto node =
            previous ? context.edit().existing(*previous) : context.edit().create(LayoutKind::Custom, style);
        context.style(node, style);
        context.edit().layout(node, *this);
        return Ok(node);
    }
};

auto empty_slot() -> Element {
    return native(LayoutKind::Leaf).style(NodeStyleBuilder{}.hit_test_visible(false).build());
}

auto decorative(Element element) -> Element { return with_semantics(rstd::move(element), {.exclude_subtree = true}); }

auto chip_icon(const ChipSlot &slot, compose::Key role, const ChipContentScope &scope, bool avatar = false) -> Element {
    auto size = scope.icon_size;
    auto style = NodeStyleBuilder{}.width(size).height(size).hit_test_visible(false);
    if (avatar)
        style.clip(Clip{true, Shape::circle({size / 2, size / 2}, size / 2)})
            .opacity(scope.enabled ? 1 : input::DisabledAvatarOpacity);
    return decorative(compose::Stack{slot.compose(rstd::move(role), scope)}.style(style.build()));
}

auto selection_indicator(const ChipContentScope &scope) -> Element {
    static constexpr PathCommand check[]{{PathVerb::Move, {9.55, 18}},
                                         {PathVerb::Line, {3.85, 12.3}},
                                         {PathVerb::Line, {5.275, 10.875}},
                                         {PathVerb::Line, {9.55, 15.15}},
                                         {PathVerb::Line, {18.725, 5.975}},
                                         {PathVerb::Line, {20.15, 7.4}},
                                         {PathVerb::Close}};
    static constexpr IconPathSegment segments[]{{0, slice<PathCommand>::from_array(check), {}}};
    return decorative(symbol(VectorIcon{slice<IconPathSegment>::from_array(segments)}, scope.icon_size, scope.color)
                          .unwrap());
}

struct CloseMark {
    using State = CloseMark;
    Color color;
    auto create() const -> State { return *this; }
    void update(State &state, BehaviorContext &context) const {
        if (state.color == color)
            return;
        state = *this;
        (void)context.document().invalidate_paint(context.target());
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto size = context.paint().size();
        auto &canvas = context.paint().canvas();
        constexpr Scalar slope = .7071067811865476;
        for (const auto direction : {-slope, slope}) {
            canvas.save();
            canvas.transform({slope, direction, -direction, slope, size.width / 2, size.height / 2});
            canvas.fill(Shape::capsule({-6.5, -.85, 13, 1.7}), color);
            canvas.restore();
        }
        return context.draw_content();
    }
};
} // namespace
} // namespace vui::material3

namespace rstd {
template <> struct Impl<vui::DrawModifier, vui::material3::CloseMark> : ImplBase<vui::material3::CloseMark> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace vui::material3 {
namespace {
auto close_mark(Color color) -> Element {
    constexpr auto size = ChipsTokens::TrailingIconSize;
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}.width(size).height(size).hit_test_visible(false).build())
        .behavior(compose::Key{"chip-close-mark"_str}, CloseMark{color});
}

auto dismiss_button(Element graphic, ChipDismiss dismiss, const Theme &theme, Color color, bool enabled,
                    source_location source) -> Element {
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = color;
    style.disabled_content = color;
    style.container_height = 24;
    style.minimum_width = 24;
    style.minimum_interactive_size = 24;
    style.content_padding = {};
    const auto shape = theme.shapes.get(ChipsTokens::SelectedShape);
    auto button =
        button_surface(rstd::move(graphic), rstd::move(dismiss.clicked), style, {shape, shape}, theme.motion,
                       {.enabled = enabled, .indication = {.focus = ButtonFocusIndication::InsetRing}}, source);
    auto semantics = Button::default_semantics();
    semantics.label = String::make(dismiss.label);
    return with_semantics(rstd::move(button), rstd::move(semantics));
}

auto valid(const ChipStateColors &value) -> bool {
    return value.container.valid() && value.label.valid() && value.leading.valid() && value.trailing.valid() &&
           value.outline.valid();
}

auto make_chip(ChipVariant variant, ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options,
               Option<ChipDismiss> dismiss, source_location source) -> Element {
    const auto theme = vui::compose::require(current_theme());
    const bool input_chip = variant == ChipVariant::Input;
    const bool filter_chip = variant == ChipVariant::Filter || variant == ChipVariant::ElevatedFilter;
    const bool selection_layout = filter_chip && options.show_selection_indicator;
    const bool check = selection_layout && selected;
    const bool avatar = input_chip && slots.avatar;
    const auto leading = check || avatar || slots.leading.is_some();
    const auto trailing = slots.trailing.is_some() || dismiss.is_some();
    const auto fixed_shape = theme.shapes.get(ChipsTokens::PressedShape);
    const auto shapes = options.shapes.unwrap_or(ChipShapes{fixed_shape, fixed_shape, fixed_shape});
    auto colors = options.colors.unwrap_or(chip_colors(theme, variant));
    if (!options.colors && options.shapes && selectable(variant))
        colors.normal.leading = theme.colors.get(ChipsTokens::UnselectedLeadingIconColor);
    const auto &on = selected ? colors.selected : colors.normal;
    const auto &off = selected ? colors.disabled_selected : colors.disabled;
    const auto &active = options.enabled ? on : off;
    const bool compact = options.shapes && selectable(variant);
    Insets padding{8, 0, 8, 0};
    Scalar leading_gap = compact && leading ? 4 : 8;
    Scalar trailing_gap = compact && trailing ? 4 : 8;
    if (input_chip) {
        padding.left = avatar || !leading ? 4 : 8;
        padding.right = trailing ? 8 : 4;
    } else if (selection_layout) {
        padding.left = leading ? 8 : 16;
        padding.right = trailing ? 8 : 16;
        leading_gap = leading ? 8 : 0;
        trailing_gap = trailing ? 8 : 0;
    } else if (filter_chip && !compact) {
        padding.right = 10;
        leading_gap = leading ? 6 : 8;
        trailing_gap = trailing ? 4 : 6;
    }
    padding = options.content_padding.unwrap_or(padding);
    if (options.spacing) {
        leading_gap = !selection_layout || leading ? *options.spacing : 0;
        trailing_gap = !selection_layout || trailing ? *options.spacing : 0;
    }
    auto lift = options.elevation.unwrap_or(elevation(variant, selected));
    for (const auto value : {padding.left, padding.right, padding.top, padding.bottom, leading_gap, trailing_gap,
                             lift.normal, lift.pressed, lift.focused, lift.hovered, lift.disabled,
                             options.minimum_interactive_size.unwrap_or(0), options.spacing.unwrap_or(0)})
        if (!finite(value) || value < 0)
            vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    if (!valid(on) || !valid(off))
        vui::compose::fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    if (options.right_to_left)
        rstd::swap(padding.left, padding.right);

    auto format = theme.typography.get(ChipsTokens::LabelText).format();
    format.wrap = TextWrap::WordOrCharacter;
    format.max_lines = 1;
    format.overflow = TextOverflow::Ellipsis;
    // RTL changes the slot positions independently of the label's text direction.
    const ChipContentScope label_scope{active.label, format, ChipsTokens::LeadingIconSize, selected, options.enabled};
    const ChipContentScope trailing_scope{active.trailing, format, ChipsTokens::TrailingIconSize, selected,
                                          options.enabled};
    const auto leading_size = avatar ? ChipsTokens::AvatarSize : ChipsTokens::LeadingIconSize;
    const ChipContentScope leading_scope{active.leading, format, leading_size, selected, options.enabled};
    auto start = check ? selection_indicator(leading_scope)
                 : leading ? chip_icon(avatar ? *slots.avatar : *slots.leading,
                                       compose::Key{avatar ? "avatar"_str : "icon"_str}, leading_scope, avatar)
                           : empty_slot();
    auto label = slots.content ? compose::Stack{slots.content->compose(compose::Key{"content"_str}, label_scope)}.style(
                                     NodeStyleBuilder{}.hit_self(false).build())
                               : compose::text(slots.label)
                                     .format(format)
                                     .color(active.label)
                                     .style(NodeStyleBuilder{}.hit_test_visible(false).build());
    auto end = slots.trailing ? chip_icon(*slots.trailing, compose::Key{"icon"_str}, trailing_scope)
               : dismiss      ? close_mark(active.trailing)
                              : empty_slot();
    if (dismiss)
        end = dismiss_button(rstd::move(end), rstd::move(dismiss).unwrap(), theme, active.trailing, options.enabled,
                             source);
    auto content =
        element(ChipRow{leading_gap, trailing_gap, options.right_to_left},
                elements({rstd::move(start).key(compose::Key{"leading"_str}),
                          rstd::move(label).key(compose::Key{"label"_str}),
                          rstd::move(end).key(compose::Key{"trailing"_str})}),
                source)
            .style(
                NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Center).hit_self(false).build());

    auto style = button_style(theme, ButtonVariant::Text);
    style.container = on.container;
    style.content = on.label;
    style.outline = on.outline;
    style.disabled_container = off.container;
    style.disabled_content = off.label;
    style.disabled_outline = Some(Color(off.outline));
    style.focus = theme.colors.get(ChipsTokens::FocusedIndicatorColor);
    style.elevation = lift;
    style.content_padding = padding;
    style.minimum_width = 0;
    if (options.minimum_interactive_size)
        style.minimum_interactive_size = *options.minimum_interactive_size;
    style.container_height = ChipsTokens::Height;
    auto semantics = Button::default_semantics();
    semantics.label = String::make(slots.label);
    if (selectable(variant)) {
        semantics.role = SemanticsRole::Checkbox;
        semantics.checked = Some(bool(selected));
    }
    auto chip = button_surface(rstd::move(content), rstd::move(clicked), style,
                               {selected ? shapes.selected : shapes.normal, shapes.pressed}, theme.motion,
                               {.enabled = options.enabled,
                                .interaction_source = rstd::move(options.interaction_source),
                                .indication = {.focus = ButtonFocusIndication::InsetRing},
                                .right_to_left = options.right_to_left},
                               source, true, {}, {}, Alignment::Stretch);
    return with_semantics(rstd::move(chip), rstd::move(semantics));
}
} // namespace

auto chip_colors(const Theme &theme, ChipVariant variant) -> ChipColors {
    const auto &colors = theme.colors;
    const auto raised = elevated(variant);
    const auto assist_variant = variant == ChipVariant::Assist || variant == ChipVariant::ElevatedAssist;
    const auto input_variant = variant == ChipVariant::Input;
    const auto selected_variant = selectable(variant);
    const auto normal_label = colors.get(assist_variant     ? assist::LabelTextColor
                                         : selected_variant ? filter::UnselectedLabelTextColor
                                                            : suggestion::LabelTextColor);
    const auto normal_leading = colors.get(input_variant ? input::UnselectedLeadingIconColor : assist::IconColor);
    const auto normal_trailing = selected_variant ? colors.get(filter::UnselectedTrailingIconColor) : normal_leading;
    const auto fill = raised ? colors.get(assist::ElevatedContainerColor) : clear;
    const auto outline = raised ? clear : colors.get(assist::FlatOutlineColor);
    const auto disabled_label = opacity(colors.get(assist::DisabledLabelTextColor), assist::DisabledLabelTextOpacity);
    const auto disabled_icon = opacity(colors.get(assist::DisabledIconColor), assist::DisabledIconOpacity);
    const auto disabled_outline =
        raised ? clear : opacity(colors.get(assist::FlatDisabledOutlineColor), assist::FlatDisabledOutlineOpacity);
    const auto disabled_fill =
        opacity(colors.get(assist::ElevatedDisabledContainerColor), assist::ElevatedDisabledContainerOpacity);
    const ChipStateColors normal{fill, normal_label, normal_leading, normal_trailing, outline};
    const ChipStateColors disabled{raised ? disabled_fill : clear, disabled_label, disabled_icon, disabled_icon,
                                   disabled_outline};
    if (!selected_variant)
        return {normal, normal, disabled, disabled};
    const ChipStateColors on{
        colors.get(filter::FlatSelectedContainerColor), colors.get(filter::SelectedLabelTextColor),
        colors.get(input_variant ? input::SelectedLeadingIconColor : filter::SelectedLeadingIconColor),
        colors.get(filter::SelectedTrailingIconColor), clear};
    return {normal, on, disabled, {disabled_fill, disabled.label, disabled.leading, disabled.trailing, clear}};
}

auto chip_shapes(const Theme &theme) -> ChipShapes {
    return {theme.shapes.get(ChipsTokens::UnselectedShape), theme.shapes.get(ChipsTokens::SelectedShape),
            theme.shapes.get(ChipsTokens::PressedShape)};
}

auto assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options, source_location source) -> Element {
    return make_chip(ChipVariant::Assist, rstd::move(slots), false, rstd::move(clicked), rstd::move(options), {},
                     source);
}

auto elevated_assist_chip(ChipSlots slots, ClickAction clicked, ChipOptions options, source_location source)
    -> Element {
    return make_chip(ChipVariant::ElevatedAssist, rstd::move(slots), false, rstd::move(clicked), rstd::move(options),
                     {}, source);
}

auto filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options, source_location source)
    -> Element {
    return make_chip(ChipVariant::Filter, rstd::move(slots), selected, rstd::move(clicked), rstd::move(options), {},
                     source);
}

auto elevated_filter_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options,
                          source_location source) -> Element {
    return make_chip(ChipVariant::ElevatedFilter, rstd::move(slots), selected, rstd::move(clicked), rstd::move(options),
                     {}, source);
}

auto input_chip(ChipSlots slots, bool selected, ClickAction clicked, ChipOptions options, Option<ChipDismiss> dismiss,
                source_location source) -> Element {
    return make_chip(ChipVariant::Input, rstd::move(slots), selected, rstd::move(clicked), rstd::move(options),
                     rstd::move(dismiss), source);
}

auto suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options, source_location source) -> Element {
    return make_chip(ChipVariant::Suggestion, rstd::move(slots), false, rstd::move(clicked), rstd::move(options), {},
                     source);
}

auto elevated_suggestion_chip(ChipSlots slots, ClickAction clicked, ChipOptions options, source_location source)
    -> Element {
    return make_chip(ChipVariant::ElevatedSuggestion, rstd::move(slots), false, rstd::move(clicked),
                     rstd::move(options), {}, source);
}
} // namespace vui::material3
