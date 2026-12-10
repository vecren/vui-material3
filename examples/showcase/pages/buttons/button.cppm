module;
#include <rstd/macro.hpp>

export module vui.material3.showcase:pages.buttons.button;
import :shared.style;
import :icons;
import :pages.buttons.button_groups;
import :pages.buttons.icon_motion;
import :pages.buttons.icon_toggle_buttons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using rstd::format;
using rstd::rc::Rc;
using rstd::rc::make_rc;

namespace showcase {
using OnSample = Action<void(ref<str>)>;

namespace {
struct Variant {
    ref<str> label;
    ButtonVariant variant;
};

constexpr Variant variants[] {
    { "Filled"_str, ButtonVariant::Filled },
    { "Elevated"_str, ButtonVariant::Elevated },
    { "Tonal"_str, ButtonVariant::FilledTonal },
    { "Outlined"_str, ButtonVariant::Outlined },
    { "Text"_str, ButtonVariant::Text },
};

auto sample_action(OnSample on_sample, ref<str> name) -> ClickResultAction {
    return [on_sample, name] {
        on_sample(name);
    };
}

auto variants_group(const Theme &theme, Scalar width, bool across, bool enabled, OnSample on_sample) -> Element {
    Vec<Element> examples;
    const auto cell_width = across ? (width - 4 * 8) / 5 : width;
    for (const auto &variant : variants) {
        examples.push(center_in_row(button(
                                        {
                                            .label = String::make(variant.label),
                                            .on_click = sample_action(on_sample, variant.label),
                                        },
                                        {
                                            option::enabled = enabled,
                                            button_option::variant = variant.variant,
                                        }),
                                    Some(Scalar(cell_width))));
    }
    auto items = across ? compose::Row { rstd::move(examples) }.gap(8) : compose::Column { rstd::move(examples) }.gap(5);
    return compose::Column {
        compose::Stack { label(enabled ? "Enabled"_str : "Disabled"_str, theme, TypographyRole::LabelLarge, theme.colors.on_surface_variant) }
            .style(NodeStyleBuilder {}.width(width).padding(4).hit_self(false).build()),
        rstd::move(items),
    }
        .gap(6);
}

auto variants_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    const auto inner = width - padding * 2;
    const auto across = inner >= 580;
    const auto group_width = across ? inner : (inner - 16) / 2;
    auto enabled = variants_group(theme, group_width, across, true, on_sample);
    auto disabled = variants_group(theme, group_width, across, false, on_sample);
    auto content = across ? compose::Column { rstd::move(enabled), rstd::move(disabled) }.gap(18)
                          : compose::Row { rstd::move(enabled), rstd::move(disabled) }.gap(16);
    return panel(rstd::move(content), theme, width, padding);
}

struct SizeSample {
    ref<str> label;
    ButtonSize size;
};

auto size_sample(const Theme &theme, SizeSample sample, OnSample on_sample) -> Element {
    auto item = button(String::make(sample.label), sample_action(on_sample, sample.label), {
                                                                                               .variant = ButtonVariant::FilledTonal,
                                                                                               .size = Some(sample.size),
                                                                                               .shapes = Some(button_metrics(theme, sample.size).shapes),
                                                                                           });
    return center_in_row(rstd::move(item));
}

auto sizes_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    auto xs = size_sample(theme, { "XS"_str, ButtonSize::ExtraSmall }, on_sample);
    auto sm = size_sample(theme, { "S"_str, ButtonSize::Small }, on_sample);
    auto md = size_sample(theme, { "M"_str, ButtonSize::Medium }, on_sample);
    auto lg = size_sample(theme, { "L"_str, ButtonSize::Large }, on_sample);
    auto xl = size_sample(theme, { "XL"_str, ButtonSize::ExtraLarge }, on_sample);
    const auto inner = width - padding * 2;
    if (inner >= 520)
        return panel(
            compose::Row { rstd::move(xs), rstd::move(sm), rstd::move(md), rstd::move(lg), rstd::move(xl) }.gap(10),
            theme,
            width,
            padding);
    auto small = compose::Row { rstd::move(xs), rstd::move(sm), rstd::move(md) }.gap(8);
    auto large = inner >= 310 ? compose::Row { rstd::move(lg), rstd::move(xl) }.gap(8)
                              : compose::Column { rstd::move(lg), rstd::move(xl) }.gap(8);
    return panel(compose::Column { rstd::move(small), rstd::move(large) }.gap(8), theme, width, padding);
}

