#pragma once

#include <chrono>
#include <cstdio>
#include <ctime>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

namespace platform::win32
{
    inline std::int64_t LogTimeMilliseconds() noexcept
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    }

    inline std::string LogTimeUtc(std::int64_t milliseconds)
    {
        const auto seconds = static_cast<std::time_t>(milliseconds / 1000);
        std::tm value{};
        if (gmtime_s(&value, &seconds) != 0) return "unavailable";
        char text[40]{};
        const int written = std::snprintf(text, sizeof(text),
            "%04d-%02d-%02dT%02d:%02d:%02d.%03lldZ",
            value.tm_year + 1900, value.tm_mon + 1, value.tm_mday,
            value.tm_hour, value.tm_min, value.tm_sec,
            static_cast<long long>(milliseconds % 1000));
        return written > 0 && written < static_cast<int>(sizeof(text)) ? text : "unavailable";
    }

    // One instance per ordered output stream. The caller serializes access.
    // Payload is compared exactly: IDs, sequence numbers and numeric values
    // stay meaningful unless an upstream producer explicitly coalesces them.
    class LogRepetition final
    {
    public:
        void Observe(std::string_view payload, std::uint64_t source,
            std::int64_t time, std::string_view formatted, std::string& output)
        {
            output.clear();
            if (count_ && source_ == source && payload_ == payload &&
                count_ != (std::numeric_limits<std::uint64_t>::max)()) {
                ++count_;
                last_ = time;
                return;
            }
            Finish(output);
            payload_.assign(payload);
            source_ = source;
            first_ = last_ = time;
            count_ = 1;
            reported_ = 1;
            output.append(formatted);
        }

        void Publish(std::string& output)
        {
            if (count_ > reported_) {
                output += "LOG_REPEAT first=" + LogTimeUtc(first_) +
                    " last=" + LogTimeUtc(last_) +
                    " count=" + std::to_string(count_) +
                    " new_repeats=" + std::to_string(count_ - reported_) + "\r\n";
                reported_ = count_;
            }
        }

        void Finish(std::string& output)
        {
            Publish(output);
            count_ = 0;
            reported_ = 0;
            payload_.clear();
        }

    private:
        std::string payload_;
        std::uint64_t source_{};
        std::uint64_t count_{};
        std::uint64_t reported_{};
        std::int64_t first_{};
        std::int64_t last_{};
    };
}
