export module vui.material3:components.inputs.scroll_field;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;

namespace vui::material3 {
struct ScrollFieldData;
struct ScrollFieldAccess;
}

export namespace vui::material3 {
struct ScrollFieldStatus {
    Index selected_option {}, target_option {};
    bool scrolling {};
    friend auto operator==(const ScrollFieldStatus &, const ScrollFieldStatus &) -> bool = default;
};

class ScrollFieldState {
    rstd::rc::Rc<ScrollFieldData> data_;
    explicit ScrollFieldState(rstd::rc::Rc<ScrollFieldData> data);
    friend struct ScrollFieldAccess;

  public:
    ScrollFieldState(const ScrollFieldState &);
    ScrollFieldState(ScrollFieldState &&) noexcept;
    auto operator=(const ScrollFieldState &) -> ScrollFieldState &;
    auto operator=(ScrollFieldState &&) noexcept -> ScrollFieldState &;
    ~ScrollFieldState();

    static auto create(Index count, Index initial = 0) -> Result<ScrollFieldState, UiError>;
    auto item_count() const -> Index;
    auto status() const -> ScrollFieldStatus;
    auto status_value() const -> state::Value<ScrollFieldStatus>;
    auto scroll_to_option(Index index) const -> Result<empty, UiError>;
    auto animate_scroll_to_option(Index index) const -> Result<empty, UiError>;
};

struct ScrollFieldColors {
    Color container, content, selected_content, disabled_container, disabled_content, disabled_selected_content;
};

struct ScrollFieldOptions {
    Scalar width { 100 }, height { 120 }, item_height { 52 };
    bool enabled { true };
    Option<ScrollFieldColors> colors;
    Option<ShapeSpec> shape;
};

struct ScrollFieldItemScope {
    Index index;
    bool selected, enabled;
    Color color;
    TextFormatValue format;
};
using ScrollFieldItem = ContentFor<const ScrollFieldItemScope &>;

struct [[pmacro::derive("rstd::Clone")]] ScrollFieldSlots {
    Option<ScrollFieldItem> item;
    Option<Action<String(Index)>> describe;
};

auto scroll_field_colors(const Theme &theme) -> ScrollFieldColors;

[[vui::compose]]
auto scroll_field(ScrollFieldState state, String label, ScrollFieldOptions options = {}, ScrollFieldSlots slots = {},
                  source_location source = source_location::current()) -> Element;
}
