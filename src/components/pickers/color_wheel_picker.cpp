module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.pickers.color_wheel_picker;
import :components.pickers.color_picker_icons;
import :components.pickers.color_picker_slider;
import :components.pickers.color_picker_surfaces;
import :components.buttons.segmented_button;
import :components.popups.alert_dialog;
import :styles.text;
import vui.image;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::sync::Arc;

namespace vui::material3 {
namespace {
constexpr Scalar tau = 6.2831853071795864769;
constexpr Scalar outer = .495, inner = .403;
constexpr Color white { 1, 1, 1, 1 }, black { 0, 0, 0, 1 };

auto unit(Scalar value) -> Scalar { return max(Scalar(0), min(Scalar(1), value)); }
auto wrap(Scalar value) -> Scalar { return value - __builtin_floor(value); }
auto byte(Scalar value) -> u8 { return u8(static_cast<unsigned char>(unit(value) * 255 + .5)); }
auto alpha(Argb value) -> Scalar { return alpha_from_argb(value).to_primitive() / 255.0; }

struct Hsv {
    Scalar hue {}, saturation {}, value {};
    auto operator==(const Hsv &) const -> bool = default;
};

auto hsv_from(Argb color, Hsv previous = {}) -> Hsv {
    const auto r = red_from_argb(color).to_primitive() / 255.0;
    const auto g = green_from_argb(color).to_primitive() / 255.0;
    const auto b = blue_from_argb(color).to_primitive() / 255.0;
    const auto high = max(r, max(g, b)), low = min(r, min(g, b));
    const auto chroma = high - low;
    if (chroma == 0)
        return { previous.hue, high == 0 ? previous.saturation : Scalar(0), high };
    const auto hue = high == r ? (g - b) / chroma : high == g ? 2 + (b - r) / chroma
                                                              : 4 + (r - g) / chroma;
    return { wrap(hue / 6), chroma / high, high };
}

auto hue_channel(Scalar hue, Scalar offset) -> Scalar {
    return unit(__builtin_fabs(6 * wrap(hue + offset) - 3) - 1);
}

auto hsv_argb(Hsv hsv, Scalar opacity = 1) -> Argb {
    const auto channel = [&](Scalar offset) {
        return byte(hsv.value * (1 - hsv.saturation * (1 - hue_channel(hsv.hue, offset))));
    };
    return argb_from_rgba(channel(0), channel(2.0 / 3), channel(1.0 / 3), byte(opacity));
}

auto angle_at(Point point) -> Scalar { return wrap(__builtin_atan2(-point.y, point.x) / tau); }

struct TriangleWeights {
    Scalar hue, white, black;
};

// Unrotated vertices are (inner, 0) and (-inner/2, +/- sqrt(3)*inner/2).
constexpr Scalar half_height = inner * .866025403784438647;

auto weights_at(Point point) -> TriangleWeights {
    const auto hue = (point.x / inner + .5) / 1.5;
    const auto remainder = 1 - hue;
    return { hue, (remainder + point.y / half_height) / 2, (remainder - point.y / half_height) / 2 };
}

auto triangle_point(Hsv hsv) -> Point {
    const auto hue = hsv.saturation * hsv.value;
    const auto white = (1 - hsv.saturation) * hsv.value;
    return { inner * (1.5 * hue - .5), half_height * (white - (1 - hsv.value)) };
}

auto rotation(Scalar hue) -> Transform {
    const auto c = __builtin_cos(hue * tau), s = __builtin_sin(hue * tau);
    return { c, -s, s, c, 0, 0 };
}

auto color_image(Index size, auto sample) -> Result<ImageData, ImageReadError> {
    Vec<unsigned char> bytes;
    bytes.reserve(usize(size) * usize(size) * usize(4));
    for (Index y {}; y < size; ++y) {
        for (Index x {}; x < size; ++x) {
            const auto color = sample(Point { (x + .5) / size - .5, (y + .5) / size - .5 });
            bytes.push(red_from_argb(color).to_primitive());
            bytes.push(green_from_argb(color).to_primitive());
            bytes.push(blue_from_argb(color).to_primitive());
            bytes.push(alpha_from_argb(color).to_primitive());
        }
    }
    auto image = ImageData::rgba8_srgb(size, size, bytes.as_slice());
    if (image.is_err())
        return Err(ImageReadError { .stage = ImageReadStage::Pixels, .pixels = Some(image.unwrap_err()) });
    return Ok(rstd::move(image).unwrap());
}

auto ring_image() -> const ImageData & {
    static const auto ring = color_picker_detail::make_rainbow_ring(256, inner, outer, false);
    return ring;
}

auto triangle_outline() -> const Path & {
    static constexpr PathCommand commands[] {
        { PathVerb::Move, { inner, 0 } },
        { PathVerb::Line, { -inner / 2, half_height } },
        { PathVerb::Line, { -inner / 2, -half_height } },
        { PathVerb::Close },
    };
    static const auto path = Path::create(slice<PathCommand>::from_array(commands)).unwrap();
    return path;
}

auto triangle_image(Scalar hue, Index size) -> Result<ImageData, ImageReadError> {
    const auto r = hue_channel(hue, 0), g = hue_channel(hue, 2.0 / 3), b = hue_channel(hue, 1.0 / 3);
    return color_image(size, [r, g, b](Point p) {
        const auto w = weights_at(p);
        // Extend opaque colors beyond the edge so only the Canvas clip supplies antialiasing.
        const auto hue = max(Scalar(0), w.hue), white = max(Scalar(0), w.white);
        const auto sum = hue + white + max(Scalar(0), w.black);
        return argb_from_rgb(byte((r * hue + white) / sum), byte((g * hue + white) / sum), byte((b * hue + white) / sum));
    });
}

struct WheelTriangleProvider {
    static constexpr Index size = 96;
    Index degree;
};
}
}

