#pragma once

#include <atomic>
#include <chrono>
#include <interfaces/IInputsEngine.hpp>
#include <interfaces/IPhysicsEngine.hpp>
#include <interfaces/IRenderEngine.hpp>
#include <interfaces/IUIEngine.hpp>
#include <types/BodyEdit.hpp>
#include <types/Scene.hpp>
#include <types/UICommand.hpp>
#include <utils/physicalConstants.hpp>
#include "src/Buffers/LockedQueue.hpp"
#include "src/Buffers/buffers.hpp"
#include "src/Catalog/BodyCatalog.hpp"
#include "src/Interpolation/Snapshot.hpp"
#include "src/Interpolation/SnapshotInterpolator.hpp"
#include "src/ModuleManager/ModuleManager.hpp"
#include "src/Timing/SimulationClock.hpp"
#include "src/Timing/SimulationControl.hpp"
#include "src/Timing/TickPacer.hpp"
#include "types/World.hpp"

namespace core {
    inline constexpr double DEFAULT_SIMULATED_DAYS_PER_SECOND = 20.0;
    inline constexpr double DEFAULT_TIME_SCALE = DEFAULT_SIMULATED_DAYS_PER_SECOND * common::constants::SECONDS_PER_DAY;
    inline constexpr std::chrono::milliseconds PHYSICS_TICK_PERIOD{16};
    inline constexpr std::chrono::milliseconds PHYSICS_TICK_BUDGET{12};
    inline constexpr std::chrono::milliseconds RENDER_FRAME_PERIOD{16};

    enum class SimulationState {
        OK,
        INITIALIZATION_ERROR,
        SHARED_LOADER_ERROR,
    };

    class Simulation {
        public:
            core::SimulationState initializeCore(const std::string& filename) noexcept;
            void launchSimulation();

        private:
            void _launchPhysics();
            void _launchRenderer();

            void _initCatalog(const common::SceneDescription& scene);
            void _initPhysics(const common::SceneDescription& scene);
            void _initRender();
            void _initUI();

            void _applyPendingEdits(common::IPhysicsEngine& physicsEngine);
            void _stepPhysics(common::IPhysicsEngine& physicsEngine, Seconds elapsed);
            void _syncPhysicsOut(common::IPhysicsEngine& physicsEngine);

            [[nodiscard]] bool _initRenderingModules(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine,
                                                     common::IInputsEngine& inputsEngine);

            void _renderFrame(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine,
                              common::IInputsEngine& inputsEngine);
            static void _dispatchActions(common::IInputsEngine& inputsEngine, common::IRenderEngine& renderEngine);
            void _consumeSnapshot(common::IUIEngine& uiEngine);
            void _publishStates(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine);
            void _routeCommands(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine);
            [[nodiscard]] bool _route(const common::BodyEdit& edit, common::IRenderEngine& renderEngine);
            [[nodiscard]] bool _route(const common::SimulationCommand& command, common::IRenderEngine& renderEngine);
            [[nodiscard]] static bool _route(const common::RenderCommand& command, common::IRenderEngine& renderEngine);
            bool _applyEdit(const common::BodyPatch& patch);
            bool _applyEdit(const common::BodyAdd& add);
            bool _applyEdit(const common::BodyRemove& remove);
            void _publishBodies(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine);
            void _syncRenderedWorld(common::IRenderEngine& renderEngine);

            ModuleManager _moduleManager;

            std::atomic<bool> is_running = true;

            BodyCatalog _catalog;
            common::SpecificDataPhysics _specificDataPhysics;
            common::SpecificDataRender _specificDataRender;
            common::SpecificDataUI _specificDataUI;
            TripleBuffering<Snapshot> _snapshots;
            LockedQueue<common::BodyEdit> _edits;
            SimulationControl _simulationControl{DEFAULT_TIME_SCALE};
            SimulationClock _simulationClock{PHYSICS_TICK_BUDGET};
            SnapshotInterpolator _interpolator;
    };
} // namespace core
