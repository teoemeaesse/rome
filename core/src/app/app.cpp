#include "rm/app/app.hpp"

#include "rm/app/twin_threads.hpp"
#include "rm/debug/log.hpp"
#include "rm/debug/metrics.hpp"

namespace rome::core {
    Application::Application(const Config& config)
        : config(config),
          strategy(std::move(MakeUnique<TwinStrategy>(*this))),
          tickRate(config.tickRate, config.tickRateWindow),
          renderRate(config.renderRate, config.renderRateWindow),
          ecs(config.pluginDirectory) {
        if (config.isMemoryLogging) {
            rome::core::Metrics::getInstance().registerThread("Main");
            rome::core::Metrics::getInstance().setIsMemoryTracking(true);
        }
    }

    Application::Application(const Config& config, Unique<ApplicationStrategy>&& strategy)
        : config(config),
          strategy(std::move(strategy)),
          tickRate(config.tickRate, config.tickRateWindow),
          renderRate(config.renderRate, config.renderRateWindow),
          ecs(config.pluginDirectory) {
        if (config.isMemoryLogging) {
            rome::core::Metrics::getInstance().registerThread("Main");
            rome::core::Metrics::getInstance().setIsMemoryTracking(true);
        }
    }

    b8 Application::loadPlugins() {
        if (ecs.loadPlugins()) return true;

        RM_ERROR("Failed to load plugins from %s", config.pluginDirectory.string().c_str());
        return false;
    }

    void Application::start() { strategy->start(config.tickRate, config.renderRate); }

    void Application::pause() { strategy->pause(); }

    void Application::stop() { strategy->stop(); }
}  // namespace rome::core
