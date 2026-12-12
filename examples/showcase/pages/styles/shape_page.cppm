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

constexpr CornerSample corner_samples[] {
    { ShapeRole::CornerNone, "None"_str },
    { ShapeRole::CornerExtraSmall, "Extra small"_str },
    { ShapeRole::CornerSmall, "Small"_str },
    { ShapeRole::CornerMedium, "Medium"_str },
    { ShapeRole::CornerLarge, "Large"_str },
    { ShapeRole::CornerLargeIncreased, "Large increased"_str },
    { ShapeRole::CornerExtraLarge, "Extra large"_str },
    { ShapeRole::CornerExtraLargeIncreased, "Extra large increased"_str },
    { ShapeRole::CornerExtraExtraLarge, "Extra extra large"_str },
    { ShapeRole::CornerFull, "Full"_str },
    { ShapeRole::CornerExtraSmallTop, "Extra small top"_str },
    { ShapeRole::CornerLargeStart, "Large start"_str },
    { ShapeRole::CornerLargeTop, "Large top"_str },
    { ShapeRole::CornerLargeEnd, "Large end"_str },
    { ShapeRole::CornerExtraLargeTop, "Extra large top"_str },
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
    canvas.transform({ extent, 0, 0, extent, origin.x, origin.y });
    canvas.fill_path(path, color);
    canvas.restore();
}

struct TilePaint {
    using Node = TilePaint;
    Color color;
    ShapeSpec shape;
    Option<Path> path;

    auto eq(const TilePaint &other) const noexcept -> bool { return color == other.color && shape == other.shape && path == other.path; }
    auto ne(const TilePaint &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node { color, shape, path ? Some(Path(*path)) : None<Path>() }); }
    auto update(Node &state, BehaviorContext &) const -> ComposeResult<empty> {
        state = rstd_try(create());
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        auto &paint = context.paint();
        const auto size = paint.size();
        if (path) {
            const auto extent = min(size.width, size.height);
            draw_path(paint.canvas(), *path, { (size.width - extent) / 2, (size.height - extent) / 2 }, extent, color);
        } else {
            constexpr Size reference { 140, 112 };
            const auto scale = min(size.width / reference.width, size.height / reference.height);
            auto &canvas = paint.canvas();
            canvas.save();
            canvas.transform({ scale, 0, 0, scale, (size.width - reference.width * scale) / 2, (size.height - reference.height * scale) / 2 });
            canvas.fill(shape.resolve({ 0, 0, reference.width, reference.height }), color);
            canvas.restore();
        }
        return context.draw_content();
    }
};

auto tile_art(Scalar width, Scalar height, TilePaint paint) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(height)
                   .horizontal(Alignment::Center)
                   .vertical(Alignment::Center)
                   .hit_test_visible(false)
                   .build())
        .behavior(rstd::move(paint));
}

auto tile(const Theme &theme, Scalar width, ref<str> name, Element art) -> Element {
    auto preview = compose::Stack { rstd::move(art) }.style(NodeStyleBuilder {}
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
                                   .style(NodeStyleBuilder {}.width(width).hit_test_visible(false).build()),
                               { .role = SemanticsRole::Text, .label = String::make(name) });
    return compose::Column { rstd::move(preview), rstd::move(text) }.style(
        NodeStyleBuilder {}.width(width).height(112).gap(6).hit_self(false).build());
}

auto shape_grid(const Theme &theme, Scalar width, slice<Path> paths, bool expressive) -> Element {
    constexpr Scalar spacing = 8;
    const unsigned columns = width >= 620 ? 7 : width >= 470 ? 5
                                            : width >= 350   ? 4
                                                             : 3;
    const auto cell = (width - spacing * (columns - 1)) / columns;
    Vec<Element> rows, entries;
    auto append = [&](Element entry) {
        entries.push(rstd::move(entry));
        if (entries.len() == usize(columns)) {
            rows.push(compose::Row { rstd::move(entries) }.gap(spacing));
            entries = {};
        }
    };
    if (expressive) {
        usize i {};
        for (const auto &entry : material_shapes()) {
            append(tile(theme, cell, entry.name, tile_art(48, 48, { .color = theme.colors.tertiary, .path = Some(Path(paths[i++])) })));
        }
    } else {
        for (const auto &entry : corner_samples)
            append(tile(theme, cell, entry.name, tile_art(min(Scalar(70), cell - 12), 56, { .color = theme.colors.primary, .shape = theme.shapes.get(entry.role) })));
    }
    if (!entries.is_empty())
        rows.push(compose::Row { rstd::move(entries) }.gap(spacing));
    return compose::Column { rstd::move(rows) }.gap(spacing);
}
}

