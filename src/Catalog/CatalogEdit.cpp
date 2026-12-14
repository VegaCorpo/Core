#include "CatalogEdit.hpp"
#include <algorithm>
#include <cmath>
#include "src/Catalog/CatalogSync.hpp"

bool core::CatalogEdit::apply(core::BodyCatalog& catalog, const common::BodyPatch& patch)
{
    const auto body = std::ranges::find(catalog.bodies, patch.id, &core::BodyEntry::id);

    if (body == catalog.bodies.end() || !core::CatalogEdit::_isValid(patch))
        return false;

    if (patch.name)
        body->name = *patch.name;
    if (patch.mass)
        body->mass = *patch.mass;
    if (patch.radius)
        body->radius = *patch.radius;
    return true;
}

std::optional<std::size_t> core::CatalogEdit::add(core::BodyCatalog& catalog, const common::BodyDescription& body)
{
    if (!core::CatalogEdit::_isValid(body))
        return std::nullopt;

    core::BodyEntry entry = core::CatalogSync::entryOf(body);

    entry.id = catalog.nextId;
    catalog.nextId += 1;
    catalog.bodies.push_back(entry);
    return entry.id;
}

bool core::CatalogEdit::remove(core::BodyCatalog& catalog, std::size_t id)
{
    return std::erase_if(catalog.bodies, [id](const core::BodyEntry& body) { return body.id == id; }) > 0;
}

bool core::CatalogEdit::_isValid(const common::BodyPatch& patch)
{
    return (!patch.name || core::CatalogEdit::_isValidName(*patch.name)) &&
        (!patch.mass || core::CatalogEdit::_isValidMass(*patch.mass)) &&
        (!patch.radius || core::CatalogEdit::_isValidRadius(*patch.radius)) &&
        (!patch.position || core::CatalogEdit::_isFinite(patch.position->x, patch.position->y, patch.position->z)) &&
        (!patch.velocity || core::CatalogEdit::_isFinite(patch.velocity->x, patch.velocity->y, patch.velocity->z));
}

bool core::CatalogEdit::_isValid(const common::BodyDescription& body)
{
    return core::CatalogEdit::_isValidName(body.name) && core::CatalogEdit::_isValidMass(body.mass) &&
        core::CatalogEdit::_isValidRadius(body.radius) && core::CatalogEdit::_isValidTexture(body.texture) &&
        core::CatalogEdit::_isValidOrientation(body.orientation) &&
        core::CatalogEdit::_isFinite(body.position.x, body.position.y, body.position.z) &&
        core::CatalogEdit::_isFinite(body.velocity.x, body.velocity.y, body.velocity.z) &&
        core::CatalogEdit::_isFinite(body.acceleration.x, body.acceleration.y, body.acceleration.z) &&
        core::CatalogEdit::_isFinite(body.angularVelocity.x, body.angularVelocity.y, body.angularVelocity.z);
}

bool core::CatalogEdit::_isValidName(const common::components::Name& name)
{
    return name.value[0] != '\0' && std::ranges::find(name.value, '\0') != std::ranges::end(name.value);
}

bool core::CatalogEdit::_isValidMass(const common::components::Mass& mass)
{
    const double value = static_cast<double>(mass.mantissa) * std::pow(10.0, mass.exponent);

    return std::isfinite(value) && value > 0.0;
}

bool core::CatalogEdit::_isValidRadius(const common::components::Radius& radius)
{
    return std::isfinite(radius.value) && radius.value > 0.0F;
}

bool core::CatalogEdit::_isValidTexture(const common::components::Texture& texture)
{
    return std::ranges::find(texture.path, '\0') != std::ranges::end(texture.path);
}

bool core::CatalogEdit::_isValidOrientation(const common::components::Orientation& orientation)
{
    return std::isfinite(orientation.scalar) && core::CatalogEdit::_isFinite(orientation.x, orientation.y, orientation.z) &&
        (orientation.scalar != 0.0 || orientation.x != 0.0 || orientation.y != 0.0 || orientation.z != 0.0);
}

bool core::CatalogEdit::_isFinite(double x, double y, double z)
{
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}
