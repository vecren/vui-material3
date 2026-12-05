export module vui.material3:components.inputs.combo_box;
import :styles.theme;

using namespace rstd::prelude;

export namespace vui::material3 {
struct ComboBoxItem {
    compose::Key key;
    String text;
    bool enabled{true};
};

struct ComboBoxOptions {
    bool enabled{true}, right_to_left{};
    Option<Scalar> max_popup_width;
    Option<Scalar> max_popup_height;
    bool show_label{true};
};

using ComboBoxHostContent = compose::ContentFor<compose::Element, Vec<compose::Element>>;

// Place the host outside scrolling content and within the modal pane containing the fields.
[[vui::compose]]
auto combo_box_host(compose::Content body, source_location source = source_location::current()) -> compose::Element;
// Use the body's modal owner to mount the menu layers in its popup coordinates.
[[vui::compose]]
auto combo_box_host(compose::Content body, ComboBoxHostContent host,
                    source_location source = source_location::current()) -> compose::Element;

// Selection is controlled by the caller; keys must be unique within the list.
[[vui::compose]]
auto combo_box(String label, Vec<ComboBoxItem> items, Option<compose::Key> selected,
               compose::Action<void(compose::Key)> on_selected, ComboBoxOptions options = {},
               source_location source = source_location::current()) -> compose::Element;
}

export template <>
struct rstd::Impl<rstd::clone::Clone, vui::material3::ComboBoxItem>
    : rstd::DefaultInImpl<rstd::clone::Clone, vui::material3::ComboBoxItem> {
    auto clone() const -> vui::material3::ComboBoxItem {
        const auto &item = this->self();
        return {vui::compose::Key(item.key), item.text.clone(), item.enabled};
    }
};
