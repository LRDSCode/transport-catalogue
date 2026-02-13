#include <iostream>

#include "transport_catalogue.h"
#include "json_reader.h"
#include "map_renderer.h"
#include "request_handler.h"
#include "transport_router.h"

int main() {
    TransportCatalogue catalogue;
    json_reader::Reader reader(catalogue);
    reader.Parse(std::cin);
    reader.FillCatalogue();

    const auto routing_settings = reader.GetRoutingSettings();
    const TransportRouter transport_router(routing_settings, catalogue);

    const RequestHandler handler(catalogue);
    const map_renderer::MapRenderer renderer(reader.GetRenderSettings());
    reader.ProcessRequestsAndPrint(handler, renderer, transport_router, std::cout);

}
