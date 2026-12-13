#include "rm/entry/entry.hpp"

#include <filesystem>

#include "rm/debug/metrics.hpp"
#include "rm/platform/platform.hpp"

rome::i32 main(rome::i32 argc, char** argv) {
    // Initialize the engine.
    rome::core::Platform::init();
    rome::core::Platform::log();
    rome::core::Metrics::getInstance().start();

    // Create the application.
    auto app = createApplication();

    const std::filesystem::path pluginsDir = rome::core::Platform::getExecutablePath().parent_path() / "bin";

    // Load plugins, then run the application.
    rome::i32 result = EXIT_FAILURE;
    if (app->loadPlugins(pluginsDir)) {
        app->setup();
        app->start();
        app->shutdown();
        result = EXIT_SUCCESS;
    }

    // Cleanup.
    delete app;
    rome::core::Metrics::getInstance().stop();

    return result;
}
