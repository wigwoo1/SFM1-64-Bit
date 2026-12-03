#include "source_interface_bindings_candidate.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <utility>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<class T> void write(std::ostream& out, T value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
    require(bool(out), "write test output");
}

template<class T> T read(std::istream& in) {
    T value{};
    in.read(reinterpret_cast<char*>(&value), sizeof(value));
    require(bool(in), "read fixture scalar");
    return value;
}

std::string readText(std::istream& in) {
    const auto length = read<uint32_t>(in);
    require(length != 0 && length < 128, "bounded service name");
    std::string value(length, '\0');
    in.read(value.data(), static_cast<std::streamsize>(value.size()));
    require(bool(in), "read fixture name");
    return value;
}

void writeText(std::ostream& out, const std::string& value) {
    write<uint32_t>(out, static_cast<uint32_t>(value.size()));
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
    require(bool(out), "write test name");
}

struct Row {
    std::string name;
    bool available = false;
    uint32_t providerIndex = UINT32_MAX;
};

// Deliberately only an identity fixture for a borrowed address. It does not
// emulate any Source provider API.
struct ProviderIdentityFixture {
    std::string name;
    uint32_t sourceProviderIndex = UINT32_MAX;
    uint64_t marker = UINT64_C(0x53464d363449444e);
};

