// Color grid palette adapted from Mochi Compose (40a12a7), Copyright 2026 mochi-compose contributors.
// SPDX-License-Identifier: Apache-2.0
module vui.material3;
import :components.pickers.color_picker_surfaces;
import :components.pickers.color_picker_slider;
import :components.buttons.segmented_button;
import vui.material3.color;
import vui.compose;
import rstd;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;

namespace vui::material3::color_picker_detail {
void draw_color_checker(Canvas &canvas, Rect bounds, Scalar tile) {
    const auto light = color_from_argb(0xfff5f5f5_u32), dark = color_from_argb(0xffb9b9b9_u32);
    canvas.fill(Shape::rectangle(bounds), light);
    for (Scalar y = 0; y < bounds.height; y += tile) {
        const auto offset = unsigned(y / tile) % 2 == 0 ? tile : 0;
        for (Scalar x = offset; x < bounds.width; x += 2 * tile)
            canvas.fill(Shape::rectangle({ bounds.x + x, bounds.y + y, min(tile, bounds.width - x), min(tile, bounds.height - y) }), dark);
    }
}

namespace {
constexpr Index grid_columns = 12, grid_rows = 10;
constexpr Index spectrum_width = 96, spectrum_height = 80;
constexpr Scalar full_turn = 6.2831853071795864769;

auto unit(Scalar value) -> Scalar { return max(Scalar(0), min(Scalar(1), value)); }

auto byte(Scalar value) -> u8 { return u8(static_cast<unsigned char>(unit(value) * 255 + .5)); }

auto rgb_of(Argb color) -> Argb { return color & 0xffffff_u32; }

auto with_alpha_of(Argb rgb, Argb value) -> Argb { return rgb_of(rgb) | (value & 0xff000000_u32); }

auto red(Argb color) -> Scalar { return Scalar(red_from_argb(color).to_primitive()) / 255; }

auto green(Argb color) -> Scalar { return Scalar(green_from_argb(color).to_primitive()) / 255; }

auto blue(Argb color) -> Scalar { return Scalar(blue_from_argb(color).to_primitive()) / 255; }

auto wrap_fraction(Scalar value) -> Scalar { return value - __builtin_floor(value); }

auto hsl_rgb(Scalar hue, Scalar saturation, Scalar lightness) -> Argb {
    const auto chroma = (1 - __builtin_fabs(2 * lightness - 1)) * saturation;
    auto channel = [&](Scalar offset) {
        const auto wave = __builtin_fabs(6 * wrap_fraction(hue + offset) - 3) - 1;
        return byte(lightness + chroma * (unit(wave) - .5));
    };
    return argb_from_rgb(channel(0), channel(2.0 / 3), channel(1.0 / 3));
}

struct SpectrumPoint {
    Point xy;
    Scalar z;
    friend auto operator==(const SpectrumPoint &, const SpectrumPoint &) -> bool = default;
};

auto hsl_point(Argb color) -> SpectrumPoint {
    const auto r = red(color), g = green(color), b = blue(color);
    const auto low = min(r, min(g, b)), high = max(r, max(g, b));
    const auto chroma = high - low;
    const auto lightness = (high + low) * .5;
    if (chroma == 0)
        return { { 0, 1 - lightness }, 0 };
    const auto hue = (high == r ? (g - b) / chroma : high == g ? 2 + (b - r) / chroma
                                                               : 4 + (r - g) / chroma) /
                     6;
    return { { wrap_fraction(hue), 1 - lightness }, unit(chroma / (1 - __builtin_fabs(2 * lightness - 1))) };
}

enum class SpectrumModel { Hsl,
                           Hct,
                           Lab,
                           Lch };
struct SpectrumDescription {
    ref<str> name, slider;
    Index slider_max;
};
constexpr SpectrumDescription spectrum_models[] {
    { "HSL"_str, "Saturation"_str, 100 },
    { "HCT"_str, "Chroma"_str, 150 },
    { "Lab"_str, "Lightness"_str, 100 },
    { "LCH"_str, "Chroma"_str, 150 },
};

auto spectrum_color(SpectrumModel model, SpectrumPoint point) -> Argb {
    const auto x = point.xy.x, y = point.xy.y, z = point.z;
    switch (model) {
    case SpectrumModel::Hsl:
        return hsl_rgb(x, z, 1 - y);
    case SpectrumModel::Hct:
        return Hct::from(f64(x * 360), f64(z * 150), f64((1 - y) * 100)).argb();
    case SpectrumModel::Lab:
        return argb_from_lab_gamut_mapped({ f64(z * 100), f64((x * 2 - 1) * 128), f64((1 - y * 2) * 128) });
    case SpectrumModel::Lch: {
        const auto hue = f64(x * full_turn), chroma = f64(z * 150);
        return argb_from_lab_gamut_mapped({ f64((1 - y) * 100), chroma * hue.cos(), chroma * hue.sin() });
    }
    }
    return {};
}

auto spectrum_point(SpectrumModel model, Argb value) -> SpectrumPoint {
    switch (model) {
    case SpectrumModel::Hsl:
        return hsl_point(value);
    case SpectrumModel::Hct: {
        const auto hct = Hct::from_argb(value);
        return { { unit(hct.hue().to_primitive() / 360), unit(1 - hct.tone().to_primitive() / 100) },
                 unit(hct.chroma().to_primitive() / 150) };
    }
    case SpectrumModel::Lab: {
        const auto lab = lab_from_argb(value);
        return { { unit(.5 + lab.a.to_primitive() / 256), unit(.5 - lab.b.to_primitive() / 256) },
                 unit(lab.l.to_primitive() / 100) };
    }
    case SpectrumModel::Lch: {
        const auto lab = lab_from_argb(value);
        const auto hue = lab.b.atan2(lab.a).to_primitive();
        return { { wrap_fraction(hue / full_turn), unit(1 - lab.l.to_primitive() / 100) },
                 unit(lab.a.hypot(lab.b).to_primitive() / 150) };
    }
    }
    return {};
}

struct Grid {
    Argb cells[grid_columns * grid_rows];

