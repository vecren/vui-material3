module vui.material3;
import :theme;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::move;

namespace vui::material3 {
namespace {
auto rgb(Index red, Index green, Index blue) -> Color {
    return Color::from_srgba8(red, green, blue).unwrap();
}

const CompositionLocal<StableValue<Theme>> local_theme{StableValue{light_theme()}};
}

auto light_theme() -> Theme {
    return {{rgb(255, 248, 252), rgb(32, 26, 35), rgb(103, 80, 164),
             rgb(255, 255, 255), rgb(121, 116, 126), rgb(232, 222, 248)}};
}

auto dark_theme() -> Theme {
    return {{rgb(24, 19, 29), rgb(237, 225, 240), rgb(208, 188, 255),
             rgb(56, 30, 114), rgb(168, 160, 175), rgb(73, 62, 91)}};
}

auto current_theme() -> ComposeResult<Theme> {
    auto theme = read(local_theme);
    if (theme.is_err()) return Err(theme.unwrap_err());
    return Ok(Theme(theme->value().value));
}

auto with_theme(Theme theme, Element content) -> Element {
    return provide({local_theme.provides(StableValue{theme})}, move(content));
}
}
