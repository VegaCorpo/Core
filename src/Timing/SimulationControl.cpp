#include "SimulationControl.hpp"
#include <cmath>
#include <variant>

core::SimulationControl::SimulationControl(double initialTimeScale) : _timeScale(initialTimeScale)
{}

void core::SimulationControl::handle(const common::SimulationCommand& command)
{
    std::visit([this](const auto& value) { this->_apply(value); }, command);
}

common::PublishedDataCore core::SimulationControl::status() const
{
    return {.timeScale = this->timeScale()};
}

void core::SimulationControl::_apply(const common::SetTimeScale& command)
{
    if (!core::SimulationControl::_isValidTimeScale(command.simulatedSecondsPerSecond))
        return;
    this->_timeScale.store(command.simulatedSecondsPerSecond);
}

bool core::SimulationControl::_isValidTimeScale(double timeScale) noexcept
{
    return std::isfinite(timeScale) && timeScale > 0.0;
}
