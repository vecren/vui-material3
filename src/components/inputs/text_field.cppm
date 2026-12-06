module;
#include <rstd/enum.hpp>

export module vui.material3:components.inputs.text_field;
import :components.options;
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

struct TextFieldSlots {
    String label, placeholder, prefix, suffix, supporting, error;
    Option<TextFieldContent> leading, trailing;
    // Nonempty text overrides the editor's accessible label without adding visual content.
    String semantic_label;

    auto clone() const -> TextFieldSlots {
        return { label.clone(),
                 placeholder.clone(),
                 prefix.clone(),
                 suffix.clone(),
                 supporting.clone(),
                 error.clone(),
                 leading ? Some(TextFieldContent(*leading)) : None<TextFieldContent>(),
                 trailing ? Some(TextFieldContent(*trailing)) : None<TextFieldContent>(),
                 semantic_label.clone() };
    }
};

struct TextFieldInputOptions {
    // Secure input requires a single-line TextEdit.
    bool secure {};
    // Let ancestors handle Escape when no IME composition is active.
    bool propagate_escape {};
    TextObfuscationMode obfuscation { TextObfuscationMode::Hidden };
};

struct [[pmacro::derive("rstd::Clone")]] TextFieldOptions {
    TextFieldVariant variant { TextFieldVariant::Filled };
    bool enabled { true }, read_only {}, right_to_left {}, is_error {};
    Index min_lines { 1 }, max_lines { 1 }, counter_limit {};
    TextInputAction input_action {};
    // Submits committed text from an editable single-line model.
    Option<compose::TextFieldSubmitAction> submitted;
    TextFieldInputOptions input;
    // When set, attaches this requester to the native editor instead of the local one.
    Option<compose::FocusRequester> focus_requester;
    TextFieldSize size { TextFieldSize::Medium };
    Option<compose::TextFieldEditedAction> edited;
};

struct TextFieldRequired {
    const TextEdit &model;
};

class TextFieldArg {
    RSTD_ENUM(TextFieldArg,
              (Label, (String value;)), (Placeholder, (String value;)), (Prefix, (String value;)),
              (Suffix, (String value;)), (Supporting, (String value;)), (Error, (String value;)),
              (SemanticLabel, (String value;)),
              (Leading, (TextFieldContent value;)), (Trailing, (TextFieldContent value;)),
              (Variant, (TextFieldVariant value;)), (Size, (TextFieldSize value;)),
              (Enabled, (bool value;)), (ReadOnly, (bool value;)))

    TextFieldArg(option::EnabledArg option) : TextFieldArg(Enabled(option.value)) {}
};

namespace text_field_option {
inline constexpr detail::ValueKeyword<TextFieldArg, String> label { TextFieldArg::Label<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> placeholder { TextFieldArg::Placeholder<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> prefix { TextFieldArg::Prefix<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> suffix { TextFieldArg::Suffix<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> supporting { TextFieldArg::Supporting<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> error { TextFieldArg::Error<String> };
inline constexpr detail::ValueKeyword<TextFieldArg, String> semantic_label { TextFieldArg::SemanticLabel<String> };
inline constexpr detail::SlotKeyword<TextFieldArg, const TextFieldContentScope &> leading {
    TextFieldArg::Leading<TextFieldContent>
};
inline constexpr detail::SlotKeyword<TextFieldArg, const TextFieldContentScope &> trailing {
    TextFieldArg::Trailing<TextFieldContent>
};
inline constexpr detail::ValueKeyword<TextFieldArg, TextFieldVariant> variant { TextFieldArg::Variant<TextFieldVariant> };
inline constexpr detail::ValueKeyword<TextFieldArg, TextFieldSize> size { TextFieldArg::Size<TextFieldSize> };
inline constexpr detail::ValueKeyword<TextFieldArg, bool> read_only { TextFieldArg::ReadOnly<bool> };
}

auto text_field(TextFieldRequired required, rstd::initializer_list<TextFieldArg> arguments = {},
                source_location source = source_location::current()) -> Element;

[[vui::compose]]
auto text_field(const TextEdit &model, TextFieldSlots slots = {}, TextFieldOptions options = {},
                source_location source = source_location::current()) -> Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::TextFieldSlots>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::TextFieldSlots> {
    auto clone() const -> vui::material3::TextFieldSlots { return this->self().clone(); }
};
