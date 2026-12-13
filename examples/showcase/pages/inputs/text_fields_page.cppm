export module vui.material3.showcase:pages.inputs.text_fields_page;
import :shared.style;
import :icons;

using namespace vui;
using namespace vui::compose;
using namespace vui::material3;
using namespace rstd::prelude;
using namespace rstd::literals;
using vui::material3::text_field;

namespace showcase {
namespace {
constexpr Scalar gap = 16;
constexpr Scalar two_column_width = 580;

auto initialize_edit(ref<str> initial = ""_str, bool single_line = true) {
    return [initial, single_line] {
        return TextEdit::create(initial, { .single_line = single_line }).unwrap();
    };
}

auto field_width(Element field, Scalar width) -> Element {
    return rstd::move(field).style(NodeStyleBuilder {}.width(width).build());
}

auto pair_fields(bool wide, Element first, Element second) -> Element {
    return native(wide ? LayoutKind::Row : LayoutKind::Column, elements({ rstd::move(first), rstd::move(second) }))
        .gap(gap);
}

auto section(const Theme &theme, ref<str> title, Vec<Element> fields) -> Element {
    auto heading = label(title, theme, TypographyRole::TitleMedium);
    return compose::Column { rstd::move(heading), compose::Column { rstd::move(fields) }.gap(gap) }.gap(12);
}

auto field_icon(VectorIcon icon) -> TextFieldContent {
    return TextFieldContent {
        [icon](const TextFieldContentScope &scope) {
            return symbol(icon, scope.icon_size, scope.color).unwrap();
        }
    };
}

auto phone_digits(ref<str> proposed) -> bool {
    if (proposed->len() > usize(10))
        return false;
    for (auto scalar : proposed->chars())
        if (scalar.to_primitive() < '0' || scalar.to_primitive() > '9')
            return false;
    return true;
}

auto phone_separators(const TextBoundaries &source) -> Vec<TextOutputInsertion> {
    Vec<TextOutputInsertion> separators;
    if (source.contains(4))
        separators.push({ 3, " "_Str });
    if (source.contains(7))
        separators.push({ 6, " "_Str });
    return separators;
}

[[vui::compose]]
auto search_field(const TextEdit &edit, bool populated) -> Element {
    Option<TextFieldContent> trailing;
    if (populated) {
        auto clear = vui::material3::ClickAction { [target = edit.clone()]() mutable {
            target.set_text(""_str).unwrap();
        } };
        trailing = Some(TextFieldContent { [clear] [[vui::compose]] (const TextFieldContentScope &scope) -> Element {
            return icon_button({
                .label = "Clear search"_Str,
                .on_click = clear,
                .enabled = scope.enabled,
                .content = [color = scope.color](const ButtonContentScope &style) {
                    return symbol(symbols::close(), style.icon_size, color).unwrap();
                },
            });
        } });
    }
    return text_field({
        .model = edit.clone(),
        .label = "Search"_Str,
        .placeholder = "Search projects"_Str,
        .leading = field_icon(symbols::search()),
        .trailing = rstd::move(trailing),
    });
}
} // namespace
} // namespace showcase

