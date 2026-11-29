export module vui.material3.showcase:style;
export import vui.material3;

using namespace vui;
using namespace vui::compose;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::material3;

export namespace showcase {
enum class Page {
    Components, Button, SplitButtons, SegmentedButtons, FloatingActionButtons, Dialog, Menu, Styles, Color, Elevation,
    Typography, Shape, Indicators, Slider, Motion, Switch, Chips, Checkbox, RadioButton,
};

auto label(ref<str> value, const Theme &theme, TypographyRole role, Color color) -> Element {
    const auto style = theme.typography.get(role);
    return with_semantics(text(value).color(color).format(style.format())
        .style(NodeStyleBuilder{}.hit_test_visible(false).build()),
        {.role = SemanticsRole::Text, .label = String::make(value)});
}

auto label(ref<str> value, const Theme &theme, TypographyRole role) -> Element {
    return label(value, theme, role, theme.colors.on_surface);
}

auto center_in_row(Element element, Option<Scalar> width = {}) -> Element {
    return stack({rstd::move(element)})
        .style(NodeStyleBuilder{}.width(width).vertical(Alignment::Center).hit_self(false).build());
}

auto panel(Element content, const Theme &theme, Scalar width, Scalar padding) -> Element {
    return stack({rstd::move(content)})
        .style(NodeStyleBuilder{}.width(width).padding(padding).radius(24)
            .background(theme.colors.surface_container_lowest).hit_self(false).build());
}
} // namespace showcase
