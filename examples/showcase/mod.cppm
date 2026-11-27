module;
#include <rstd/macro.hpp>

export module vui.material3.showcase;
import :style;
import :home;
import :button;
import :icons;
import :icon_motion;
import vui.host;
import vectext;

using namespace vui;
using namespace vui::compose;
using namespace vui::host;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace showcase;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::ffi::CStr;
using rstd::io::eprintln;
using rstd::io::println;
using vectext::SystemTextService;

namespace {
constexpr Size initial_size{820, 760};
constexpr Scalar toolbar_height = 68;

struct Showcase {
    Composition &composition;
    Page page{Page::Components};
    Size size{initial_size};
    bool dark{};
    IconModes icon_modes;
    unsigned clicks{};
    ref<str> last_click{""_str};

    void navigate(Page next) {
        if (page == next) return;
        page = next;
        composition.invalidate();
    }

    auto toolbar(const Theme &theme, Scalar width) -> ComposeResult<Element> {
        auto mode = rstd_try(vui::material3::button(dark ? "Light mode"_str : "Dark mode"_str,
            ClickAction{[this] { dark = !dark; composition.invalidate(); }},
            {.variant = ButtonVariant::Text, .indication = {.focus = ButtonFocusIndication::InsetRing}}));
        auto leading = stack({label("Material 3"_str, theme, TypographyRole::TitleMedium)})
            .style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_self(false).build());
        if (page == Page::Button) {
            auto back = rstd_try(vui::material3::button(ButtonSlots{
                .label = "Components"_str,
                .leading = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                    return symbol(symbols::arrow_back(), scope.icon_size, scope.color).unwrap();
                }}),
            }, ClickAction{[this] { navigate(Page::Components); }},
                {.variant = ButtonVariant::Text, .indication = {.focus = ButtonFocusIndication::InsetRing}}));
            leading = stack({rstd::move(back)}).style(NodeStyleBuilder{}.vertical(Alignment::Center).hit_self(false).build());
        }
        return Ok(stack({
            rstd::move(leading),
            stack({rstd::move(mode)}).style(NodeStyleBuilder{}.horizontal(Alignment::End)
                .vertical(Alignment::Center).hit_self(false).build()),
        }).style(NodeStyleBuilder{}.width(width).height(toolbar_height)
            .horizontal(Alignment::Center).hit_self(false).build()));
    }

    auto screen() -> ComposeResult<Element> {
        auto theme = rstd_try(current_theme());
        const Scalar margin = size.width < 560 ? 18 : 28;
        const auto width = min(Scalar(740), max(Scalar(264), size.width - 2 * margin));
        auto bar = rstd_try(toolbar(theme, width));
        auto page_body = page == Page::Components
            ? home(theme, width, ClickAction{[this] { navigate(Page::Button); }})
            : button_page(theme, width, clicks, last_click, icon_modes, Action<void(ref<str>)>{[this](ref<str> name) {
                last_click = name;
                ++clicks;
                composition.invalidate();
            }},
                ClickAction{[this] { icon_modes.favorite = !icon_modes.favorite; composition.invalidate(); }},
                ClickAction{[this] { icon_modes.alternate = !icon_modes.alternate; composition.invalidate(); }});
        auto body = rstd_try(rstd::move(page_body));
        auto content = stack({stack({rstd::move(body)})
            .style(NodeStyleBuilder{}.width(width).horizontal(Alignment::Center).hit_self(false).build())})
            .style(NodeStyleBuilder{}.width(size.width).padding(margin).hit_self(false).build());
        auto scroll = scroll_view(rstd::move(content), {.motion = {.enabled = true}})
            .style(NodeStyleBuilder{}.width(size.width).height(max(Scalar(0), size.height - toolbar_height)).build())
            .key(compose::Key{page == Page::Components ? "components-page"_str : "button-page"_str});
        return Ok(column({rstd::move(bar), rstd::move(scroll)}).style(NodeStyleBuilder{}.width(size.width).height(size.height)
            .background(theme.colors.surface).build()));
    }

    auto content() -> Element {
        return with_theme(dark ? dark_theme() : light_theme(),
            component<Showcase>(compose::Key{"showcase"_str}, [this](CompositionContext &) { return screen(); }));
    }
};

auto activate(UiSession &session, ref<str> label) -> Result<empty, UiError> {
    auto snapshot = session.semantics().snapshot();
    for (const auto &node : snapshot.nodes()) {
        if (node.enabled && node.properties.role == SemanticsRole::Button && node.properties.label.as_str() == label) {
            auto performed = session.semantics().perform(node.id, SemanticsAction::Activate);
            if (performed.is_ok() && performed.unwrap()) return Ok(empty{});
            break;
        }
    }
    eprintln("showcase could not activate {}", label);
    return Err(UiError::InvalidValue);
}

