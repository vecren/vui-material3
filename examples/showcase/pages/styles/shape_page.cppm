module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.styles.shape_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::cmp::min;
using rstd::rc::Rc;
using rstd::rc::Weak;
using rstd::rc::make_rc;

namespace showcase {
namespace {
struct CornerSample {
    ShapeRole role;
    ref<str> name;
};

constexpr CornerSample corner_samples[]{
    {ShapeRole::CornerNone, "None"_str},
    {ShapeRole::CornerExtraSmall, "Extra small"_str},
    {ShapeRole::CornerSmall, "Small"_str},
    {ShapeRole::CornerMedium, "Medium"_str},
    {ShapeRole::CornerLarge, "Large"_str},
    {ShapeRole::CornerLargeIncreased, "Large increased"_str},
    {ShapeRole::CornerExtraLarge, "Extra large"_str},
    {ShapeRole::CornerExtraLargeIncreased, "Extra large increased"_str},
    {ShapeRole::CornerExtraExtraLarge, "Extra extra large"_str},
    {ShapeRole::CornerFull, "Full"_str},
    {ShapeRole::CornerExtraSmallTop, "Extra small top"_str},
    {ShapeRole::CornerLargeStart, "Large start"_str},
    {ShapeRole::CornerLargeTop, "Large top"_str},
    {ShapeRole::CornerLargeEnd, "Large end"_str},
    {ShapeRole::CornerExtraLargeTop, "Extra large top"_str},
};

auto geometry_error(PolygonError error) -> ComposeError {
    return ComposeError(ComposeStage::Evaluation,
                        Some(error == PolygonError::Limit ? UiError::Limit : UiError::InvalidValue));
}

auto path_error(PathError error) -> UiError {
    return error == PathError::Limit ? UiError::Limit : UiError::InvalidValue;
}

auto preset_path(MaterialShape id) -> ComposeResult<Path> {
    auto path = rstd_try(material_shape(id).path(), Err(ComposeError(ComposeStage::Evaluation, Some(path_error(_e)))));
    return Ok(rstd::move(path));
}

void draw_path(Canvas &canvas, const Path &path, Point origin, Scalar extent, Color color) {
    canvas.save();
    canvas.transform({extent, 0, 0, extent, origin.x, origin.y});
    canvas.fill_path(path, color);
    canvas.restore();
}

struct TilePaint {
    using State = TilePaint;
    Color color;
    ShapeSpec shape;
    Option<Path> path;

    auto create() const -> State { return {color, shape, path ? Some(Path(*path)) : None<Path>()}; }
    void update(State &state, BehaviorContext &context) const {
        if (state.color == color && state.shape == shape && state.path == path)
            return;
        state = create();
        context.document().invalidate_paint(context.target()).unwrap();
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (path) {
            const auto extent = min(size.width, size.height);
            draw_path(paint.canvas(), *path, {(size.width - extent) / 2, (size.height - extent) / 2}, extent, color);
        } else {
            constexpr Size reference{140, 112};
            const auto scale = min(size.width / reference.width, size.height / reference.height);
            auto &canvas = paint.canvas();
            canvas.save();
            canvas.transform({scale, 0, 0, scale, (size.width - reference.width * scale) / 2,
                              (size.height - reference.height * scale) / 2});
            canvas.fill(shape.resolve({0, 0, reference.width, reference.height}), color);
            canvas.restore();
        }
        return context.draw_content();
    }
};

auto tile_art(Scalar width, Scalar height, TilePaint paint) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}
                   .width(width)
                   .height(height)
                   .horizontal(Alignment::Center)
                   .vertical(Alignment::Center)
                   .hit_test_visible(false)
                   .build())
        .behavior(compose::Key{"shape-tile"_str}, rstd::move(paint));
}

