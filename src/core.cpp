#include <chrono>
#include <cstddef>
#include <interfaces/IPhysicsEngine.hpp>
#include <interfaces/IRenderEngine.hpp>
#include <interfaces/IUIEngine.hpp>
#include <optional>
#include <queue>
#include <thread>
#include <variant>
#include <vector>
#include "interfaces/ILoaderEngine.hpp"
#include "src/Catalog/CatalogEdit.hpp"
#include "src/Catalog/CatalogSync.hpp"
#include "src/ModuleManager/ModuleManager.hpp"
#include "src/PhysicsSync/PhysicsSync.hpp"
#include "src/RenderSync/RenderSync.hpp"
#include "src/UISync/UISync.hpp"
#include "types/World.hpp"

#include <types/types.hpp>
#include "core.hpp"

core::SimulationState core::Simulation::initializeCore(const std::string& filename) noexcept
{
    if (this->_moduleManager.loadPluginsVersion() != core::ModuleManagerError::SUCCESS) {
        return core::SimulationState::SHARED_LOADER_ERROR;
    }

    if (this->_moduleManager.loadEngines() != core::ModuleManagerError::SUCCESS)
        return core::SimulationState::SHARED_LOADER_ERROR;

    const auto scene = this->_moduleManager.get_Module<common::ILoaderEngine>()->createScene(filename);

    if (!scene)
        return core::SimulationState::INITIALIZATION_ERROR;

    this->_initCatalog(*scene);
    this->_initPhysics(*scene);
    this->_initRender();
    this->_initUI();

    return core::SimulationState::OK;
}

void core::Simulation::launchSimulation()
{
    std::thread physicsThread(&core::Simulation::_launchPhysics, this);

    this->_launchRenderer();
    physicsThread.join();
}

void core::Simulation::_initCatalog(const common::SceneDescription& scene)
{
    core::CatalogSync::gather(scene, this->_catalog);
}

void core::Simulation::_initPhysics(const common::SceneDescription& scene)
{
    core::PhysicsSync::gather(scene, this->_specificDataPhysics);
    this->_moduleManager.get_Module<common::IPhysicsEngine>()->init(this->_specificDataPhysics);
}

void core::Simulation::_initRender()
{
    core::RenderSync::gather(this->_catalog, this->_specificDataRender);
}

void core::Simulation::_initUI()
{
    core::UISync::gather(this->_catalog, this->_specificDataUI);
}

void core::Simulation::_launchPhysics()
{
    auto* physicsEngine = this->_moduleManager.get_Module<common::IPhysicsEngine>();
    TickPacer pacer(PHYSICS_TICK_PERIOD);

    while (this->is_running) {
        pacer.waitNextTick();
        this->_applyPendingEdits(*physicsEngine);
        this->_stepPhysics(*physicsEngine, pacer.lastInterval());
    }
    physicsEngine->shutdown();
}

void core::Simulation::_applyPendingEdits(common::IPhysicsEngine& physicsEngine)
{
    const std::vector<common::BodyEdit> edits = this->_edits.takeAll();

    if (edits.empty())
        return;

    core::PhysicsSync::absorb(physicsEngine.publish(), this->_specificDataPhysics);
    for (const common::BodyEdit& edit : edits)
        std::visit([this](const auto& value) { core::PhysicsSync::apply(value, this->_specificDataPhysics); }, edit);
    physicsEngine.syncIn(this->_specificDataPhysics);
}

void core::Simulation::_stepPhysics(common::IPhysicsEngine& physicsEngine, Seconds elapsed)
{
    const double stepDuration = physicsEngine.stepDuration();
    const std::size_t steps =
        this->_simulationClock.stepsDue(elapsed, stepDuration, this->_simulationControl.timeScale());

    if (steps == 0)
        return;

    const SteadyClock::time_point start = SteadyClock::now();

    physicsEngine.update(stepDuration * static_cast<double>(steps));
    this->_simulationClock.recordCost(SteadyClock::now() - start, steps);
    this->_syncPhysicsOut(physicsEngine);
}

void core::Simulation::_syncPhysicsOut(common::IPhysicsEngine& physicsEngine)
{
    Snapshot& snapshot = this->_snapshots.getWriter();

    snapshot.state = physicsEngine.publish();
    snapshot.publishedAt = SteadyClock::now();
    this->_snapshots.publish();
}

