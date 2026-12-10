module vui.material3;
import :components.inputs.text_field;
import :components.inputs.text_field_layout;
import :components.options;
import vui.material3.tokens.components;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::rc::Rc;

namespace vui::material3 {
namespace {
struct NamedTextField {};
namespace Filled = tokens::FilledTextFieldTokens;
namespace Outlined = tokens::OutlinedTextFieldTokens;

auto field_size(TextFieldSize size) -> Option<TextFieldSizeMetrics> {
    using enum TextFieldSize;
    switch (size) {
    case ExtraSmall:
        return Some(TextFieldSizeMetrics { 40, 12, 4, 12, 18, 8, TypographyRole::BodySmall });
    case Small:
        return Some(TextFieldSizeMetrics { 48, 12, 6, 12, 20, 8, TypographyRole::BodyMedium });
    case Medium:
        return Some(TextFieldSizeMetrics { 56, 16, 8, 12, 24, 16, Filled::InputFont });
    case Large:
        return Some(TextFieldSizeMetrics { 64, 20, 12, 20, 24, 12, Filled::InputFont });
    case ExtraLarge:
        return Some(TextFieldSizeMetrics { 72, 24, 16, 24, 32, 16, Filled::InputFont });
    }
    return None();
}

struct FieldColors {
    Color container, indicator, input, label, hint, leading, trailing, supporting, caret, selection;
    Scalar thickness;
};

auto alpha(Color color, float amount) -> Color { return color.modulate({ amount, amount, amount, amount }); }

auto field_colors(const Theme &theme, const TextFieldOptions &options, bool focused, bool hovered, bool error)
    -> FieldColors {
    const auto &scheme = theme.colors;
    const bool outlined = options.variant == TextFieldVariant::Outlined;
    const auto variant = scheme.on_surface_variant;
    const auto primary = scheme.primary;
    const auto error_accent = hovered && !focused ? scheme.on_error_container : scheme.error;
    const Color transparent { 0, 0, 0, 0 };
    FieldColors result {
        outlined ? transparent : scheme.get(Filled::ContainerColor),
        scheme.get(outlined ? Outlined::OutlineColor : Filled::ActiveIndicatorColor),
        scheme.on_surface,
        variant,
        variant,
        variant,
        variant,
        variant,
        primary,
        alpha(primary, .4f),
        outlined ? Outlined::OutlineWidth : Filled::ActiveIndicatorHeight,
    };
    if (!options.enabled) {
        const auto muted = alpha(scheme.on_surface, Filled::DisabledInputOpacity);
        result.container = outlined ? transparent : alpha(scheme.on_surface, Filled::DisabledContainerOpacity);
        result.indicator = alpha(scheme.on_surface,
                                 outlined ? Outlined::DisabledOutlineOpacity : Filled::DisabledActiveIndicatorOpacity);
        result.input = result.label = result.hint = result.leading = result.trailing = result.supporting = muted;
        return result;
    }
    if (focused)
        result.thickness = Filled::FocusActiveIndicatorHeight;
    if (error) {
        result.indicator = result.label = result.trailing = error_accent;
        result.supporting = result.caret = scheme.error;
    } else if (focused) {
        result.indicator = result.label = primary;
    } else if (hovered) {
        result.indicator = scheme.on_surface;
    }
    return result;
}

auto typography_for(const TypographyStyle &style, bool multiline) -> TextFormat {
    auto format = style.format();
    format.wrap = multiline ? TextWrap::WordOrCharacter : TextWrap::None;
    return format;
}

auto decoration_text(ref<str> value, Color color, const TypographyStyle &typography, bool multiline = false)
    -> Element {
    auto format = typography_for(typography, multiline);
    format.overflow = multiline ? TextOverflow::Clip : TextOverflow::Ellipsis;
    return compose::text(value).format(format).color(color).style(NodeStyleBuilder {}.hit_test_visible(false).build());
}
} // namespace

auto text_field(TextFieldRequired required, rstd::initializer_list<TextFieldArg> arguments, source_location source)
    -> Element {
    TextFieldSlots slots;
    TextFieldOptions options;
    unsigned seen {};
    for (const auto &argument : arguments) {
        const auto tag = argument.tag();
        detail::check_named_option(seen, unsigned(tag), "Duplicate TextField option"_str, source);
        switch (tag) {
        case TextFieldArg::Tag::Label:
            slots.label = argument.as_Label().value.clone();
            break;
        case TextFieldArg::Tag::Placeholder:
            slots.placeholder = argument.as_Placeholder().value.clone();
            break;
        case TextFieldArg::Tag::Prefix:
            slots.prefix = argument.as_Prefix().value.clone();
            break;
        case TextFieldArg::Tag::Suffix:
            slots.suffix = argument.as_Suffix().value.clone();
            break;
        case TextFieldArg::Tag::Supporting:
            slots.supporting = argument.as_Supporting().value.clone();
            break;
        case TextFieldArg::Tag::Error:
            slots.error = argument.as_Error().value.clone();
            break;
        case TextFieldArg::Tag::SemanticLabel:
            slots.semantic_label = argument.as_SemanticLabel().value.clone();
            break;
        case TextFieldArg::Tag::Leading:
            slots.leading = Some(TextFieldContent(argument.as_Leading().value));
            break;
        case TextFieldArg::Tag::Trailing:
            slots.trailing = Some(TextFieldContent(argument.as_Trailing().value));
            break;
        case TextFieldArg::Tag::Variant:
            options.variant = argument.as_Variant().value;
            break;
        case TextFieldArg::Tag::Size:
            options.size = argument.as_Size().value;
            break;
        case TextFieldArg::Tag::Enabled:
            options.enabled = argument.as_Enabled().value;
            break;
        case TextFieldArg::Tag::ReadOnly:
            options.read_only = argument.as_ReadOnly().value;
            break;
        }
    }
    return component<NamedTextField>(
        detail::named_call_identity(source),
        [model = required.model.clone(), slots = rstd::move(slots), options = rstd::move(options), source](CompositionContext &) {
            return text_field(model, slots.clone(), rstd::as<rstd::clone::Clone>(options).clone(), source);
        },
        source);
}

auto text_field(const TextEdit &model, TextFieldSlots slots, TextFieldOptions options, source_location source)
    -> Element {
    require(options.min_lines > 0 && (options.max_lines == 0 || options.max_lines >= options.min_lines),
            "text field line range is invalid"_str,
            source);
    require(unsigned(options.variant) <= unsigned(TextFieldVariant::Outlined), "text field variant is invalid"_str, source);
    const auto size = field_size(options.size);
    require(size.is_some(), "text field size is invalid"_str, source);
    const auto theme = require(current_theme(), source);
    const auto edited = compose::read(model.value()).value();
    const auto focused = compose::state(false);
    const auto hovered = compose::state(false);
    const auto local_focus = compose::remember_focus_requester();
    const auto focus = options.focus_requester ? *options.focus_requester : *require(local_focus.get(), source);
    const auto has_focus = options.enabled && compose::read(focused.value()).value();
    const auto has_hover = options.enabled && compose::read(hovered.value()).value();
    const auto empty_value = edited.display.text()->is_empty();
    const auto has_label = !slots.label.is_empty();
    const auto floating = has_focus || !empty_value;
    const auto affixes = !has_label || floating;
    const auto count = edited.text.graphemes().len() - usize(1);
    const auto error = options.is_error || (options.counter_limit && count > usize(options.counter_limit));
    const auto colors = field_colors(theme, options, has_focus, has_hover, error);
    const auto body = theme.typography.get(size->input_font);
    const auto supporting_style = theme.typography.get(Filled::SupportingFont);
    const bool outlined = options.variant == TextFieldVariant::Outlined;
    const bool multiline = !model.options().single_line;
    const auto max_lines = multiline ? options.max_lines : Index(1);
    const auto support = error && !slots.error.is_empty() ? slots.error.as_str() : slots.supporting.as_str();
    const auto &semantic_label =
        !slots.semantic_label.is_empty() ? slots.semantic_label : (has_label ? slots.label : slots.placeholder);
    auto editor_format = typography_for(body, multiline);
    if (options.right_to_left)
        editor_format.alignment = TextAlignment::Right;

    auto editor = basic_text_field(model,
                                   { .appearance = { .format = editor_format,
                                                     .text = colors.input,
                                                     .placeholder = colors.hint,
                                                     .selection = colors.selection,
                                                     .caret = colors.caret,
                                                     .composition = colors.caret,
                                                     .caret_width = 2,
                                                     .caret_blink_rate = 1 },
                                     .placeholder = affixes ? slots.placeholder.clone() : String {},
                                     .semantic_label = semantic_label.clone(),
                                     .read_only = options.read_only,
                                     .min_lines = multiline ? options.min_lines : Index(1),
                                     .max_lines = max_lines,
                                     .propagate_escape = options.input.propagate_escape,
                                     .input_action = options.input_action,
                                     .submitted = options.submitted.take(),
                                     .edited = options.edited.take(),
                                     .secure = options.input.secure,
                                     .obfuscation = options.input.obfuscation },
                                   source);
    editor = rstd::move(editor).style(NodeStyleBuilder {}.horizontal(Alignment::Stretch).build());
    editor = on_focus_changed(focus_requester(rstd::move(editor), focus),
                              FocusChangedAction { [focused](FocusState state) {
                                  (void)focused.set(state.is_focused);
                              } });

    TextFieldParts parts;
    Vec<Element> children;
    const auto add = [&](TextFieldPart part, Element child) {
        parts.indices[unsigned(part)] = Some(children.len());
        children.push(rstd::move(child).key(compose::Key { Serial(unsigned(part)) }));
    };
    const auto add_text = [&](TextFieldPart part, ref<str> value, Color color, const TypographyStyle &style, bool multiline = false) {
        if (!value->is_empty())
            add(part, decoration_text(value, color, style, multiline));
    };
    add(TextFieldPart::Editor, rstd::move(editor));
    add_text(TextFieldPart::Label, slots.label.as_str(), colors.label, floating ? supporting_style : body);
    if (affixes) {
        add_text(TextFieldPart::Prefix, slots.prefix.as_str(), colors.hint, body);
        add_text(TextFieldPart::Suffix, slots.suffix.as_str(), colors.hint, body);
    }
    if (slots.leading)
        add(TextFieldPart::Leading,
            slots.leading->compose(compose::Key { "text-field-leading"_str },
                                   { colors.leading, options.enabled, size->icon_size },
                                   source));
    if (slots.trailing)
        add(TextFieldPart::Trailing,
            slots.trailing->compose(compose::Key { "text-field-trailing"_str },
                                    { colors.trailing, options.enabled, size->icon_size },
                                    source));
    if (!support->is_empty()) {
        auto caption = decoration_text(support, colors.supporting, supporting_style, true);
        add(TextFieldPart::Supporting,
            with_semantics(rstd::move(caption), { .role = SemanticsRole::Text, .label = String::make(support) }));
    }
    if (options.counter_limit) {
        auto counter = rstd::format("{} / {}", count, options.counter_limit);
        auto caption = decoration_text(counter.as_str(), colors.supporting, supporting_style);
        add(TextFieldPart::Counter,
            with_semantics(rstd::move(caption), { .role = SemanticsRole::Text, .label = rstd::move(counter) }));
    }
    const auto geometry = require(compose::remember<Rc<TextFieldGeometry>>([floating] {
                                      return rstd::rc::make_rc<TextFieldGeometry>(
                                          TextFieldGeometry { .label_progress = floating ? Scalar(1) : Scalar(0) });
                                  }).get(),
                                  source)
                              ->clone();
    return text_field_layout(
        rstd::move(children),
        parts,
        { .variant = options.variant,
          .enabled = options.enabled,
          .right_to_left = options.right_to_left,
          .floating = floating,
          .max_lines = max_lines,
          .shape = theme.shapes.get(outlined ? Outlined::ContainerShape : Filled::ContainerShape),
          .container = colors.container,
          .indicator = colors.indicator,
          .thickness = colors.thickness,
          .label_scale = body.size > 0 && supporting_style.size > 0 ? supporting_style.size / body.size : Scalar(1),
          .label_line_height = has_label ? supporting_style.line_height : Scalar(0),
          .motion = theme.motion.fast_spatial,
          .size = *size },
        geometry,
        focus,
        hovered,
        source);
}
}
