module;
#include <rstd/macro.hpp>

module vui.material3;
import :components.inputs.slider_presentation;
import vui.material3.tokens.slider;

using namespace rstd::prelude;
using namespace rstd::literals;
using namespace vui::compose;
using rstd::cmp::max;
using rstd::cmp::min;
using rstd::rc::Weak;

namespace vui::material3 {
namespace {
constexpr Scalar label_size = 28;
constexpr Scalar label_gap = 4;
constexpr Scalar label_tip = 6;
constexpr Scalar halo_radius = 24;
constexpr float halo_opacity = .24f;

using ValueFormatter = Action<String(Scalar)>;

auto copy_formatter(const Option<ValueFormatter> &formatter) -> Option<ValueFormatter> {
    return formatter ? Some(ValueFormatter(*formatter)) : None<ValueFormatter>();
}

auto same_formatter(const Option<ValueFormatter> &a, const Option<ValueFormatter> &b) -> bool {
    return a.is_some() == b.is_some() && (!a || a->same_instance(*b));
}

struct SliderAppearance {
    Option<ValueFormatter> formatter;
    TypographyStyle typography;
    Color background, text, halo;
    SliderLabelVisibility visibility;
    bool legacy, vertical, enabled;

    auto operator==(const SliderAppearance &other) const -> bool {
        return same_formatter(formatter, other.formatter) && typography == other.typography &&
               background == other.background && text == other.text && halo == other.halo &&
               visibility == other.visibility && legacy == other.legacy && vertical == other.vertical &&
               enabled == other.enabled;
    }

    auto clone() const -> SliderAppearance {
        return {copy_formatter(formatter), typography, background, text, halo, visibility, legacy, vertical, enabled};
    }
};

auto center_in(Scalar center, Scalar extent, Scalar available) -> Scalar {
    if (extent >= available)
        return center;
    return min(available - extent / 2, max(extent / 2, center));
}

auto label_decorator(Rect box, Point thumb, bool vertical) -> Result<Path, UiError> {
    constexpr Scalar cubic = .552284749831;
    const auto r = box.height / 2;
    const auto c = r * cubic;
    const auto x = box.x, y = box.y, right = x + box.width, bottom = y + box.height;
    const auto center = Point{x + box.width / 2, y + r};
    const auto arrow = r * .62;
    const auto corner1 = vertical ? Point{right - arrow, center.y - arrow} : Point{center.x - arrow, bottom - arrow};
    const auto corner2 = vertical ? Point{right - arrow, center.y + arrow} : Point{center.x + arrow, bottom - arrow};
    const auto tip = vertical ? Point{right + label_tip, thumb.y} : Point{thumb.x, bottom + label_tip};
    const PathCommand commands[]{
        {PathVerb::Move, {x + r, y}},
        {PathVerb::Line, {right - r, y}},
        {PathVerb::Cubic, {right, y + r}, {right - r + c, y}, {right, y + r - c}},
        {PathVerb::Cubic, {right - r, bottom}, {right, bottom - r + c}, {right - r + c, bottom}},
        {PathVerb::Line, {x + r, bottom}},
        {PathVerb::Cubic, {x, bottom - r}, {x + r - c, bottom}, {x, bottom - r + c}},
        {PathVerb::Cubic, {x + r, y}, {x, y + r - c}, {x + r - c, y}},
        {PathVerb::Close},
        {PathVerb::Move, corner1},
        {PathVerb::Line, vertical ? tip : corner2},
        {PathVerb::Line, vertical ? corner2 : tip},
        {PathVerb::Close},
    };
    auto path = rstd_try(Path::create(slice<PathCommand>::from_array(commands)), Err(UiError::PaintFailed));
    return Ok(rstd::move(path));
}

struct SliderPresentation {
    struct State {
        SliderAppearance appearance;
        UiSession *session{};
        String label;
        Option<TextLayout> text_layout;