void core::Simulation::_launchRenderer()
{
    auto* renderEngine = this->_moduleManager.get_Module<common::IRenderEngine>();
    auto* uiEngine = this->_moduleManager.get_Module<common::IUIEngine>();
    auto* inputsEngine = this->_moduleManager.get_Module<common::IInputsEngine>();

    if (!this->_initRenderingModules(*renderEngine, *uiEngine, *inputsEngine)) {
        this->is_running = false;
        return;
    }

    TickPacer pacer(RENDER_FRAME_PERIOD);

    while (this->is_running && renderEngine->isRunning()) {
        pacer.waitNextTick();
        this->_renderFrame(*renderEngine, *uiEngine, *inputsEngine);
    }
    this->is_running = false;
}

bool core::Simulation::_initRenderingModules(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine,
                                             common::IInputsEngine& inputsEngine)
{
    if (!renderEngine.init(this->_specificDataRender))
        return false;

    uiEngine.init(renderEngine.getWindowHandle(), this->_specificDataUI);
    return inputsEngine.init(renderEngine.getWindowHandle());
}

void core::Simulation::_renderFrame(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine,
                                    common::IInputsEngine& inputsEngine)
{
    this->_consumeSnapshot(uiEngine);
    this->_syncRenderedWorld(renderEngine);
    core::Simulation::_dispatchActions(inputsEngine, renderEngine);
    renderEngine.update();
    this->_publishStates(renderEngine, uiEngine);
    renderEngine.render([&uiEngine]() { uiEngine.render(); });
    this->_routeCommands(renderEngine, uiEngine);
}

void core::Simulation::_publishStates(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine)
{
    uiEngine.syncRender(renderEngine.publishDataRender());
    uiEngine.syncSimulation(this->_simulationControl.status());
}

void core::Simulation::_dispatchActions(common::IInputsEngine& inputsEngine, common::IRenderEngine& renderEngine)
{
    std::queue<common::InputAction> actions = inputsEngine.poll();

    renderEngine.handleActions(actions);
}

void core::Simulation::_consumeSnapshot(common::IUIEngine& uiEngine)
{
    if (!this->_snapshots.tryConsume())
        return;

    const Snapshot& snapshot = this->_snapshots.getReader();

    this->_interpolator.push(snapshot);
    uiEngine.update(snapshot.state);
}

void core::Simulation::_routeCommands(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine)
{
    bool catalogChanged = false;

    for (const common::UICommand& command : uiEngine.pollCommands())
        catalogChanged |=
            std::visit([this, &renderEngine](const auto& value) { return this->_route(value, renderEngine); }, command);
    if (catalogChanged)
        this->_publishBodies(renderEngine, uiEngine);
}

bool core::Simulation::_route(const common::BodyEdit& edit, common::IRenderEngine&)
{
    return std::visit([this](const auto& value) { return this->_applyEdit(value); }, edit);
}

bool core::Simulation::_route(const common::SimulationCommand& command, common::IRenderEngine&)
{
    this->_simulationControl.handle(command);
    return false;
}

bool core::Simulation::_route(const common::RenderCommand& command, common::IRenderEngine& renderEngine)
{
    renderEngine.handleCommand(command);
    return false;
}

bool core::Simulation::_applyEdit(const common::BodyPatch& patch)
{
    if (!core::CatalogEdit::apply(this->_catalog, patch))
        return false;
    this->_edits.push(patch);
    return true;
}

bool core::Simulation::_applyEdit(const common::BodyAdd& add)
{
    const std::optional<std::size_t> id = core::CatalogEdit::add(this->_catalog, add.body);

    if (!id)
        return false;

    common::BodyAdd accepted = add;

    accepted.body.id = *id;
    this->_edits.push(accepted);
    return true;
}

bool core::Simulation::_applyEdit(const common::BodyRemove& remove)
{
    if (!core::CatalogEdit::remove(this->_catalog, remove.id))
        return false;
    this->_edits.push(remove);
    return true;
}

void core::Simulation::_publishBodies(common::IRenderEngine& renderEngine, common::IUIEngine& uiEngine)
{
    core::RenderSync::gather(this->_catalog, this->_specificDataRender);
    core::UISync::gather(this->_catalog, this->_specificDataUI);
    renderEngine.updateBodies(this->_specificDataRender);
    uiEngine.updateBodies(this->_specificDataUI);
}

void core::Simulation::_syncRenderedWorld(common::IRenderEngine& renderEngine)
{
    if (!this->_interpolator.ready())
        return;
    renderEngine.syncIn(this->_interpolator.get_snapshot(SteadyClock::now()));
}
