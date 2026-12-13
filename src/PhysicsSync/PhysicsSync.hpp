#pragma once

#include <cstddef>
#include <types/BodyEdit.hpp>
#include <types/Scene.hpp>
#include <types/World.hpp>
#include <vector>

namespace core {
    class PhysicsSync {
        public:
            static void gather(const common::SceneDescription& scene, common::SpecificDataPhysics& world);
            static void absorb(const common::WorldState& state, common::SpecificDataPhysics& world);
            static void apply(const common::BodyPatch& patch, common::SpecificDataPhysics& world);
            static void apply(const common::BodyAdd& add, common::SpecificDataPhysics& world);
            static void apply(const common::BodyRemove& remove, common::SpecificDataPhysics& world);

        private:
            static void _prepare(common::SpecificDataPhysics& world, std::size_t capacity);
            static void _append(const common::BodyDescription& body, common::SpecificDataPhysics& world);

            template<typename T>
            static void _eraseAt(std::vector<T>& values, std::size_t index)
            {
                values.erase(values.begin() + static_cast<std::ptrdiff_t>(index));
            }
    };
} // namespace core