namespace detail {
struct ShapePlayback {
    Option<Morph> morph;
    Scalar phase {};
    Option<Serial> sampled;
    UiDocument *document {};
    UiId node;
    NodeRef slider;

    auto progress() const -> Scalar { return phase > 1 ? 2 - phase : phase; }

    auto repaint() const -> Result<empty, UiError> {
        return document ? document->invalidate_paint(node) : Result<empty, UiError>(Ok(empty {}));
    }

    auto draw(Canvas &canvas, Size size, Scalar extent, Color color) const -> Result<empty, UiError> {
        if (!morph || extent <= 0)
            return Ok(empty {});
        auto path = rstd_try(morph->path(progress()), Err(path_error(_e)));
        draw_path(canvas, path, { (size.width - extent) / 2, (size.height - extent) / 2 }, extent, color);
        return Ok(empty {});
    }
};

struct MorphPaint {
    struct Node {
        Rc<ShapePlayback> playback;
        Color color;
        Scalar preferred_extent;
        bool playing;
        MotionId motion;

        auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
            auto &model = *playback.get();
            if (!playing)
                return Ok(MotionStatus::Idle);
            const auto now = context.now_ns();
            const auto previous = model.sampled.unwrap_or(now);
            model.sampled = Some(Serial(now));
            if (now > previous) {
                if (auto slider = model.slider.id()) {
                    const auto status = Slider::status(*model.document, slider.unwrap()).unwrap_or(SliderStatus {});
                    if (!status.dragging) {
                        constexpr Scalar pair_duration_ns = 1'200'000'000;
                        model.phase =
                            (f64(model.phase + Scalar(now - previous) / pair_duration_ns) % f64(2.)).to_primitive();
                        rstd_try(Slider::set_value(*model.document, slider.unwrap(), model.progress()),
                                 Err(MotionError::Unavailable));
                    }
                }
                rstd_try(model.repaint(), Err(MotionError::Unavailable));
            }
            constexpr Serial interval = 8'333'333;
            rstd_try(context.request_tick(now + min(interval, ~Serial {} - now)));
            return Ok(MotionStatus::Running);
        }

        auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
            rstd_try(context.draw_content());
            auto &paint = context.paint();
            const auto size = paint.size();
            return playback->draw(paint.canvas(), size, min(preferred_extent, min(size.width, size.height)), color);
        }

        auto attach(BehaviorContext &context, Weak<Node> receiver) -> ComposeResult<EffectLease> {
            auto binding = rstd_try(context.session().motion().bind(rstd::move(receiver)),
                                    Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
            motion = binding.id;
            auto &model = *playback.get();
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

    Rc<ShapePlayback> playback;
    Color color;
    Scalar extent;
    bool playing;

    auto create() const -> ComposeResult<Node> { return Ok(Node { playback.clone(), color, extent, playing, {} }); }
    auto update(Node &state, BehaviorContext &context) const -> ComposeResult<empty> {
        state.color = color;
        state.preferred_extent = extent;
        if (state.playing != playing)
            state.playback.get()->sampled = None();
        state.playing = playing;
        if (playing && state.motion.value) {
            rstd_try(context.session().motion().request(state.motion),
                     Err(ComposeError(ComposeStage::Effect, Some(UiError::InvalidValue))));
        }
        rstd_try(playback.get()->repaint(), Err(ComposeError(ComposeStage::Effect, Some(_e))));
        return Ok(empty {});
    }
};

auto animated_shape(Scalar width, Scalar height, Scalar extent, Color ink, Color background,
                    const Rc<ShapePlayback> &playback, bool playing) -> Element {
    return native(LayoutKind::Leaf)
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(height)
                   .radius(16)
                   .vertical(Alignment::Center)
                   .background(background)
                   .hit_test_visible(false)
                   .build())
        .behavior(MorphPaint { playback.clone(), ink, extent, playing });
}
}
}

