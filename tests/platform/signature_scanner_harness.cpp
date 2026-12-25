#include "../../src/hooks/signature_scanner.hpp"
#include "../../src/hooks/signatures/signature_definitions.hpp"

#include <windows.h>

#include <cstddef>
#include <cstdio>
#include <iostream>

namespace
{
    bool CheckPattern(const char* name, const char* pattern, std::size_t expectedSize)
    {
        const auto parsed = hooks::ParseSignatureForTest(pattern);
        if (parsed.size() != expectedSize) {
            std::cerr << name << ": unexpected token count " << parsed.size() << "\n";
            return false;
        }
        return true;
    }

    bool CheckEnterWildcards()
    {
        const auto parsed = hooks::ParseSignatureForTest(hooks::signatures::CinematicEnter);
        constexpr std::size_t wildcardRanges[][2] = {{4, 7}, {9, 12}, {17, 20}, {27, 30}};
        for (std::size_t index = 0; index < parsed.size(); ++index) {
            bool expectedWildcard = false;
            for (const auto& range : wildcardRanges)
                expectedWildcard = expectedWildcard || (index >= range[0] && index <= range[1]);
            if ((parsed[index] == -1) != expectedWildcard) {
                std::cerr << "CinematicEnter: wildcard position mismatch at token " << index << "\n";
                return false;
            }
        }
        return true;
    }

    bool CheckDialogueBoundaryDisplacement()
    {
        const auto pattern = hooks::ParseSignatureForTest(hooks::signatures::DialogueBoundary);
        const auto previousBuild = hooks::ParseSignatureForTest(
            "48 8B 0A 48 8B 01 0F 28 CE FF 90 08 06 00 00 "
            "0F 2E 76 2C 75 02 7B 1A");
        auto updatedBuild = previousBuild;
        updatedBuild.back() = 0x3E;

        for (std::size_t index = 0; index < pattern.size(); ++index) {
            if (pattern[index] == -1 ? index != previousBuild.size() - 1 :
                pattern[index] != previousBuild[index] || pattern[index] != updatedBuild[index]) {
                std::cerr << "DialogueBoundary: build compatibility mismatch at token " << index << "\n";
                return false;
            }
        }
        return true;
    }

    bool CheckMixedTokens()
    {
        const auto singleWildcard = hooks::ParseSignatureForTest("AA ?? BB");
        if (singleWildcard.size() != 3 || singleWildcard[0] != 0xAA ||
            singleWildcard[1] != -1 || singleWildcard[2] != 0xBB) {
            std::cerr << "AA ?? BB: token or wildcard mismatch\n";
            return false;
        }

        const auto doubleWildcard = hooks::ParseSignatureForTest("AA ?? ?? BB");
        if (doubleWildcard.size() != 4 || doubleWildcard[0] != 0xAA ||
            doubleWildcard[1] != -1 || doubleWildcard[2] != -1 ||
            doubleWildcard[3] != 0xBB) {
            std::cerr << "AA ?? ?? BB: token or wildcard mismatch\n";
            return false;
        }
        const auto literals = hooks::ParseSignatureForTest("  00  aF Ff  ");
        if (literals != std::vector<int>{0x00, 0xAF, 0xFF}) {
            std::cerr << "Hex byte range, casing or spaces were parsed incorrectly\n";
            return false;
        }
        return true;
    }

    bool CheckMalformedScan()
    {
        const auto module = GetModuleHandleW(nullptr);
        hooks::ExecutableSpan code{};
        if (!hooks::FindSectionSpan(module, ".text", code) || code.size < 2) {
            std::cerr << "Could not locate the harness's first two code bytes\n";
            return false;
        }

        char prefix[6]{};
        std::snprintf(prefix, sizeof(prefix), "%02X %02X",
            static_cast<unsigned>(code.begin[0]), static_cast<unsigned>(code.begin[1]));
        const auto valid = hooks::FindAll(module, prefix);
        if (valid.empty() || valid.front() != code.begin) {
            std::cerr << "Expected a known executable-section match for the valid prefix\n";
            return false;
        }
        char malformed[9]{};
        std::snprintf(malformed, sizeof(malformed), "%s ZZ", prefix);
        if (!hooks::FindAll(module, malformed).empty()) {
            std::cerr << "Malformed pattern matched its valid executable prefix\n";
            return false;
        }
        if (!hooks::FindAll(module, "").empty() || !hooks::FindAll(module, nullptr).empty()) {
            std::cerr << "Malformed or empty pattern produced executable matches\n";
            return false;
        }
        return true;
    }

    bool CheckRejectedPatterns()
    {
        for (const char* malformed : {
            "AA ZZ", "ZZ AA", "AA ?", "AA ???", "AA ?F", "AA F?",
            "AA?? BB", "??AA", "A A", "AABB", "100", "AA 1FF", "-1",
            "+A", "0xAA", "AA\tBB", "AA,BB", "  ", "", "?? ??",
        }) {
            if (!hooks::ParseSignatureForTest(malformed).empty()) {
                std::cerr << "Accepted an invalid signature: " << malformed << '\n';
                return false;
            }
        }
        return true;
    }
}

int main()
{
    if (!CheckPattern("DialogueBoundary", hooks::signatures::DialogueBoundary, 23) ||
        !CheckPattern("CinematicAspectSetter", hooks::signatures::CinematicAspectSetter, 38) ||
        !CheckPattern("CinematicEnter", hooks::signatures::CinematicEnter, 31) ||
        !CheckPattern("CinematicExit", hooks::signatures::CinematicExit, 28) ||
        !CheckPattern("CinematicExitIndexed", hooks::signatures::CinematicExitIndexed, 65) ||
        !CheckEnterWildcards() ||
        !CheckDialogueBoundaryDisplacement() ||
        !CheckMixedTokens() ||
        !CheckMalformedScan() ||
        !CheckRejectedPatterns())
        return 1;

    for (const auto* signature : {
        hooks::signatures::DialogueBoundary,
        hooks::signatures::CinematicAspectSetter,
        hooks::signatures::CinematicEnter,
        hooks::signatures::CinematicExit,
        hooks::signatures::CinematicExitIndexed,
    }) {
        try {
            const auto matches = hooks::FindAll(GetModuleHandleW(nullptr), signature);
            if (!matches.empty()) {
                std::cerr << "unexpected match in harness image\n";
                return 1;
            }
        } catch (...) {
            std::cerr << "FindAll threw while scanning a production signature\n";
            return 1;
        }
    }

    std::cout << "Signature scanner harness: PASS\n";
    return 0;
}
