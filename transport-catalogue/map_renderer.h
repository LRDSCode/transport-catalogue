#pragma once

#include "svg.h"
#include "geo.h"
#include "request_handler.h"

namespace map_renderer {
    inline const double EPSILON = 1e-6;
    bool IsZero(double value);

    class SphereProjector;

    struct RenderSettings {
        double width = 0;
        double height = 0;
        double padding = 0;
        double line_width = 0;
        double stop_radius = 0;
        int bus_label_font_size = 0;
        int stop_label_font_size = 0;
        svg::Point bus_label_offset;
        svg::Point stop_label_offset;
        svg::Color underlayer_color;
        double underlayer_width = 0;
        std::vector<svg::Color> color_palette;
    };

    class MapRenderer {
    public:
        MapRenderer(const RenderSettings& settings)
            : settings_(settings) {}

        void SetSettings(const RenderSettings& settings);
        svg::Document Render(const std::deque<Bus>& buses) const;


    private:
        RenderSettings settings_;
        svg::Document image_;
        size_t current_color_ = 0;
    };

}