export namespace showcase {
auto shape_artwork(const Theme &theme, Scalar width) -> Element {
    auto path = vui::compose::require(preset_path(MaterialShape::SoftBurst));
    return compose::Stack {
        tile_art(40, 40, { .color = theme.colors.on_tertiary_container, .path = Some(rstd::move(path)) })
    }
        .style(NodeStyleBuilder {}
                   .width(width)
                   .height(56)
                   .radius(12)
                   .background(theme.colors.tertiary_container)
                   .hit_self(false)
                   .build());
}

enum class ShapePicker { From,
                         To };

struct ShapeState {
    MaterialShape from { MaterialShape::Circle }, to { MaterialShape::SoftBurst };
    Option<ShapePicker> open;
    bool playing {};

    friend auto operator==(const ShapeState &, const ShapeState &) -> bool = default;
};

class ShapeDemo {
    Option<MaterialShape> prepared_from_, prepared_to_;
    NodeRef from_anchor_, to_anchor_;
    Rc<detail::ShapePlayback> pair_ = make_rc<detail::ShapePlayback>();
    Vec<Path> presets_;

    auto prepare(MaterialShape from, MaterialShape to) -> ComposeResult<empty> {
        if (presets_.is_empty()) {
            Vec<Path> paths;
            for (const auto &entry : material_shapes())
                paths.push(rstd_try(preset_path(entry.id)));
            presets_ = rstd::move(paths);
        }
        if (prepared_from_ != Some(from) || prepared_to_ != Some(to)) {
            auto morph = rstd_try(Morph::create(material_shape(from), material_shape(to)), Err(geometry_error(_e)));
            pair_.get()->morph = Some(rstd::move(morph));
            pair_.get()->sampled = None();
            prepared_from_ = Some(from);
            prepared_to_ = Some(to);
        }
        return Ok(empty {});
    }

    auto selector(const Theme &theme, ShapePicker picker, MaterialShape id, Scalar width, State<ShapeState> state)
        -> Element {
        auto style = button_style(theme, ButtonVariant::FilledTonal);
        style.minimum_width = width;
        auto entry = button({ .label = String::make(material_shapes()[usize(unsigned(id))].name),
                              .on_click =
                                  [state, picker] {
                                      state
                                          .update([picker](ShapeState next) {
                                              next.open = Some(ShapePicker(picker));
                                              return next;
                                          })
                                          .unwrap();
                                  },
                              .style = Some(style),
                              .trailing =
                                  [](const ButtonContentScope &scope) {
                                      return symbol(symbols::expand_more(), scope.icon_size, scope.color).unwrap();
                                  } });
        auto title = label(picker == ShapePicker::From ? "From"_str : "To"_str, theme, TypographyRole::LabelMedium);
        return compose::Column { rstd::move(title),
                                 rstd::move(entry).reference(picker == ShapePicker::From ? from_anchor_ : to_anchor_) }
            .gap(2);
    }

