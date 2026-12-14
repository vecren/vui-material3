import rstd;
import vui.examples;
import vui.js;
import vui.testing;
import example.material3;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui;
namespace cx = vui::compose;

namespace {
constexpr Index width = 456, height = 296;

auto smoke(UiSession &session, cx::Composition &composition) -> int {
    testing::UiTest test(session, { { width, height }, 1, 1 });
    auto expect_progress = [&](Scalar expected) {
        if (examples::composition_status(composition).is_err())
            return false;
        auto tree = test.snapshot();
        for (const auto &node : tree.nodes()) {
            const auto &props = node.properties;
            if (props.role == SemanticsRole::ProgressBar && props.label.as_str() == "Chapters read"_str)
                return props.progress && props.progress->value && *props.progress->value == expected;
        }
        return false;
    };
    auto activate = [&](ref<str> label, Scalar expected) {
        auto button = test.find(label, Some(SemanticsRole::Button));
        return button.is_ok() && test.perform(button.unwrap(), SemanticsAction::Activate).is_ok() && expect_progress(expected);
    };
    if (test.pump().is_err() || !expect_progress(3. / 8.) || !activate("Next chapter"_str, .5) || !activate("Undo"_str, 3. / 8.) ||
        !activate("Reset"_str, 0)) {
        rstd::io::eprintln("Reading goal did not update as expected");
        return 1;
    }
    rstd::io::println("Material 3 TSX button actions and progress passed");
    return 0;
}

auto run(js::Page &page, UiSession &session, examples::Application *app, unsigned frames) -> int {
    auto &ui = session.document();
    auto service = Box<vectext::SystemTextService>::make();
    ui.set_text_service(Box<TextService>::from_raw(rstd::move(service).into_raw().template cast<TextService>())).unwrap();
    auto root = ui.create<Stack>(examples::block(width, height, Color::from_srgba8(242, 238, 250).unwrap())).unwrap();
    ui.mount(root).unwrap();
    auto composition = cx::Composition::create(session, root).unwrap();
    cx::require(composition.set_content(page.content()));
    auto resize = [&](const SurfaceInfo &surface) {
        auto size = surface.logical_size;
        ui.set_layout(root, LayoutStyleBuilder {}.width(size.width).height(size.height).build()).unwrap();
    };
    auto check = [&](const AdvanceResult &) {
        return examples::composition_status(composition);
    };
    auto code = app ? app->run(frames, resize, check, [] {}) : smoke(session, composition);
    composition.close();
    return code;
}
}

int main(int argc, char **argv) {
    auto path = "app.tsx"_str;
    unsigned frames {};
    auto arg = argc > 1 ? rstd::ffi::CStr::from_ptr(argv[1]).to_str().unwrap_or(""_str) : ""_str;
    bool headless = argc == 2 && arg == "--smoke"_str;
    if (argc == 3 && arg == "--frames"_str) {
        if (!examples::frame_limit(argc - 1, argv + 1, frames))
            return 2;
    } else if (argc == 2 && !arg.starts_with("-"_str)) {
        path = arg;
    } else if (argc != 1 && !headless) {
        rstd::io::eprintln("usage: vui-material3-tsx [page.tsx | --smoke | --frames N]");
        return 2;
    }
    auto loaded = js::Page::load_with(ref<rstd::path::Path>(path), { example::material3::vecjs_module() });
    if (loaded.is_err()) {
        rstd::io::eprintln("{} {}", path, loaded.unwrap_err());
        return 1;
    }
    auto page = loaded.unwrap();
    int code = 1;
    try {
        if (headless) {
            UiSession session;
            code = run(page, session, nullptr, 0);
        } else {
            examples::Application app;
            if (app.open("Reading goal", width, height))
                code = run(page, app.session, &app, frames);
        }
    } catch (const cx::ComposeError &error) {
        rstd::io::eprintln("Compose failed at {}: {}", error.path.as_str(), error.operation.as_str());
    }
    page.close();
    auto failure = page.take_cleanup_error();
    if (!failure.is_empty()) {
        rstd::io::eprintln("Page cleanup failed {}", failure.as_str());
        return 1;
    }
    return code;
}