struct IconFrames {
    struct IconDraw {
        RenderId node;
        Transform box;
        float opacity;
    };

    Path favorite_outline = symbols::favorite().path().unwrap();
    Path favorite_filled = symbols::favorite().path(1).unwrap();
    Path search_path = symbols::search().path().unwrap();
    Path home_path = symbols::home().path().unwrap();
    Path settings_path = symbols::settings().path().unwrap();
    Vec<Path> fill_paths;
    Option<IconDraw> favorite;
    Option<Color> favorite_color;
    bool fixed_fill_box{true}, crossfade{}, switched{}, filled{}, search{}, recolored{};

    void observe(const UiFrame &view) {
        Option<IconDraw> home, settings;
        auto plan = view.plan();
        for (Index pass{}; usize(pass) < plan.pass_count(); ++pass) {
            for (const auto &draw : plan.draws(pass)) {
                if (!draw.is_Path()) continue;
                const auto &path = draw.as_Path();
                const auto commands = path.path.commands();
                const IconDraw icon{path.node, path.transform, path.color.a};
                if (!favorite && commands == favorite_outline.commands()) {
                    favorite = Some(IconDraw(icon));
                    favorite_color = Some(Color(path.color));
                }
                if (favorite && favorite->node == icon.node) {
                    fixed_fill_box &= favorite->box == icon.box;
                    recolored |= path.color != *favorite_color;
                    filled |= commands == favorite_filled.commands();
                    bool known{};
                    for (const auto &previous : fill_paths) known |= previous.commands() == commands;
                    if (!known) fill_paths.push(Path(path.path));
                } else if (commands == home_path.commands()) home = Some(IconDraw(icon));
                else if (commands == settings_path.commands()) settings = Some(IconDraw(icon));
                else if (commands == search_path.commands()) search = true;
            }
        }
        if (home && settings) {
            crossfade |= home->node == settings->node && home->box == settings->box && home->opacity > 0 &&
                settings->opacity > 0 && __builtin_fabsf(home->opacity + settings->opacity - 1) < .001f;
        }
        switched |= settings && !home && settings->opacity == 1;
    }

    auto passed() const -> bool {
        return fixed_fill_box && fill_paths.len() >= usize(3) && crossfade && switched && filled && search && recolored;
    }
};

auto verify_icon_pixels() -> bool {
    constexpr SurfaceInfo surface{{128, 32}, 1, 1};
    constexpr Color white{1, 1, 1, 1};
    DisplayListRecorder canvas;
    if (draw_symbol(canvas, symbols::search(), {4, 4}, 24, white).is_err()) return false;
    const auto heart = symbols::favorite();
    for (Index i{}; i < 3; ++i)
        if (draw_symbol(canvas, heart, {Scalar(36 + 32 * i), 4}, 24, white, Scalar(i) / 2).is_err())
            return false;
    auto content = rstd::move(canvas).finish();
    if (content.is_err()) return false;
    RenderScene scene(1);
    TransactionBuilder edit({1, 0, 1, 1});
    const RenderId root{1, 0, 1};
    edit.create(root, {}, rstd::move(content).unwrap());
    edit.root(Some(RenderId(root)));
    if (scene.apply(rstd::move(edit).finish()).is_err()) return false;
    auto plan = FramePlanner{}.build(scene, surface, 1);
    gpu::Renderer renderer;
    if (plan.is_err() || renderer.initialize().is_err() ||
        renderer.prepare(rstd::move(plan).unwrap()).is_err() || renderer.submit().is_err() || renderer.wait().is_err())
        return false;
    auto pixels = renderer.readback();
    if (pixels.is_err() || pixels->width != 128 || pixels->height != 32) return false;
    auto alpha = [&](Index x, Index y) { return unsigned(pixels->rgba[usize((y * pixels->width + x) * 4 + 3)]); };
    unsigned coverage[3]{};
    bool antialias{};
    for (Index i{}; i < 3; ++i) {
        for (Index y = 4; y < 28; ++y) {
            for (Index x = 36 + 32 * i; x < 60 + 32 * i; ++x) {
                const auto value = alpha(x, y);
                coverage[i] += value;
                antialias |= value > 0 && value < 255;
            }
        }
    }
    const auto hole = alpha(13, 13), rim = alpha(13, 8);
    println("Showcase path pixels search hole={} rim={} heart={}/{}/{} aa={}",
        hole, rim, coverage[0], coverage[1], coverage[2], antialias);
    return hole == 0 && rim == 255 && coverage[0] > 0 &&
        coverage[0] < coverage[1] && coverage[1] < coverage[2] && antialias;
}
} // namespace