struct SlotFrame {
    using Node = SlotFrame;
    Color color;

    auto eq(const SlotFrame &other) const noexcept -> bool { return color == other.color; }
    auto ne(const SlotFrame &other) const noexcept -> bool { return !eq(other); }
    auto create() const -> ComposeResult<Node> { return Ok(Node { color }); }
    auto update(Node &node, BehaviorContext &) const -> ComposeResult<empty> {
        node.color = color;
        return Ok(empty {});
    }
    auto draw(ModifierDrawContext &context) -> Result<empty, UiError> {
        rstd_try(context.draw_content());
        auto &paint = context.paint();
        const auto size = paint.size();
        paint.canvas().border(Shape::capsule({ 0, 0, size.width, size.height }), 1, color);
        return Ok(empty {});
    }
};

[[vui::compose]]
auto slots_panel(const Theme &theme, Scalar width, Scalar padding, OnSample on_sample) -> Element {
    auto active = compose::state(false);
    auto search = compose::state(0u);
    auto next = compose::state(0u);
    const auto accent_label = compose::read(active).value() ? "Accent on"_str : "Accent"_str;
    const auto searches = compose::read(search).value(), advances = compose::read(next).value();
    const auto frame = compose::Modifier {}.then(SlotFrame { theme.colors.outline_variant }).padding(5);
    auto items = elements({
        button(
            {
                .label = searches ? format("Search ({})", searches) : "Search"_Str,
                .on_click = [on_sample, search] {
                    on_sample("Search"_str);
                    return search.update([](unsigned clicks) {
                        return clicks + 1;
                    });
                },
            },
            {
                button_option::modifier = frame,
                button_option::leading = button_icon_slot(symbols::search()),
            }),
        button({
                   .label = advances ? format("Continue ({})", advances) : "Continue"_Str,
                   .on_click = [on_sample, next] {
                       on_sample("Continue"_str);
                       return next.update([](unsigned clicks) {
                           return clicks + 1;
                       });
                   },
               },
               {
                   button_option::variant = ButtonVariant::Outlined,
                   button_option::trailing = button_icon_slot(symbols::arrow_forward()),
                   button_option::modifier = frame,
               }),
        button({
                   .label = String::make(accent_label),
                   .on_click = [on_sample, active] {
                       on_sample("Accent"_str);
                       return active.update([](bool value) {
                           return !value;
                       });
                   },
               },
               {
                   button_option::content = [accent_label, accent = theme.colors.tertiary](const ButtonContentScope &scope) {
                       return compose::Row {
                           native(LayoutKind::Leaf)
                               .style(NodeStyleBuilder {}.width(12).height(12).radius(6).background(accent).hit_test_visible(false).build()),
                           scope.text(accent_label),
                       }
                           .gap(scope.icon_spacing)
                           .linear_layout({ .cross_axis_alignment = Some(Alignment::Center) });
                   },
                   button_option::variant = ButtonVariant::FilledTonal,
               }),
    });
    const auto across = width - padding * 2 >= 450;
    return panel(across ? compose::Row { rstd::move(items) }.gap(12) : compose::Column { rstd::move(items) }.gap(6), theme, width, padding);
}

struct SaveProgress {
    bool busy {};
    unsigned percent {};
    friend auto operator==(const SaveProgress &, const SaveProgress &) -> bool = default;
};

struct SavePlayback {
    State<SaveProgress> progress;
    UiSession *session {};
    MotionId driver;
    Option<Serial> started;

    void start() {
        if (!session || state::read(progress.value()).unwrap().value().busy)
            return;
        session->motion().request(driver).unwrap();
        started = None();
        progress.set({ true, 0 }).unwrap();
    }

