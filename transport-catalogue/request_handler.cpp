#include "request_handler.h"

RequestHandler::RequestHandler(const TransportCatalogue& db)
    : db_(db) {}

std::optional<BusRouteInfo> RequestHandler::GetBusStat(const std::string_view& bus_name) const {
    return db_.GetBusInfo(bus_name);
}

const std::vector<std::string_view> *RequestHandler::GetBusesByStop(const std::string_view& stop_name) const {
    return db_.GetBusesForStop(stop_name);
}

const std::deque<Bus> &RequestHandler::GetBuses() const {
    return db_.GetBuses();
}

