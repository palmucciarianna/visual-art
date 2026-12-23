#include "Application.h"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
    AppOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--preview") {
            options.highQuality = false;
        } else if (arg == "--export-mp4") {
            options.exportMp4 = true;
        } else if (arg == "--output" && i + 1 < argc) {
            options.outputPath = argv[++i];
        } else if (arg == "--shaders" && i + 1 < argc) {
            options.shaderDir = argv[++i];
        } else if (arg == "--help") {
            std::cout << "Usage: digital_bouquet [--preview] [--export-mp4] [--output path.mp4] [--shaders dir]\n";
            return 0;
        }
    }

    Application app(options);
    if (!app.init()) {
        return 1;
    }
    return app.run();
}
