export module vui.material3.showcase:pages.cards.carousel_page;
import :shared.style;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using rstd::cmp::min;

namespace showcase {
namespace {
struct SkyStudy {
    ref<str> name;
    unsigned sky, horizon, planet, shade;
    Point center;
    Scalar radius, orbit;
};

constexpr SkyStudy studies[] {
    { "Terminator"_str, 0x1a2445, 0x333f6d, 0xf3cd93, 0xbb796d, { .45, .51 }, .29, -.17 },
    { "Umbral moon"_str, 0x292139, 0x563d61, 0xeea19b, 0x9c566d, { .56, .45 }, .25, .12 },
    { "Blue hour"_str, 0x112d42, 0x1e5270, 0x94d9dd, 0x4384a3, { .44, .58 }, .32, .22 },
    { "Rings"_str, 0x362a38, 0x634152, 0xf2bc80, 0xb86961, { .52, .48 }, .22, -.30 },
    { "Pale sun"_str, 0x25344b, 0x465674, 0xf5dfa8, 0xbbad83, { .52, .57 }, .34, .10 },
    { "Afterglow"_str, 0x291d40, 0x5b3c6e, 0xdcb7ee, 0x9a73bc, { .55, .44 }, .27, -.26 },
};

constexpr Index study_count = sizeof(studies) / sizeof(studies[0]);

auto ink(unsigned rgb) -> Color { return Color::from_srgba8(rgb >> 16, (rgb >> 8) & 255, rgb & 255).unwrap(); }
}

struct SkyArtwork {
    using Node = SkyArtwork;
    Index index;

    auto eq(const SkyArtwork &other) const noexcept -> bool { return index == other.index; }
    auto ne(const SkyArtwork &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node(*this)); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = *this;
        return Ok(empty {});
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (size.width <= 0 || size.height <= 0)
            return context.draw_content();

        const auto &study = studies[index];
        const auto sky = ink(study.sky);
        const auto horizon = ink(study.horizon);
        const auto planet = ink(study.planet);
        const auto shade = ink(study.shade);
        auto &canvas = paint.canvas();
        canvas.fill(Shape::rectangle({ 0, 0, size.width, size.height }), sky);

        constexpr PathCommand horizon_commands[] {
            { PathVerb::Move, { 0, 78 } },
            { PathVerb::Cubic, { 100, 73 }, { 27, 94 }, { 68, 53 } },
            { PathVerb::Line, { 100, 100 } },
            { PathVerb::Line, { 0, 100 } },
            { PathVerb::Close },
        };
        static const auto rim = Path::create(slice<PathCommand>::from_array(horizon_commands)).unwrap();
        canvas.save();
        canvas.transform({ size.width / 100, 0, 0, size.height / 100, 0, 0 });
        canvas.fill_path(rim, horizon);
        canvas.restore();

        const auto unit = min(size.width, size.height);
        constexpr Point stars[] { { .08, .21 }, { .17, .49 }, { .26, .18 }, { .33, .34 }, { .45, .10 }, { .59, .15 }, { .71, .27 }, { .81, .42 }, { .92, .19 }, { .87, .63 } };
        for (const auto star : stars)
            canvas.fill(Shape::circle({ star.x * size.width, star.y * size.height }, unit * .007), planet);

        const Point center { study.center.x * size.width, study.center.y * size.height };
        const auto radius = unit * study.radius;
        const auto disc = Shape::circle(center, radius);
        canvas.save();
        canvas.transform({ 1, study.orbit, 0, 1, center.x, center.y });
        canvas.border(Shape::rounded_rect({ -radius * 1.64, -radius * .15, radius * 3.28, radius * .30 }, radius * .15),
                      unit * .008,
                      shade);
        canvas.restore();

        canvas.fill(disc, shade);
        canvas.save();
        canvas.clip(disc);
        const auto light_center = index % 2 == 0 ? center.x - radius * .34 : center.x + radius * .34;
        canvas.fill(Shape::circle({ light_center, center.y - radius * .19 }, radius), planet);
        canvas.restore();
        return context.draw_content();
    }
};
}

namespace rstd {
template <>
struct Impl<vui::DrawModifier, showcase::SkyArtwork> : ImplBase<showcase::SkyArtwork> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
}