auto tile(const Theme &theme, Scalar width, ref<str> name, Element art) -> Element {
    auto preview = stack({rstd::move(art)})
                       .style(NodeStyleBuilder{}
                                  .width(width)
                                  .height(72)
                                  .radius(16)
                                  .background(theme.colors.surface_container_low)
                                  .hit_self(false)
                                  .build());
    auto format = theme.typography.get(TypographyRole::LabelSmall).format();
    format.alignment = TextAlignment::Center;
    auto text = with_semantics(compose::text(name)
                                   .format(format)
                                   .color(theme.colors.on_surface)
                                   .style(NodeStyleBuilder{}.width(width).hit_test_visible(false).build()),
                               {.role = SemanticsRole::Text, .label = String::make(name)});
    return column({rstd::move(preview), rstd::move(text)})
        .style(NodeStyleBuilder{}.width(width).height(112).gap(6).hit_self(false).build());
}

auto shape_grid(const Theme &theme, Scalar width, slice<Path> paths, bool expressive) -> Element {
    constexpr Scalar spacing = 8;
    const unsigned columns = width >= 620 ? 7 : width >= 470 ? 5 : width >= 350 ? 4 : 3;
    const auto cell = (width - spacing * (columns - 1)) / columns;
    Vec<Element> rows, entries;
    auto append = [&](Element entry) {
        entries.push(rstd::move(entry));
        if (entries.len() == usize(columns)) {
            rows.push(row(rstd::move(entries)).gap(spacing));
            entries = {};
        }
    };
    if (expressive) {
        usize i{};
        for (const auto &entry : material_shapes()) {
            append(tile(theme, cell, entry.name,
                        tile_art(48, 48, {.color = theme.colors.tertiary, .path = Some(Path(paths[i++]))})));
        }
    } else {
        for (const auto &entry : corner_samples)
            append(tile(theme, cell, entry.name,
                        tile_art(min(Scalar(70), cell - 12), 56,
                                 {.color = theme.colors.primary, .shape = theme.shapes.get(entry.role)})));
    }
    if (!entries.is_empty())
        rows.push(row(rstd::move(entries)).gap(spacing));
    return column(rstd::move(rows)).gap(spacing);
}
}

namespace detail {
struct ShapePlayback {
    Option<Morph> morph;
    bool playing{};
    Scalar phase{};
    Option<Serial> sampled;
    UiDocument *document{};
    UiId node;
    NodeRef slider;

    auto progress() const -> Scalar { return phase > 1 ? 2 - phase : phase; }

    void set_playing(bool value) {
        playing = value;
        sampled = None();
    }

    auto repaint() const -> Result<empty, UiError> {
        return document ? document->invalidate_paint(node) : Result<empty, UiError>(Ok(empty{}));
    }

    auto draw(Canvas &canvas, Size size, Scalar extent, Color color) const -> Result<empty, UiError> {
        if (!morph || extent <= 0)
            return Ok(empty{});
        auto path = rstd_try(morph->path(progress()), Err(path_error(_e)));
        draw_path(canvas, path, {(size.width - extent) / 2, (size.height - extent) / 2}, extent, color);
        return Ok(empty{});
    }
};

struct MorphPaint {
    struct State {
        Rc<ShapePlayback> playback;
        Color color;
        Scalar preferred_extent;
        MotionId motion;

        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            auto &model = *playback.get();
            if (!model.playing)
                return Ok(MotionStatus::Idle);
            const auto now = context.now_ns();
            const auto previous = model.sampled.unwrap_or(now);
            model.sampled = Some(Serial(now));
            if (now > previous) {
                if (auto slider = model.slider.id()) {
                    const auto status = Slider::status(*model.document, slider.unwrap()).unwrap_or(SliderStatus{});
                    if (!status.dragging) {
                        constexpr Scalar pair_duration_ns = 1'200'000'000;
                        model.phase = __builtin_fmod(model.phase + Scalar(now - previous) / pair_duration_ns, 2.);
                        rstd_try(Slider::set_value(*model.document, slider.unwrap(), model.progress()),
                                 Err(MotionError::Unavailable));
                    }
                }
                rstd_try(model.repaint(), Err(MotionError::Unavailable));
            }
            constexpr Serial interval = 8'333'333;
            rstd_try(context.request_tick(now + min(interval, ~Serial{} - now)));
            return Ok(MotionStatus::Running);
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            rstd_try(context.draw_content());
            auto &paint = context.paint();
            const auto size = paint.size();
            return playback->draw(paint.canvas(), size, min(preferred_extent, min(size.width, size.height)), color);
        }
    };

