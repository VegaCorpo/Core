#include "CatalogSync.hpp"
#include <algorithm>

void core::CatalogSync::gather(const common::SceneDescription& scene, core::BodyCatalog& catalog)
{
    catalog.bodies.clear();
    catalog.bodies.reserve(scene.bodies.size());
    catalog.nextId = 0;

    for (const common::BodyDescription& body : scene.bodies) {
        catalog.bodies.push_back(core::CatalogSync::entryOf(body));
        catalog.nextId = std::max(catalog.nextId, body.id + 1);
    }
}

core::BodyEntry core::CatalogSync::entryOf(const common::BodyDescription& body)
{
    return {.id = body.id,
            .name = body.name,
            .mass = body.mass,
            .radius = body.radius,
            .texture = body.texture,
            .angularVelocity = body.angularVelocity};
}