    auto morph_panel(const Theme &theme, Scalar width, const ShapeState &sample, State<ShapeState> state) -> Element {
        constexpr Scalar padding = 14, gap = 14;
        const auto body = width - 2 * padding;
        const bool compact = body < 540;
        const auto stage_width = compact ? body : 208;
        auto preview = detail::animated_shape(stage_width, compact ? 176 : 218, 136, theme.colors.primary, theme.colors.primary_container, pair_, sample.playing);
        const auto controls_width = compact ? body : body - stage_width - gap;
        const bool stack_pickers = controls_width < 320;
        const auto pick_width = stack_pickers ? controls_width : (controls_width - 8) / 2;
        auto from = selector(theme, ShapePicker::From, sample.from, pick_width, state).key(compose::Key { "from"_str });
        auto to = selector(theme, ShapePicker::To, sample.to, pick_width, state).key(compose::Key { "to"_str });
        auto pickers =
            native(stack_pickers ? LayoutKind::Column : LayoutKind::Row, elements({ rstd::move(from), rstd::move(to) }))
                .gap(8);

        auto track = slider_style(theme);
        track.length = controls_width - track.thumb_size;
        auto scrub = vui::material3::slider({ .label = "Morph progress"_Str,
                                              .value = pair_->progress(),
                                              .on_change =
                                                  [playback = pair_.clone(), state](Scalar value) mutable {
                                                      playback.get()->phase = value;
                                                      playback.get()->repaint().unwrap();
                                                      state
                                                          .update([](ShapeState next) {
                                                              next.playing = false;
                                                              return next;
                                                          })
                                                          .unwrap();
                                                  },
                                              .style = Some(track),
                                              .reference = Some(NodeRef(pair_->slider)) });
        auto
            play = button({ .label = sample.playing ? "Pause"_Str : "Play"_Str, .on_click = [state] {
                               state
                                   .update([](ShapeState next) {
                                       next.playing = !next.playing;
                                       return next;
                                   })
                                   .unwrap();
                           } });
        auto controls = compose::Column { rstd::move(pickers), rstd::move(scrub), rstd::move(play) }.gap(6);
        auto inside = native(compact ? LayoutKind::Column : LayoutKind::Row,
                             elements({ rstd::move(preview), rstd::move(controls) }))
                          .gap(gap);
        return panel(rstd::move(inside), theme, width, padding);
    }

  public:
    void leave(State<ShapeState> state) {
        state
            .update([](ShapeState next) {
                next.open = None();
                next.playing = false;
                return next;
            })
            .unwrap();
        from_anchor_ = NodeRef {};
        to_anchor_ = NodeRef {};
        pair_.get()->slider = NodeRef {};
        pair_.get()->sampled = None();
    }

    auto overlay(const ShapeState &selection, State<ShapeState> state) -> Element {
        if (!selection.open)
            return fragment();
        const bool from = *selection.open == ShapePicker::From;
        const auto close = Action<void(PopupCloseReason)> { [state](PopupCloseReason) {
            state
                .update([](ShapeState next) {
                    next.open = None();
                    return next;
                })
                .unwrap();
        } };
        Vec<Element> items;
        for (const auto &entry : material_shapes()) {
            auto item = legacy_dropdown_menu_item(
                { .slots = { .label = String::make(entry.name) },
                  .on_click =
                      [state, from, id = entry.id] {
                          state
                              .update([from, id](ShapeState next) {
                                  (from ? next.from : next.to) = id;
                                  next.playing = false;
                                  next.open = None();
                                  return next;
                              })
                              .unwrap();
                      },
                  .options = { .checked = Some((from ? selection.from : selection.to) == entry.id) } });
            items.push(rstd::move(item).key(compose::Key { Serial(entry.id) }));
        }
        return legacy_dropdown_menu({ .anchor = from ? from_anchor_ : to_anchor_,
                                      .items = rstd::move(items),
                                      .on_dismiss_request = close,
                                      .options = { .max_height = Some(Scalar(336)) } });
    }

    auto screen(const Theme &theme, Scalar width, const ShapeState &sample, State<ShapeState> state) -> Element {
        vui::compose::require(prepare(sample.from, sample.to));
        auto pair = morph_panel(theme, width, sample, state);
        auto section = [&](ref<str> title, Element content) {
            return compose::Column { label(title, theme, TypographyRole::TitleLarge), rstd::move(content) }.gap(10);
        };
        return compose::Column {
            section("Morph"_str, rstd::move(pair)),
            section("Expressive shapes"_str, shape_grid(theme, width, presets_.as_slice(), true)),
            section("Component corners"_str, shape_grid(theme, width, {}, false)),
        }
            .gap(20);
    }
};

[[vui::compose]]
auto shape_page(const Theme &theme, Scalar width, State<ShapeState> state, Borrowed<ShapeDemo> owner) -> Element {
    const auto snapshot = compose::snapshot(state.value());
    return owner->screen(theme, width, snapshot.value(), state);
}

[[vui::compose]]
auto shape_overlay(State<ShapeState> state, Borrowed<ShapeDemo> owner) -> Element {
    const auto snapshot = compose::snapshot(state.value());
    return owner->overlay(snapshot.value(), state);
}
}
