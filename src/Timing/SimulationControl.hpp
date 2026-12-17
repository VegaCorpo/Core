#pragma once

#include <atomic>
#include <types/SimulationCommand.hpp>
#include <types/World.hpp>

namespace core {
    class SimulationControl {
        public:
            explicit SimulationControl(double initialTimeScale);

            void handle(const common::SimulationCommand& command);

            [[nodiscard]] double timeScale() const noexcept { return this->_timeScale.load(); }
            [[nodiscard]] common::PublishedDataCore status() const;

        private:
            void _apply(const common::SetTimeScale& command);

            [[nodiscard]] static bool _isValidTimeScale(double timeScale) noexcept;

            std::atomic<double> _timeScale;
    };
} // namespace core