    auto sample(MotionContext &context, FrameTiming) -> Result<MotionStatus, MotionError> {
        const auto next = state::read(progress.value()).unwrap().value();
        if (!next.busy)
            return Ok(MotionStatus::Idle);
        constexpr Serial interval = 150'000'000;
        const auto now = context.now_ns();
        if (!started)
            started = Some(Serial(now));
        const auto steps = rstd::min(Serial(10), (now - *started) / interval);
        const auto percent = static_cast<unsigned>(steps) * 10;
        rstd_try(progress.set({ percent < 100, percent }), Err(MotionError::Unavailable));
        if (percent == 100)
            return Ok(MotionStatus::Idle);
        const auto delay = interval - (now - *started) % interval;
        rstd_try(context.request_tick(now + rstd::min(delay, ~Serial {} - now)));
        return Ok(MotionStatus::Running);
    }
};
} // namespace
} // namespace showcase

template <>
struct rstd::Impl<vui::MotionDriver, showcase::SavePlayback> : ImplBase<showcase::SavePlayback> {
    auto sample(MotionContext &context, FrameTiming timing) -> Result<MotionStatus, MotionError> {
        return self().sample(context, timing);
    }
};

namespace showcase {
namespace {
enum class SyncStatus { Ready,
                        Syncing,
                        Synced };

[[vui::compose]]
auto busy_button_examples(const Theme &theme, Scalar width) -> Element {
    auto progress = compose::state(SaveProgress {});
    const auto save = compose::read(progress.value()).value();
    auto playback =
        compose::remember<Rc<SavePlayback>>([progress] {
            return make_rc<SavePlayback>(SavePlayback { progress });
        })
            .get()
            .unwrap()
            ->clone();
    compose::effect({}, [playback](CommittedContext &context) mutable -> ComposeResult<EffectLease> {
        auto registration = rstd_try(context.session().motion().bind(playback.downgrade()),
                                     Err(ComposeError(ComposeStage::Effect, Some(UiError::Limit))));
        playback.get()->session = &context.session();
        playback.get()->driver = registration.id;
        return Ok(EffectLease([playback, binding = rstd::move(registration.binding)]() mutable {
            binding.disconnect();
            playback.get()->session = nullptr;
        }));
    });
    auto sync = compose::state(SyncStatus::Ready);
    const auto sync_status = compose::read(sync.value()).value();
    const bool syncing = sync_status == SyncStatus::Syncing;

    auto save_button = busy_button("Save changes"_Str, ClickAction { [playback]() mutable {
                                       playback.get()->start();
                                   } },
                                   { save.busy, Some(Scalar(save.percent) / 100) });
    const auto save_label = save.busy             ? format("Saving {}%", save.percent)
                            : save.percent == 100 ? "Changes saved"_Str
                                                  : "Ready to save"_Str;
    auto save_sample =
        compose::Column {
            rstd::move(save_button),
            label(save_label.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant),
        }
            .gap(6);

    auto sync_button = busy_button("Sync project"_Str, ClickAction { [sync] {
                                       sync.set(SyncStatus::Syncing).unwrap();
                                   } },
                                   { .busy = syncing },
                                   { .variant = ButtonVariant::FilledTonal });
    const auto sync_label = syncing                             ? "Waiting for sync"_str
                            : sync_status == SyncStatus::Synced ? "Project synced"_str
                                                                : "Ready to sync"_str;
    auto sync_sample =
        compose::Column {
            compose::Row {
                rstd::move(sync_button),
                button(
                    {
                        .label = "Finish sync"_Str,
                        .on_click = [sync] {
                            return sync.set(SyncStatus::Synced);
                        },
                    },
                    {
                        button_option::variant = ButtonVariant::Text,
                        option::enabled = syncing,
                    }),
            }
                .gap(4),
            label(sync_label, theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant),
        }
            .gap(6);

    const auto across = width >= 500;
    auto examples = across ? compose::Row { rstd::move(save_sample), rstd::move(sync_sample) }.gap(24)
                           : compose::Column { rstd::move(save_sample), rstd::move(sync_sample) }.gap(16);
    return compose::Column { label("Busy buttons"_str, theme, TypographyRole::TitleLarge),
                             panel(rstd::move(examples), theme, width, width >= 460 ? 20 : 12) }
        .gap(10);
}

auto button_page(const Theme &theme, Scalar width, unsigned clicks, ref<str> last_click, IconModes mode,
                 OnSample on_sample, ClickAction favorite, ClickAction swap_icon) -> Element {
    const Scalar padding = width >= 460 ? 20 : 12;
    auto variants = variants_panel(theme, width, padding, on_sample);
    auto sizes = sizes_panel(theme, width, padding, on_sample);
    auto slots = slots_panel(theme, width, padding, on_sample);
    auto icons = icons_panel(theme, width, padding, mode, rstd::move(favorite), rstd::move(swap_icon));
    auto count = clicks == 0 ? String::make("No clicks yet"_str) : format("{} ({})", last_click, clicks);
    auto status =
        compose::Stack { label(count.as_str(), theme, TypographyRole::LabelMedium, theme.colors.on_surface_variant) }
            .style(NodeStyleBuilder {}.horizontal(Alignment::End).vertical(Alignment::Center).hit_self(false).build());
    auto heading = compose::Stack { label("Variants"_str, theme, TypographyRole::TitleLarge), rstd::move(status) }.style(
        NodeStyleBuilder {}.width(width).hit_self(false).build());
    return compose::Column {
        compose::Column { label("Icon motion"_str, theme, TypographyRole::TitleLarge), rstd::move(icons) }.gap(10),
        compose::Column { rstd::move(heading), rstd::move(variants) }.gap(10),
        compose::Column { label("Expressive sizes"_str, theme, TypographyRole::TitleLarge), rstd::move(sizes) }.gap(10),
        compose::Column { label("Content slots"_str, theme, TypographyRole::TitleLarge), rstd::move(slots) }.gap(10),
    }
        .gap(22);
}
} // namespace
} // namespace showcase

