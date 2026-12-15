export module vui.material3:components.inputs.text_field;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class TextFieldVariant { Filled,
                              Outlined };
enum class TextFieldSize { Medium,
                           Small,
                           ExtraSmall,
                           Large,
                           ExtraLarge };

struct TextFieldContentScope {
    Color color;
    bool enabled;
    Scalar icon_size { 24 };
    auto operator==(const TextFieldContentScope &) const -> bool = default;
};
using TextFieldContent = ContentFor<const TextFieldContentScope &>;

struct TextFieldInputOptions {
    // Secure input requires a single-line TextEdit.
    bool secure {};
    // Let ancestors handle Escape when no IME composition is active.
    bool propagate_escape {};
    TextObfuscationMode obfuscation { TextObfuscationMode::Hidden };
};

struct [[pmacro::derive("rstd::Clone")]] TextFieldArgs {
    TextEdit model;
    String label, placeholder, prefix, suffix, supporting, error;
    // Overrides the editor's accessible label without adding visual content.
    String semantic_label;
    compose::OptionalAction<void(const TextEditState &)> on_submit, on_edit;
    TextFieldVariant variant { TextFieldVariant::Filled };
    bool enabled { true }, read_only {}, right_to_left {}, is_error {};
    Index min_lines { 1 }, max_lines { 1 }, counter_limit {};
    TextInputAction input_action {};
    TextFieldInputOptions input;
    Option<compose::FocusRequester> focus_requester;
    TextFieldSize size { TextFieldSize::Medium };
    compose::OptionalContentFor<const TextFieldContentScope &> leading, trailing;
};

[[vui::compose]]
auto text_field(TextFieldArgs args) -> compose::Element;
}

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::text_field>;
