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
auto color_patch(Color color, Color background, Scalar width) -> Element {
    auto patch = native(LayoutKind::Leaf).style(NodeStyleBuilder {}.width(width - 24).height(32).radius(8).background(color).horizontal(Alignment::Center).vertical(Alignment::Center).build());
    return compose::Stack { rstd::move(patch) }.style(NodeStyleBuilder {}
                                                          .width(width)
                                                          .height(56)
                                                          .radius(12)
                                                          .background(background)
                                                          .hit_test_visible(false)
                                                          .build());
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto color_picker_page(const Theme &theme, Scalar width) -> Element {
    constexpr Scalar inset = 16, gap = 12;
    const auto picker_width = min(width, Scalar(472));
    const auto well_width = width >= 660 ? width - picker_width - gap : picker_width;
    const auto well_content_width = well_width - 2 * inset;
    const auto patch_width = (well_content_width - 4) / 2;
    auto selection = compose::state(0xb7478fb6_u32);
    const auto value = compose::read(selection.value()).value();
    auto changed = ColorPickerChange { [selection](Argb next) {
        selection.set(next).unwrap();
    } };

    auto picker = panel(color_picker(value, changed, { .max_width = picker_width - 2 * inset }), theme, picker_width, inset);
    auto well = color_well("Edit color"_Str, value, changed);
    auto header = compose::Stack {
        center_in_row(label("Color well"_str, theme, TypographyRole::TitleMedium)),
        rstd::move(well).align_x(Alignment::End).align_y(Alignment::Center),
    }
                      .style(NodeStyleBuilder {}.width(well_content_width).min_height(48).hit_self(false).build());
    const auto ink = color_from_argb(value);
    auto comparison = compose::Row {
        color_patch(ink, color_from_argb(0xfff5f1f7_u32), patch_width),
        color_patch(ink, color_from_argb(0xff292533_u32), patch_width),
    }
                          .gap(4);
    auto sample = panel(compose::Column { rstd::move(header), rstd::move(comparison) }.gap(8), theme, well_width, inset);
    return flow_row(elements({ rstd::move(picker), rstd::move(sample) }), { .column_spacing = gap, .row_spacing = gap })
        .width(width);
}
}
