module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.styles.styles_page;
import :shared.style;
import :icons;
import :pages.styles.elevation_page;
import :pages.styles.typography_page;
import :pages.styles.shape_page;
import :pages.styles.motion_page;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;

namespace showcase {
namespace {
constexpr Scalar gap = 4;
struct Swatch {
    ref<str> name;
    ColorRole fill, ink;
};
using enum ColorRole;

constexpr Swatch accents[][4] {
    { { "Primary"_str, Primary, OnPrimary },
      { "On Primary"_str, OnPrimary, Primary },
      { "Primary Container"_str, PrimaryContainer, OnPrimaryContainer },
      { "On Primary Container"_str, OnPrimaryContainer, PrimaryContainer } },
    { { "Secondary"_str, Secondary, OnSecondary },
      { "On Secondary"_str, OnSecondary, Secondary },
      { "Secondary Container"_str, SecondaryContainer, OnSecondaryContainer },
      { "On Secondary Container"_str, OnSecondaryContainer, SecondaryContainer } },
    { { "Tertiary"_str, Tertiary, OnTertiary },
      { "On Tertiary"_str, OnTertiary, Tertiary },
      { "Tertiary Container"_str, TertiaryContainer, OnTertiaryContainer },
      { "On Tertiary Container"_str, OnTertiaryContainer, TertiaryContainer } },
    { { "Error"_str, Error, OnError },
      { "On Error"_str, OnError, Error },
      { "Error Container"_str, ErrorContainer, OnErrorContainer },
      { "On Error Container"_str, OnErrorContainer, ErrorContainer } },
};
constexpr Swatch fixed[][4] {
    { { "Primary Fixed"_str, PrimaryFixed, OnPrimaryFixed },
      { "Primary Fixed Dim"_str, PrimaryFixedDim, OnPrimaryFixed },
      { "On Primary Fixed"_str, OnPrimaryFixed, PrimaryFixed },
      { "On Primary Fixed Variant"_str, OnPrimaryFixedVariant, PrimaryFixed } },
    { { "Secondary Fixed"_str, SecondaryFixed, OnSecondaryFixed },
      { "Secondary Fixed Dim"_str, SecondaryFixedDim, OnSecondaryFixed },
      { "On Secondary Fixed"_str, OnSecondaryFixed, SecondaryFixed },
      { "On Secondary Fixed Variant"_str, OnSecondaryFixedVariant, SecondaryFixed } },
    { { "Tertiary Fixed"_str, TertiaryFixed, OnTertiaryFixed },
      { "Tertiary Fixed Dim"_str, TertiaryFixedDim, OnTertiaryFixed },
      { "On Tertiary Fixed"_str, OnTertiaryFixed, TertiaryFixed },
      { "On Tertiary Fixed Variant"_str, OnTertiaryFixedVariant, TertiaryFixed } },
};
constexpr Swatch surfaces[] {
    { "Surface Dim"_str, SurfaceDim, OnSurface },
    { "Surface"_str, Surface, OnSurface },
    { "Surface Bright"_str, SurfaceBright, OnSurface },
};
constexpr Swatch containers[] {
    { "Surface Container Lowest"_str, SurfaceContainerLowest, OnSurface },
    { "Surface Container Low"_str, SurfaceContainerLow, OnSurface },
    { "Surface Container"_str, SurfaceContainer, OnSurface },
    { "Surface Container High"_str, SurfaceContainerHigh, OnSurface },
    { "Surface Container Highest"_str, SurfaceContainerHighest, OnSurface },
};
constexpr Swatch supporting[] {
    { "On Surface"_str, OnSurface, Surface },
    { "On Surface Variant"_str, OnSurfaceVariant, Surface },
    { "Outline"_str, Outline, Surface },
    { "Outline Variant"_str, OutlineVariant, OnSurface },
};

struct Seed {
    ref<str> label;
    Argb argb;
};
constexpr Seed seeds[] {
    { "Purple"_str, 0xff6750a4_u32 },
    { "Blue"_str, 0xff1d64c2_u32 },
    { "Green"_str, 0xff386a20_u32 },
    { "Coral"_str, 0xffb64b4b_u32 },
    { "Gold"_str, 0xffa66b22_u32 },
};
struct Variant {
    ref<str> label;
    ColorSchemeVariant value;
};
constexpr Variant variants[] {
    { "Tonal Spot"_str, ColorSchemeVariant::TonalSpot },
    { "Neutral"_str, ColorSchemeVariant::Neutral },
    { "Vibrant"_str, ColorSchemeVariant::Vibrant },
    { "Expressive"_str, ColorSchemeVariant::Expressive },
    { "Monochrome"_str, ColorSchemeVariant::Monochrome },
    { "Rainbow"_str, ColorSchemeVariant::Rainbow },
    { "Fruit Salad"_str, ColorSchemeVariant::FruitSalad },
    { "Fidelity"_str, ColorSchemeVariant::Fidelity },
    { "Content"_str, ColorSchemeVariant::Content },
};

struct ContrastChoice {
    ref<str> label;
    f64 level;
};
constexpr ContrastChoice contrasts[] { { "Low"_str, -1_f64 }, { "Standard"_str, 0_f64 }, { "High"_str, 1_f64 } };

auto seed_color(usize index) -> Color { return color_from_argb(seeds[index.to_primitive()].argb); }

auto block(Color color, Scalar width, Scalar height) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}.width(width).height(height).background(color).hit_test_visible(false).build());
}

