#include "json_reader.h"
#include "domain.h"
#include "json_builder.h"

#include <algorithm>
#include <sstream>
#include <string>

namespace json_reader {
    Reader::Reader(TransportCatalogue& catalogue)
        : catalogue_(catalogue) {}

    namespace detail {
        void ParseStop(const json::Array& base_requests, TransportCatalogue& catalogue) {
            for (const json::Node& request_node : base_requests) {
                if (request_node.AsMap().at("type").AsString() == "Stop") {
                    std::string_view stop_name = request_node.AsMap().at("name").AsString();
                    geo::Coordinates coords;
                    coords.lat = request_node.AsMap().at("latitude").AsDouble();
                    coords.lng = request_node.AsMap().at("longitude").AsDouble();
                    catalogue.AddStop(stop_name, coords);
                }
            }
        }

        void ParseDistances(const json::Array& base_requests, TransportCatalogue& catalogue) {
            for (const json::Node& request_node : base_requests) {
                if (request_node.AsMap().at("type").AsString() == "Stop") {
                    std::string_view stop_name_from = request_node.AsMap().at("name").AsString();
                    const Stop* from =  catalogue.GetStop(stop_name_from);
                    json::Dict stop_distances = request_node.AsMap().at("road_distances").AsMap();
                    for (const auto& request_stop: stop_distances) {
                        std::string_view stop_name_to = request_stop.first;
                        const Stop* to = catalogue.GetStop(stop_name_to);
                        if (to == nullptr) {
                            throw std::invalid_argument("Stop '" + std::string(stop_name_to) + "' doesn't exist");
                        }
                        int dist = request_stop.second.AsInt();
                        catalogue.SetDistance(from, to, dist);
                    }
                }
            }
        }

        void ParseBuses(const json::Array& base_requests, TransportCatalogue& catalogue) {
            for (const json::Node& request_node : base_requests) {
                if (request_node.AsMap().at("type").AsString() == "Bus") {
                    std::string_view bus_name = request_node.AsMap().at("name").AsString();
                    bool is_round = request_node.AsMap().at("is_roundtrip").AsBool();
                    const json::Array& stops = request_node.AsMap().at("stops").AsArray();
                    std::vector<std::string_view> to_catalogue;
                    for (const json::Node& stop_name: stops) {
                        to_catalogue.emplace_back(stop_name.AsString());
                    }
                    if (!is_round) {
                        for (int i = static_cast<int>(stops.size()) - 2; i >= 0; --i) {
                            to_catalogue.emplace_back(stops[i].AsString());
                        }
                    }
                    catalogue.AddBus(bus_name, to_catalogue, is_round);
                }
            }
        }

        json::Array ParseStats(const json::Array& stat_requests, TransportCatalogue& catalogue) {
            json::Array answers;

            for (const json::Node& stat_node : stat_requests) {
                json::Dict answer;
                int request_id = stat_node.AsMap().at("id").AsInt();
                answer["request_id"] = json::Node(request_id);
                if (stat_node.AsMap().at("type").AsString() == "Stop") {
                    std::string_view stop_name = stat_node.AsMap().at("name").AsString();
                    const auto* bus_names = catalogue.GetBusesForStop(stop_name);
                    if (!bus_names) {
                        answer["error_message"] = json::Node("not found");
                    } else {
                        json::Array buses_array;
                        std::vector<std::string> sorted_buses;
                        for (std::string_view bus_name : *bus_names) {
                            sorted_buses.emplace_back(bus_name);
                        }
                        std::sort(sorted_buses.begin(), sorted_buses.end());

                        for(const auto& bus_name : sorted_buses) {
                            buses_array.emplace_back(bus_name);
                        }
                        answer["buses"] = json::Node(buses_array);
                    }
                } else if (stat_node.AsMap().at("type").AsString() == "Bus") {
                    std::string_view bus_name = stat_node.AsMap().at("name").AsString();
                    std::optional<BusRouteInfo> bus_info = catalogue.GetBusInfo(bus_name);
                    if (bus_info == std::nullopt) {
                        answer["error_message"] = json::Node("not found");
                    } else {
                        const auto& info = *bus_info;
                        answer["route_length"] = json::Node(info.route_length);
                        answer["curvature"] = json::Node(info.curvature);
                        answer["stop_count"] = json::Node(static_cast<int>(info.total_stops));
                        answer["unique_stop_count"] = json::Node(static_cast<int>(info.unique_stops));
                    }
                }

                answers.emplace_back(json::Node(answer));
            }

            return answers;
        }