    Grid() {
        for (Index x {}; x < grid_columns; ++x) {
            const auto gray = byte(1 - Scalar(x) / (grid_columns - 1));
            cells[x] = argb_from_rgb(gray, gray, gray);
        }
        for (Index y { 1 }; y < grid_rows; ++y) {
            const auto lightness = .16 + (y - 1) * (.78 / (grid_rows - 2));
            const auto saturation = y < grid_rows / 2 ? 1 : 1 - (y - grid_rows / 2) * .06;
            for (Index x {}; x < grid_columns; ++x)
                cells[y * grid_columns + x] = hsl_rgb((200 + x * 30) / 360.0, saturation, lightness);
        }
    }

    auto selected(Argb value) const -> Option<Point> {
        for (Index i {}; i < grid_columns * grid_rows; ++i)
            if (rgb_of(cells[i]) == rgb_of(value))
                return Some(cell_center(i));
        return None();
    }

    static auto cell_center(Index i) -> Point {
        return { (i % grid_columns + .5) / grid_columns, (i / grid_columns + .5) / grid_rows };
    }

    static auto cell_at(Point point) -> Index {
        return min(Index(point.y * grid_rows), grid_rows - 1) * grid_columns +
               min(Index(point.x * grid_columns), grid_columns - 1);
    }
};

auto palette() -> const Grid & {
    static const Grid value;
    return value;
}

auto image(Index width, Index height, auto sample) -> ImageData {
    Vec<unsigned char> bytes;
    bytes.reserve(usize(width) * usize(height) * usize(4));
    for (Index y {}; y < height; ++y) {
        for (Index x {}; x < width; ++x) {
            const auto color = sample(x, y);
            bytes.push(red_from_argb(color).to_primitive());
            bytes.push(green_from_argb(color).to_primitive());
            bytes.push(blue_from_argb(color).to_primitive());
            bytes.push(alpha_from_argb(color).to_primitive());
        }
    }
    return ImageData::rgba8_srgb(width, height, bytes.as_slice()).unwrap();
}

auto palette_image() -> const ImageData & {
    static const auto value = image(grid_columns, grid_rows, [](Index x, Index y) {
        return palette().cells[y * grid_columns + x];
    });
    return value;
}

auto spectrum_image(SpectrumModel model, Scalar z) -> ImageData {
    return image(spectrum_width, spectrum_height, [model, z](Index x, Index y) {
        return spectrum_color(model, { { Scalar(x) / (spectrum_width - 1), Scalar(y) / (spectrum_height - 1) }, z });
    });
}

constexpr Color black_edge { 0, 0, 0, .64f };
constexpr Color white_edge { 1, 1, 1, 1 };

struct Plane {
    ImageData image;
    Option<Point> marker;
    Color marker_color;
    Color focus_color;
    Scalar radius;
    bool grid;

