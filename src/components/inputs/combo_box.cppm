export module vui.material3:components.inputs.combo_box;
import :styles.theme;
import :components.inputs.text_field;

using namespace rstd::prelude;

export namespace vui::material3 {
struct ComboBoxItem {
    compose::Key key;
    String text;
    bool enabled { true };
    String tooltip;
};

struct ComboBoxOptions {
    bool enabled { true }, right_to_left {};
    Option<Scalar> max_popup_width;
    Option<Scalar> max_popup_height;
    bool show_label { true };
    TextFieldSize size { TextFieldSize::Small };
};

}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::ComboBoxItem>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::ComboBoxItem> {
    auto clone() const -> vui::material3::ComboBoxItem {
        const auto &item = this->self();
        return { vui::compose::Key(item.key), item.text.clone(), item.enabled, item.tooltip.clone() };
    }
};

export namespace vui::material3 {
using ComboBoxHostContent = compose::ContentFor<compose::Element, Vec<compose::Element>>;

struct ComboBoxHostArgs {
    compose::Content content;
    compose::OptionalContentFor<compose::Element, Vec<compose::Element>> host;
    friend auto operator==(const ComboBoxHostArgs &, const ComboBoxHostArgs &) -> bool = default;
};

struct [[pmacro::derive("rstd::Clone")]] ComboBoxArgs {
    String label;
    Vec<ComboBoxItem> items;
    Option<compose::Key> selected;
    compose::Action<void(compose::Key)> on_selected;
    bool enabled { true }, right_to_left {};
    Option<Scalar> max_popup_width, max_popup_height;
    bool show_label { true };
    TextFieldSize size { TextFieldSize::Small };
};

struct [[pmacro::derive("rstd::Clone")]] EditableComboBoxArgs {
    TextEdit editor;
    String label;
    Vec<ComboBoxItem> items;
    Option<compose::Key> selected;
    compose::Action<void(compose::Key)> on_selected;
    ComboBoxOptions combo;
    String placeholder, toggle_label;
    TextFieldVariant variant { TextFieldVariant::Outlined };
    compose::OptionalAction<void(const TextEditState &)> on_submit;
};

// Keep the host outside scrolling content, in the modal pane that owns the fields.
[[vui::compose]]
auto combo_box_host(ComboBoxHostArgs args) -> compose::Element;

// The caller controls selection and supplies unique keys.
[[vui::compose]]
auto combo_box(ComboBoxArgs args) -> compose::Element;
[[vui::compose]]
auto editable_combo_box(EditableComboBoxArgs args) -> compose::Element;
}

export template <>
inline constexpr bool vui::compose::compiler::input_stable<vui::material3::ComboBoxHostArgs> = true;

export extern template struct vui::compose::compiler::NamedCall<&vui::material3::combo_box>;
