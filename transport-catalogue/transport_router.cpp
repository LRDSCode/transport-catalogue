#include "transport_router.h"

TransportRouter::TransportRouter(const RoutingSettings &settings, const TransportCatalogue &catalogue)
    : settings_(settings)
    , catalogue_(catalogue)
    , graph_(catalogue_.GetStopsCount() * 2) {

    graph::VertexId current_vertex_id = 0;

    for (const auto& stop : catalogue_.GetStops()) {
        auto& vertex_ids = stop_to_vertex_ids_[&stop];
        vertex_ids.first = current_vertex_id++;
        vertex_ids.second = current_vertex_id++;

        const auto edge_id = graph_.AddEdge({
            vertex_ids.first,
            vertex_ids.second,
            (double)settings_.bus_wait_time
        });

        edge_id_to_route_item_[edge_id] = RouteItemWait{
            &stop,
            (double)settings_.bus_wait_time
        };
    }

    for (const auto& bus : catalogue_.GetBuses()) {
        const auto& stops = bus.stops;
        if (stops.empty()) {
            continue;
        }

        for (size_t from_idx = 0; from_idx < stops.size(); ++from_idx) {
            int distance = 0;
            for (size_t to_idx = from_idx + 1; to_idx < stops.size(); ++to_idx) {
                distance += catalogue_.GetDistance(stops[to_idx - 1], stops[to_idx]);

                const double travel_time = distance / (settings_.bus_velocity * 1000.0 / 60.0);

                const auto edge_id = graph_.AddEdge({
                    stop_to_vertex_ids_.at(stops[from_idx]).second,
                    stop_to_vertex_ids_.at(stops[to_idx]).first,
                    travel_time
                });

                edge_id_to_route_item_[edge_id] = RouteItemBus{
                    &bus,
                    to_idx - from_idx,
                    travel_time
                };
            }
        }
    }

    router_ = std::make_unique<graph::Router<double>>(graph_);
}

std::optional<RouteInfo> TransportRouter::BuildRoute(std::string_view from, std::string_view to) const {
    const auto* stop_from = catalogue_.GetStop(from);
    const auto* stop_to = catalogue_.GetStop(to);

    if (!stop_from || !stop_to) {
        return std::nullopt;
    }

    const auto& from_vertex_ids = stop_to_vertex_ids_.at(stop_from);
    const auto& to_vertex_ids = stop_to_vertex_ids_.at(stop_to);

    const auto route = router_->BuildRoute(from_vertex_ids.first, to_vertex_ids.first);

    if (!route) {
        return std::nullopt;
    }

    RouteInfo route_info;
    route_info.total_time = route->weight;

    for (const auto edge_id : route->edges) {
        route_info.items.push_back(edge_id_to_route_item_.at(edge_id));
    }

    return route_info;
}