namespace rstd {
using vui::material3::WheelTriangleProvider;

template <>
struct Impl<vui::ImageProvider, WheelTriangleProvider> : ImplBase<WheelTriangleProvider> {
    auto obtain_key(const vui::ImageConfiguration &) const -> Result<vui::ImageKey, vui::ImageReadError> {
        return Ok(vui::ImageKey::make<WheelTriangleProvider>("wheel-triangle"_Str, { vui::Serial(self().degree), WheelTriangleProvider::size }));
    }

    auto load(const vui::ImageKey &key) const -> Result<vui::ImageData, vui::ImageReadError> {
        const auto variants = key.variants();
        return vui::material3::triangle_image(variants[usize(0)] / 360.0, vui::Index(variants[usize(1)]));
    }
};
}

namespace vui::material3 {
namespace {
using HsvAction = Action<void(Hsv)>;
enum class WheelRegion { Hue,
                         Triangle };

auto wheel_region(Point point, Scalar hue) -> Option<WheelRegion> {
    const auto radius_squared = point.x * point.x + point.y * point.y;
    if (radius_squared >= inner * inner && radius_squared <= outer * outer)
        return Some(WheelRegion::Hue);
    const auto weights = weights_at(rotation(-hue).map(point));
    if (min(weights.hue, min(weights.white, weights.black)) >= -1e-9)
        return Some(WheelRegion::Triangle);
    return None();
}

auto wheel_pick(Hsv hsv, WheelRegion region, Point point) -> Hsv {
    if (region == WheelRegion::Hue) {
        if (point.x != 0 || point.y != 0)
            hsv.hue = angle_at(point);
    } else {
        const auto w = weights_at(rotation(-hsv.hue).map(point));
        const auto h = unit(w.hue), white = unit(w.white), black = unit(w.black);
        hsv.value = (h + white) / (h + white + black);
        if (h + white > 1e-9)
            hsv.saturation = h / (h + white);
    }
    return hsv;
}

auto dial_key(Hsv hsv, const InputEvent &event) -> Option<Hsv> {
    if (event.modifiers.control || event.modifiers.alt || event.modifiers.meta)
        return None();
    if (event.type == EventType::SemanticAction) {
        if (event.semantic_action != SemanticsAction::Increment && event.semantic_action != SemanticsAction::Decrement)
            return None();
        hsv.hue = wrap(hsv.hue + (event.semantic_action == SemanticsAction::Increment ? 1 : -1) / 360.0);
        return Some(Hsv(hsv));
    }
    switch (event.key) {
    case vui::Key::Left:
    case vui::Key::Right: {
        const auto direction = event.key == vui::Key::Right ? 1 : -1;
        if (event.modifiers.shift)
            hsv.saturation = unit(hsv.saturation + direction * .01);
        else
            hsv.hue = wrap(hsv.hue + direction / 360.0);
        break;
    }
    case vui::Key::Up:
    case vui::Key::Down:
        hsv.value = unit(hsv.value + (event.key == vui::Key::Up ? .01 : -.01));
        break;
    default:
        return None();
    }
    return Some(Hsv(hsv));
}
} // namespace

namespace color_picker_detail {
struct WheelNode {
    static constexpr bool auto_invalidate = false;

