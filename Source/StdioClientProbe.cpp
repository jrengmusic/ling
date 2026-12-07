#include "StdioClientProbe.h"

#if LING_USING_SCHEMA
juce::Result StdioClientProbe::run (const jam::MarkdownDocument& manifest, const juce::File& folder)
{
    static constexpr int bufferSize { 1 << 20 };
    static constexpr double maximumPeriodMilliseconds { 1.0 };
    static constexpr std::string_view lineSeparator { ": " };
    static constexpr std::string_view bytesLabel { "bytes=" };
    static constexpr std::string_view exitLabel { " exit=" };
    static constexpr std::string_view standardOutput { "out" };
    static constexpr std::string_view joinedOutput { "out+err" };
    static const jam::HashMap<jam::String, int> streamFlags {
        { jam::String { standardOutput }, jam::StdioClient::wantStdOut },
        { jam::String { joinedOutput }, jam::StdioClient::wantStdOut | jam::StdioClient::wantStdErr }
    };

    for (const auto* row : manifest.getTableRows (Id::stdioClient))
    {
        jam::Strings arguments (jam::ChildProcess::getArguments (manifest.getTableValue (*row, Id::flag)));

        arguments.insert (0, manifest.getTableValue (*row, Id::command));

        juce::WaitableEvent finished;
        int byteCount { 0 };
        int exitCode { EXIT_FAILURE };
        jam::StdioClient client;

        client.onBytesReady = [&client, &byteCount] (int)
        {
            client.applyPendingData ([&byteCount] (const char*, int size)
            {
                byteCount += size;
                return size;
            });
        };
        client.onExit = [&finished, &exitCode] (int code)
        {
            exitCode = code;
            finished.signal();
        };

        if (client.open (arguments, folder, streamFlags.at (manifest.getTableValue (*row, Id::streams)), nullptr, bufferSize, maximumPeriodMilliseconds))
        {
            const auto input { manifest.getTableValue (*row, Id::input) };

            if (input.isNotEmpty())
            {
                client.write (input.data(), input.length());
                client.flush();
            }

            finished.wait();
        }

        jam::String rows;
        rows.append (manifest.getTableValue (*row, Id::name));
        rows.append (lineSeparator);
        rows.append (bytesLabel);
        jam::String::appendDecimal (rows, byteCount);
        rows.append (exitLabel);
        jam::String::appendDecimal (rows, exitCode);
        jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
        fwrite (rows.data(), sizeof (char), rows.size(), stdout);
        fflush (stdout);
    }

    return juce::Result::ok();
}
#endif