    Rc<ShapePlayback> playback;
    Color color;
    Scalar extent;

    auto create() const -> State { return {playback.clone(), color, extent, {}}; }
    auto update(State &state, BehaviorContext &context) const -> ComposeResult<empty> {
        state.color = color;
        state.preferred_extent = extent;
        if (playback->playing && state.motion.value) {
            rstd_try(context.session().motion().request(state.motion),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        }
        rstd_try(playback.get()->repaint(), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty{});
    }
    auto attach(State &state, BehaviorContext &context, Weak<State> receiver) const -> ComposeResult<EffectLease> {
        auto binding = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                                Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        state.motion = binding.id;
        auto &model = *state.playback.get();
        model.document = &context.document();
        model.node = context.target();
        return Ok(EffectLease(
            [playback = playback.clone(), node = model.node, binding = rstd::move(binding.binding)]() mutable {
                binding.disconnect();
                if (playback->node == node) {
                    playback.get()->document = nullptr;
                    playback.get()->sampled = None();
                }
            }));
    }
};

auto animated_shape(Scalar width, Scalar height, Scalar extent, Color ink, Color background,
                    const Rc<ShapePlayback> &playback) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder{}
                   .width(width)
                   .height(height)
                   .radius(16)
                   .vertical(Alignment::Center)
                   .background(background)
                   .hit_test_visible(false)
                   .build())
        .behavior(compose::Key{"morph-preview"_str}, MorphPaint{playback.clone(), ink, extent});
}
}
}

export namespace showcase {
auto shape_artwork(const Theme &theme, Scalar width) -> ComposeResult<Element> {
    auto path = rstd_try(preset_path(MaterialShape::SoftBurst));
    return Ok(stack({tile_art(40, 40, {.color = theme.colors.on_tertiary_container, .path = Some(rstd::move(path))})})
                  .style(NodeStyleBuilder{}
                             .width(width)
                             .height(56)
                             .radius(12)
                             .background(theme.colors.tertiary_container)
                             .hit_self(false)
                             .build()));
}

class ShapeDemo {
    using Playback = detail::ShapePlayback;
    MaterialShape from_{MaterialShape::Circle}, to_{MaterialShape::SoftBurst};
    Option<MaterialShape> prepared_from_, prepared_to_;
    NodeRef from_anchor_, to_anchor_;
    enum class Picker { From, To };
    Option<Picker> open_;
    Rc<Playback> pair_ = make_rc<Playback>();
    Vec<Path> presets_;

    auto prepare() -> ComposeResult<empty> {
        if (presets_.is_empty()) {
            Vec<Path> paths;
            for (const auto &entry : material_shapes())
                paths.push(rstd_try(preset_path(entry.id)));
            presets_ = rstd::move(paths);
        }
        if (prepared_from_ != Some(from_) || prepared_to_ != Some(to_)) {
            auto morph = rstd_try(Morph::create(material_shape(from_), material_shape(to_)), Err(geometry_error(_e)));
            pair_.get()->morph = Some(rstd::move(morph));
            prepared_from_ = Some(from_);
            prepared_to_ = Some(to_);
        }
        return Ok(empty{});
    }

    auto selector(const Theme &theme, Picker picker, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        const auto id = picker == Picker::From ? from_ : to_;
        auto style = button_style(theme, ButtonVariant::FilledTonal);
        style.minimum_width = width;
        auto entry = rstd_try(
            button(ButtonSlots{.label = String::make(material_shapes()[usize(unsigned(id))].name),
                               .trailing = Some(ButtonSlot{[](const ButtonContentScope &scope) {
                                   return symbol(symbols::expand_more(), scope.icon_size, scope.color).unwrap();
                               }})},
                   ClickAction{[this, picker, invalidate] {
                       open_ = Some(Picker(picker));
                       invalidate();
                   }},
                   {.style = Some(style)}));
        auto title = label(picker == Picker::From ? "From"_str : "To"_str, theme, TypographyRole::LabelMedium);
        return Ok(
            column({rstd::move(title), rstd::move(entry).reference(picker == Picker::From ? from_anchor_ : to_anchor_)})
                .gap(2));
    }

