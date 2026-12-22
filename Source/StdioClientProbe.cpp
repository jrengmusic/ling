#include "StdioClientProbe.h"

#if LING_USING_SCHEMA
jam::Result StdioClientProbe::run (const jam::MarkdownDocument& manifest, const jam::File& folder)
{
    static constexpr int bufferSize { 1 << 20 };
    static constexpr double maximumPeriodMilliseconds { 1.0 };
    static constexpr std::string_view bytesLabel { "bytes=" };
    static constexpr std::string_view exitLabel { " exit=" };
    static constexpr std::string_view joinedOutput { "out+err" };
    static const jam::HashMap<jam::String, int> streamFlags {
        { jam::String { Id::out }, jam::StdioClient::wantStdOut },
        { jam::String { joinedOutput }, jam::StdioClient::wantStdOut | jam::StdioClient::wantStdErr }
    };

    for (const auto* row : manifest.getTableRows (Id::stdioClient))
    {
        jam::Strings arguments (jam::ChildProcess::getArguments (manifest.getTableValue (*row, Id::flag)));

        arguments.insert (0, manifest.getTableValue (*row, Id::command));

        jam::WaitableEvent finished;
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
        rows.append (Id::diagnosticSeparator);
        rows.append (bytesLabel);
        jam::String::appendDecimal (rows, byteCount);
        rows.append (exitLabel);
        jam::String::appendDecimal (rows, exitCode);
        jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
        [[maybe_unused]] const auto written { fwrite (rows.data(), sizeof (char), rows.size(), stdout) };
        EXPECT (written == rows.size());
        fflush (stdout);
    }

    return jam::Result::ok();
}
#endif
