#include <algorithm>
#include <cstdlib>
#include <optional>
#include <map>

#include "map_renderer.h"

namespace map_renderer {

    bool IsZero(double value) {
        return std::abs(value) < EPSILON;
    }

    class SphereProjector {
    public:
        // points_begin и points_end задают начало и конец интервала элементов geo::Coordinates
        template <typename PointInputIt>
        SphereProjector(PointInputIt points_begin, PointInputIt points_end,
                        double max_width, double max_height, double padding)
            : padding_(padding) //
        {
            // Если точки поверхности сферы не заданы, вычислять нечего
            if (points_begin == points_end) {
                return;
            }

            // Находим точки с минимальной и максимальной долготой
            const auto [left_it, right_it] = std::minmax_element(
                points_begin, points_end,
                [](auto lhs, auto rhs) { return lhs.lng < rhs.lng; });
            min_lon_ = left_it->lng;
            const double max_lon = right_it->lng;

            // Находим точки с минимальной и максимальной широтой
            const auto [bottom_it, top_it] = std::minmax_element(
                points_begin, points_end,
                [](auto lhs, auto rhs) { return lhs.lat < rhs.lat; });
            const double min_lat = bottom_it->lat;
            max_lat_ = top_it->lat;

            // Вычисляем коэффициент масштабирования вдоль координаты x
            std::optional<double> width_zoom;
            if (!IsZero(max_lon - min_lon_)) {
                width_zoom = (max_width - 2 * padding) / (max_lon - min_lon_);
            }

            // Вычисляем коэффициент масштабирования вдоль координаты y
            std::optional<double> height_zoom;
            if (!IsZero(max_lat_ - min_lat)) {
                height_zoom = (max_height - 2 * padding) / (max_lat_ - min_lat);
            }

            if (width_zoom && height_zoom) {
                // Коэффициенты масштабирования по ширине и высоте ненулевые,
                // берём минимальный из них
                zoom_coeff_ = std::min(*width_zoom, *height_zoom);
            } else if (width_zoom) {
                // Коэффициент масштабирования по ширине ненулевой, используем его
                zoom_coeff_ = *width_zoom;
            } else if (height_zoom) {
                // Коэффициент масштабирования по высоте ненулевой, используем его
                zoom_coeff_ = *height_zoom;
            }
        }

        // Проецирует широту и долготу в координаты внутри SVG-изображения
        svg::Point operator()(geo::Coordinates coords) const {
            return {
                (coords.lng - min_lon_) * zoom_coeff_ + padding_,
                (max_lat_ - coords.lat) * zoom_coeff_ + padding_
            };
        }

    private:
        double padding_;
        double min_lon_ = 0;
        double max_lat_ = 0;
        double zoom_coeff_ = 0;
    };

    svg::Document MapRenderer::Render(const std::deque<Bus> &buses) const {
        svg::Document doc;
        std::vector<geo::Coordinates> all_coords;
        std::map<std::string_view, const Stop*> sorted_stops;

        for (const auto& bus : buses) {
            for (const Stop* stop : bus.stops) {
                all_coords.push_back(stop->coordinates);
                sorted_stops[stop->name] = stop;
            }
        }
        const SphereProjector projector(all_coords.begin(), all_coords.end(),
                                        settings_.width, settings_.height, settings_.padding);

        std::vector<const Bus*> sorted_buses;
        for (const auto& bus : buses) {
            if (!bus.stops.empty()) {
                sorted_buses.push_back(&bus);
            }
        }

        std::sort(sorted_buses.begin(), sorted_buses.end(), [](const Bus* a, const Bus* b) {
            return a->name < b->name;
        });

        size_t color_index = 0;
        // Слой 1: Линии маршрутов
        for (const Bus* bus : sorted_buses) {
            const svg::Color& route_color = settings_.color_palette[color_index % settings_.color_palette.size()];
            color_index++;

            svg::Polyline polyline;
            polyline.SetFillColor("none").SetStrokeColor(route_color).SetStrokeWidth(settings_.line_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND).SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

            for (const Stop* stop : bus->stops) {
                polyline.AddPoint(projector(stop->coordinates));
            }
            doc.Add(polyline);
        }

        // Слой 2: Названия маршрутов
        color_index = 0;
        for (const Bus* bus : sorted_buses) {
            const svg::Color& route_color = settings_.color_palette[color_index % settings_.color_palette.size()];
            color_index++;

            const Stop* first_stop = bus->stops.front();

            svg::Text underlayer, text_label;
            underlayer.SetPosition(projector(first_stop->coordinates)).SetOffset(settings_.bus_label_offset)
                .SetFontSize(settings_.bus_label_font_size).SetFontFamily("Verdana").SetFontWeight("bold")
                .SetData(bus->name).SetFillColor(settings_.underlayer_color)
                .SetStrokeColor(settings_.underlayer_color).SetStrokeWidth(settings_.underlayer_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND).SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

            text_label.SetPosition(projector(first_stop->coordinates)).SetOffset(settings_.bus_label_offset)
                .SetFontSize(settings_.bus_label_font_size).SetFontFamily("Verdana").SetFontWeight("bold")
                .SetData(bus->name).SetFillColor(route_color);

            doc.Add(underlayer);
            doc.Add(text_label);

            if (!bus->is_roundtrip) {
                const Stop* last_stop = bus->stops[bus->stops.size() / 2];

                if (first_stop != last_stop) {
                    underlayer.SetPosition(projector(last_stop->coordinates));
                    text_label.SetPosition(projector(last_stop->coordinates));

                    doc.Add(underlayer);
                    doc.Add(text_label);
                }
            }
        }

        // Слой 3: Круги остановок
        for (const auto& [stop_name, stop_ptr] : sorted_stops) {
            svg::Circle circle;
            circle.SetCenter(projector(stop_ptr->coordinates))
                .SetRadius(settings_.stop_radius)
                .SetFillColor("white");
            doc.Add(circle);
        }

        // Слой 4: Названия остановок
        for (const auto& [stop_name, stop_ptr] : sorted_stops) {
            svg::Text underlayer, text_label;
            underlayer.SetPosition(projector(stop_ptr->coordinates)).SetOffset(settings_.stop_label_offset)
                .SetFontSize(settings_.stop_label_font_size).SetFontFamily("Verdana")
                .SetData(std::string(stop_name)).SetFillColor(settings_.underlayer_color)
                .SetStrokeColor(settings_.underlayer_color).SetStrokeWidth(settings_.underlayer_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND).SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

            text_label.SetPosition(projector(stop_ptr->coordinates)).SetOffset(settings_.stop_label_offset)
                .SetFontSize(settings_.stop_label_font_size).SetFontFamily("Verdana")
                .SetData(std::string(stop_name)).SetFillColor("black");

            doc.Add(underlayer);
            doc.Add(text_label);
        }

        return doc;
    }

} // namespace map_renderer