    struct Drag {
        PointerKey key;
        WheelRegion region;
    };
    Hsv hsv;
    ImageData triangle;
    HsvAction changed;
    Color focus;
    Option<Drag> drag;
    bool focused {};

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
            if (auto next = dial_key(hsv, input)) {
                changed(*next);
                context.prevent_default();
                context.stop_propagation();
            }
            return;
        }
        const PointerKey key { input.device, input.pointer };
        const bool down = input.type == EventType::PointerDown;
        if ((!down && (!drag || drag->key != key)) || (down && (drag ||
                                                                (input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary))))
            return;
        if (input.type == EventType::PointerCancel || input.type == EventType::CaptureLost) {
            drag = None();
            return;
        }
        const auto *visual = context.visual(event.current);
        const auto position = context.content_position();
        if (!visual || !position)
            return;
        const auto size = visual->content_geometry.size;
        const auto extent = min(size.width, size.height);
        if (extent <= 0)
            return;
        const Point point { (position->x - size.width / 2) / extent, (position->y - size.height / 2) / extent };
        if (down) {
            const auto region = wheel_region(point, hsv.hue);
            if (!region || !context.capture_pointer(PointerCaptureMode::Exclusive))
                return;
            drag = Some(Drag { key, *region });
            context.retain_focus_on_pointer_press();
        } else if (input.type != EventType::PointerMove && input.type != EventType::PointerUp) {
            return;
        } else if (input.type == EventType::PointerUp && input.pointer_kind != PointerKind::Touch && input.button != PointerButton::Primary) {
            return;
        }
        const auto region = drag->region;
        if (input.type == EventType::PointerUp) {
            drag = None();
            (void)context.release_pointer();
        }
        changed(wheel_pick(hsv, region, point));
        context.prevent_default();
        context.stop_propagation();
    }

    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        auto &canvas = paint.canvas();
        const auto size = paint.size();
        const auto extent = min(size.width, size.height);
        if (extent <= 0)
            return context.draw_content();
        const Point center { size.width / 2, size.height / 2 };
        const auto ring = ring_image();
        canvas.image(ring, { center.x - extent / 2, center.y - extent / 2, extent, extent }, { 0, 0, Scalar(ring.width()), Scalar(ring.height()) });
        canvas.save();
        auto transform = rotation(hsv.hue);
        transform.tx = center.x;
        transform.ty = center.y;
        canvas.transform(transform);
        canvas.save();
        canvas.transform({ extent, 0, 0, extent, 0, 0 });
        canvas.clip_path(triangle_outline());
        canvas.image(triangle, { -.5, -.5, 1, 1 }, { 0, 0, Scalar(triangle.width()), Scalar(triangle.height()) });
        canvas.restore();
        const auto handle = Shape::rounded_rect({ inner * extent - 3, -2.5, (outer - inner) * extent + 6, 5 }, 2.5);
        canvas.fill(handle, black);
        canvas.fill(handle.inset(1), white);
        const auto position = triangle_point(hsv);
        const auto marker = Shape::circle({ position.x * extent, position.y * extent }, 7);
        canvas.border(marker, 3, black);
        canvas.border(marker, 1.5, white);
        canvas.restore();
        if (focused)
            canvas.border(Shape::circle(center, max(Scalar(0), extent / 2 - 1)), 2, focus);
        return context.draw_content();
    }
};
} // namespace color_picker_detail
} // namespace vui::material3

namespace rstd {
using vui::material3::color_picker_detail::WheelNode;
template <>
struct Impl<vui::Behavior, WheelNode> : ImplBase<WheelNode> {
    void handle(vui::EventContext &context, const vui::RoutedEvent &event) { self().handle(context, event); }
};
template <>
struct Impl<vui::DrawModifier, WheelNode> : ImplBase<WheelNode> {
    auto draw(vui::ModifierDrawContext &context) -> Result<empty, vui::UiError> { return self().draw(context); }
};
} // namespace rstd

