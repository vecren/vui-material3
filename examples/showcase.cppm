export module vui.material3.showcase;
import vui.material3;
import vui.host;
import vectext;
import rstd;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::format;
using rstd::move;
using rstd::ffi::CStr;
using rstd::io::eprintln;
using rstd::io::println;
using vectext::SystemTextService;

namespace m3 = vui::material3;

namespace {
auto text(ref<str> value, Scalar size, Color color, bool bold = false) -> Element {
    return compose::text(value).color(color)
        .format(TextFormatBuilder{}.size(size).bold(bold).build());
}

struct DemoState {
    unsigned apply_count{};
    Scalar brightness{.65}, warmth{.35};
    bool dark{true};
};

struct Panel {};

auto screen(DemoState &state, Composition &composition) -> Element {
    return m3::with_theme(state.dark ? m3::dark_theme() : m3::light_theme(),
        component<Panel>(compose::Key{"settings"_str}, [&](CompositionContext &) -> ComposeResult<Element> {
            auto theme = m3::current_theme().unwrap();
            const auto &colors = theme.colors;
            const auto refresh = [&state, &composition] {
                composition.set_content(screen(state, composition)).unwrap();
            };
            auto count = format("Changes applied  {}", state.apply_count);
            const auto mode_label = state.dark ? "Light theme"_str : "Dark theme"_str;
            const auto preview = state.dark ? m3::light_theme() : m3::dark_theme();
            auto swatch = native(LayoutKind::Leaf)
                .style(NodeStyleBuilder{}.width(14).height(14).radius(7)
                    .background(preview.colors.primary).vertical(Alignment::Center).build());
            auto mode_content = row({move(swatch), text(mode_label, 14, colors.primary, true)})
                .gap(8).style(NodeStyleBuilder{}.hit_test_visible(false).vertical(Alignment::Center).build());
            auto mode = m3::button(move(mode_content),
                m3::ClickAction{[&state, refresh] { state.dark = !state.dark; refresh(); }},
                {.variant = m3::ButtonVariant::Outlined});
            if (mode.is_err()) return Err(mode.unwrap_err());
            auto mode_semantics = Button::default_semantics();
            mode_semantics.label = String::make(mode_label);
            auto apply = m3::button("Apply"_str,
                m3::ClickAction{[&state, refresh] { ++state.apply_count; refresh(); }},
                {.variant = m3::ButtonVariant::Elevated});
            if (apply.is_err()) return Err(apply.unwrap_err());
            auto thumb = native(LayoutKind::Leaf)
                .style(NodeStyleBuilder{}.width(32).height(22).radius(8).background(colors.primary).build());
            auto brightness = m3::slider("Brightness"_str, state.brightness,
                m3::ValueAction{[&state](Scalar value) { state.brightness = value; }},
                {.input = {.step = .05}});
            if (brightness.is_err()) return Err(brightness.unwrap_err());
            auto warmth = m3::slider("Warmth"_str, state.warmth,
                m3::ValueAction{[&state](Scalar value) { state.warmth = value; }},
                {.slots = {.thumb = Some(move(thumb))}});
            if (warmth.is_err()) return Err(warmth.unwrap_err());

            return Ok(column({
                text("Color and light"_str, 36, colors.on_surface, true),
                column({
                    text("Brightness"_str, 16, colors.on_surface, true), brightness.unwrap(),
                    text("Warmth"_str, 16, colors.on_surface, true), warmth.unwrap(),
                }).gap(6),
                row({apply.unwrap(), with_semantics(mode.unwrap(), move(mode_semantics))}).gap(12),
                text(count.as_str(), 14, colors.on_surface),
            }).style(NodeStyleBuilder{}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch)
                .padding(36).gap(26).background(colors.surface).build()));
        }));
}
} // namespace

int main(int argc, char **argv) {
    const bool smoke = argc == 2 && CStr::from_ptr(argv[1]).to_str().unwrap() == "--smoke"_str;
    if (argc != 1 && !smoke) {
        eprintln("usage: showcase [--smoke]");
        return 2;
    }
    Application app;
    auto window = app.open({.title = "Vui Material 3", .width = 540, .height = 500, .validation = false});
    if (window.is_err()) {
        eprintln("open failed stage={} vk={}", unsigned(window.unwrap_err().stage), int(window.unwrap_err().result));
        return 1;
    }
    auto &session = app.session();
    auto &ui = session.document();
    auto fonts = Box<SystemTextService>::make();
    ui.set_text_service(Box<TextService>::from_raw(move(fonts).into_raw().template cast<TextService>())).unwrap();
    session.input().set_navigation([&](EventRouter &router, const InputEvent &event) {
        if (event.type == EventType::KeyDown && event.key == vui::Key::Escape) app.request_close();
        else TabNavigation{}(router, event);
    });
    auto root = ui.create<Stack>().unwrap();
    ui.mount(root).unwrap();
    DemoState state;
    auto composition = Composition::create(session, root).unwrap();
    composition.set_content(screen(state, composition)).unwrap();

    bool rendered{};
    auto hooks = callback_hooks(
        [&](const HostEvents &events) {
            auto size = events.surface.logical_size;
            return ui.set_layout(root, LayoutStyleBuilder{}.width(size.width).height(size.height).build());
        },
        [&](const AdvanceResult &) -> Result<empty, UiError> {
            auto result = composition.last_result();
            if (result && result->is_err()) {
                auto error = result->unwrap_err();
                eprintln("composition failed stage={} operation={}", unsigned(error.stage), error.operation.as_str());
                return Err(error.ui.unwrap_or(UiError::InvalidValue));
            }
            return Ok(empty{});
        },
        [&](const FrameEvent &event) -> Result<empty, UiError> {
            if (event.type == FrameEventType::GpuComplete) {
                rendered = true;
                if (smoke) app.request_close();
            }
            return Ok(empty{});
        },
        [] { return true; });
    auto result = app.run(hooks);
    if (result.is_err()) {
        eprintln("run failed stage={}", unsigned(result.unwrap_err().stage));
        return 1;
    }
    if (smoke && rendered) println("Material 3 showcase presented a frame");
    return smoke && !rendered ? 1 : 0;
}