        void prepare_label(Scalar value) {
            auto text = appearance.formatter
                            ? (*appearance.formatter)(value)
                            : (f64(value).trunc().to_primitive() == value ? rstd::format("{:.0}", value)
                                                                          : rstd::format("{:.2}", value));
            if (text.as_str() != label.as_str()) {
                label = rstd::move(text);
                text_layout = {};
            }
            if (text_layout || label.as_str()->is_empty())
                return;
            const auto format = appearance.typography.format();
            auto layout = session->document().shape_text({.text = label.as_str(),
                                                          .family = format.family,
                                                          .size = format.size,
                                                          .wrap = TextWrap::None,
                                                          .bold = format.bold,
                                                          .max_lines = 1,
                                                          .character_spacing = format.character_spacing,
                                                          .line_height = format.line_height,
                                                          .line_height_alignment = format.line_height_alignment});
            if (layout.is_ok())
                text_layout = Some(layout.unwrap());
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            auto &paint = context.paint();
            if (!session || !appearance.enabled)
                return context.draw_content();
            auto &document = session->document();
            const auto status = Slider::status(document, paint.id());
            if (status.is_err())
                return context.draw_content();
            const bool show_label = appearance.visibility == SliderLabelVisibility::Always ||
                                    (appearance.visibility == SliderLabelVisibility::Automatic && status->dragging);
            const bool show_halo =
                appearance.legacy && (status->dragging || session->input().focused() == Some(paint.id()));
            if (!show_label && !show_halo)
                return context.draw_content();

            const auto parts = Slider::parts(document, paint.id());
            if (parts.is_err())
                return context.draw_content();
            const auto bounds = document.layout_slot(parts->handle);
            const auto geometry = document.content_geometry(paint.id());
            const auto inverse = paint.local_to_node().inverse();
            if (bounds.is_err() || !*bounds || geometry.is_err() || !inverse)
                return context.draw_content();

            const auto thumb = **bounds;
            const auto center = Point{thumb.x + thumb.width / 2, thumb.y + thumb.height / 2};
            const auto mapping = *inverse * geometry->local_to_node;
            auto &canvas = paint.canvas();
            if (show_halo) {
                canvas.save();
                canvas.transform(mapping);
                canvas.fill(Shape::circle(center, halo_radius), appearance.halo);
                canvas.restore();
            }
            rstd_try(context.draw_content());

            if (!show_label)
                return Ok(empty{});
            prepare_label(status->value);
            if (!text_layout)
                return Ok(empty{});
            const auto text_bounds = text_layout->typographic_bounds();
            const auto height =
                appearance.legacy
                    ? max(label_size, text_bounds.height + 8)
                    : max(Scalar(32), text_bounds.height + 2 * tokens::SliderTokens::ValueIndicatorActiveBottomSpace);
            const auto width = max(height, text_bounds.width + (appearance.legacy ? 8 : 20));
            const auto y = center_in(center.y, height, geometry->size.height);
            const auto x = center_in(center.x, width, geometry->size.width);
            const auto gap = label_gap + (appearance.legacy ? label_tip : 0);
            const auto box = appearance.vertical ? Rect{thumb.x - gap - width, y - height / 2, width, height}
                                                 : Rect{x - width / 2, thumb.y - gap - height, width, height};
            canvas.save();
            canvas.transform(mapping);
            if (appearance.legacy) {
                auto path = label_decorator(box, center, appearance.vertical);
                if (path.is_err()) {
                    canvas.restore();
                    return Err(path.unwrap_err());
                }
                canvas.fill_path(path.unwrap(), appearance.background);
            } else {
                canvas.fill(Shape::capsule(box), appearance.background);
            }
            canvas.text(TextLayout(*text_layout),
                        {box.x + (width - text_bounds.width) / 2 - text_bounds.x,
                         box.y + (height - text_bounds.height) / 2 - text_bounds.y},
                        appearance.text);
            canvas.restore();
            return Ok(empty{});
        }
    };

    SliderAppearance appearance;

    auto create() const -> State { return {.appearance = appearance.clone()}; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        if (state.appearance == appearance)
            return Ok(empty{});
        if (state.appearance.typography != appearance.typography)
            state.text_layout = {};
        state.appearance = appearance.clone();
        rstd_try(context.document().invalidate_paint(context.target()),
                 Err(ComposeError(ComposeStage::Effect, Some<UiError>(_e))));
        return Ok(empty{});
    }
    auto attach(State &state, BehaviorContext &context, Weak<State>) const -> EffectLease {
        state.session = &context.session();
        return {};
    }
};
}

auto slider_presentation(Element control, const Theme &theme, const SliderOptions &options, const SliderStyle &style)
    -> Element {
    using namespace tokens::SliderTokens;
    const bool legacy = options.variant == SliderVariant::Legacy;
    const auto halo = style.thumb.modulate({halo_opacity, halo_opacity, halo_opacity, halo_opacity});
    const auto visibility = options.label_visibility == SliderLabelVisibility::Default
                                ? SliderLabelVisibility::Automatic
                                : options.label_visibility;
    return rstd::move(control).behavior(
        compose::Key{"material3-slider-presentation"_str},
        SliderPresentation{{copy_formatter(options.format_value),
                            theme.typography.get(legacy ? TypographyRole::BodySmall : TypographyRole::LabelLarge),
                            legacy ? theme.colors.primary : theme.colors.get(ValueIndicatorContainerColor),
                            legacy ? theme.colors.on_primary : theme.colors.get(ValueIndicatorLabelLabelTextColor),
                            halo, visibility, legacy, options.input.axis == SliderAxis::Vertical, options.enabled}});
}
}