    friend auto operator==(const Plane &, const Plane &) -> bool = default;

    auto marker_shape(Size size) const -> Shape {
        const Point center { marker->x * size.width, marker->y * size.height };
        if (!grid)
            return Shape::circle(center, min(Scalar(11), min(size.width, size.height) / 2));

        const auto half_width = size.width / (2 * grid_columns);
        const auto half_height = size.height / (2 * grid_rows);
        const auto inset = min(Scalar(1.5), min(half_width, half_height) / 2);
        return Shape::rounded_rect({ center.x - half_width + inset, center.y - half_height + inset, 2 * (half_width - inset), 2 * (half_height - inset) }, 3);
    }
};

using PickPoint = Action<void(Point)>;

auto keyboard_point(vui::Key key, Point current, bool grid) -> Option<Point> {
    const auto step_x = grid ? 1.0 / grid_columns : .02;
    const auto step_y = grid ? 1.0 / grid_rows : .02;
    switch (key) {
    case vui::Key::Left:
        return Some(Point { unit(current.x - step_x), current.y });
    case vui::Key::Right:
        return Some(Point { unit(current.x + step_x), current.y });
    case vui::Key::Up:
        return Some(Point { current.x, unit(current.y - step_y) });
    case vui::Key::Down:
        return Some(Point { current.x, unit(current.y + step_y) });
    case vui::Key::Home:
        return Some(Point { 0, 0 });
    case vui::Key::End:
        return Some(Point { 1, 1 });
    default:
        return None();
    }
}
} // namespace

auto make_rainbow_ring(Index resolution, Scalar inner_radius, Scalar outer_radius, bool clockwise) -> ImageData {
    return image(resolution, resolution, [resolution, inner_radius, outer_radius, clockwise](Index x, Index y) {
        const auto dx = (x + .5) / resolution - .5, dy = (y + .5) / resolution - .5;
        const auto radius = __builtin_sqrt(dx * dx + dy * dy);
        const auto angle = __builtin_atan2(clockwise ? dy : -dy, dx) / full_turn;
        const auto coverage = unit(min(radius - inner_radius, outer_radius - radius) * resolution + .5);
        return (hsl_rgb(angle, 1, .5) & 0xffffff_u32) | (byte(coverage).into<u32>() << 24_u64);
    });
}

struct PlaneNode {
    static constexpr bool auto_invalidate = false;

    Plane plane;
    PickPoint picked;
    Option<PointerKey> pointer;
    bool focused {};

    void pick_input(EventContext &context, UiId id) {
        const auto *visual = context.visual(id);
        const auto point = context.content_position();
        if (!visual || !point)
            return;
        const auto size = visual->content_geometry.size;
        if (size.width > 0 && size.height > 0)
            picked({ unit(point->x / size.width), unit(point->y / size.height) });
    }

    auto semantic_point(SemanticsAction action) const -> Option<Point> {
        if (action != SemanticsAction::Increment && action != SemanticsAction::Decrement)
            return None();
        const int direction = action == SemanticsAction::Increment ? 1 : -1;
        const auto current = plane.marker ? *plane.marker : Point {};
        if (!plane.grid)
            return Some(Point { unit(current.x + direction * .02), current.y });
        const auto cell = int(Grid::cell_at(current));
        const auto next = max(0, min(cell + direction, int(grid_columns * grid_rows - 1)));
        return Some(Grid::cell_center(Index(next)));
    }