void writeSnapshot(std::ostream& out, uint32_t stage,
                   const std::vector<SourceInterfaceBindingCellCandidate>& cells,
                   const SourceInterfaceBindingsCandidate& bindings) {
    write<uint32_t>(out, stage);
    write<int32_t>(out, bindings.depth());
    write<uint32_t>(out, static_cast<uint32_t>(bindings.history().size()));
    for (const auto& cell : cells) write<uint32_t>(out, cell.value ? 1u : 0u);
    for (const auto& record : bindings.history()) {
        require(record.cell >= cells.data() && record.cell < cells.data() + cells.size(),
                "history retains a stable cell in this table");
        write<uint32_t>(out, static_cast<uint32_t>(record.cell - cells.data()));
        write<int32_t>(out, record.phase);
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        static_assert(sizeof(void*) == 8, "this parity probe must be native x64");
        require(argc == 3, "expected owned fixture corpus and output paths only");
        const std::string inputPath = argv[1];
        const std::string outputPath = argv[2];
        require(inputPath.rfind("D:/SFM64-development-tests/", 0) == 0 ||
                inputPath.rfind("D:\\SFM64-development-tests\\", 0) == 0,
                "fixture corpus must be on the disposable test drive");
        require(outputPath.rfind("D:/SFM64-development-tests/", 0) == 0 ||
                outputPath.rfind("D:\\SFM64-development-tests\\", 0) == 0,
                "test output must be on the disposable test drive");

        std::ifstream input(inputPath, std::ios::binary);
        require(bool(input) && read<uint32_t>(input) == 56,
                "fixture contains the exact 56-row reference table");
        std::vector<Row> rows;
        rows.reserve(56);
        for (uint32_t i = 0; i < 56; ++i) {
            Row row;
            row.name = readText(input);
            const auto available = read<uint32_t>(input);
            row.providerIndex = read<uint32_t>(input);
            require(available <= 1, "fixture availability bit");
            row.available = available != 0;
            require(row.available ? row.providerIndex < 12 : row.providerIndex == UINT32_MAX,
                    "provider source identity agrees with availability");
            rows.push_back(std::move(row));
        }
        require(input.peek() == std::char_traits<char>::eof(), "fixture has no trailing bytes");

        // Allocate and finish all provider identities before exposing pointers.
        std::map<std::string, uint32_t> sourceByName;
        for (const auto& row : rows) {
            auto [where, inserted] = sourceByName.emplace(row.name, row.providerIndex);
            require(inserted || where->second == row.providerIndex,
                    "duplicate names preserve their actual provider source identity");
        }
        std::vector<ProviderIdentityFixture> providerStorage;
        providerStorage.reserve(sourceByName.size());
        for (const auto& [name, source] : sourceByName) {
            if (source != UINT32_MAX) providerStorage.push_back({name, source});
        }
        std::map<std::string, ProviderIdentityFixture*> providers;
        for (auto& provider : providerStorage) {
            providers.emplace(provider.name, &provider);
        }

        std::vector<SourceInterfaceBindingCellCandidate> cells;
        cells.reserve(56);
        for (const auto& row : rows) cells.push_back({row.name, nullptr});
        require(cells.size() == 56 && uintptr_t(cells.data()) > UINT32_MAX,
                "stable native alias cells use untruncated x64 addresses");
        for (auto& provider : providerStorage) {
            require(uintptr_t(&provider) > UINT32_MAX, "provider identity uses x64 address");
        }

        std::vector<std::pair<std::string, void*>> calls;
        calls.reserve(56);
        std::vector<SourceInterfaceBindingsCandidate::Factory> factories;
        factories.emplace_back([&](const std::string& name) -> void* {
            calls.emplace_back(name, nullptr);
            const auto found = providers.find(name);
            if (found == providers.end()) return nullptr;
            calls.back().second = found->second;
            return found->second;
        });
        require(factories.size() == 1, "one native factory mirrors the reference call boundary");

        std::ofstream output(outputPath, std::ios::binary | std::ios::trunc);
        require(bool(output), "open native parity output");
        write<uint32_t>(output, UINT32_C(0x31525042)); // BPR1
        write<uint32_t>(output, static_cast<uint32_t>(factories.size()));
        write<uint64_t>(output, static_cast<uint64_t>(uintptr_t(cells.data())));
        write<uint32_t>(output, 3);
        std::vector<SourceInterfaceBindingCellCandidate*> retainedHistoryCells;
        retainedHistoryCells.reserve(29);

        {
            SourceInterfaceBindingsCandidate bindings(cells);
            require(uintptr_t(&bindings) > UINT32_MAX, "binding owner uses untruncated x64 address");
            require(bindings.depth() == 0 && bindings.history().empty(),
                    "initial native state begins empty without history seeding");
            writeSnapshot(output, 0, cells, bindings);

            bindings.connect(factories);
            require(calls.size() == 56, "one factory queried exactly once for each row");
            require(bindings.depth() == 1 && bindings.history().size() == 29,
                    "connected native phase and successful-cell history count");
            require(uintptr_t(bindings.history().data()) > UINT32_MAX,
                    "native history storage uses an untruncated x64 address");
            for (uint32_t i = 0; i < 56; ++i) {
                require(calls[i].first == rows[i].name,
                        "native factory query order matches the 56-row oracle");
                require((calls[i].second != nullptr) == rows[i].available,
                        "native query presence matches verified original provider input");
                if (rows[i].available) {
                    const auto* provider = static_cast<const ProviderIdentityFixture*>(calls[i].second);
                    require(provider->sourceProviderIndex == rows[i].providerIndex,
                            "native query retains the verified source provider identity");
                    require(calls[i].second == providers.at(rows[i].name),
                            "duplicate service names resolve to the same fixture identity");
                }
                require((cells[i].value != nullptr) == rows[i].available,
                        "distinct alias cell holds the row's expected availability");
            }
            uint32_t historyIndex = 0;
            for (uint32_t i = 0; i < 56; ++i) {
                if (!rows[i].available) continue;
                const auto& record = bindings.history()[historyIndex++];
                require(record.cell == &cells[i] && record.phase == 0,
                        "history order and first-acquisition phase match the reference");
                require(uintptr_t(record.cell) > UINT32_MAX,
                        "history retains the complete native cell pointer");
                retainedHistoryCells.push_back(record.cell);
            }
            writeSnapshot(output, 1, cells, bindings);

            bindings.disconnect();
            require(bindings.depth() == 0 && bindings.history().size() == 29,
                    "disconnect clears phase but keeps the original records");
            for (const auto& cell : cells) {
                require(cell.value == nullptr, "disconnect clears every borrowed alias");
            }
            for (size_t i = 0; i < bindings.history().size(); ++i) {
                const auto& record = bindings.history()[i];
                require(record.cell == retainedHistoryCells[i], "disconnect retains each original cell identity");
                require(record.phase == 0, "disconnect preserves recorded phase");
                require(uintptr_t(record.cell) > UINT32_MAX,
                        "retained history pointer remains full-width");
            }
            writeSnapshot(output, 2, cells, bindings);
        }

        require(providerStorage.size() == providers.size(), "provider fixtures outlive the binding owner");
        for (const auto& provider : providerStorage) {
            require(provider.marker == UINT64_C(0x53464d363449444e) &&
                    providers.at(provider.name) == &provider,
                    "binding owner destruction does not invalidate borrowed provider identities");
        }
        write<uint32_t>(output, static_cast<uint32_t>(calls.size()));
        for (size_t i = 0; i < calls.size(); ++i) {
            write<uint32_t>(output, static_cast<uint32_t>(i));
            write<uint32_t>(output, calls[i].second ? rows[i].providerIndex : UINT32_MAX);
            write<uint64_t>(output, static_cast<uint64_t>(uintptr_t(calls[i].second)));
            writeText(output, calls[i].first);
        }
        output.close();
        require(bool(output), "close complete native parity output");
        std::cout << "PASS native x64 borrowed binding algorithm parity rows=56 bound=29 calls=56\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "SERVER_BINDING_PARITY_FAILED: " << error.what() << '\n';
        return 1;
    }
}
