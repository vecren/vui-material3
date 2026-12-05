module vui.material3:components.pickers.color_picker_icons;
import :icons.vector_icons;

using namespace rstd::prelude;

namespace vui::material3::color_picker_detail {
// Material Symbols Rounded, FILL 0, weight 400, optical size 24.
inline constexpr PathCommand colorize_outline[] {
    { PathVerb::Move, { 3, 20 } },
    { PathVerb::Line, { 3, 17.075 } },
    { PathVerb::Quadratic, { 3.15, 16.3125 }, { 3, 16.675 } },
    { PathVerb::Quadratic, { 3.575, 15.675 }, { 3.3, 15.95 } },
    { PathVerb::Line, { 11.95, 7.3 } },
    { PathVerb::Line, { 10.5, 5.9 } },
    { PathVerb::Line, { 11.95, 4.5 } },
    { PathVerb::Line, { 13.85, 6.4 } },
    { PathVerb::Line, { 16.95, 3.3 } },
    { PathVerb::Quadratic, { 17.2625, 3.1 }, { 17.075, 3.175 } },
    { PathVerb::Quadratic, { 17.65, 3.025 }, { 17.45, 3.025 } },
    { PathVerb::Quadratic, { 18.025, 3.1 }, { 17.85, 3.025 } },
    { PathVerb::Quadratic, { 18.35, 3.3 }, { 18.2, 3.175 } },
    { PathVerb::Line, { 20.7, 5.65 } },
    { PathVerb::Quadratic, { 20.9, 5.975 }, { 20.825, 5.8 } },
    { PathVerb::Quadratic, { 20.975, 6.35 }, { 20.975, 6.15 } },
    { PathVerb::Quadratic, { 20.9, 6.7375 }, { 20.975, 6.55 } },
    { PathVerb::Quadratic, { 20.7, 7.05 }, { 20.825, 6.925 } },
    { PathVerb::Line, { 17.625, 10.125 } },
    { PathVerb::Line, { 19.525, 12.075 } },
    { PathVerb::Line, { 18.1, 13.5 } },
    { PathVerb::Line, { 16.7, 12.05 } },
    { PathVerb::Line, { 8.325, 20.425 } },
    { PathVerb::Quadratic, { 7.6875, 20.85 }, { 8.05, 20.7 } },
    { PathVerb::Quadratic, { 6.925, 21 }, { 7.325, 21 } },
    { PathVerb::Line, { 4, 21 } },
    { PathVerb::Quadratic, { 3.2875, 20.7125 }, { 3.575, 21 } },
    { PathVerb::Quadratic, { 3, 20 }, { 3, 20.425 } },
    { PathVerb::Close },
    { PathVerb::Move, { 5, 19 } },
    { PathVerb::Line, { 6.95, 19 } },
    { PathVerb::Line, { 15.25, 10.65 } },
    { PathVerb::Line, { 13.35, 8.75 } },
    { PathVerb::Line, { 5, 17.05 } },
    { PathVerb::Close },
    { PathVerb::Move, { 16.175, 8.75 } },
    { PathVerb::Line, { 18.575, 6.35 } },
    { PathVerb::Line, { 17.65, 5.425 } },
    { PathVerb::Line, { 15.25, 7.825 } },
    { PathVerb::Close },
};
inline constexpr IconPathSegment colorize_segments[] { { 0, slice<PathCommand>::from_array(colorize_outline), {} } };
inline constexpr VectorIcon colorize { slice<IconPathSegment>::from_array(colorize_segments) };

inline constexpr PathCommand arrow_drop_up_outline[] {
    { PathVerb::Move, { 8.2, 14 } },
    { PathVerb::Quadratic, { 7.8375, 13.85 }, { 7.975, 14 } },
    { PathVerb::Quadratic, { 7.7, 13.5 }, { 7.7, 13.7 } },
    { PathVerb::Quadratic, { 7.85, 13.15 }, { 7.7, 13.45 } },
    { PathVerb::Line, { 11.475, 9.525 } },
    { PathVerb::Quadratic, { 11.725, 9.35 }, { 11.6, 9.4 } },
    { PathVerb::Quadratic, { 12, 9.3 }, { 11.85, 9.3 } },
    { PathVerb::Quadratic, { 12.275, 9.35 }, { 12.15, 9.3 } },
    { PathVerb::Quadratic, { 12.525, 9.525 }, { 12.4, 9.4 } },
    { PathVerb::Line, { 16.15, 13.15 } },
    { PathVerb::Quadratic, { 16.2625, 13.3125 }, { 16.225, 13.225 } },
    { PathVerb::Quadratic, { 16.3, 13.5 }, { 16.3, 13.4 } },
    { PathVerb::Quadratic, { 16.1625, 13.85 }, { 16.3, 13.7 } },
    { PathVerb::Quadratic, { 15.8, 14 }, { 16.025, 14 } },
    { PathVerb::Close },
};
inline constexpr IconPathSegment arrow_drop_up_segments[] { { 0, slice<PathCommand>::from_array(arrow_drop_up_outline), {} } };
inline constexpr VectorIcon arrow_drop_up { slice<IconPathSegment>::from_array(arrow_drop_up_segments) };

inline constexpr PathCommand arrow_drop_down_outline[] {
    { PathVerb::Move, { 11.475, 14.475 } },
    { PathVerb::Line, { 7.85, 10.85 } },
    { PathVerb::Quadratic, { 7.7375, 10.6875 }, { 7.775, 10.775 } },
    { PathVerb::Quadratic, { 7.7, 10.5 }, { 7.7, 10.6 } },
    { PathVerb::Quadratic, { 7.8375, 10.15 }, { 7.7, 10.3 } },
    { PathVerb::Quadratic, { 8.2, 10 }, { 7.975, 10 } },
    { PathVerb::Line, { 15.8, 10 } },
    { PathVerb::Quadratic, { 16.1625, 10.15 }, { 16.025, 10 } },
    { PathVerb::Quadratic, { 16.3, 10.5 }, { 16.3, 10.3 } },
    { PathVerb::Quadratic, { 16.15, 10.85 }, { 16.3, 10.55 } },
    { PathVerb::Line, { 12.525, 14.475 } },
    { PathVerb::Quadratic, { 12.275, 14.65 }, { 12.4, 14.6 } },
    { PathVerb::Quadratic, { 12, 14.7 }, { 12.15, 14.7 } },
    { PathVerb::Quadratic, { 11.725, 14.65 }, { 11.85, 14.7 } },
    { PathVerb::Quadratic, { 11.475, 14.475 }, { 11.6, 14.6 } },
    { PathVerb::Close },
};
inline constexpr IconPathSegment arrow_drop_down_segments[] { { 0, slice<PathCommand>::from_array(arrow_drop_down_outline), {} } };
inline constexpr VectorIcon arrow_drop_down { slice<IconPathSegment>::from_array(arrow_drop_down_segments) };

}