    void handle(EventContext &context, const RoutedEvent &event) {
        if (event.target != event.current)
            return;
        const auto &input = event.input;
        if (input.type == EventType::FocusGained || input.type == EventType::FocusLost) {
            focused = input.type == EventType::FocusGained;
            (void)context.document().invalidate_paint(event.current);
            return;
        }
        if (input.type == EventType::KeyDown || input.type == EventType::SemanticAction) {
            if (input.type == EventType::KeyDown && (input.modifiers.control || input.modifiers.alt || input.modifiers.meta))
                return;
            const auto current = plane.marker ? *plane.marker : Point {};
            const auto next = input.type == EventType::KeyDown
                                  ? keyboard_point(input.key, current, plane.grid)
                                  : semantic_point(input.semantic_action);
            if (next) {
                picked(*next);
                context.prevent_default();
                context.stop_propagation();
            }
            return;
        }
        const PointerKey key { input.device, input.pointer };
        if (input.type == EventType::PointerDown) {
            if (pointer || (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary) ||
                !context.capture_pointer(PointerCaptureMode::Exclusive))
                return;
            pointer = Some(PointerKey(key));
            context.retain_focus_on_pointer_press();
        } else if (!pointer || *pointer != key) {
            return;
        } else if (input.type == EventType::PointerCancel || input.type == EventType::CaptureLost) {
            pointer = None();
            return;
        } else if (input.type == EventType::PointerUp) {
            if (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary)
                return;
            pointer = None();
            (void)context.release_pointer();
        } else if (input.type != EventType::PointerMove) {
            return;
        }
        pick_input(context, event.current);
        context.prevent_default();
        context.stop_propagation();
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        const auto size = context.paint().size();
        const auto surface = Shape::rounded_rect({ 0, 0, size.width, size.height }, plane.radius);
        if (surface.empty())
            return context.draw_content();
        auto &canvas = context.paint().canvas();
        canvas.save();
        canvas.clip(surface);
        const Rect source { 0, 0, Scalar(plane.image.width()), Scalar(plane.image.height()) };
        canvas.image(plane.image, surface.bounds, source, plane.grid ? ImageSampling::Nearest : ImageSampling::Linear);
        if (plane.marker) {
            const auto marker = plane.marker_shape(size);
            if (!plane.grid)
                canvas.fill(marker, plane.marker_color);
            canvas.border(marker, 4, black_edge);
            canvas.border(marker, 2, white_edge);
        }
        canvas.restore();
        if (focused)
            canvas.border(surface, 2, plane.focus_color);
        return context.draw_content();
    }
};
} // namespace vui::material3::color_picker_detail

namespace rstd {
using vui::material3::color_picker_detail::PlaneNode;
template <>
struct Impl<vui::Behavior, PlaneNode> : ImplBase<PlaneNode> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <>
struct Impl<vui::DrawModifier, PlaneNode> : ImplBase<PlaneNode> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace vui::material3::color_picker_detail {
namespace {
struct PlaneModifier {
    using Node = PlaneNode;
    Plane plane;
    PickPoint picked;