    auto morph_panel(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        constexpr Scalar padding = 14, gap = 14;
        const auto body = width - 2 * padding;
        const bool compact = body < 540;
        const auto stage_width = compact ? body : 208;
        auto preview = detail::animated_shape(stage_width, compact ? 176 : 218, 136, theme.colors.primary,
                                              theme.colors.primary_container, pair_);
        const auto controls_width = compact ? body : body - stage_width - gap;
        const bool stack_pickers = controls_width < 320;
        const auto pick_width = stack_pickers ? controls_width : (controls_width - 8) / 2;
        auto from = rstd_try(selector(theme, Picker::From, pick_width, invalidate)).key(compose::Key{"from"_str});
        auto to = rstd_try(selector(theme, Picker::To, pick_width, invalidate)).key(compose::Key{"to"_str});
        auto pickers =
            native(stack_pickers ? LayoutKind::Column : LayoutKind::Row, elements({rstd::move(from), rstd::move(to)}))
                .gap(8);

        auto track = slider_style(theme);
        track.length = controls_width - track.thumb_size;
        auto scrub = rstd_try(vui::material3::slider(
            "Morph progress"_Str, pair_->progress(), ValueAction{[this, invalidate](Scalar value) {
                auto &preview = *pair_.get();
                const bool was_playing = preview.playing;
                preview.phase = value;
                preview.set_playing(false);
                preview.repaint().unwrap();
                if (was_playing)
                    invalidate();
            }},
            {.style = Some(track), .reference = Some(NodeRef(pair_->slider))}));
        auto play = rstd_try(button(pair_->playing ? "Pause"_Str : "Play"_Str, ClickAction{[this, invalidate] {
                                        pair_.get()->set_playing(!pair_->playing);
                                        invalidate();
                                    }}));
        auto controls = column({rstd::move(pickers), rstd::move(scrub), rstd::move(play)}).gap(6);
        auto inside = native(compact ? LayoutKind::Column : LayoutKind::Row,
                             elements({rstd::move(preview), rstd::move(controls)}))
                          .gap(gap);
        return Ok(panel(rstd::move(inside), theme, width, padding));
    }

  public:
    void leave() {
        open_ = None();
        from_anchor_ = NodeRef{};
        to_anchor_ = NodeRef{};
        pair_.get()->slider = NodeRef{};
        pair_.get()->set_playing(false);
    }
    auto menu_open() const -> bool { return open_.is_some(); }

    auto overlay(ClickAction invalidate) -> ComposeResult<Element> {
        const auto picker = *open_;
        const bool from = picker == Picker::From;
        const auto close = ClickAction{[this, invalidate] {
            open_ = None();
            invalidate();
        }};
        Vec<Element> items;
        for (const auto &entry : material_shapes()) {
            auto item = rstd_try(legacy_dropdown_menu_item({.label = String::make(entry.name)},
                                                           ClickAction{[this, from, close, id = entry.id] {
                                                               (from ? from_ : to_) = id;
                                                               pair_.get()->set_playing(false);
                                                               close();
                                                           }},
                                                           {.checked = Some((from ? from_ : to_) == entry.id)}));
            items.push(rstd::move(item).key(compose::Key{Serial(entry.id)}));
        }
        return legacy_dropdown_menu(from ? from_anchor_ : to_anchor_, rstd::move(items),
                                    Action<void(PopupCloseReason)>{[close](PopupCloseReason) { close(); }},
                                    {.max_height = Some(Scalar(336))});
    }

    auto screen(const Theme &theme, Scalar width, ClickAction invalidate) -> ComposeResult<Element> {
        rstd_try(prepare());
        auto pair = rstd_try(morph_panel(theme, width, invalidate));
        auto section = [&](ref<str> title, Element content) {
            return column({label(title, theme, TypographyRole::TitleLarge), rstd::move(content)}).gap(10);
        };
        return Ok(column({
                             section("Morph"_str, rstd::move(pair)),
                             section("Expressive shapes"_str, shape_grid(theme, width, presets_.as_slice(), true)),
                             section("Component corners"_str, shape_grid(theme, width, {}, false)),
                         })
                      .gap(20));
    }
};
}
