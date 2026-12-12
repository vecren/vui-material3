export module vui.material3.showcase:pages.inputs.color_picker_page;
import :shared.style;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

namespace showcase {
namespace {
auto picker_trigger(ref<str> title, Element button, const Theme &theme) -> Element {
    return compose::Column {
        label(title, theme, TypographyRole::LabelLarge).align_x(Alignment::Center),
        rstd::move(button).align_x(Alignment::Center),
    }
        .width(110)
        .gap(4);
}

auto picker_sample(ref<str> title, Element picker, const Theme &theme, Scalar width, Scalar padding) -> Element {
    return panel(compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(picker) }.gap(8),
                 theme,
                 width,
                 padding);
}
}

export [[vui::compose]]
auto color_picker_page(const Theme &theme, Scalar width, NodeRef wheel_sample) -> Element {
    constexpr Scalar inset = 16, gap = 12;
    const auto grid_width = min(width, Scalar(472));
    const auto wheel_width = min(width, Scalar(392));
    auto grid_selection = compose::state(0xb7478fb6_u32);
    auto wheel_selection = compose::state(0xdc7152b8_u32);
    const auto grid_color = compose::read(grid_selection);
    const auto wheel_color = compose::read(wheel_selection);
    auto grid_changed = ColorPickerChange { [grid_selection](Argb next) {
        (void)grid_selection.set(next);
    } };
    auto wheel_changed = ColorPickerChange { [wheel_selection](Argb next) {
        (void)wheel_selection.set(next);
    } };

    auto well = color_well({ .title = "Edit color"_Str, .value = grid_color, .on_change = grid_changed });
    auto wheel_button = color_wheel_picker_button(
        { .title = "Pick wheel color"_Str, .value = wheel_color, .on_change = wheel_changed });
    auto triggers = panel(compose::Row { picker_trigger("Color well"_str, rstd::move(well), theme),
                                         picker_trigger("Picker button"_str, rstd::move(wheel_button), theme) }
                              .gap(gap),
                          theme,
                          min(width, Scalar(276)),
                          inset);
    auto palette = picker_sample(
        "Palette"_str,
        color_picker(
            { .value = grid_color, .on_change = grid_changed, .options = { .max_width = grid_width - 2 * inset } }),
        theme,
        grid_width,
        inset);
    auto wheel = picker_sample("Color wheel"_str,
                               color_wheel_picker({ .value = wheel_color, .on_change = wheel_changed }),
                               theme,
                               wheel_width,
                               inset)
                     .reference(wheel_sample);
    auto examples = flow_row(elements({ rstd::move(palette), rstd::move(wheel) }), { .column_spacing = gap, .row_spacing = gap }).width(width);
    return compose::Column { rstd::move(triggers), rstd::move(examples) }.gap(gap);
}
}
