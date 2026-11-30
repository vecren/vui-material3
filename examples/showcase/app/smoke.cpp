module;
#include <rstd/macro.hpp>

module vui.material3.showcase;
import :app.smoke;
import :icons;
import vui.controls;
import vui.material3.adaptive;
import vui.material3.tokens.components;

using namespace vui;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::io::eprintln;
using rstd::io::println;

namespace showcase {
ShowcaseSmoke::IconFrames::IconFrames()
    : outline(symbols::favorite().path().unwrap()), filled(symbols::favorite().path(1).unwrap()),
      home(symbols::home().path().unwrap()), settings(symbols::settings().path().unwrap()) {}

void ShowcaseSmoke::IconFrames::observe(const UiFrame &frame, SmokeAction last_action) {
    Vec<Draw> homes, gears;
    const auto plan = frame.plan();
    for (Index pass{}; usize(pass) < plan.pass_count(); ++pass) {
        for (const auto &draw : plan.draws(pass)) {
            if (!draw.is_Path())
                continue;
            const auto &path = draw.as_Path();
            const auto commands = path.path.commands();
            const Draw icon{path.node, path.transform, path.color};
            if (!favorite && commands == outline.commands())
                favorite = Some(Draw(icon));
            if (favorite && favorite->node == icon.node) {
                const bool is_outline = commands == outline.commands();
                const bool is_filled = commands == filled.commands();
                fixed_box &= favorite->transform == icon.transform;
                intermediate |= !is_outline && !is_filled;
                full |= is_filled;
                recolored |= last_action == SmokeAction::DarkTheme && is_filled && icon.color != favorite->color;
            }
            if (last_action != SmokeAction::SwitchIcon)
                continue;
            if (commands == home.commands())
                homes.push(Draw(icon));
            if (commands == settings.commands())
                gears.push(Draw(icon));
        }
    }
    for (const auto &gear : gears) {
        bool has_home{};
        for (const auto &home : homes) {
            if (home.node != gear.node)
                continue;
            has_home = true;
            if (home.transform == gear.transform && home.color.a > 0 && gear.color.a > 0 &&
                f32(home.color.a + gear.color.a - 1).abs().to_primitive() < .001f)
                switching = Some(RenderId(gear.node));
        }
        swapped |= switching == Some(RenderId(gear.node)) && !has_home && gear.color.a == 1;
    }
}

auto ShowcaseSmoke::check_layout(UiSession &session, Size size, Scalar header_height, const compose::NodeRef &scroll,
                                 const compose::NodeRef &bar, bool compact) -> Result<empty, UiError> {
    const auto scroll_id = rstd_try(scroll.id(), Err(UiError::InvalidId));
    const auto snapshot = session.input().snapshot();
    if (!snapshot || (scroll_ && *scroll_ != scroll_id)) {
        eprintln("Showcase resize replaced the scroll node at width {}", size.width);
        return Err(UiError::InvalidId);
    }
    const auto transform = rstd_try(snapshot->local_to_surface(scroll_id));
    const auto origin = transform.map({0, 0});
    const auto viewport = rstd_try(ScrollView::metrics(session.document(), scroll_id)).viewport;
    const auto rail = compact ? 0 : tokens::NavigationRailCollapsedTokens::ContainerWidth;
    if (bar.id().is_ok() != compact || f64(origin.x - rail).abs().to_primitive() > .01 ||
        f64(origin.y - header_height).abs().to_primitive() > .01) {
        eprintln("Showcase navigation and app bar geometry failed at width {}", size.width);
        return Err(UiError::InvalidValue);
    }
    const auto semantics = session.semantics().snapshot();
    unsigned active_destinations{};
    for (const auto &node : semantics.nodes()) {
        if (node.properties.role != SemanticsRole::RadioButton || node.properties.checked != Some(true))
            continue;
        const auto bounds = node.bounds;
        const bool aligned = compact ? bounds.y >= origin.y + viewport.height - .01
                                     : bounds.x + bounds.width <= rail + .01 && bounds.y >= origin.y - .01;
        if (!aligned) {
            eprintln("Showcase active destination is outside its navigation layout at width {}", size.width);
            return Err(UiError::InvalidValue);
        }
        ++active_destinations;
    }
    if (active_destinations != 1) {
        eprintln("Showcase expected one active destination at width {}, found {}", size.width, active_destinations);
        return Err(UiError::InvalidValue);
    }
    scroll_ = Some(UiId(scroll_id));
    println("Showcase resize width={} scroll preserved rail={} app bar={}", size.width, !compact, compact);
    return Ok(empty{});
}

auto ShowcaseSmoke::advance(const UiFrame &frame, bool animating, UiSession &session, Size size, Scalar header_height,
                            const compose::NodeRef &scroll, const compose::NodeRef &bar)
    -> Result<SmokeAction, UiError> {
    const auto revision = frame.identity().ui_revision;
    const auto next = [&]() -> SmokeAction {
        using enum SmokeAction;
        if (revision <= last_revision_)
            return Wait;
        switch (last_action_) {
        case Wait:
            icons_.observe(frame, last_action_);
            return icons_.favorite ? FillFavorite : Wait;
        case FillFavorite:
            icons_.observe(frame, last_action_);
            return !animating && icons_.fixed_box && icons_.intermediate && icons_.full ? SwitchIcon : Wait;
        case SwitchIcon:
            icons_.observe(frame, last_action_);
            return !animating && icons_.swapped ? DarkTheme : Wait;
        case DarkTheme:
            icons_.observe(frame, last_action_);
            return icons_.fixed_box && icons_.recolored ? ShowHome : Wait;
        case ShowHome:
            return size.width >= adaptive::MediumWidthLowerBound && size.width < adaptive::ExpandedWidthLowerBound
                       ? ResizeWide
                       : Wait;
        case ResizeWide:
            return size.width >= adaptive::ExpandedWidthLowerBound ? ResizeCompact : Wait;
        case ResizeCompact:
            return size.width < adaptive::MediumWidthLowerBound ? Close : Wait;
        case Close:
            return Close;
        }
    }();
    if (next == SmokeAction::Wait) {
        if (started_.elapsed().as_millis().to_primitive() < 4000)
            return Ok(next);
        eprintln("Showcase smoke timed out after action {} at width {} outline={} fill={} intermediate={} "
                 "fixed box={} crossfade={} swapped={} recolored={}",
                 unsigned(last_action_), size.width, icons_.favorite.is_some(), icons_.full, icons_.intermediate,
                 icons_.fixed_box, icons_.switching.is_some(), icons_.swapped, icons_.recolored);
        return Err(UiError::Limit);
    }
    if (next == SmokeAction::ShowHome)
        println("Showcase icon animation fill, crossfade and theme passed");
    if (next == SmokeAction::ResizeWide || next == SmokeAction::ResizeCompact || next == SmokeAction::Close)
        rstd_try(check_layout(session, size, header_height, scroll, bar, next == SmokeAction::Close));
    last_action_ = next;
    last_revision_ = revision;
    started_ = rstd::time::Instant::now();
    return Ok(next);
}

auto ShowcaseSmoke::verify_icon_pixels() -> bool {
    constexpr SurfaceInfo surface{{128, 32}, 1, 1};
    constexpr Color white{1, 1, 1, 1};
    DisplayListRecorder canvas;
    if (draw_symbol(canvas, symbols::search(), {4, 4}, 24, white).is_err())
        return false;
    const auto heart = symbols::favorite();
    for (Index i{}; i < 3; ++i)
        if (draw_symbol(canvas, heart, {Scalar(36 + 32 * i), 4}, 24, white, Scalar(i) / 2).is_err())
            return false;
    auto content = rstd::move(canvas).finish();
    if (content.is_err())
        return false;
    RenderScene scene(1);
    TransactionBuilder edit({1, 0, 1, 1});
    const RenderId root{1, 0, 1};
    edit.create(root, {}, rstd::move(content).unwrap());
    edit.root(Some(RenderId(root)));
    if (scene.apply(rstd::move(edit).finish()).is_err())
        return false;
    auto plan = FramePlanner{}.build(scene, surface, 1);
    gpu::Renderer renderer;
    if (plan.is_err() || renderer.initialize().is_err() || renderer.prepare(rstd::move(plan).unwrap()).is_err() ||
        renderer.submit().is_err() || renderer.wait().is_err())
        return false;
    auto pixels = renderer.readback();
    if (pixels.is_err() || pixels->width != 128 || pixels->height != 32)
        return false;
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
    println("Showcase path pixels search hole={} rim={} heart={}/{}/{} aa={}", hole, rim, coverage[0], coverage[1],
            coverage[2], antialias);
    return hole == 0 && rim == 255 && coverage[0] > 0 && coverage[0] < coverage[1] && coverage[1] < coverage[2] &&
           antialias;
}
} // namespace showcase