export namespace showcase {
struct ButtonDemo {
    IconModes icon_modes;
    IconToggleButtonsState icon_buttons;
    ButtonGroupDemo groups;
    unsigned clicks {}, icon_clicks {};
    ref<str> last_click { ""_str };
    friend auto operator==(const ButtonDemo &, const ButtonDemo &) -> bool = default;
};

[[vui::compose]]
auto buttons_page(const Theme &theme, Scalar width, State<ButtonDemo> state) -> Element {
    const auto demo = compose::read(state.value()).value();
    auto sample_clicked = OnSample { [state](ref<str> name) {
        state
            .update([name](ButtonDemo next) {
                next.last_click = name;
                ++next.clicks;
                return next;
            })
            .unwrap();
    } };
    const auto toggle_motion = [state](bool IconModes::*member) {
        return ClickAction { [state, member] {
            state
                .update([member](ButtonDemo next) {
                    auto &checked = next.icon_modes.*member;
                    checked = !checked;
                    return next;
                })
                .unwrap();
        } };
    };
    auto standard = button_page(theme, width, demo.clicks, demo.last_click, demo.icon_modes, rstd::move(sample_clicked), toggle_motion(&IconModes::favorite), toggle_motion(&IconModes::alternate));
    auto busy = busy_button_examples(theme, width);
    const auto toggle_choice = [state](unsigned IconToggleButtonsState::*member) {
        return Action<void(Index, bool)> { [state, member](Index item, bool checked) {
            state
                .update([member, item, checked](ButtonDemo next) {
                    const auto mask = 1u << item;
                    auto &bits = next.icon_buttons.*member;
                    bits = checked ? bits | mask : bits & ~mask;
                    return next;
                })
                .unwrap();
        } };
    };
    auto icon_clicked = ClickAction { [state] {
        state
            .update([](ButtonDemo next) {
                ++next.icon_clicks;
                return next;
            })
            .unwrap();
    } };
    auto icons = icon_toggle_button_examples(theme, width, demo.icon_buttons, toggle_choice(&IconToggleButtonsState::icon_checked), toggle_choice(&IconToggleButtonsState::checked), rstd::move(icon_clicked));
    auto group_clicked = OnSample { [state](ref<str> name) {
        state
            .update([name](ButtonDemo next) {
                next.groups.last_action = name;
                return next;
            })
            .unwrap();
    } };
    auto group_selected = Action<void(unsigned)> { [state](unsigned selected) {
        state
            .update([selected](ButtonDemo next) {
                next.groups.selected = selected;
                return next;
            })
            .unwrap();
    } };
    auto grouped = button_group_examples(theme, width, demo.groups.selected, rstd::move(group_clicked), rstd::move(group_selected));
    return compose::Column { rstd::move(standard), rstd::move(busy), rstd::move(icons), rstd::move(grouped) }.gap(22);
}
} // namespace showcase
