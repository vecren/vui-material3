export module vui.material3:components.carousel.carousel;
import :styles.theme;

using namespace rstd::prelude;

namespace vui::material3 {
struct CarouselData;
struct CarouselAccess;
}

export namespace vui::material3 {
enum class CarouselVariant { MultiBrowse,
                             Uncontained,
                             Hero,
                             CenteredHero,
                             FullScreen };
enum class CarouselOrientation { Horizontal,
                                 Vertical };
enum class CarouselSnap { Default,
                          None,
                          Nearest,
                          SingleAdvance };

struct CarouselOptions {
    CarouselVariant variant {};
    CarouselOrientation orientation {};
    Scalar height { 184 };
    Scalar preferred_item_size {}, item_spacing {};
    Scalar min_small_item_size { 40 }, max_small_item_size { 56 };
    Scalar before_padding {}, after_padding {};
    bool right_to_left {}, user_scroll_enabled { true };
    Option<ShapeSpec> shape;
    CarouselSnap snap {};
    friend auto operator==(const CarouselOptions &, const CarouselOptions &) -> bool = default;
};

struct CarouselStatus {
    Index current_item {}, item_count {};
    bool can_scroll_backward {}, can_scroll_forward {};
    friend auto operator==(const CarouselStatus &, const CarouselStatus &) -> bool = default;
};

struct CarouselItemInfo {
    Rect mask;
    Scalar main_axis_size {}, full_main_axis_size {};
};

class CarouselState {
    rstd::rc::Rc<CarouselData> data_;
    friend struct CarouselAccess;

  public:
    explicit CarouselState(Index initial_item = 0);
    CarouselState(const CarouselState &);
    CarouselState(CarouselState &&) noexcept;
    auto operator=(const CarouselState &) -> CarouselState &;
    auto operator=(CarouselState &&) noexcept -> CarouselState &;
    ~CarouselState();

    auto status() const -> CarouselStatus;
    auto status_value() const -> state::Value<CarouselStatus>;
    auto item_info(Index index) const -> Option<CarouselItemInfo>;
    auto scroll_to_item(Index index) const -> Result<empty, UiError>;
    auto animate_scroll_to_item(Index index) const -> Result<empty, UiError>;
};

using CarouselItem = compose::ContentFor<Index>;
using CarouselItemKey = compose::Action<compose::Key(Index)>;

struct CarouselArgs {
    CarouselState state;
    Index item_count;
    CarouselOptions options;
    compose::OptionalAction<compose::Key(Index)> key;
    CarouselItem item;
};

[[vui::compose]]
auto carousel(CarouselArgs args) -> compose::Element;
}
