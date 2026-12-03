#pragma once
#include "source_pending_string_control_candidate.h"

// Admitted component domain only: one existing live control, default300,
// integer30 and reset. The caller retains the sole value/payload owner.
class SourceBorrowedFpsValueCandidate {
    SourcePendingStringControlCandidate& value;
public:
    explicit SourceBorrowedFpsValueCandidate(SourcePendingStringControlCandidate& control)
        : value(control) {
        if (value.stage != 1 || value.capacity != 4 || value.bytes.size() != 4 ||
            value.integer != 300 || value.number != 300.0f ||
            std::memcmp(value.bytes.data(), "300", 4) != 0)
            throw std::invalid_argument("live default300 control required");
    }
    SourceBorrowedFpsValueCandidate(const SourceBorrowedFpsValueCandidate&) = delete;
    SourceBorrowedFpsValueCandidate& operator=(const SourceBorrowedFpsValueCandidate&) = delete;

    void setInteger30() {
        if (value.stage != 1) throw std::invalid_argument("live borrowed control required");
        if (value.integer != 30) value.set("30");
    }
    void reset() {
        if (value.stage != 1) throw std::invalid_argument("live borrowed control required");
        value.set("300");
    }
};
