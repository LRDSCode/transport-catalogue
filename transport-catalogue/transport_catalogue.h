#pragma once

#include <vector>
#include <deque>
#include <unordered_map>
#include <optional>
#include <utility>

#include "domain.h"

class TransportCatalogue {
public:
    struct StopPairHasher {
        size_t operator()(const std::pair<const Stop*, const Stop*>& p) const {
            return std::hash<const void*>{}(p.first) * 37 + std::hash<const void*>{}(p.second);
        }
    };

    void AddStop(std::string_view name, geo::Coordinates coordinates);

    void AddBus(std::string_view name, const std::vector<std::string_view>& stops, bool is_roundtrip);

    void SetDistance(const Stop* from, const Stop* to, int distance);

    int GetDistance(const Stop* from, const Stop* to) const;

    const Stop* GetStop(std::string_view name) const;

    const Bus* GetBus(std::string_view name) const;

    std::optional<BusRouteInfo> GetBusInfo(std::string_view name) const;

    const std::vector<std::string_view>* GetBusesForStop(std::string_view stop_name) const;

    const std::deque<Bus>& GetBuses() const;

    size_t GetStopsCount() const;

    const std::deque<Stop>& GetStops() const;

private:
    std::deque<Stop> stops_;
    std::unordered_map<std::string_view, const Stop*> stop_name_to_stop;

    std::deque<Bus> bus_routes_;
    std::unordered_map<std::string_view, const Bus*> bus_name_to_route;

    std::unordered_map<const Stop*, std::vector<std::string_view>> stop_to_buses_;
    std::unordered_map<std::pair<const Stop*, const Stop*>, int, StopPairHasher> stop_distances_;
};