auto ink(Color background, Color preferred) -> Color {
    const auto bg = argb_from_color(background).unwrap();
    if (contrast_ratio(bg, argb_from_color(preferred).unwrap()) >= 4.5_f64)
        return preferred;
    constexpr Argb black = 0xff000000_u32, white = 0xffffffff_u32;
    return color_from_argb(contrast_ratio(bg, black) > contrast_ratio(bg, white) ? black : white);
}

auto sample(const Theme &theme, ref<str> name, Color fill, Color foreground, Scalar width, Scalar height) -> Element {
    return compose::Stack { label(name, theme, TypographyRole::BodyMedium, ink(fill, foreground)) }
        .style(NodeStyleBuilder {}.width(width).height(height).padding(10).background(fill).hit_self(false).build())
        .key(compose::Key { name });
}

auto sample(const Theme &theme, const ColorScheme &colors, Swatch swatch, Scalar width, Scalar height) -> Element {
    return sample(theme, swatch.name, colors.get(swatch.fill), colors.get(swatch.ink), width, height);
}

auto cell_width(Scalar width, unsigned columns) -> Scalar { return (width - gap * (columns - 1)) / columns; }

auto rows(Vec<Element> tiles, unsigned columns, Scalar spacing = gap) -> Element {
    Vec<Element> lines, line;
    for (auto &tile : tiles) {
        line.push(rstd::move(tile));
        if (line.len() == usize(columns)) {
            lines.push(compose::Row { rstd::move(line) }.gap(spacing));
            line = Vec<Element> {};
        }
    }
    if (!line.is_empty())
        lines.push(compose::Row { rstd::move(line) }.gap(spacing));
    return compose::Column { rstd::move(lines) }.gap(spacing);
}

auto samples(const Theme &theme, const ColorScheme &colors, slice<Swatch> items, Scalar width, unsigned columns,
             Scalar height) -> Element {
    Vec<Element> tiles;
    for (const auto &item : items)
        tiles.push(sample(theme, colors, item, cell_width(width, columns), height));
    return rows(rstd::move(tiles), columns);
}

