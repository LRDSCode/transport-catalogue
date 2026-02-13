#include <unordered_set>
#include "transport_catalogue.h"

void TransportCatalogue::AddStop(std::string_view name, geo::Coordinates coordinates) {
    stops_.emplace_back(std::string(name), coordinates);
    stop_name_to_stop[stops_.back().name] = &stops_.back();

    const Stop* new_stop_ptr = &stops_.back();
    stop_name_to_stop[new_stop_ptr->name] = new_stop_ptr;

    stop_to_buses_[new_stop_ptr];
}

void TransportCatalogue::AddBus(std::string_view name, const std::vector<std::string_view>& stops, bool is_roundtrip) {
    bus_routes_.emplace_back();
    Bus& new_bus = bus_routes_.back();
    new_bus.name = name;
    new_bus.is_roundtrip = is_roundtrip;

    for (std::string_view stop_name : stops) {
        new_bus.stops.push_back(GetStop(stop_name));
    }

    bus_name_to_route[new_bus.name] = &new_bus;

    std::unordered_set<const Stop*> unique_stops(new_bus.stops.begin(), new_bus.stops.end());
    for (const Stop* stop : unique_stops) {
        stop_to_buses_.at(stop).push_back(new_bus.name);
    }
}

void TransportCatalogue::SetDistance(const Stop *from, const Stop *to, int distance)
{
    stop_distances_[{from, to}] = distance;
}

int TransportCatalogue::GetDistance(const Stop *from, const Stop *to) const
{
    auto it = stop_distances_.find({from, to});
    if (it != stop_distances_.end()) {
        return it ->second;
    }

    it = stop_distances_.find({to, from});
    if (it != stop_distances_.end()) {
        return it ->second;
    }

    return 0;
}

const Stop *TransportCatalogue::GetStop(std::string_view name) const
{
    if (stop_name_to_stop.find(name) != stop_name_to_stop.end()) {
        return stop_name_to_stop.at(name);
    }
    return nullptr;
}

const Bus *TransportCatalogue::GetBus(std::string_view name) const
{
    if (bus_name_to_route.find(name) != bus_name_to_route.end()) {
        return bus_name_to_route.at(name);
    }
    return nullptr;
}

std::optional<BusRouteInfo> TransportCatalogue::GetBusInfo(std::string_view name) const
{
    const Bus* bus = GetBus(name);
    if (!bus) {
        return std::nullopt;
    }

    BusRouteInfo info;
    info.total_stops = bus->stops.size();

    std::unordered_set<const Stop*> unique_stops;
    for (const Stop* stop: bus->stops) {
        unique_stops.insert(stop);
    }
    info.unique_stops = unique_stops.size();

    int road_length = 0;
    double geo_length = 0.0;

    if (bus->stops.size() > 1) {
        for (size_t i = 0; i < bus->stops.size() - 1; ++i) {
            const Stop* from = bus->stops[i];
            const Stop* to = bus->stops[i + 1];
            road_length += GetDistance(from, to);
            geo_length += ComputeDistance(from->coordinates, to->coordinates);
        }
    }

    info.route_length = road_length;
    if (geo_length > 0) {
        info.curvature = road_length / geo_length;
    }

    return info;
}

const std::vector<std::string_view>* TransportCatalogue::GetBusesForStop(std::string_view stop_name) const {
    const Stop* stop = GetStop(stop_name);
    if (!stop) {
        return nullptr;
    }
    if (auto it = stop_to_buses_.find(stop); it != stop_to_buses_.end()) {
        return &it->second;
    }
    return nullptr;
}

const std::deque<Bus> &TransportCatalogue::GetBuses() const {
    return bus_routes_;
}

size_t TransportCatalogue::GetStopsCount() const {
    return stops_.size();
}

const std::deque<Stop> &TransportCatalogue::GetStops() const {
    return stops_;
}