namespace vui::material3 {
namespace {
struct WheelPaint {
    using Node = color_picker_detail::WheelNode;
    Hsv hsv;
    ImageData triangle;
    HsvAction changed;
    Color focus;

    auto create() const -> ComposeResult<Node> { return Ok(Node { hsv, triangle, changed, focus }); }
    auto update(Node &node, BehaviorContext &context) const -> ComposeResult<empty> {
        node.changed = changed;
        if (node.hsv == hsv && node.triangle == triangle && node.focus == focus)
            return Ok(empty {});
        node.hsv = hsv;
        node.triangle = triangle;
        node.focus = focus;
        context.invalidate_draw();
        return Ok(empty {});
    }
};

[[vui::compose]]
auto wheel(Hsv hsv, HsvAction changed, Scalar extent, const Theme &theme, source_location source) -> Element {
    const auto degree = Index(hsv.hue * 360 + .5) % 360;
    auto cache = remember<Rc<ImageLoader>>([] {
        constexpr Serial capacity = 64;
        constexpr Serial size = WheelTriangleProvider::size;
        return rstd::rc::make_rc<ImageLoader>(ImageLoaderLimits { usize(capacity), capacity * size * size * 4 });
    });
    const auto &loader = *require(cache.get(), source);
    auto bitmap = remember<ImageData>(EffectKeys { compose::Key { Serial(degree) } }, [loader = loader.clone(), degree, source] {
        return require(loader->resolve(WheelTriangleProvider { degree }), [](Arc<ImageReadError>) {
            auto error = ComposeError(ComposeStage::Evaluation);
            error.operation = "generate color wheel triangle"_Str;
            return error;
        },
                       source);
    });
    auto node = focusable(native(LayoutKind::Leaf).width(extent).height(extent).align_x(Alignment::Center));
    return with_semantics(rstd::move(node), { .role = SemanticsRole::Slider, .label = "Hue wheel"_Str, .value = rstd::format("{:.0}°", hsv.hue * 360), .actions = semantics_action_mask(SemanticsAction::Increment) | semantics_action_mask(SemanticsAction::Decrement) })
        .behavior(WheelPaint { hsv, *require(bitmap.get(), source), changed, theme.colors.primary });
}

enum class Channel { Hue,
                     Saturation,
                     Value,
                     Red,
                     Green,
                     Blue,
                     Alpha };
struct ChannelSpec {
    ref<str> name, short_name;
    unsigned maximum;
};
constexpr ChannelSpec specs[] {
    { "Hue"_str, "H"_str, 360 },
    { "Saturation"_str, "S"_str, 100 },
    { "Brightness"_str, "V"_str, 100 },
    { "Red"_str, "R"_str, 255 },
    { "Green"_str, "G"_str, 255 },
    { "Blue"_str, "B"_str, 255 },
    { "Alpha"_str, "A"_str, 255 },
};

struct EditedColor {
    Argb argb;
    Hsv hsv;
    auto operator==(const EditedColor &) const -> bool = default;

    auto amount(Channel channel) const -> unsigned {
        switch (channel) {
        case Channel::Hue:
            return unsigned(hsv.hue * 360 + .5);
        case Channel::Saturation:
            return unsigned(hsv.saturation * 100 + .5);
        case Channel::Value:
            return unsigned(hsv.value * 100 + .5);
        case Channel::Red:
            return red_from_argb(argb).to_primitive();
        case Channel::Green:
            return green_from_argb(argb).to_primitive();
        case Channel::Blue:
            return blue_from_argb(argb).to_primitive();
        case Channel::Alpha:
            return alpha_from_argb(argb).to_primitive();
        }
        return 0;
    }

    auto with_hsv(Hsv next) const -> EditedColor { return { hsv_argb(next, alpha(argb)), next }; }