auto neutral_samples(const Theme &theme, const ColorScheme &colors, Scalar width, bool compact) -> Element {
    const auto surface_width = compact ? width : width - cell_width(width, 4) - gap;
    const auto side_width = compact ? width : cell_width(width, 4);
    auto roles =
        compose::Column {
            samples(theme, colors, slice<Swatch>::from_array(surfaces), surface_width, 3, 64),
            samples(theme, colors, slice<Swatch>::from_array(containers), surface_width, compact ? 3 : 5, 84),
            samples(theme, colors, slice<Swatch>::from_array(supporting), surface_width, compact ? 2 : 4, 56),
        }
            .gap(gap);
    auto inverse =
        compose::Column {
            sample(theme, colors, { "Inverse Surface"_str, InverseSurface, InverseOnSurface }, side_width, 48),
            sample(theme, colors, { "Inverse On Surface"_str, InverseOnSurface, InverseSurface }, side_width, 44),
            sample(theme, colors, { "Inverse Primary"_str, InversePrimary, Primary }, side_width, 48),
            compose::Row {
                sample(theme, "Scrim"_str, colors.scrim, { 1, 1, 1, 1 }, cell_width(side_width, 2), 44),
                sample(theme, "Shadow"_str, colors.shadow, { 1, 1, 1, 1 }, cell_width(side_width, 2), 44),
            }
                .gap(gap),
        }
            .gap(gap);
    return compact ? compose::Column { rstd::move(roles), rstd::move(inverse) }.gap(12)
                   : compose::Row { rstd::move(roles), rstd::move(inverse) }.gap(gap);
}

auto board(const Theme &theme, const ColorScheme &colors, Scalar width) -> Element {
    const bool compact = width < 540;
    const auto accents_columns = compact ? 2u : 4u;
    const auto fixed_columns = compact ? 1u : 3u;
    Vec<Element> accent_tiles, fixed_tiles;
    for (const auto &family : accents) {
        const auto span = cell_width(width, accents_columns);
        accent_tiles.push(compose::Column {
            sample(theme, colors, family[0], span, 58),
            sample(theme, colors, family[1], span, 42),
            sample(theme, colors, family[2], span, 64),
            sample(theme, colors, family[3], span, 58),
        });
    }
    for (const auto &family : fixed) {
        const auto span = cell_width(width, fixed_columns);
        fixed_tiles.push(compose::Column {
            compose::Row { sample(theme, colors, family[0], span / 2, 64),
                           sample(theme, colors, family[1], span / 2, 64) },
            sample(theme, colors, family[2], span, 42),
            sample(theme, colors, family[3], span, 48),
        });
    }
    return compose::Column { rows(rstd::move(accent_tiles), accents_columns),
                             rows(rstd::move(fixed_tiles), fixed_columns),
                             neutral_samples(theme, colors, width, compact) }
        .gap(14);
}
auto style_entry(const Theme &theme, ref<str> title, Element art, Scalar width, vui::material3::ClickAction open)
    -> Element {
    auto face = compose::Column { rstd::move(art), label(title, theme, TypographyRole::TitleMedium) }.gap(12);
    auto style = button_style(theme);
    style.container = theme.colors.surface_container_lowest;
    style.content = theme.colors.on_surface;
    style.radius = 24;
    style.content_padding = { 16, 16, 16, 16 };
    style.minimum_width = width;
    return button({ .label = String::make(title),
                    .on_click = rstd::move(open),
                    .style = Some(style),
                    .content = [face](const ButtonContentScope &) {
                        return face;
                    } });
}
}
}

