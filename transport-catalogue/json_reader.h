#pragma once

#include "transport_catalogue.h"
#include "json.h"
#include "map_renderer.h"
#include "transport_router.h"

namespace json_reader {
    class Reader {
    public:
        Reader(TransportCatalogue& catalogue);

        void Parse(std::istream& input);

        void FillCatalogue();

        map_renderer::RenderSettings GetRenderSettings() const;

        void ProcessRequestsAndPrint(const RequestHandler& request_handler,
                                     const map_renderer::MapRenderer& renderer,
                                     const TransportRouter& transport_router,
                                     std::ostream& output);

        RoutingSettings GetRoutingSettings() const;

    private:
        TransportCatalogue& catalogue_;
        json::Document document_{nullptr};
    };
}
