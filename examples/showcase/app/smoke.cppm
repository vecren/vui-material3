module vui.material3.showcase:app.smoke;
import vui.host;
import vui.compose;
import :shared.style;

namespace showcase {
using namespace rstd::prelude;
using namespace vui;

enum class SmokeAction { Wait,
                         FillFavorite,
                         SwitchIcon,
                         DarkTheme,
                         ShowHome,
                         ResizeWide,
                         ResizeCompact,
                         Close };

class ShowcaseSmoke {
    struct Draw {
        RenderId node;
        Transform transform;
        Color color;
    };
    struct IconFrames {
        Path outline, filled, home, settings;
        Option<Draw> favorite;
        Option<RenderId> switching;
        bool fixed_box { true }, intermediate {}, full {}, swapped {}, recolored {};

        IconFrames();
        void observe(const UiFrame &frame, SmokeAction last_action);
    } icons_;

    SmokeAction last_action_ { SmokeAction::Wait };
    Serial last_revision_ {};
    rstd::time::Instant started_ { rstd::time::Instant::now() };
    Option<UiId> scroll_;

    auto check_layout(UiSession &, Size, Scalar header_height, const compose::NodeRef &scroll,
                      const compose::NodeRef &bar, bool compact) -> Result<empty, UiError>;

  public:
    static auto verify_icon_pixels() -> bool;
    auto advance(const UiFrame &, bool animating, UiSession &, Size, Scalar header_height,
                 const compose::NodeRef &scroll, const compose::NodeRef &bar, const compose::NodeRef &viewport,
                 Color background) -> Result<SmokeAction, UiError>;
};

class ShowcaseDemosSmoke {
    usize next_ {};
    bool pickers_only_ {};
    rstd::time::Instant started_ { rstd::time::Instant::now() };

  public:
    explicit ShowcaseDemosSmoke(bool pickers_only = false) : pickers_only_(pickers_only) {}
    auto advance(UiSession &, Page, const compose::NodeRef &scroll, const compose::Action<void(Page)> &navigate)
        -> Result<bool, UiError>;
};
}
