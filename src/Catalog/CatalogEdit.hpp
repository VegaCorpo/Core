#pragma once

#include <components/mass.hpp>
#include <components/name.hpp>
#include <components/orientation.hpp>
#include <components/radius.hpp>
#include <components/texture.hpp>
#include <cstddef>
#include <optional>
#include <types/BodyPatch.hpp>
#include <types/Scene.hpp>
#include "src/Catalog/BodyCatalog.hpp"

namespace core {
    class CatalogEdit {
        public:
            static bool apply(core::BodyCatalog& catalog, const common::BodyPatch& patch);
            static std::optional<std::size_t> add(core::BodyCatalog& catalog, const common::BodyDescription& body);
            static bool remove(core::BodyCatalog& catalog, std::size_t id);

        private:
            static bool _isValid(const common::BodyPatch& patch);
            static bool _isValid(const common::BodyDescription& body);
            static bool _isValidName(const common::components::Name& name);
            static bool _isValidMass(const common::components::Mass& mass);
            static bool _isValidRadius(const common::components::Radius& radius);
            static bool _isValidTexture(const common::components::Texture& texture);
            static bool _isValidOrientation(const common::components::Orientation& orientation);
            static bool _isFinite(double x, double y, double z);
    };
} // namespace core