export namespace showcase {
[[vui::compose]]
auto text_fields_page(const Theme &theme, Scalar width) -> Element {
    const bool wide = width >= two_column_width;
    const auto cell = wide ? (width - gap) / 2 : width;

    auto project = compose::remember(initialize_edit());
    auto owner = compose::remember(initialize_edit("Alex Morgan"_str));
    auto project_field = text_field({
        .model = rstd::move(project),
        .label = "Project name"_Str,
        .placeholder = "Enter a name"_Str,
    });
    auto owner_field = text_field({
        .model = rstd::move(owner),
        .label = "Owner"_Str,
        .variant = TextFieldVariant::Outlined,
    });
    auto variants = pair_fields(wide,
                                compose::Column { label("Filled"_str, theme, TypographyRole::LabelLarge),
                                                  field_width(rstd::move(project_field), cell) }
                                    .gap(8),
                                compose::Column { label("Outlined"_str, theme, TypographyRole::LabelLarge),
                                                  field_width(rstd::move(owner_field), cell) }
                                    .gap(8));

    auto folder = compose::remember(initialize_edit("Sketches"_str));
    auto tag = compose::remember(initialize_edit());
    auto compact_filled = text_field({
        .model = rstd::move(folder),
        .label = "Folder"_Str,
        .semantic_label = "Compact filled field"_Str,
        .size = TextFieldSize::Small,
    });
    auto compact_outlined = text_field({
        .model = rstd::move(tag),
        .label = "Tag"_Str,
        .placeholder = "Add a tag"_Str,
        .semantic_label = "Compact outlined field"_Str,
        .variant = TextFieldVariant::Outlined,
        .size = TextFieldSize::Small,
    });
    auto filter = compose::remember(initialize_edit("Sketches"_str));
    auto medium_state = compose::remember(initialize_edit("Design team"_str));
    auto large_state = compose::remember(initialize_edit("Collections"_str));
    auto extra_large_state = compose::remember(initialize_edit("Studio archive"_str));
    auto extra_small = text_field({
        .model = rstd::move(filter),
        .label = "Extra small"_Str,
        .variant = TextFieldVariant::Outlined,
        .size = TextFieldSize::ExtraSmall,
        .leading = field_icon(symbols::search()),
    });
    auto medium = text_field({ .model = rstd::move(medium_state), .label = "Medium"_Str, .variant = TextFieldVariant::Outlined });
    auto large = text_field({
        .model = rstd::move(large_state),
        .label = "Large"_Str,
        .variant = TextFieldVariant::Outlined,
        .size = TextFieldSize::Large,
    });
    auto extra_large = text_field({
        .model = rstd::move(extra_large_state),
        .label = "Extra large"_Str,
        .variant = TextFieldVariant::Outlined,
        .size = TextFieldSize::ExtraLarge,
        .leading = field_icon(symbols::search()),
    });
    auto sizes = elements({
        pair_fields(wide, field_width(rstd::move(extra_small), cell), field_width(rstd::move(compact_outlined), cell)),
        pair_fields(wide, field_width(rstd::move(compact_filled), cell), field_width(rstd::move(medium), cell)),
        pair_fields(wide, field_width(rstd::move(large), cell), field_width(rstd::move(extra_large), cell)),
    });

    auto query_edit = compose::remember(initialize_edit("Design systems"_str));
    const auto query_state = compose::read(query_edit.value());
    auto search = field_width(search_field(query_edit, !query_state.text.text()->is_empty()), width);

    auto budget = compose::remember(initialize_edit("75.00"_str));
    auto slug = compose::remember(initialize_edit("studio-archive-2026"_str));
    auto budget_field = text_field({
        .model = rstd::move(budget),
        .label = "Budget"_Str,
        .prefix = "$"_Str,
        .suffix = "USD"_Str,
        .supporting = "Estimated project cost"_Str,
    });
    auto slug_field = text_field({
        .model = rstd::move(slug),
        .label = "Project slug"_Str,
        .supporting = "Used in the project link"_Str,
        .error = "Use up to 16 characters"_Str,
        .variant = TextFieldVariant::Outlined,
        .counter_limit = 16,
    });
    auto details =
        pair_fields(wide, field_width(rstd::move(budget_field), cell), field_width(rstd::move(slug_field), cell));

    auto phone = compose::remember([] {
        return TextEdit::create("4155550132"_str, { .input_filter = phone_digits, .output_transform = phone_separators })
            .unwrap();
    });
    auto phone_field =
        text_field({ .model = rstd::move(phone), .label = "Phone"_Str, .variant = TextFieldVariant::Outlined });

    auto notes = compose::remember(
        initialize_edit("Review the latest sketches.\nShare feedback on Friday."_str, false));
    auto note_field = text_field({
        .model = rstd::move(notes),
        .label = "Project notes"_Str,
        .variant = TextFieldVariant::Outlined,
        .min_lines = 3,
        .max_lines = 5,
    });

    auto access = compose::remember(initialize_edit("Team members"_str));
    auto identifier = compose::remember(initialize_edit("DS-1041"_str));
    auto access_field = text_field({ .model = rstd::move(access), .label = "Access"_Str, .enabled = false });
    auto identifier_field = text_field({
        .model = rstd::move(identifier),
        .label = "Project ID"_Str,
        .variant = TextFieldVariant::Outlined,
        .read_only = true,
    });
    auto availability =
        pair_fields(wide, field_width(rstd::move(access_field), cell), field_width(rstd::move(identifier_field), cell));

    return compose::Column {
        rstd::move(variants),
        section(theme, "Sizes"_str, rstd::move(sizes)),
        section(theme, "Configurations"_str, elements({ rstd::move(search), rstd::move(details), field_width(rstd::move(phone_field), width), field_width(rstd::move(note_field), width) })),
        section(theme, "Disabled and read-only"_str, elements({ rstd::move(availability) }))
    }
        .gap(24);
}
} // namespace showcase
