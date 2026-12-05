export module vui.material3:components.options;
import vui.compose;
import rstd;

export namespace vui::material3::option {
struct EnabledArg {
    bool value;
};

struct EnabledKeyword {
    constexpr auto operator=(bool value) const -> EnabledArg { return { value }; }
};

inline constexpr EnabledKeyword enabled {};

struct ModifierArg {
    compose::Modifier value;
};

struct ModifierKeyword {
    auto operator=(compose::Modifier value) const -> ModifierArg { return { rstd::move(value) }; }
};

struct RightToLeftArg {
    bool value;
};

struct RightToLeftKeyword {
    constexpr auto operator=(bool value) const -> RightToLeftArg { return { value }; }
};

inline constexpr ModifierKeyword modifier {};
inline constexpr RightToLeftKeyword right_to_left {};
}

export namespace vui::material3::detail {
using namespace rstd::prelude;

template <class Arg, class T>
struct ValueKeyword {
    Arg (*make)(T &&);

    constexpr auto operator=(T value) const -> Arg { return make(rstd::move(value)); }
};

template <class Arg, class... A>
struct SlotKeyword {
    using Slot = compose::ContentFor<A...>;
    Arg (*make)(Slot &&);

    auto operator=(Slot slot) const -> Arg { return make(rstd::move(slot)); }

    template <class F>
        requires requires(F &body, A... args) {
            { body(args...) } -> rstd::mtp::convertible_to<compose::Element>;
        } || requires(F &body, compose::CompositionContext &context, A... args) {
            { body(context, args...) } -> rstd::mtp::convertible_to<compose::Element>;
        }
    auto operator=([[clang::annotate("vui.compose.content.v2"), clang::annotate("vui.compose.deferred.v2")]] F body) const -> Arg {
        return make(Slot { rstd::move(body) });
    }
};

auto check_named_option(unsigned &seen, unsigned tag, ref<str> duplicate_message, source_location source) -> void;
auto named_call_identity(source_location source) -> compose::CallIdentity;
}
