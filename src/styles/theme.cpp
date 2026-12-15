module;
#include <rstd/macro.hpp>

module vui.material3;
import :styles.theme;

using namespace rstd::prelude;
using namespace vui::compose;
using rstd::move;

namespace vui::material3 {
namespace {
const CompositionLocal<StableValue<Theme>> local_theme { StableValue { light_theme() } };
}

auto light_theme() -> Theme { return { light_color_scheme() }; }

auto dark_theme() -> Theme { return { dark_color_scheme() }; }

auto expressive_theme() -> Theme {
    return { .colors = expressive_light_color_scheme(), .motion = MotionScheme::expressive() };
}

auto current_theme() -> Theme { return read(local_theme).value; }

auto with_theme(ThemeArgs args) -> Element {
    if (!finite(args.theme.minimum_interactive_size) || args.theme.minimum_interactive_size < 0)
        fail(ComposeError(ComposeStage::Evaluation, Some(UiError::InvalidValue)));
    return provide({ local_theme.provides(StableValue { move(args.theme) }) }, move(args.content));
}
}

template struct vui::compose::compiler::NamedCall<&vui::material3::current_theme>;
