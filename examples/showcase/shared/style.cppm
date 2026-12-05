export module vui.material3.showcase:shared.style;
export import vui.material3;

using namespace vui;
using namespace vui::compose;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::material3;

export namespace showcase {
enum class Page {
    Components,
    Button,
    SplitButtons,
    SegmentedButtons,
    FloatingActionButtons,
    Dialog,
    Menu,
    Styles,
    Color,
    Elevation,
    Typography,
    Shape,
    Indicators,
    Slider,
    Motion,
    Switch,
    Chips,
    Checkbox,
    RadioButton,
    TopAppBar,
    Tabs,
    Scrollbar,
    Lists,
    Snackbar,
    Tooltip,
    Cards,
    TextFields,
    Search,
    Sheets,
    ScrollFields,
    Carousel,
    SplitView,
    Toolbars,
    Gestures,
    DatePickers,
    TimePickers,
    ColorPicker,
};

constexpr auto page_title(Page page) -> ref<str> {
    switch (page) {
    case Page::Components:
        return "Components"_str;
    case Page::Button:
        return "Button"_str;
    case Page::SplitButtons:
        return "Split button"_str;
    case Page::SplitView:
        return "Split view"_str;
    case Page::SegmentedButtons:
        return "Segmented buttons"_str;
    case Page::FloatingActionButtons:
        return "Floating action buttons"_str;
    case Page::Dialog:
        return "Dialog"_str;
    case Page::Menu:
        return "Menu"_str;
    case Page::Snackbar:
        return "Snackbar"_str;
    case Page::Tooltip:
        return "Tooltip"_str;
    case Page::Cards:
        return "Cards"_str;
    case Page::TextFields:
        return "Text fields"_str;
    case Page::Search:
        return "Search"_str;
    case Page::Sheets:
        return "Sheets"_str;
    case Page::ScrollFields:
        return "Scroll fields"_str;
    case Page::Carousel:
        return "Carousel"_str;
    case Page::Styles:
        return "Styles"_str;
    case Page::Color:
        return "Color"_str;
    case Page::Elevation:
        return "Elevation"_str;
    case Page::Typography:
        return "Typography"_str;
    case Page::Shape:
        return "Shape"_str;
    case Page::Indicators:
        return "Loading & Progress"_str;
    case Page::Slider:
        return "Slider"_str;
    case Page::Scrollbar:
        return "Scrollbar"_str;
    case Page::Motion:
        return "Motion"_str;
    case Page::Switch:
        return "Switch"_str;
    case Page::Chips:
        return "Chips"_str;
    case Page::Checkbox:
        return "Checkbox"_str;
    case Page::RadioButton:
        return "Radio button"_str;
    case Page::TopAppBar:
        return "Top app bar"_str;
    case Page::Toolbars:
        return "Toolbars"_str;
    case Page::Gestures:
        return "Gestures"_str;
    case Page::DatePickers:
        return "Date pickers"_str;
    case Page::TimePickers:
        return "Time pickers"_str;
    case Page::ColorPicker:
        return "Color picker"_str;
    case Page::Tabs:
        return "Tabs"_str;
    case Page::Lists:
        return "Lists"_str;
    }
    return ""_str;
}

auto label(ref<str> value, const Theme &theme, TypographyRole role, Color color) -> Element {
    const auto style = theme.typography.get(role);
    return with_semantics(
        compose::text(value).color(color).format(style.format()).style(NodeStyleBuilder {}.hit_test_visible(false).build()),
        { .role = SemanticsRole::Text, .label = String::make(value) });
}

auto label(ref<str> value, const Theme &theme, TypographyRole role) -> Element {
    return label(value, theme, role, theme.colors.on_surface);
}

auto center_in_row(Element element, Option<Scalar> width = {}) -> Element {
    return compose::Stack { rstd::move(element) }.style(
        NodeStyleBuilder {}.width(width).vertical(Alignment::Center).hit_self(false).build());
}

auto panel(Element content, const Theme &theme, Scalar width, Scalar padding) -> Element {
    return compose::Stack { rstd::move(content) }.style(NodeStyleBuilder {}
                                                            .width(width)
                                                            .padding(padding)
                                                            .radius(24)
                                                            .background(theme.colors.surface_container_lowest)
                                                            .hit_self(false)
                                                            .build());
}
} // namespace showcase
