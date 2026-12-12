export module vui.material3:components.popups.snackbar_host;
export import :components.popups.snackbar;
import :styles.theme;

using namespace rstd::prelude;
using vui::compose::Action;
using vui::compose::ContentFor;
using vui::compose::Element;

export namespace vui::material3 {
enum class SnackbarPresentation {
    Queue,
    // Shows the latest notice, suspending indefinite notices and restoring them in reverse order.
    ReplaceTransient,
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarHostOptions {
    bool animate { true }, right_to_left {};
    compose::OptionalContentFor<const SnackbarData &> content;
    // Receives a duration in nanoseconds and whether the message contains controls.
    compose::OptionalAction<Serial(Serial, bool)> recommended_timeout;
};

class SnackbarHostState {
    struct Data;
    rstd::rc::Rc<Data> data_;
    friend struct SnackbarHostAccess;

  public:
    SnackbarHostState();
    explicit SnackbarHostState(SnackbarPresentation presentation);
    SnackbarHostState(const SnackbarHostState &);
    SnackbarHostState(SnackbarHostState &&) noexcept;
    auto operator=(const SnackbarHostState &) -> SnackbarHostState &;
    auto operator=(SnackbarHostState &&) noexcept -> SnackbarHostState &;
    ~SnackbarHostState();
    auto show(SnackbarRequest request, Option<Action<void(SnackbarResult)>> on_finished = {}) const -> SnackbarId;
    auto dismiss(SnackbarId id) const -> bool;
    auto perform_action(SnackbarId id) const -> bool;
    auto current() const -> Option<SnackbarId>;
    auto operator==(const SnackbarHostState &other) const -> bool;
};

struct [[pmacro::derive("rstd::Clone")]] SnackbarHostArgs {
    SnackbarHostState state;
    SnackbarHostOptions options;
};

[[vui::compose]]
auto snackbar_host(SnackbarHostArgs args) -> Element;
}
