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
namespace {
auto has_page_background(const UiFrame &frame, Option<RenderId> viewport, Color background) -> bool {
    if (!viewport)
        return false;
    const auto plan = frame.plan();
    const auto size = frame.surface().logical_size;
    const Rect bounds { 0, 0, size.width, size.height };
    for (Index pass {}; usize(pass) < plan.pass_count(); ++pass) {
        for (const auto &draw : plan.draws(pass)) {
            if (!draw.is_Shape())
                continue;
            const auto &shape = draw.as_Shape();
            if (shape.node == *viewport && shape.shape.bounds == bounds && shape.color == background &&
                shape.border_width == 0)
                return true;
        }
    }
    return false;
}
}

ShowcaseSmoke::IconFrames::IconFrames()
    : outline(symbols::favorite().path().unwrap()), filled(symbols::favorite().path(1).unwrap()),
      home(symbols::home().path().unwrap()), settings(symbols::settings().path().unwrap()) {}

void ShowcaseSmoke::IconFrames::observe(const UiFrame &frame, SmokeAction last_action) {
    Vec<Draw> homes, gears;
    const auto plan = frame.plan();
    for (Index pass {}; usize(pass) < plan.pass_count(); ++pass) {
        for (const auto &draw : plan.draws(pass)) {
            if (!draw.is_Path())
                continue;
            const auto &path = draw.as_Path();
            const auto commands = path.path.commands();
            const Draw icon { path.node, path.transform, path.color };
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
        bool has_home {};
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
    const auto origin = transform.map({ 0, 0 });
    const auto viewport = rstd_try(ScrollView::metrics(session.document(), scroll_id)).viewport;
    const auto rail = compact ? 0 : tokens::NavigationRailCollapsedTokens::ContainerWidth;
    if (bar.id().is_ok() != compact || f64(origin.x - rail).abs().to_primitive() > .01 ||
        f64(origin.y - header_height).abs().to_primitive() > .01) {
        eprintln("Showcase navigation and app bar geometry failed at width {}", size.width);
        return Err(UiError::InvalidValue);
    }
    const auto semantics = session.semantics().snapshot();
    unsigned active_destinations {};
    for (const auto &node : semantics.nodes()) {
        if (node.properties.role != SemanticsRole::Tab || node.properties.selected != Some(true))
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
    return Ok(empty {});
}

auto ShowcaseSmoke::advance(const UiFrame &frame, bool animating, UiSession &session, Size size, Scalar header_height,
                            const compose::NodeRef &scroll, const compose::NodeRef &bar, const compose::NodeRef &viewport,
                            Color background)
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
                 unsigned(last_action_),
                 size.width,
                 icons_.favorite.is_some(),
                 icons_.full,
                 icons_.intermediate,
                 icons_.fixed_box,
                 icons_.switching.is_some(),
                 icons_.swapped,
                 icons_.recolored);
        return Err(UiError::Limit);
    }
    const auto viewport_id = rstd_try(viewport.id(), Err(UiError::InvalidId));
    if (!has_page_background(frame, session.render_id(viewport_id), background)) {
        eprintln("Showcase page background missing at width {} after action {}", size.width, unsigned(last_action_));
        return Err(UiError::InvalidValue);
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
    constexpr SurfaceInfo surface { { 128, 32 }, 1, 1 };
    constexpr Color white { 1, 1, 1, 1 };
    DisplayListRecorder canvas;
    if (draw_symbol(canvas, symbols::search(), { 4, 4 }, 24, white).is_err())
        return false;
    const auto heart = symbols::favorite();
    for (Index i {}; i < 3; ++i)
        if (draw_symbol(canvas, heart, { Scalar(36 + 32 * i), 4 }, 24, white, Scalar(i) / 2).is_err())
            return false;
    auto content = rstd::move(canvas).finish();
    if (content.is_err())
        return false;
    RenderScene scene(1);
    TransactionBuilder edit({ 1, 0, 1, 1 });
    const RenderId root { 1, 0, 1 };
    edit.create(root, {}, rstd::move(content).unwrap());
    edit.root(Some(RenderId(root)));
    if (scene.apply(rstd::move(edit).finish()).is_err())
        return false;
    auto plan = FramePlanner {}.build(scene, surface, 1);
    gpu::Renderer renderer;
    if (plan.is_err() || renderer.initialize().is_err() || renderer.prepare(rstd::move(plan).unwrap()).is_err() ||
        renderer.submit().is_err() || renderer.wait().is_err())
        return false;
    auto pixels = renderer.readback();
    if (pixels.is_err() || pixels->width != 128 || pixels->height != 32)
        return false;
    auto alpha = [&](Index x, Index y) {
        return unsigned(pixels->rgba[usize((y * pixels->width + x) * 4 + 3)]);
    };
    unsigned coverage[3] {};
    bool antialias {};
    for (Index i {}; i < 3; ++i) {
        for (Index y = 4; y < 28; ++y) {
            for (Index x = 36 + 32 * i; x < 60 + 32 * i; ++x) {
                const auto value = alpha(x, y);
                coverage[i] += value;
                antialias |= value > 0 && value < 255;
            }
        }
    }
    const auto hole = alpha(13, 13), rim = alpha(13, 8);
    println("Showcase path pixels search hole={} rim={} heart={}/{}/{} aa={}", hole, rim, coverage[0], coverage[1], coverage[2], antialias);
    return hole == 0 && rim == 255 && coverage[0] > 0 && coverage[0] < coverage[1] && coverage[1] < coverage[2] &&
           antialias;
}

auto ShowcaseDemosSmoke::advance(UiSession &session, Page page, const compose::NodeRef &scroll,
                                 const compose::Action<void(Page)> &navigate) -> Result<bool, UiError> {
    enum class Check { Present,
                       Absent,
                       Activate,
                       Progress,
                       Value };
    struct Sample {
        Page page;
        ref<str> label;
        SemanticsRole role;
        Check check;
        bool find_by_scrolling {};
        ref<str> value { ""_str };
    };
    using enum SemanticsRole;
    using enum Check;
    constexpr Sample samples[] {
        { Page::Components, "Open navigation drawer"_str, Button, Activate },
        { Page::Components, "Close navigation drawer"_str, Button, Activate },
        { Page::Components, "Close navigation drawer"_str, Button, Absent },
        { Page::Menu, "Export format"_str, ComboBox, Activate, true },
        { Page::Menu, "Markdown"_str, RadioButton, Activate },
        { Page::Menu, "Export format"_str, ComboBox, Value, false, "Markdown"_str },
        { Page::Menu, "Project owner"_str, TextField, Present, true },
        { Page::Menu, "Show project members"_str, Button, Activate, true },
        { Page::Menu, "Jamie Chen"_str, RadioButton, Activate },
        { Page::Menu, "Project owner"_str, TextField, Value, false, "Jamie Chen"_str },
        { Page::SplitView, "Release checklist"_str, RadioButton, Activate, true },
        { Page::SplitView, "In review"_str, Text, Present },
        { Page::Dialog, "Edit notifications"_str, Button, Activate, true },
        { Page::Dialog, "Notification settings"_str, Dialog, Present },
        { Page::Dialog, "Save settings"_str, Button, Activate },
        { Page::Dialog, "Notification settings saved"_str, Text, Present },
        { Page::Dialog, "Notification settings"_str, Dialog, Absent },
        { Page::Button, "Search"_str, Button, Activate, true },
        { Page::Button, "Search (1)"_str, Button, Present },
        { Page::Button, "Continue"_str, Button, Activate, true },
        { Page::Button, "Continue (1)"_str, Button, Present },
        { Page::Button, "Accent"_str, Button, Activate, true },
        { Page::Button, "Accent on"_str, Button, Present },
        { Page::Button, "Save changes"_str, Button, Activate, true },
        { Page::Button, "Save changes"_str, Button, Progress },
        { Page::Button, "Changes saved"_str, Text, Present },
        { Page::Button, "Sync project"_str, Button, Activate, true },
        { Page::Button, "Finish sync"_str, Button, Activate, true },
        { Page::Button, "Project synced"_str, Text, Present },
        { Page::Snackbar, "Pause sync"_str, Button, Activate, true },
        { Page::Snackbar, "Resume sync"_str, Button, Present },
        { Page::Snackbar, "Queue retry"_str, Button, Activate },
        { Page::Snackbar, "Queue retry"_str, Button, Activate },
        { Page::Snackbar, "Resume sync"_str, Button, Absent },
        { Page::Snackbar, "Resume sync"_str, Button, Activate },
        { Page::Snackbar, "Sync resumed"_str, Text, Present },
        { Page::TextFields, "Compact filled field"_str, TextField, Present, true },
        { Page::TextFields, "Compact outlined field"_str, TextField, Present, true },
        { Page::TextFields, "Phone"_str, TextField, Value, true, "4155550132"_str },
        { Page::Indicators, "Conservative loading fit"_str, ProgressBar, Present, true },
        { Page::Indicators, "Radial loading fit"_str, ProgressBar, Present, true },
        { Page::Indicators, "Large active loading shape"_str, ProgressBar, Present, true },
        { Page::Indicators, "Animated progress value"_str, ProgressBar, Present, true },
        { Page::Indicators, "Disjoint indeterminate progress"_str, ProgressBar, Present, true },
        { Page::Search, "Field notes"_str, Text, Present, true },
        { Page::Tooltip, "Install update"_str, Button, Present, true },
        { Page::Toolbars, "More actions"_str, Button, Activate, true },
        { Page::Toolbars, "Settings"_str, Button, Activate },
        { Page::Toolbars, "Collapse"_str, Button, Activate, true },
        { Page::Toolbars, "Expand"_str, Button, Present },
        { Page::Gestures, "Refresh files"_str, Button, Activate, true },
        { Page::Gestures, "Finish refresh"_str, Button, Activate },
        { Page::Gestures, "Refreshes completed: 1"_str, Text, Present },
        { Page::Sheets, "Open scrollable sheet"_str, Button, Activate, true },
        { Page::Sheets, "Download queue"_str, Text, Present },
        { Page::Sheets, "Done"_str, Button, Activate },
        { Page::Sheets, "Download queue"_str, Text, Absent },
        { Page::Components, "Split view"_str, Button, Present, true },
    };
    constexpr Sample pickers[] {
        { Page::DatePickers, "Edit date"_str, Button, Activate, true },
        { Page::DatePickers, "2026-05-14"_str, Button, Activate },
        { Page::DatePickers, "OK"_str, Button, Activate },
        { Page::DatePickers, "05/14/2026"_str, Text, Present },
        { Page::DatePickers, "Open calendar"_str, Button, Activate, true },
        { Page::DatePickers, "Choose month"_str, Button, Activate },
        { Page::DatePickers, "June"_str, Button, Activate },
        { Page::DatePickers, "2026-06-01"_str, Button, Activate },
        { Page::DatePickers, "OK"_str, Button, Activate },
        { Page::DatePickers, "Date"_str, TextField, Value, false, "06/01/2026"_str },
        { Page::DatePickers, "Edit date range"_str, Button, Activate, true },
        { Page::DatePickers, "2026-05-14"_str, Button, Activate },
        { Page::DatePickers, "2026-05-18"_str, Button, Activate },
        { Page::DatePickers, "Cancel"_str, Button, Activate },
        { Page::DatePickers, "Start date – End date"_str, Text, Present },
        { Page::TimePickers, "Edit time"_str, Button, Activate, true },
        { Page::TimePickers, "10 hours"_str, Button, Activate },
        { Page::TimePickers, "5 minutes"_str, Button, Activate },
        { Page::TimePickers, "OK"_str, Button, Activate },
        { Page::TimePickers, "10:05 AM"_str, Text, Present },
        { Page::TimePickers, "Scroll time"_str, Button, Activate, true },
        { Page::TimePickers, "Hours"_str, Slider, Present },
        { Page::TimePickers, "Cancel"_str, Button, Activate },
        { Page::TimePickers, "Enter time"_str, Button, Activate, true },
        { Page::TimePickers, "Hour"_str, TextField, Present },
        { Page::TimePickers, "Cancel"_str, Button, Activate },
        { Page::TimePickers, "Horizontal dial"_str, Button, Activate, true },
        { Page::TimePickers, "10 hours"_str, Button, Activate },
        { Page::TimePickers, "Cancel"_str, Button, Activate },
        { Page::ColorPicker, "RGB"_str, RadioButton, Activate, true },
        { Page::ColorPicker, "Red"_str, Slider, Present, true },
        { Page::ColorPicker, "Edit color"_str, Button, Activate, true },
        { Page::ColorPicker, "Bottom sheet"_str, Dialog, Present },
        { Page::ColorPicker, "Done"_str, Button, Activate },
        { Page::ColorPicker, "Bottom sheet"_str, Dialog, Absent },
    };
    const usize exposed_demos = pickers_only_ ? usize() : usize(sizeof(samples) / sizeof(samples[0]));
    const auto total = exposed_demos + usize(sizeof(pickers) / sizeof(pickers[0]));
    const auto &sample = next_ < exposed_demos ? samples[next_.to_primitive()]
                                               : pickers[(next_ - exposed_demos).to_primitive()];
    if (sample.page != page) {
        navigate(sample.page);
        started_ = rstd::time::Instant::now();
        return Ok(false);
    }

    const auto passed = [this, total, &sample]() -> Result<bool, UiError> {
        if (pickers_only_)
            println("Showcase picker {} on {}", sample.label, page_title(sample.page));
        if (sample.page == Page::Button && sample.label == "Accent on"_str)
            println("Showcase named Button activation and content passed");
        if (sample.page == Page::Button && sample.label == "Continue (1)"_str)
            println("Showcase shared Button modifier activation passed");
        const bool finished = ++next_ == total;
        if (finished)
            println("{}", pickers_only_ ? "Showcase picker demos passed"_str : "Showcase component demos passed"_str);
        started_ = rstd::time::Instant::now();
        return Ok(finished);
    };
    const auto semantics = session.semantics().snapshot();
    bool found {};
    for (const auto &node : semantics.nodes()) {
        const auto &properties = node.properties;
        if (properties.role != sample.role || properties.label.as_str() != sample.label)
            continue;
        found = true;
        if (sample.check == Absent)
            break;
        if (sample.check == Progress &&
            (!properties.progress || (properties.actions & semantics_action_mask(SemanticsAction::Activate))))
            continue;
        if (sample.check == Value && properties.value.as_str() != sample.value)
            continue;
        if (sample.check == Activate) {
            if (!node.enabled || !(properties.actions & semantics_action_mask(SemanticsAction::Activate)))
                continue;
            if (!rstd_try(session.semantics().perform(node.id, SemanticsAction::Activate), [&sample](InputError error) {
                    eprintln("Showcase could not activate {} on {}: {}", sample.label, page_title(sample.page), unsigned(error));
                    return Err(UiError::InvalidValue);
                }))
                continue;
        }
        return passed();
    }
    if (sample.check == Absent && !found)
        return passed();

    if (started_.elapsed().as_millis().to_primitive() >= 5000) {
        eprintln("Showcase component smoke timed out on {} at {}", sample.label, page_title(sample.page));
        return Err(UiError::Limit);
    }
    if (sample.find_by_scrolling)
        if (auto id = scroll.id()) {
            const auto metrics = ScrollView::metrics(session.document(), *id);
            if (metrics && metrics->offset.y < metrics->maximum.y) {
                const auto next =
                    rstd::cmp::min(metrics->maximum.y, metrics->offset.y + metrics->viewport.height * .75);
                rstd_try(ScrollView::set_offset(session.document(), *id, { 0, next }));
            }
        }
    return Ok(false);
}
} // namespace showcase
