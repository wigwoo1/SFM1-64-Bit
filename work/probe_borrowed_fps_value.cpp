#include "source_borrowed_fps_value_candidate.h"
#include "native_fps_value_parity_fixture.h"
#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::invalid_argument("output wire path required");
        SourcePendingStringControlCandidate owner;
        owner.construct("300");
        const auto* payload = owner.bytes.data();
        if (sizeof(void*) != 8 || uintptr_t(&owner) <= UINT32_MAX || uintptr_t(payload) <= UINT32_MAX)
            throw std::runtime_error("full-width x64 control and payload required");
        std::ofstream out(argv[1], std::ios::binary);
        if (!out) throw std::runtime_error("output opens");
        using Wire = NativeFpsValueParityFixture; // Existing wire helpers only.
        Wire::writeU32(out, 5);
        {
            SourceBorrowedFpsValueCandidate fps(owner);
            auto record = [&](uint32_t step, int32_t integer, const char* text) {
                const auto length = std::strlen(text) + 1;
                if (owner.stage != 1 || owner.capacity != 4 || owner.bytes.size() != 4 ||
                    owner.bytes.data() != payload || owner.integer != integer ||
                    owner.number != float(integer) || std::memcmp(payload, text, length) != 0)
                    throw std::runtime_error("sole live owner/value/allocation identity mismatch");
                Wire::writeU32(out, step);
                Wire::writeI32(out, owner.integer);
                Wire::writeF32(out, owner.number);
                Wire::writeText(out, reinterpret_cast<const char*>(payload));
            };
            record(0, 300, "300");
            fps.setInteger30(); record(1, 30, "30");
            const auto same = owner.bytes;
            fps.setInteger30(); record(2, 30, "30");
            if (owner.bytes != same) throw std::runtime_error("same integer altered storage");
            fps.reset(); record(3, 300, "300");
            fps.reset(); record(4, 300, "300");
        }
        if (owner.stage != 1 || owner.bytes.data() != payload)
            throw std::runtime_error("borrowed helper altered owner lifetime");
        owner.retire();
        if (owner.stage != 2 || !owner.bytes.empty()) throw std::runtime_error("owner retirement");
        out.close();
        if (!out) throw std::runtime_error("complete output write");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
