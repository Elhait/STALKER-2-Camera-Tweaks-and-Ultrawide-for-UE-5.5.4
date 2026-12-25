#include "signature_scanner.hpp"

#include <charconv>
#include <cstring>
#include <string_view>
#include <windows.h>

namespace
{
    std::vector<int> PatternBytes(const char* pattern)
    {
        if (!pattern) return {};

        std::string_view remaining{pattern};
        std::vector<int> bytes;
        bool hasLiteral = false;
        while (true) {
            const auto start = remaining.find_first_not_of(' ');
            if (start == std::string_view::npos) break;
            remaining.remove_prefix(start);

            const auto token = remaining.substr(0, remaining.find(' '));
            if (token.size() != 2) return {};
            if (token == "??") {
                bytes.push_back(-1);
            } else {
                unsigned char value{};
                const auto end = token.data() + token.size();
                const auto result = std::from_chars(token.data(), end, value, 16);
                if (result.ec != std::errc{} || result.ptr != end) return {};
                bytes.push_back(value);
                hasLiteral = true;
            }
            remaining.remove_prefix(token.size());
        }
        if (!hasLiteral) return {};
        return bytes;
    }

    template <typename Callback>
    void ForEachExecutableSection(void* module, Callback&& callback)
    {
        const auto* base = reinterpret_cast<const std::uint8_t*>(module);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        auto* section = IMAGE_FIRST_SECTION(nt);
        for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index, ++section) {
            if ((section->Characteristics & IMAGE_SCN_MEM_EXECUTE) == 0) continue;
            auto* sectionStart = const_cast<std::uint8_t*>(base) + section->VirtualAddress;
            const auto sectionSize = static_cast<std::size_t>(section->Misc.VirtualSize);
            if (sectionSize != 0) callback(sectionStart, sectionSize);
        }
    }

    std::vector<std::uint8_t*> PatternScanAll(void* module, const char* signature)
    {
        const auto patternBytes = PatternBytes(signature);
        if (patternBytes.empty()) return {};

        std::vector<std::uint8_t*> results;
        ForEachExecutableSection(module, [&](std::uint8_t* scanBytes, std::size_t scanSize) {
            if (patternBytes.size() > scanSize) return;
            for (std::size_t offset = 0; offset <= scanSize - patternBytes.size(); ++offset) {
                    bool found = true;
                    for (std::size_t index = 0; index < patternBytes.size(); ++index) {
                        if (patternBytes[index] != -1 && scanBytes[offset + index] != patternBytes[index]) {
                            found = false;
                            break;
                        }
                    }
                    if (found) results.push_back(scanBytes + offset);
                }
        });
        return results;
    }
}

namespace hooks
{
    bool FindSectionSpan(void* module, const char* sectionName, ExecutableSpan& span)
    {
        span = {};
        if (!module || !sectionName) return false;
        const auto* base = reinterpret_cast<const std::uint8_t*>(module);
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
        auto* section = IMAGE_FIRST_SECTION(nt);
        for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index, ++section) {
            char name[IMAGE_SIZEOF_SHORT_NAME + 1]{};
            std::memcpy(name, section->Name, IMAGE_SIZEOF_SHORT_NAME);
            if (std::strcmp(name, sectionName) != 0) continue;
            if (section->Misc.VirtualSize == 0) return false;
            span.begin = const_cast<std::uint8_t*>(base) + section->VirtualAddress;
            span.size = static_cast<std::size_t>(section->Misc.VirtualSize);
            return true;
        }
        return false;
    }

    std::vector<std::uint8_t*> FindAll(void* module, const char* signature)
    {
        return PatternScanAll(module, signature);
    }

#ifdef SIGNATURE_SCANNER_TEST
    std::vector<int> ParseSignatureForTest(const char* signature)
    {
        return PatternBytes(signature);
    }
#endif
}
