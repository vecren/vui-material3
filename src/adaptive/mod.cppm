export module vui.material3.adaptive;
import vui;

export namespace vui::material3::adaptive {
inline constexpr auto MediumWidthLowerBound = Scalar(600);
inline constexpr auto ExpandedWidthLowerBound = Scalar(840);

enum class WindowWidthSizeClass { Compact,
                                  Medium,
                                  Expanded };

constexpr auto window_width_size_class(Scalar width) -> WindowWidthSizeClass {
    if (width < MediumWidthLowerBound)
        return WindowWidthSizeClass::Compact;
    if (width < ExpandedWidthLowerBound)
        return WindowWidthSizeClass::Medium;
    return WindowWidthSizeClass::Expanded;
}
}