        svg::Color ParseColor(const json::Node& node) {
            if (node.IsString()) {
                return node.AsString();
            }
            const auto& arr = node.AsArray();
            uint8_t r = arr[0].AsInt();
            uint8_t g = arr[1].AsInt();
            uint8_t b = arr[2].AsInt();
            if (arr.size() == 3) {
                return svg::Rgb{r, g, b};
            } else { // size() == 4
                double a = arr[3].AsDouble();
                return svg::Rgba{r, g, b, a};
            }
        }

    } // namespace detail

    void Reader::Parse(std::istream& input) {
        document_ = json::Load(input);
    }

    void Reader::FillCatalogue() {
        const json::Dict& root_map = document_.GetRoot().AsMap();

        const json::Array& base_requests = root_map.at("base_requests").AsArray();
        detail::ParseStop(base_requests, catalogue_);
        detail::ParseDistances(base_requests, catalogue_);
        detail::ParseBuses(base_requests, catalogue_);
    }

    map_renderer::RenderSettings Reader::GetRenderSettings() const {
        const json::Dict& root_map = document_.GetRoot().AsMap();
        const json::Dict& render_settings = root_map.at("render_settings").AsMap();
        map_renderer::RenderSettings settings;
        settings.width = render_settings.at("width").AsDouble();
        settings.height = render_settings.at("height").AsDouble();
        settings.padding = render_settings.at("padding").AsDouble();
        settings.line_width = render_settings.at("line_width").AsDouble();
        settings.stop_radius = render_settings.at("stop_radius").AsDouble();
        settings.bus_label_font_size = render_settings.at("bus_label_font_size").AsInt();
        settings.stop_label_font_size = render_settings.at("stop_label_font_size").AsInt();
        settings.bus_label_offset.x = render_settings.at("bus_label_offset").AsArray()[0].AsDouble();
        settings.bus_label_offset.y = render_settings.at("bus_label_offset").AsArray()[1].AsDouble();
        settings.stop_label_offset.x = render_settings.at("stop_label_offset").AsArray()[0].AsDouble();
        settings.stop_label_offset.y = render_settings.at("stop_label_offset").AsArray()[1].AsDouble();
        settings.underlayer_color = detail::ParseColor(render_settings.at("underlayer_color"));
        settings.underlayer_width = render_settings.at("underlayer_width").AsDouble();
        const json::Array& palette_from_json = render_settings.at("color_palette").AsArray();
        for (const auto& color_node : palette_from_json) {
            settings.color_palette.push_back(detail::ParseColor(color_node));
        }

        return settings;
    }