export namespace showcase {
auto styles_page(const Theme &theme, Scalar width, vui::material3::ClickAction open_color,
                 vui::material3::ClickAction open_elevation, vui::material3::ClickAction open_typography,
                 vui::material3::ClickAction open_shape, vui::material3::ClickAction open_motion) -> Element {
    constexpr Scalar spacing = 12;
    const unsigned columns = width >= 700 ? 3 : width >= 540 ? 2
                                                             : 1;
    const auto card_width = min((width - spacing * (columns - 1)) / columns, Scalar(330));
    const auto artwork_width = card_width - 32;
    const auto tile = cell_width(artwork_width, 3);
    auto colors = compose::Row { block(theme.colors.primary, tile, 56), block(theme.colors.secondary, tile, 56), block(theme.colors.tertiary, tile, 56) }
                      .gap(gap);
    auto color = style_entry(theme, page_title(Page::Color), rstd::move(colors), card_width, rstd::move(open_color));
    auto elevation = style_entry(theme, page_title(Page::Elevation), elevation_artwork(theme, artwork_width), card_width, rstd::move(open_elevation));
    auto typography = style_entry(theme, page_title(Page::Typography), typography_artwork(theme, artwork_width), card_width, rstd::move(open_typography));
    auto shape_art = shape_artwork(theme, artwork_width);
    auto shape = style_entry(theme, page_title(Page::Shape), rstd::move(shape_art), card_width, rstd::move(open_shape));
    auto motion = style_entry(theme, page_title(Page::Motion), motion_artwork(theme, artwork_width), card_width, rstd::move(open_motion));
    return rows(elements({ rstd::move(color), rstd::move(elevation), rstd::move(typography), rstd::move(shape), rstd::move(motion) }),
                columns,
                spacing);
}

struct ColorSettings {
    usize seed {}, variant {}, contrast { 1 };
    bool apply_to_showcase {};
    friend auto operator==(const ColorSettings &, const ColorSettings &) -> bool = default;
};

struct ColorState {
    State<ColorSettings> settings;
    State<bool> menu_open;
};

struct ColorDemo {
    NodeRef anchor;

