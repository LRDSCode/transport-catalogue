#pragma once

#include "router.h"
#include "transport_catalogue.h"
#include "domain.h"

#include <memory>
#include <variant>

struct RoutingSettings {
    int bus_wait_time = 0;
    double bus_velocity = 0.0;
};

struct RouteItemWait {
    const Stop* stop = nullptr;
    double time = 0.0;
};

struct RouteItemBus {
    const Bus* bus = nullptr;
    size_t span_count = 0;
    double time = 0.0;
};

using RouteItem = std::variant<RouteItemWait, RouteItemBus>;

struct RouteInfo {
    double total_time = 0.0;
    std::vector<RouteItem> items;
};

class TransportRouter {
public:
    TransportRouter(const RoutingSettings& settings, const TransportCatalogue& catalogue);

    std::optional<RouteInfo> BuildRoute(std::string_view from, std::string_view to) const;

private:
    const RoutingSettings& settings_;
    const TransportCatalogue& catalogue_;
    graph::DirectedWeightedGraph<double> graph_;
    std::unique_ptr<graph::Router<double>> router_;
    std::unordered_map<const Stop*, std::pair<graph::VertexId, graph::VertexId>> stop_to_vertex_ids_;
    std::unordered_map<graph::EdgeId, RouteItem> edge_id_to_route_item_;
};