    auto with_channel(Channel channel, unsigned amount) const -> EditedColor {
        auto next = hsv;
        switch (channel) {
        case Channel::Hue:
            next.hue = amount / 360.0;
            return with_hsv(next);
        case Channel::Saturation:
            next.saturation = amount / 100.0;
            return with_hsv(next);
        case Channel::Value:
            next.value = amount / 100.0;
            return with_hsv(next);
        case Channel::Alpha:
            return { (argb & 0xffffff_u32) | (u32(amount) << 24_u64), next };
        case Channel::Red:
        case Channel::Green:
        case Channel::Blue: {
            const auto shift = u64((unsigned(Channel::Blue) - unsigned(channel)) * 8);
            const auto rgb = (argb & ~(0xff_u32 << shift)) | (u32(amount) << shift);
            return { rgb, hsv_from(rgb, next) };
        }
        }
        return *this;
    }
};

auto channel_number(ref<str> text, unsigned maximum) -> Option<unsigned> {
    if (text->is_empty())
        return None();
    unsigned result = 0;
    for (auto byte : text->as_bytes()) {
        const auto digit = byte.to_primitive();
        if (digit < '0' || digit > '9')
            return None();
        result = result * 10 + unsigned(digit - '0');
    }
    return result <= maximum ? Some(unsigned(result)) : None<unsigned>();
}

auto numeric_input(ref<str> value) -> bool {
    return value->is_empty() || bool(channel_number(value, 999));
}

using NumberAction = Action<void(unsigned)>;

constexpr Scalar stepper_width = 60, stepper_height = 24, step_button_width = 18;

auto step_button(ref<str> label, VectorIcon glyph, ClickAction click, const Theme &theme) -> Element {
    auto icon = symbol(glyph, 12, theme.colors.on_surface_variant).unwrap();
    auto style = button_style(theme, ButtonVariant::Text);
    style.content = theme.colors.on_surface;
    style.content_padding = {};
    style.minimum_width = step_button_width;
    style.minimum_interactive_size = 0;
    style.container_height = stepper_height / 2;
    const auto corners = ShapeSpec::rounded(4);
    auto entry = button(rstd::move(icon), rstd::move(click), { .variant = ButtonVariant::Text, .style = Some(style), .shapes = Some(ButtonShapes { corners, corners }), .indication = { .focus = ButtonFocusIndication::InsetRing } });
    auto info = Button::default_semantics();
    info.label = String::make(label);
    return with_semantics(rstd::move(entry), rstd::move(info));
}

[[vui::compose]]
auto stepper(Channel channel, unsigned amount, NumberAction changed, const Theme &theme) -> Element {
    const auto &spec = specs[unsigned(channel)];
    auto model = remember<TextEdit>([amount] {
        return TextEdit::create(rstd::format("{}", amount).as_str(), { .max_graphemes = 3, .input_filter = numeric_input }).unwrap();
    });
    const auto &editor = *require(model.get());
    effect(EffectKeys { compose::Key { Serial(amount) } }, [editor = editor.clone(), amount, maximum = spec.maximum]() mutable {
        auto state = editor.state();
        if (state && channel_number(state->text.text(), maximum) != Some(unsigned(amount)))
            (void)editor.set_text(rstd::format("{}", amount).as_str());
        return EffectLease {};
    });
    auto format = theme.typography.get(TypographyRole::LabelSmall).format();
    format.wrap = TextWrap::None;
    format.alignment = TextAlignment::Center;
    auto number = basic_text_field(editor, { .appearance = { .format = format, .text = theme.colors.on_surface, .selection = theme.colors.primary_container, .caret = theme.colors.primary }, .semantic_label = rstd::format("{} value", spec.name), .max_lines = 1, .select_all_on_focus = true, .propagate_escape = true, .edited = Some(TextFieldEditedAction { [changed, maximum = spec.maximum](const TextEditState &state) {
                                                                                                                                                                                                                                                                                                                                if (auto parsed = channel_number(state.text.text(), maximum))
                                                                                                                                                                                                                                                                                                                                    changed(*parsed);
                                                                                                                                                                                                                                                                                                                            } }) });
    number = on_focus_changed(rstd::move(number), FocusChangedAction { [editor = editor.clone(), amount, maximum = spec.maximum](FocusState focus) mutable {
                                  if (!focus.is_focused) {
                                      auto state = editor.state();
                                      if (state && !channel_number(state->text.text(), maximum))
                                          (void)editor.set_text(rstd::format("{}", amount).as_str());
                                  }
                              } });
    auto up = step_button(rstd::format("Increase {}", spec.name).as_str(), color_picker_detail::arrow_drop_up, ClickAction { [changed, channel, amount, maximum = spec.maximum] {
                              changed(amount == maximum && channel == Channel::Hue ? 1 : min(amount + 1, maximum));
                          } },
                          theme);
    auto down = step_button(rstd::format("Decrease {}", spec.name).as_str(), color_picker_detail::arrow_drop_down, ClickAction { [changed, channel, amount, maximum = spec.maximum] {
                                changed(amount > 0 ? amount - 1 : channel == Channel::Hue ? maximum - 1
                                                                                          : 0);
                            } },
                            theme);
    return compose::Row { rstd::move(number).width(stepper_width - step_button_width).height(stepper_height),
                          compose::Column { rstd::move(up), rstd::move(down) } }
        .style(NodeStyleBuilder {}.width(stepper_width).height(stepper_height).radius(4).background(theme.colors.surface_container_highest).build());
}

[[vui::compose]]
auto channel_row(Channel channel, EditedColor color, Action<void(EditedColor)> edit, Scalar width, const Theme &theme) -> Element {
    const auto &spec = specs[unsigned(channel)];
    const auto amount = color.amount(channel);
    const auto low = color.with_channel(channel, 0).argb;
    const auto high = color.with_channel(channel, spec.maximum).argb;
    auto changed = NumberAction { [color, channel, edit](unsigned next) {
        edit(color.with_channel(channel, next));
    } };
    constexpr Scalar label_width = 16, gap = 8;
    using color_picker_detail::ColorPickerTrack;
    auto colors = color_picker_detail::ColorPickerSliderColors { low, high, high | 0xff000000_u32 };
    if (channel == Channel::Hue) {
        colors.track = ColorPickerTrack::Hue;
        colors.thumb = hsv_argb({ color.hsv.hue, 1, 1 });
    } else if (channel == Channel::Alpha) {
        colors.track = ColorPickerTrack::Alpha;
        colors.thumb = color.argb;
    }
    auto slider = color_picker_detail::picker_slider(String::make(spec.name), Scalar(amount), ValueAction { [changed](Scalar next) {
                                                         changed(unsigned(next));
                                                     } },
                                                     { .maximum = Scalar(spec.maximum), .step = 1, .keyboard_step = 1 },
                                                     width - label_width - stepper_width - 2 * gap,
                                                     colors)
                      .align_y(Alignment::Center);
    auto name = vui::material3::text(spec.short_name, { .role = TypographyRole::LabelMedium, .color = Some(Color(theme.colors.on_surface_variant)) })
                    .width(label_width)
                    .align_y(Alignment::Center);
    return compose::Row { rstd::move(name), rstd::move(slider), stepper(channel, amount, changed, theme).align_y(Alignment::Center) }.gap(gap);
}

auto caption_hex(Argb value, bool supports_alpha) -> String {
    const auto rgb = value & 0xffffff_u32;
    return supports_alpha ? rstd::format("#{:06X}{:02X}", rgb, alpha_from_argb(value)) : rstd::format("#{:06X}", rgb);
}

[[vui::compose]]
auto wheel_picker_body(Argb value, ColorPickerChange changed, ColorWheelPickerOptions options, Scalar width, source_location source) -> Element {
    const auto theme = require(current_theme(), source);
    auto editor = compose::state(EditedColor { value, hsv_from(value) });
    const auto remembered = read(editor).value();
    const auto current = remembered.argb == value ? remembered : EditedColor { value, hsv_from(value, remembered.hsv) };
    if (remembered.argb != value)
        on_commit([editor, current](CommittedContext &) {
            return editor.set(current);
        });
    auto edit = Action<void(EditedColor)> { [editor, value, changed](EditedColor next) {
        (void)editor.set(next);
        if (next.argb != value)
            changed(next.argb);
    } };

    auto mode = compose::state(false);
    const bool rgb = read(mode).value();
    Vec<SegmentedButtonItem> modes;
    modes.push({ compose::Key { "hsv"_str }, "HSV"_Str, !rgb });
    modes.push({ compose::Key { "rgb"_str }, "RGB"_Str, rgb });
    auto select = single_choice_segmented_button_row(rstd::move(modes), Action<void(compose::Key)> { [mode](compose::Key choice) {
                                                         (void)mode.set(choice == compose::Key { "rgb"_str });
                                                     } },
                                                     { .show_default_icon = false, .size = Some(ButtonSize::ExtraSmall) });
    auto preview = native(LayoutKind::Leaf).style(NodeStyleBuilder {}.width(20).height(20).radius(4).background(color_from_argb(value)).vertical(Alignment::Center).build());
    auto preview_line = compose::Row {
        rstd::move(preview),
        vui::material3::text(caption_hex(value, options.supports_alpha).as_str(), { .role = TypographyRole::LabelMedium })
            .align_y(Alignment::Center),
    }
                            .gap(8)
                            .align_y(Alignment::Center);
    auto header = width >= 224
                      ? compose::Row { rstd::move(preview_line), compose::Stack {}.weight(1).hit_self(false), rstd::move(select) }.width(width).gap(8)
                      : compose::Column { rstd::move(preview_line), rstd::move(select).align_x(Alignment::End) }.width(width).gap(4);
    Vec<Element> rows;
    if (options.show_wheel)
        rows.push(wheel(current.hsv, HsvAction { [current, edit](Hsv next) {
                            edit(current.with_hsv(next));
                        } },
                        min(width, Scalar(240)),
                        theme,
                        source));
    rows.push(rstd::move(header));
    const auto first = rgb ? unsigned(Channel::Red) : unsigned(Channel::Hue);
    for (unsigned i = first; i < first + 3; ++i) {
        auto group = compose::group(compose::Key { Serial(i) });
        rows.push(channel_row(Channel(i), current, edit, width, theme));
    }
    if (options.supports_alpha)
        rows.push(channel_row(Channel::Alpha, current, edit, width, theme));
    return compose::Column { rstd::move(rows) }.width(width).gap(6);
}

struct ColorDraft {
    Argb initial, value;
    auto operator==(const ColorDraft &) const -> bool = default;
};
} // namespace

auto color_wheel_picker(Argb value, ColorPickerChange changed, ColorWheelPickerOptions options, source_location source) -> Element {
    require(finite(options.max_width) && options.max_width > 0, "color wheel width is invalid"_str, source);
    return with_constraints(compose::Key { "color-wheel-picker"_str }, [value, changed, options, source](CompositionContext &, LayoutConstraints limits) {
        const auto width = min(options.max_width, limits.max_width.unwrap_or(options.max_width));
        return width > 0 ? wheel_picker_body(value, changed, options, width, source) : fragment();
    },
                            source);
}

auto color_wheel_picker_dialog(String title, Argb initial, ColorPickerChange confirmed, Action<void()> dismissed,
                               ColorWheelPickerOptions options, source_location source) -> Element {
    auto draft = compose::state(ColorDraft { initial, initial });
    const auto current = read(draft).value();
    const auto value = current.initial == initial ? current.value : initial;
    if (current.initial != initial)
        on_commit([draft, initial](CommittedContext &) {
            return draft.set({ initial, initial });
        });
    auto name = rstd::rc::make_rc<String>(rstd::move(title));
    auto content = DialogSlot { [draft, initial, value, options, source] [[vui::compose]] (const DialogContentStyle &) -> Element {
        auto picker = color_wheel_picker(value, ColorPickerChange { [draft, initial](Argb next) {
                                             (void)draft.set({ initial, next });
                                         } },
                                         options,
                                         source);
        return scroll_view(rstd::move(picker), { .motion = { .enabled = true, .synchronous_drag = true }, .viewport_layout = { .fit_width = true, .fit_height = true } });
    } };
    return alert_dialog({ .confirm = button("OK"_Str, ClickAction { [confirmed, value] {
                                                confirmed(value);
                                            } },
                                            { .variant = ButtonVariant::Text }),
                          .dismiss = Some(button("Cancel"_Str, ClickAction { [dismissed] {
                                                     dismissed();
                                                 } },
                                                 { .variant = ButtonVariant::Text })),
                          .title = Some(DialogSlot { [name](const DialogContentStyle &style) {
                              return compose::text(name->as_str()).format(style.text.view()).color(style.color);
                          } }),
                          .body = Some(rstd::move(content)) },
                        Action<void(PopupCloseReason)> { [dismissed](PopupCloseReason) {
                            dismissed();
                        } },
                        { .width = Some(options.max_width + 32),
                          .layout = { .padding = { 16, 16, 16, 12 }, .header_spacing = 10, .body_spacing = 8 } },
                        source);
}
}