    auto create() const -> ComposeResult<Node> { return Ok(Node { plane, picked }); }
    auto update(Node &node, BehaviorContext &context) const -> ComposeResult<empty> {
        node.picked = picked;
        if (node.plane == plane)
            return Ok(empty {});
        node.plane = plane;
        context.invalidate_draw();
        return Ok(empty {});
    }
};

auto surface(Plane plane, Scalar width, ref<str> label, Argb color, PickPoint picked) -> Element {
    const auto height = min(Scalar(260), width * grid_rows / grid_columns);
    auto contents = focusable(native(LayoutKind::Leaf).style(NodeStyleBuilder {}.width(width).height(height).build()));
    return with_semantics(rstd::move(contents), { .role = SemanticsRole::Slider, .label = String::make(label), .value = rstd::format("#{:06X}", rgb_of(color)), .actions = semantics_action_mask(SemanticsAction::Increment) | semantics_action_mask(SemanticsAction::Decrement) })
        .behavior(PlaneModifier { rstd::move(plane), rstd::move(picked) });
}

struct SpectrumPick {
    SpectrumModel model;
    SpectrumPoint point;
    Argb emitted;
    friend auto operator==(const SpectrumPick &, const SpectrumPick &) -> bool = default;
};

} // namespace

auto picker_grid(Argb value, ColorPickerChange changed, Scalar width, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    return surface({ palette_image(), palette().selected(value), {}, theme.colors.primary, theme.shapes.medium.radii.top_left, true },
                   width,
                   "Color grid"_str,
                   value,
                   PickPoint { [value, changed](Point point) {
                       const auto next = with_alpha_of(palette().cells[Grid::cell_at(point)], value);
                       if (next != value)
                           changed(next);
                   } });
}

auto picker_spectrum(Argb value, ColorPickerChange changed, Scalar width, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    const auto models = compose::state(SpectrumModel::Hsl);
    const auto picks = compose::state(Option<SpectrumPick> {});
    const auto model = compose::read(models).value();
    const auto last = compose::read(picks).value();
    const auto point = last && last->model == model && rgb_of(last->emitted) == rgb_of(value) ? last->point
                                                                                              : spectrum_point(model, value);
    const auto &description = spectrum_models[unsigned(model)];
    const auto step = Scalar(1) / description.slider_max;
    const auto z_sample = Index(point.z * description.slider_max + .5);
    auto cached = compose::remember<ImageData>(
        EffectKeys { compose::Key { Serial(model) }, compose::Key { Serial(z_sample) } },
        [model, z = z_sample * step] {
            return spectrum_image(model, z);
        });
    auto texture = *require(cached.get(), source);
    const auto pick = [picks, model, value, changed](SpectrumPoint next) {
        const auto selected = with_alpha_of(spectrum_color(model, next), value);
        (void)picks.set(Some(SpectrumPick { model, next, selected }));
        if (selected != value)
            changed(selected);
    };
    Vec<SegmentedButtonItem> items;
    for (unsigned i {}; i < sizeof(spectrum_models) / sizeof(spectrum_models[0]); ++i) {
        items.push({ .key = compose::Key { spectrum_models[i].name },
                     .label = String::make(spectrum_models[i].name),
                     .selected = i == unsigned(model) });
    }
    auto selector = single_choice_segmented_button_row(rstd::move(items), Action<void(compose::Key)> { [models](compose::Key selected) {
                                                           for (unsigned i {}; i < sizeof(spectrum_models) / sizeof(spectrum_models[0]); ++i)
                                                               if (selected == compose::Key { spectrum_models[i].name }) {
                                                                   (void)models.set(SpectrumModel(i));
                                                                   return;
                                                               }
                                                       } },
                                                       { .show_default_icon = false, .size = Some(ButtonSize::ExtraSmall) })
                        .style(NodeStyleBuilder {}.width(width).build());
    auto plane = surface({ rstd::move(texture), Some(Point(point.xy)), color_from_argb(with_alpha_of(value, 0xff000000_u32)), theme.colors.primary, theme.shapes.medium.radii.top_left, false },
                         width,
                         "Color spectrum"_str,
                         value,
                         PickPoint { [pick, z = point.z](Point next) {
                             pick({ next, z });
                         } });
    const auto typography = theme.typography.get(TypographyRole::LabelMedium).format();
    auto number = model == SpectrumModel::Hsl ? rstd::format("{}%", z_sample) : rstd::format("{}", z_sample);
    auto labels = compose::Stack {
        compose::text(description.slider).format(typography).color(theme.colors.on_surface),
        compose::text(number.as_str()).format(typography).color(theme.colors.on_surface_variant).align_x(Alignment::End).align_y(Alignment::Center),
    }
                      .width(width);
    auto level = picker_slider(String::make(description.slider), point.z, ValueAction { [pick, xy = point.xy](Scalar next) {
                                   pick({ xy, next });
                               } },
                               { .step = step, .keyboard_step = step },
                               width,
                               { spectrum_color(model, { point.xy, 0 }), spectrum_color(model, { point.xy, 1 }), value | 0xff000000_u32 },
                               source);
    return compose::Column { rstd::move(selector), rstd::move(plane), compose::Column { rstd::move(labels), rstd::move(level) }.gap(2) }
        .gap(8);
}
} // namespace vui::material3::color_picker_detail
