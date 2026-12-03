#pragma once

#include "source_pending_string_control_candidate.h"
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>

// Component-only parity for the admitted five fps_max values. The existing
// pending string control remains the sole owner of parsed value and storage.
struct NativeFpsValueParityFixture {
    SourcePendingStringControlCandidate control;
    const std::string defaultValue = "300";

    NativeFpsValueParityFixture() { control.construct(defaultValue); }

    void setInteger30() {
        if (control.integer != 30) control.set("30");
    }

    void reset() { control.set(defaultValue); }

    void check(int32_t integer, const char* value) const {
        const size_t length = std::char_traits<char>::length(value);
        if (control.stage != 1 || control.capacity != 4 ||
            control.bytes.size() != control.capacity ||
            control.integer != integer || control.number != float(integer) ||
            control.bytes.size() < length + 1 ||
            std::memcmp(control.bytes.data(), value, length + 1) != 0)
            throw std::runtime_error("native fps value/capacity/state mismatch");
    }

    static void writeU32(std::ostream& out, uint32_t value) {
        const std::array<char, 4> bytes{{char(value), char(value >> 8),
                                         char(value >> 16), char(value >> 24)}};
        out.write(bytes.data(), bytes.size());
    }

    static void writeI32(std::ostream& out, int32_t value) {
        writeU32(out, static_cast<uint32_t>(value));
    }

    static void writeF32(std::ostream& out, float value) {
        uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        writeU32(out, bits);
    }

    static void writeText(std::ostream& out, const char* value) {
        const auto length = static_cast<uint32_t>(std::char_traits<char>::length(value));
        writeU32(out, length);
        out.write(value, length);
    }

    void run(const char* path) {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("cannot create native parity wire");
        writeU32(out, 5);
        auto record = [&](uint32_t index, int32_t integer, const char* value) {
            check(integer, value);
            writeU32(out, index);
            writeI32(out, control.integer);
            writeF32(out, control.number);
            writeText(out, reinterpret_cast<const char*>(control.bytes.data()));
        };

        record(0, 300, "300");
        setInteger30();
        record(1, 30, "30");
        setInteger30();
        record(2, 30, "30");
        reset();
        record(3, 300, "300");
        reset();
        record(4, 300, "300");
        out.close();
        if (!out) throw std::runtime_error("native parity wire write failed");

        control.retire();
        if (control.stage != 2 || !control.bytes.empty())
            throw std::runtime_error("native control did not retire exactly once");
    }
};
