export module vui.material3.showcase:pages.inputs.component_search;
import vui.compose;
import rstd;
using namespace rstd::prelude;
using namespace rstd::literals;

export namespace showcase::search {
struct Entry {
    ref<str> name, detail;
    auto matches(ref<str> needle) const -> bool;
};

inline constexpr Entry components[] {
    { "Button"_str, "Actions"_str },
    { "Cards"_str, "Containment"_str },
    { "Dialog"_str, "Containment"_str },
    { "Menu"_str, "Selection"_str },
    { "Search"_str, "Navigation"_str },
    { "Slider"_str, "Selection"_str },
    { "Snackbar"_str, "Communication"_str },
    { "Text fields"_str, "Input"_str },
    { "Tooltip"_str, "Communication"_str },
};

auto lower(ref<str> value) -> String;

enum class Status { Loading,
                    Ready,
                    Failed };
struct Results {
    Status status { Status::Loading };
    bool matches[sizeof(components) / sizeof(*components)] {};
    friend auto operator==(const Results &, const Results &) -> bool = default;
};

class ComponentSearch {
    Option<rstd::async::Runtime> runtime_;

  public:
    auto start(String query, bool simulate_failure, vui::UiSender<Results> sender) -> vui::compose::EffectLease;
};
} // namespace showcase::search
