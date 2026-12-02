#include "samples/sample.hpp"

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
        for (int i = 1; i < argc; ++i) {
            const std::string_view arg = argv[i];
            if (arg == "--list") {
                for (const auto& sample : kk101::samples())
                    std::cout << sample.name << " - " << sample.description << '\n';
                return 0;
            }
            if (arg == "--help") {
                std::cout << "Usage: kk101 [--list] [--sample NAME] [--validation] [--require-kosmickrisp]\n";
                return 0;
            }
            if (arg == "--validation")
                options.validation = true;
            else if (arg == "--require-kosmickrisp")
                options.require_kosmickrisp = true;
            else if (arg == "--sample" && i + 1 < argc)
                selected = argv[++i];
            else
                throw std::runtime_error("Unknown or incomplete argument: " + std::string(arg));
        }
        const auto entries = kk101::samples();
        const auto sample = std::ranges::find(entries, selected, &kk101::Sample::name);
        if (sample == entries.end())
            throw std::runtime_error("Unknown sample: " + std::string(selected) + ". Use --list.");
        kk101::Context context(options);
        std::cout << "Sample: " << sample->name << '\n';
        sample->run(context);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
