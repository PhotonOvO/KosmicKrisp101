#include "samples/sample.hpp"

#ifdef KK101_HAS_METAL4
#include "framework/metal4/context.hpp"
#endif

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

int main(int argc, char** argv)
{
    try {
        kk101::Options options;
        std::string_view selected = "buffer_copy";
        std::string_view backend = "vulkan";
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg = argv[i];
            if (arg == "--list") {
                for (const auto& sample : kk101::samples())
                    std::cout << sample.name << " [vulkan"
                              << (sample.run_metal4 ? ", metal4" : "")
                              << "] - " << sample.description << '\n';
                return 0;
            }
            if (arg == "--help") {
                std::cout << "Usage: kk101 [--list] [--sample NAME] [--backend vulkan|metal4] "
                             "[--validation] [--require-kosmickrisp]\n";
                return 0;
            }
            if (arg == "--validation")
                options.validation = true;
            else if (arg == "--require-kosmickrisp")
                options.require_kosmickrisp = true;
            else if (arg == "--sample" && i + 1 < argc)
                selected = argv[++i];
            else if (arg == "--backend" && i + 1 < argc)
                backend = argv[++i];
            else
                throw std::runtime_error("Unknown or incomplete argument: " + std::string(arg));
        }
        const auto entries = kk101::samples();
        const auto sample = std::ranges::find(entries, selected, &kk101::Sample::name);
        if (sample == entries.end())
            throw std::runtime_error("Unknown sample: " + std::string(selected) + ". Use --list.");
        if (backend == "vulkan") {
            kk101::Context context(options);
            std::cout << "Sample: " << sample->name << "\nBackend: vulkan\n";
            sample->run(context);
        } else if (backend == "metal4") {
            if (options.validation || options.require_kosmickrisp)
                throw std::runtime_error("--validation and --require-kosmickrisp are Vulkan-only options");
#ifdef KK101_HAS_METAL4
            if (sample->run_metal4 == nullptr)
                throw std::runtime_error("Selected sample has no Metal 4 implementation");
            kk101::MetalContext context;
            std::cout << "Sample: " << sample->name << "\nBackend: metal4 (metal-cpp)\n";
            sample->run_metal4(context);
#else
            throw std::runtime_error("Metal 4 backend is not built; it requires macOS and KK101_ENABLE_METAL4=ON");
#endif
        } else {
            throw std::runtime_error("Unknown backend: " + std::string(backend));
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
