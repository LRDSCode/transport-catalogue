#pragma once

#include <string>
#include <vector>

#include "geo.h"

struct Stop {
    std::string name;
    geo::Coordinates coordinates;
};

struct Bus {
    std::string name;
    std::vector<const Stop*> stops;
    bool is_roundtrip = false;
};

struct BusRouteInfo {
    size_t total_stops = 0;
    size_t unique_stops = 0;
    int route_length = 0;
    double curvature = 1.0;
};
