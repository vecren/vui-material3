export module vui.material3:components.options;

export namespace vui::material3::option {
struct EnabledArg {
    bool value;
};

struct EnabledKeyword {
    constexpr auto operator=(bool value) const -> EnabledArg { return { value }; }
};

inline constexpr EnabledKeyword enabled {};
}
