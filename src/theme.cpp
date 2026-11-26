module vui.material3;
import :theme;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::move;

namespace vui::material3 {
namespace {
const CompositionLocal<StableValue<Theme>> local_theme{StableValue{light_theme()}};
}

auto light_theme() -> Theme {
    return {light_color_scheme()};
}

auto dark_theme() -> Theme {
    return {dark_color_scheme()};
}

auto expressive_theme() -> Theme {
    return {.colors = expressive_light_color_scheme(), .motion = MotionScheme::expressive()};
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
