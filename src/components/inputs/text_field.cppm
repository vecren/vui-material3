export module vui.material3:components.inputs.text_field;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class TextFieldVariant { Filled, Outlined };

struct TextFieldContentScope {
    Color color;
    bool enabled;
    auto operator==(const TextFieldContentScope &) const -> bool = default;
};
using TextFieldContent = ContentFor<const TextFieldContentScope &>;

struct TextFieldSlots {
    String label, placeholder, prefix, suffix, supporting, error;
    Option<TextFieldContent> leading, trailing;

    auto clone() const -> TextFieldSlots {
        return {label.clone(),
                placeholder.clone(),
                prefix.clone(),
                suffix.clone(),
                supporting.clone(),
                error.clone(),
                leading ? Some(TextFieldContent(*leading)) : None<TextFieldContent>(),
                trailing ? Some(TextFieldContent(*trailing)) : None<TextFieldContent>()};
    }
};

struct TextFieldInputOptions {
    // Secure input requires a single-line TextEdit.
    bool secure{};
};

struct [[pmacro::derive("rstd::Clone")]] TextFieldOptions {
    TextFieldVariant variant{TextFieldVariant::Filled};
    bool enabled{true}, read_only{}, right_to_left{}, is_error{};
    Index min_lines{1}, max_lines{1}, counter_limit{};
    TextInputAction input_action{};
    // Submits committed text from an editable single-line model.
    Option<compose::TextFieldSubmitAction> submitted;
    TextFieldInputOptions input;
};

[[vui::compose]]
auto text_field(const TextEdit &model, TextFieldSlots slots = {}, TextFieldOptions options = {},
                source_location source = source_location::current()) -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::TextFieldSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::TextFieldSlots> {
    auto clone() const -> vui::material3::TextFieldSlots { return this->self().clone(); }
};