extern "C++" int main(int argc, char **argv) {
    const bool smoke = argc == 2 && CStr::from_ptr(argv[1]).to_str().unwrap() == "--smoke"_str;
    if (argc != 1 && !smoke) {
        eprintln("usage: showcase [--smoke]");
        return 2;
    }
    if (smoke && !verify_icon_pixels()) {
        eprintln("Showcase vector icon pixels failed validation");
        return 1;
    }

    Application app;
    auto opened = app.open({.title = "Vui Material 3 Showcase", .width = Index(initial_size.width),
        .height = Index(initial_size.height), .validation = false});
    if (opened.is_err()) {
        auto error = opened.unwrap_err();
        eprintln("open failed stage={} vk={}", unsigned(error.stage), int(error.result));
        return 1;
    }
    app.window().set_minimum_size(320, 320).unwrap();
    auto &session = app.session();
    auto &ui = session.document();
    auto fonts = Box<SystemTextService>::make();
    ui.set_text_service(Box<TextService>::from_raw(rstd::move(fonts).into_raw().template cast<TextService>())).unwrap();
    auto root = ui.create<Stack>().unwrap();
    ui.mount(root).unwrap();
    auto composition = Composition::create(session, root).unwrap();
    Showcase showcase{composition};
    composition.set_content([&](CompositionContext &) -> ComposeResult<Element> {
        return Ok(showcase.content());
    }).unwrap();
    session.input().set_navigation([&](EventRouter &router, const InputEvent &event) {
        if (event.type == EventType::KeyDown && event.key == vui::Key::Escape && !event.repeat) {
            if (showcase.page == Page::Button) showcase.navigate(Page::Components);
            else app.request_close();
        } else {
            TabNavigation{}(router, event);
        }
    });

    const ref<str> smoke_actions[]{
        "Button"_str, "Favorite"_str, "Switch icon"_str, "Filled"_str, "Dark mode"_str, "Components"_str,
    };
    constexpr unsigned smoke_action_count = sizeof(smoke_actions) / sizeof(smoke_actions[0]);
    unsigned smoke_step{};
    bool smoke_passed{}, animating{};
    IconFrames icon_frames;
    auto hooks = callback_hooks(
        [&](const HostEvents &events) -> Result<empty, UiError> {
            const auto size = events.surface.logical_size;
            if (size.width > 0 && size.height > 0 && size != showcase.size) {
                showcase.size = size;
                composition.invalidate();
            }
            return ui.set_layout(root, LayoutStyleBuilder{}.width(size.width).height(size.height).build());
        },
        [&](const AdvanceResult &advanced) -> Result<empty, UiError> {
            animating = advanced.animations_active;
            auto result = composition.last_result();
            if (result) rstd_try(rstd::move(*result), [](ComposeError error) {
                eprintln("composition failed stage={} operation={}", unsigned(error.stage), error.operation.as_str());
                return Err(error.ui.unwrap_or(UiError::InvalidValue));
            });
            (void)session.motion().poll_events();
            return Ok(empty{});
        },
        [&](const FrameEvent &event) -> Result<empty, UiError> {
            if (!smoke || event.type != FrameEventType::GpuComplete) return Ok(empty{});
            if (auto view = event.completed_view()) icon_frames.observe(*view);
            if (animating) return Ok(empty{});
            if (smoke_step < smoke_action_count) {
                rstd_try(activate(session, smoke_actions[smoke_step]));
                ++smoke_step;
            } else {
                smoke_passed = showcase.page == Page::Components && showcase.dark && showcase.clicks == 1 &&
                    showcase.icon_modes.favorite && showcase.icon_modes.alternate && icon_frames.passed();
                app.request_close();
            }
            return Ok(empty{});
        },
        [] { return true; });
    auto run = app.run(hooks);
    if (run.is_err()) {
        eprintln("run failed stage={}", unsigned(run.unwrap_err().stage));
        return 1;
    }
    if (smoke) {
        println("Showcase fill paths={} fixed box={} crossfade={} final icon={} filled={} search={} recolored={}",
            icon_frames.fill_paths.len(), icon_frames.fixed_fill_box, icon_frames.crossfade, icon_frames.switched,
            icon_frames.filled, icon_frames.search, icon_frames.recolored);
    }
    return smoke && !smoke_passed ? 1 : 0;
}