namespace showcase {
namespace {
auto study_artwork(Index index) -> Element {
    auto art =
        native(LayoutKind::Leaf)
            .style(
                NodeStyleBuilder {}.horizontal(Alignment::Stretch).vertical(Alignment::Stretch).hit_self(false).build())
            .behavior(SkyArtwork { index });
    return with_semantics(rstd::move(art), { .role = SemanticsRole::Image, .label = String::make(studies[index].name) });
}

[[vui::compose]]
auto study_carousel(CarouselState state, CarouselOptions options, Scalar width) -> Element {
    return carousel({
                        .state = state,
                        .item_count = study_count,
                        .options = options,
                        .key = [](Index index) {
                            return compose::Key { studies[index].name };
                        },
                        .item = [](Index index) {
                            return study_artwork(index);
                        },
                    })
        .style(NodeStyleBuilder {}.width(width).height(options.height).build());
}

[[vui::compose]]
auto horizontal_example(const Theme &theme, ref<str> title, Scalar width, CarouselOptions options, Index initial = 0)
    -> Element {
    auto state = compose::remember([initial] {
        return CarouselState(initial);
    });
    auto preview = study_carousel(state, options, width);
    return compose::Column { label(title, theme, TypographyRole::TitleMedium), rstd::move(preview) }.gap(8);
}

[[vui::compose]]
auto full_screen_controls(const Theme &theme, CarouselState state) -> Element {
    const auto current = compose::read(state.status_value()).current_item;
    auto previous = button({ .label = "Previous"_Str,
                             .on_click = [state, current] {
                                 state.animate_scroll_to_item(current - 1).unwrap();
                             },
                             .enabled = current > 0,
                             .variant = ButtonVariant::Text });
    auto next = button({ .label = "Next"_Str,
                         .on_click = [state, current] {
                             state.animate_scroll_to_item(current + 1).unwrap();
                         },
                         .enabled = current + 1 < study_count,
                         .variant = ButtonVariant::Text });
    return compose::Row { center_in_row(label(studies[current].name, theme, TypographyRole::BodyMedium)),
                          rstd::move(previous),
                          rstd::move(next) }
        .style(NodeStyleBuilder {}.gap(4).hit_self(false).build());
}

[[vui::compose]]
auto full_screen_example(const Theme &theme, Scalar width) -> Element {
    auto state = compose::remember([] {
        return CarouselState();
    });
    auto preview = study_carousel(
        state,
        { .variant = CarouselVariant::FullScreen, .orientation = CarouselOrientation::Vertical, .height = 260 },
        width);
    return compose::Column { label("Full-screen"_str, theme, TypographyRole::TitleMedium), rstd::move(preview), full_screen_controls(theme, state) }
        .gap(8);
}
}
}

export namespace showcase {
[[vui::compose]]
auto carousel_page(const Theme &theme, Scalar width) -> Element {
    constexpr Scalar gap = 18;
    const bool paired = width >= 600;
    const auto cell_width = paired ? (width - gap) / 2 : width;
    const auto direction = paired ? LayoutKind::Row : LayoutKind::Column;
    const auto preferred = paired ? Scalar(216) : min(Scalar(260), cell_width * .68);
    auto multi_browse = horizontal_example(
        theme,
        "Multi-browse"_str,
        cell_width,
        { .variant = CarouselVariant::MultiBrowse, .height = 166, .preferred_item_size = preferred, .item_spacing = 8 });
    auto uncontained = horizontal_example(theme, "Uncontained"_str, cell_width, { .variant = CarouselVariant::Uncontained, .height = 166, .preferred_item_size = cell_width * .42, .item_spacing = 8 });
    auto hero = horizontal_example(theme, "Hero"_str, cell_width, { .variant = CarouselVariant::Hero, .height = 184, .item_spacing = 8 });
    auto centered = horizontal_example(theme, "Centered hero"_str, cell_width, { .variant = CarouselVariant::CenteredHero, .height = 184, .item_spacing = 8 }, 1);
    auto browsing = native(direction, elements({ rstd::move(multi_browse), rstd::move(uncontained) })).gap(gap);
    auto heroes = native(direction, elements({ rstd::move(hero), rstd::move(centered) })).gap(gap);
    return compose::Column { rstd::move(browsing), rstd::move(heroes), full_screen_example(theme, width) }.gap(24);
}
}