    void Reader::ProcessRequestsAndPrint(const RequestHandler& request_handler,
                                         const map_renderer::MapRenderer& renderer,
                                         const TransportRouter& transport_router,
                                         std::ostream& output) {
        using namespace std::string_literals;

        const json::Array& requests = document_.GetRoot().AsMap().at("stat_requests").AsArray();
        json::Array responses;

        for (const auto& request_node : requests) {
            const json::Dict& request_map = request_node.AsMap();
            const auto& type = request_map.at("type").AsString();
            int request_id = request_map.at("id").AsInt();

            if (type == "Map") {
                std::ostringstream svg_stream;
                svg::Document doc = renderer.Render(request_handler.GetBuses());
                doc.Render(svg_stream);

                responses.push_back(json::Builder{}
                                        .StartDict()
                                        .Key("request_id").Value(request_id)
                                        .Key("map").Value(svg_stream.str())
                                        .EndDict()
                                        .Build());

            } else if (type == "Bus") {
                const auto& name = request_map.at("name").AsString();
                std::optional<BusRouteInfo> bus_info = request_handler.GetBusStat(name);

                if (bus_info) {
                    responses.push_back(json::Builder{}
                                            .StartDict()
                                            .Key("request_id").Value(request_id)
                                            .Key("route_length").Value(bus_info->route_length)
                                            .Key("curvature").Value(bus_info->curvature)
                                            .Key("stop_count").Value(static_cast<int>(bus_info->total_stops))
                                            .Key("unique_stop_count").Value(static_cast<int>(bus_info->unique_stops))
                                            .EndDict()
                                            .Build());
                } else {
                    responses.push_back(json::Builder{}
                                            .StartDict()
                                            .Key("request_id").Value(request_id)
                                            .Key("error_message").Value("not found"s)
                                            .EndDict()
                                            .Build());
                }

            } else if (type == "Stop") {
                    const auto& name = request_map.at("name").AsString();
                    const auto* buses_for_stop_ptr = request_handler.GetBusesByStop(name);

                    if (buses_for_stop_ptr) {
                        std::vector<std::string_view> sorted_buses(buses_for_stop_ptr->begin(), buses_for_stop_ptr->end());
                        std::sort(sorted_buses.begin(), sorted_buses.end());

                        json::Array buses_array;
                        for (const auto& bus_name : sorted_buses) {
                            buses_array.emplace_back(std::string(bus_name));
                        }

                        responses.push_back(json::Builder{}
                                                .StartDict()
                                                .Key("request_id").Value(request_id)
                                                .Key("buses").Value(buses_array)
                                                .EndDict()
                                                .Build());
                    } else {
                        responses.push_back(json::Builder{}
                                                .StartDict()
                                                .Key("request_id").Value(request_id)
                                                .Key("error_message").Value("not found"s)
                                                .EndDict()
                                                .Build());
                    }
            } else if (type == "Route") {
                const auto& from = request_map.at("from").AsString();
                const auto& to = request_map.at("to").AsString();
                const auto route = transport_router.BuildRoute(from, to);

                json::Builder builder;
                builder.StartDict().Key("request_id").Value(request_id);

                if (route) {
                    builder.Key("total_time").Value(route->total_time);
                    builder.Key("items").StartArray();
                    for (const auto& item : route->items) {
                        if (std::holds_alternative<RouteItemWait>(item)) {
                            const auto& wait_item = std::get<RouteItemWait>(item);
                            builder.StartDict()
                                .Key("type").Value("Wait"s)
                                .Key("stop_name").Value(std::string(wait_item.stop->name))
                                .Key("time").Value(wait_item.time)
                                .EndDict();
                        } else {
                            const auto& bus_item = std::get<RouteItemBus>(item);
                            builder.StartDict()
                                .Key("type").Value("Bus"s)
                                .Key("bus").Value(std::string(bus_item.bus->name))
                                .Key("span_count").Value(static_cast<int>(bus_item.span_count))
                                .Key("time").Value(bus_item.time)
                                .EndDict();
                        }
                    }
                    builder.EndArray();
                } else {
                    builder.Key("error_message").Value("not found"s);
                }
                responses.push_back(builder.EndDict().Build());
            }
        }

        json::Print(json::Document{responses}, output);
    }

    RoutingSettings Reader::GetRoutingSettings() const {
        const json::Dict& root_map = document_.GetRoot().AsMap();
        const json::Dict& routing_settings_map = root_map.at("routing_settings").AsMap();

        RoutingSettings settings;
        settings.bus_wait_time = routing_settings_map.at("bus_wait_time").AsInt();
        settings.bus_velocity = routing_settings_map.at("bus_velocity").AsDouble();

        return settings;
    }

} // namespace json_reader
