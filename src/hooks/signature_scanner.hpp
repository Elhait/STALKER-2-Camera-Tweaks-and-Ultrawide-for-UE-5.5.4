#pragma once

#include <cstdint>
#include <vector>

namespace hooks
{
    struct ExecutableSpan
    {
        std::uint8_t* begin{};
        std::size_t size{};

        bool Contains(const std::uint8_t* address, std::size_t length) const noexcept
        {
            if (!begin || address < begin || length > size) return false;
            return static_cast<std::size_t>(address - begin) <= size - length;
        }
    };

    bool FindSectionSpan(void* module, const char* sectionName, ExecutableSpan& span);

    // module must be a valid loaded PE32+ image in the current process.
    // Internal signatures use space-separated two-digit hex bytes and ?? for
    // one wildcard byte. At least one literal byte is required. Invalid
    // patterns return no matches without scanning the image.
    std::vector<std::uint8_t*> FindAll(void* module, const char* signature);

#ifdef SIGNATURE_SCANNER_TEST
    std::vector<int> ParseSignatureForTest(const char* signature);
#endif
}
