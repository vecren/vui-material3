module vui.material3;
import :components.inputs.stepper_input;
import :components.buttons.button;
import :icons.vector_icons;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;

namespace vui::material3 {
namespace {
auto parse(ref<str> text, i64 minimum, i64 maximum) -> Option<i64> {
    const auto number = rstd::from_str<i64>(text);
    return number && *number >= minimum && *number <= maximum ? Some(i64(*number)) : None<i64>();
}

auto numeric_edit(ref<str> text) -> bool {
    return text->is_empty() || text == "-"_str || bool(rstd::from_str<i64>(text));
}

[[vui::compose]]
auto step_button(String label, bool increase, bool enabled, Scalar height, ClickAction action, const Theme &theme)
    -> Element {
    const Scalar y = increase ? 1 : -1;
    const PathCommand triangle[] { { PathVerb::Move, { 6, 12 + 3 * y } },
                                   { PathVerb::Line, { 18, 12 + 3 * y } },
                                   { PathVerb::Line, { 12, 12 - 3 * y } },
                                   { PathVerb::Close } };
    const IconPathSegment shape[] { { 0, slice<PathCommand>::from_array(triangle), {} } };
    auto glyph = symbol(VectorIcon { slice<IconPathSegment>::from_array(shape) }, 14, enabled ? theme.colors.on_surface_variant : theme.colors.on_surface.modulate({ .38f, .38f, .38f, .38f })).unwrap();
    auto style = button_style(theme, ButtonVariant::Text);
    style.content_padding = {};
    style.minimum_width = 20;
    style.minimum_interactive_size = 0;
    style.container_height = height;
    return button(rstd::move(glyph), action, { .variant = ButtonVariant::Text, .enabled = enabled, .style = Some(style), .indication = { .focus = ButtonFocusIndication::InsetRing } })
        .modifier(Modifier {}.then(semantics({ .label = Some(rstd::move(label)) })));
}
}

auto stepper_input(i64 value, String label, Action<void(i64)> on_changed,
                   StepperInputOptions options, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto model = remember<TextEdit>([value] {
        return TextEdit::create(rstd::format("{}", value).as_str(),
                                { .max_graphemes = 20, .input_filter = numeric_edit })
            .unwrap();
    });
    const auto &editor = *require(model.get(), source);
    const auto minimum = options.minimum;
    const auto maximum = options.maximum;
    effect(EffectKeys { compose::Key { Serial(value.to_primitive()) } },
           [editor = editor.clone(), value, minimum, maximum]() mutable {
               if (auto state = editor.state(); state && parse(state->text.text(), minimum, maximum) != Some(i64(value)))
                   (void)editor.set_text(rstd::format("{}", value).as_str());
               return EffectLease {};
           });

    auto format = theme.typography.get(TypographyRole::BodySmall).format();
    format.wrap = TextWrap::None;
    format.alignment = TextAlignment::Center;
    auto field = basic_text_field(editor, { .appearance = { .format = format, .text = theme.colors.on_surface, .selection = theme.colors.primary_container, .caret = theme.colors.primary }, .semantic_label = rstd::move(label), .read_only = !options.enabled, .max_lines = 1, .select_all_on_focus = true, .propagate_escape = true, .edited = Some(TextFieldEditedAction { [on_changed, minimum, maximum](const TextEditState &state) {
                                                                                                                                                                                                                                                                                                                                            if (!state.composing)
                                                                                                                                                                                                                                                                                                                                                if (auto number = parse(state.text.text(), minimum, maximum))
                                                                                                                                                                                                                                                                                                                                                    on_changed(*number);
                                                                                                                                                                                                                                                                                                                                        } }) });
    field = on_focus_changed(rstd::move(field), FocusChangedAction { [editor = editor.clone(), value, minimum, maximum](FocusState focus) mutable {
                                 if (auto state = editor.state(); !focus.is_focused && state &&
                                                                  !parse(state->text.text(), minimum, maximum))
                                     (void)editor.set_text(rstd::format("{}", value).as_str());
                             } });
    const auto step = rstd::cmp::max(options.step, i64(1));
    return compose::Row {
        rstd::move(field).width(options.value_width).height(options.height),
        compose::Column {
            step_button(rstd::move(options.increase_label), true, options.enabled && value < maximum, options.height / 2, ClickAction { [on_changed, value, step, maximum] {
                            on_changed(rstd::cmp::min(value.saturating_add(step), maximum));
                        } },
                        theme),
            step_button(rstd::move(options.decrease_label), false, options.enabled && value > minimum, options.height / 2, ClickAction { [on_changed, value, step, minimum] {
                            on_changed(rstd::cmp::max(value.saturating_sub(step), minimum));
                        } },
                        theme),
        },
    }
        .style(NodeStyleBuilder {}.height(options.height).radius(4).background(theme.colors.surface_container_highest).build());
}
}
