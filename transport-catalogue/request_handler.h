#pragma once

#include "transport_catalogue.h"

class RequestHandler {
public:
    RequestHandler(const TransportCatalogue& db);
    std::optional<BusRouteInfo> GetBusStat(const std::string_view& bus_name) const;
    const std::vector<std::string_view>* GetBusesByStop(const std::string_view& stop_name) const;
    const std::deque<Bus>& GetBuses() const;

private:
    const TransportCatalogue& db_;
};
