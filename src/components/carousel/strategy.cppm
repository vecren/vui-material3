module vui.material3:components.carousel.strategy;
import :components.carousel.carousel;

namespace vui::material3 {
struct CarouselItemGeometry {
    Scalar start {}, extent {};
};

struct CarouselGeometry {
    Scalar item_extent {}, spacing {}, viewport {}, maximum {};

    auto item(Index index, Scalar position) const -> CarouselItemGeometry;
    auto snap(Index index) const -> Scalar;
    auto nearest(Scalar position) const -> Index;
    auto first_candidate(Scalar position) const -> Index;
    auto last_candidate(Scalar position) const -> Index;

  private:
    struct Keyline {
        Scalar center, extent;
    };

    struct Track {
        Scalar leading[2] {}, trailing[2] {};
        unsigned before {}, after {};
        unsigned long long focal_count {};
        Scalar leading_anchor {}, trailing_anchor {};
        Scalar start {}, origin {}, focal_extent {};
        auto count() const -> unsigned long long { return focal_count + before + after + 2; }
        auto keyline(unsigned long long index, Scalar spacing, Scalar viewport) const -> Keyline;
        auto first_focal() const -> unsigned long long { return before + 1; }
        auto last_focal() const -> unsigned long long { return before + focal_count; }
    };

    struct Blend {
        const Track *from {}, *to {};
        Scalar fraction {};
    };

    Track start_[3], end_[3];
    Scalar start_distance_[3] {}, end_distance_[3] {};
    unsigned start_steps_ {}, end_steps_ {};
    Index count_ {};

    auto stride() const -> Scalar { return item_extent + spacing; }
    auto blend(Scalar position) const -> Blend;
    auto logical_origin(Blend blend) const -> Scalar;
    auto visible_index(Scalar position, bool last) const -> Index;

    friend auto carousel_geometry(const CarouselOptions &options, Scalar viewport, Index count) -> CarouselGeometry;
};

auto carousel_geometry(const CarouselOptions &options, Scalar viewport, Index count) -> CarouselGeometry;
}
