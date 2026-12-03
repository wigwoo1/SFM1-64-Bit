#include "native_fps_value_parity_fixture.h"

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::invalid_argument("output wire path required");
        NativeFpsValueParityFixture fixture;
        fixture.run(argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