    void leave(ColorState state) {
        state.menu_open.set(false).unwrap();
        anchor = NodeRef {};
    }
};

auto selected_color_scheme(const ColorSettings &settings, bool dark) -> ComposeResult<ColorScheme> {
    return Ok(rstd_try(color_scheme_from_seed(seed_color(settings.seed),
                                              { .variant = variants[settings.variant.to_primitive()].value,
                                                .dark = dark,
                                                .contrast_level = contrasts[settings.contrast.to_primitive()].level }),
                       Err(ComposeError(ComposeStage::Evaluation, Some(_e)))));
}

[[vui::compose]]
auto color_page(const Theme &theme, Scalar width, const ColorScheme &colors, ColorState state,
                Borrowed<ColorDemo> owner) -> Element {
    const auto snapshot = compose::snapshot(state.settings.value());
    const auto &settings = snapshot.value();
    Vec<Element> swatches;
    for (usize index {}; index < usize(sizeof(seeds) / sizeof(Seed)); ++index) {
        auto choice = icon_toggle_button({ .label = String::make(seeds[index.to_primitive()].label),
                                           .checked = index == settings.seed,
                                           .on_change =
                                               [settings = state.settings, index](bool) {
                                                   settings
                                                       .update([index](ColorSettings next) {
                                                           next.seed = index;
                                                           return next;
                                                       })
                                                       .unwrap();
                                               },
                                           .variant = IconButtonVariant::Outlined,
                                           .content =
                                               [color = seed_color(index)](const ButtonContentScope &) {
                                                   return native(LayoutKind::Leaf)
                                                       .style(NodeStyleBuilder {}
                                                                  .width(22)
                                                                  .height(22)
                                                                  .radius(11)
                                                                  .background(color)
                                                                  .hit_test_visible(false)
                                                                  .build());
                                               } });
        swatches.push(rstd::move(choice).key(compose::Key { Serial(index.to_primitive()) }));
    }
    auto seed_group =
        compose::Column { label("Seed"_str, theme, TypographyRole::TitleSmall), compose::Row { rstd::move(swatches) }.gap(4) }
            .gap(4)
            .key(compose::Key { "seed"_str });
    auto selector = button({ .label = String::make(variants[settings.variant.to_primitive()].label),
                             .on_click = [menu = state.menu_open] {
                                 menu.set(true).unwrap();
                             },
                             .variant = ButtonVariant::FilledTonal,
                             .trailing = [](const ButtonContentScope &scope) {
                                 return symbol(symbols::expand_more(), scope.icon_size, scope.color).unwrap();
                             } })
                        .reference(owner->anchor);
    auto picker =
        compose::Column { label("Scheme"_str, theme, TypographyRole::TitleSmall), rstd::move(selector) }.gap(4).key(
            compose::Key { "scheme"_str });
    auto controls = native(width < 540 ? LayoutKind::Column : LayoutKind::Row,
                           elements({ rstd::move(seed_group), rstd::move(picker) }))
                        .gap(20);
    Vec<Element> contrast_buttons;
    for (usize index {}; index < usize(sizeof(contrasts) / sizeof(ContrastChoice)); ++index) {
        auto
            choice =
                toggle_button({ .label = String::make(contrasts[index.to_primitive()].label),
                                .checked = index == settings.contrast,
                                .on_change =
                                    [settings = state.settings, index](bool) {
                                        settings
                                            .update([index](ColorSettings next) {
                                                next.contrast = index;
                                                return next;
                                            })
                                            .unwrap();
                                    },
                                .variant = ButtonVariant::FilledTonal });
        contrast_buttons.push(rstd::move(choice).key(compose::Key { Serial(index.to_primitive()) }));
    }
    auto contrast_group = compose::Column { label("Contrast"_str, theme, TypographyRole::TitleSmall),
                                            compose::Row { rstd::move(contrast_buttons) }.gap(4) }
                              .gap(4)
                              .key(compose::Key { "contrast"_str });
    constexpr auto apply_label = "Apply to Showcase"_str;
    auto apply = switch_control({ .label = String::make(apply_label),
                                  .checked = settings.apply_to_showcase,
                                  .on_change = [settings = state.settings](bool checked) {
                                      settings
                                          .update([checked](ColorSettings next) {
                                              next.apply_to_showcase = checked;
                                              return next;
                                          })
                                          .unwrap();
                                  } });
    auto theme_group =
        compose::Column { label(apply_label, theme, TypographyRole::TitleSmall), rstd::move(apply) }.gap(4).key(
            compose::Key { "apply-theme"_str });
    auto options = native(width < 460 ? LayoutKind::Column : LayoutKind::Row,
                          elements({ rstd::move(contrast_group), rstd::move(theme_group) }))
                       .gap(20);
    return compose::Column { rstd::move(controls), rstd::move(options), board(theme, colors, width) }.gap(16);
}

[[vui::compose]]
auto color_overlay(ColorState state, Borrowed<ColorDemo> owner) -> Element {
    if (!compose::read(state.menu_open.value()))
        return fragment();
    const auto variant = compose::read(state.settings.value()).variant;
    const auto close =
        Action<void(PopupCloseReason)> { [menu = state.menu_open](PopupCloseReason) {
            menu.set(false).unwrap();
        } };
    Vec<Element> items;
    for (usize index {}; index < usize(sizeof(variants) / sizeof(Variant)); ++index) {
        auto entry =
            legacy_dropdown_menu_item({ .slots = { .label = String::make(variants[index.to_primitive()].label) },
                                        .on_click =
                                            [state, index] {
                                                state.settings
                                                    .update([index](ColorSettings next) {
                                                        next.variant = index;
                                                        return next;
                                                    })
                                                    .unwrap();
                                                state.menu_open.set(false).unwrap();
                                            },
                                        .options = { .checked = Some(bool(index == variant)) } });
        items.push(rstd::move(entry).key(compose::Key { Serial(index.to_primitive()) }));
    }
    return legacy_dropdown_menu(
        { .anchor = owner->anchor, .items = rstd::move(items), .on_dismiss_request = close });
}
}
