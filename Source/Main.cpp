#include <jam.h>
#include "generated/Generated.h"
#include "LINGModel.h"
#include "Processor.h"
#include "Server.h"
#include "Operation.h"
#include "Relay.h"
#include "ToolRelay.h"
#include "Manifest.h"
#include "SchemaSuite.h"
#include "StdioClientProbe.h"
#include "IndexWorker.h"

static void writeBytes (FILE* stream, const void* data, size_t size)
{
    [[maybe_unused]] const auto written { fwrite (data, sizeof (char), size, stream) };
    EXPECT (written == size);
}

/**
 * @brief Prints the banner, one line at a time, to stdout.
 */
static void printBanner()
{
    const auto newline { static_cast<char> (Chars::newline) };

    for (const auto& [name, text] : map::banner)
    {
        writeBytes (stdout, text.data(), text.size());
        writeBytes (stdout, &newline, 1);
    }
}

/**
 * @brief Returns one error line: the project name, the argument, and the message, without a trailing newline.
 *
 * @param argument  The argument that the error concerns.
 * @param message   The error text.
 * @return The error line.
 */
static jam::String getErrorLine (std::string_view argument, std::string_view message)
{
    jam::String errorLine { ProjectInfo::projectName };
    errorLine.append (Id::diagnosticSeparator);
    errorLine.append (argument);
    errorLine.append (Id::diagnosticSeparator);
    errorLine.append (message);
    return errorLine;
}

/**
 * @brief Writes one error line to stderr: the project name, the argument, and the message.
 *
 * @param argument  The argument that the error concerns.
 * @param message   The error text.
 */
static void printError (std::string_view argument, std::string_view message)
{
    auto errorLine { getErrorLine (argument, message) };
    jam::Codec::Utf8::appendEncoded (errorLine, Chars::newline);
    writeBytes (stderr, errorLine.data(), errorLine.size());
}

/**
 * @brief Writes the project name, the version, and the build commit to stdout.
 */
static void writeVersion()
{
    jam::String versionLine { ProjectInfo::projectName };
    jam::Codec::Utf8::appendEncoded (versionLine, Chars::space);
    versionLine.append (ProjectInfo::versionString);
    jam::Codec::Utf8::appendEncoded (versionLine, Chars::space);
    jam::Codec::Utf8::appendEncoded (versionLine, Chars::openParen);
    versionLine.append (CAST_COMMIT);
    jam::Codec::Utf8::appendEncoded (versionLine, Chars::closeParen);
    jam::Codec::Utf8::appendEncoded (versionLine, Chars::newline);
    writeBytes (stdout, versionLine.data(), versionLine.size());
}

/**
 * @brief Prints the banner and the help text to stdout.
 *
 * The help text is the binary resource files::lingHelp.
 */
static void printBannerAndHelp()
{
    const BinaryData::Raw binary { files::lingHelp };
    jam::String newlineText {};
    jam::Codec::Utf8::appendEncoded (newlineText, Chars::newline);

    printBanner();
    writeBytes (stdout, newlineText.data(), newlineText.size());
    EXPECT (binary.exists());
    writeBytes (stdout, binary.data, static_cast<size_t> (binary.size));
}

#if JAM_USING_PROFILER
/**
 * @brief Appends one report row for a document: its path, its declaration count, and its reference count.
 *
 * An element with the declaration role is a declaration. Every other element is a reference.
 *
 * @param rows      The text that receives the row.
 * @param path      The path of the document.
 * @param document  The document to count.
 * @param index     The index that holds the language of the document.
 */
static void appendDocument (jam::String& rows, std::string_view path, const jam::Document& document, const Index& index)
{
    int declarations { 0 };
    int references { 0 };

    for (const auto* child : document)
        child->applyFunctionRecursively ([&document, &index, &declarations, &references] (const jam::Document::Element& element)
        {
            if (index.hasRole (document, element, jam::LanguageRole::declaration))
                ++declarations;
            else
                ++references;
        });

    rows.append (path);
    jam::Codec::Utf8::appendEncoded (rows, Chars::colon);
    jam::Codec::Utf8::appendEncoded (rows, Chars::space);
    jam::String::appendDecimal (rows, declarations);
    jam::Codec::Utf8::appendEncoded (rows, Chars::space);
    rows.append (Id::declarations);
    jam::Codec::Utf8::appendEncoded (rows, Chars::comma);
    jam::Codec::Utf8::appendEncoded (rows, Chars::space);
    jam::String::appendDecimal (rows, references);
    jam::Codec::Utf8::appendEncoded (rows, Chars::space);
    rows.append (Id::references);
    jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
}
#endif

#if LING_USING_SCHEMA || JAM_USING_PROFILER
static std::unique_ptr<jam::ConfigDocument> getConfigDocument (const jam::File& manifestFile)
{
    const auto text { manifestFile.loadFileAsString() };
    const auto origin { manifestFile.getFullPathName() };

    if (const auto result { jam::ConfigDocument::isValid (text, origin) }; not result.wasOk())
        jam::ConsoleApplication::fail (result.getErrorMessage(), EXIT_FAILURE);

    return jam::ConfigDocument::parse (text, origin);
}
#endif

static jam::File getManifestFile (const jam::ArgumentList& arguments, int argumentIndex)
{
    const auto argumentFile { arguments[argumentIndex].resolveAsFile() };
    const auto workingFolder { jam::File::getCurrentWorkingDirectory() };

    if (argumentFile.existsAsFile())
        return argumentFile.getLinkedTarget();

    if (argumentFile.getFileName().compare (arguments[argumentIndex].text) == 0)
    {
        const auto manifestFile { LINGModel::getManifestFile (workingFolder, argumentFile.getFileName()) };

        return manifestFile != jam::File {} ? manifestFile : workingFolder;
    }

    return argumentFile;
}

static jam::File getExistingManifestFile (const jam::ArgumentList& arguments, int argumentIndex)
{
    const auto manifestFile { getManifestFile (arguments, argumentIndex) };

    if (manifestFile.exists())
        return manifestFile;

    jam::ConsoleApplication::fail (getErrorLine (arguments[argumentIndex].text, text::Diagnostics::failNotFound), EXIT_FAILURE);
}

static jam::String getToolchainArgument (const jam::ArgumentList& arguments, int argumentIndex)
{
    const auto toolchainIndex { argumentIndex + 1 };

    if (toolchainIndex < arguments.size())
    {
        const auto argument { arguments[toolchainIndex] };

        if (argument.isLongOption())
            return argument.text.trimCharactersAtStart (Chars::doubleDash);
    }

    return {};
}

/**
 * @class Application
 * @brief Entry-point application dispatching worker subprocesses, daemon servers, LSP/MCP relays, plugin builds, and CLI queries.
 *
 * `initialise()` checks first for `--index-worker:<pipe>` so out-of-process semantic workers attach directly to
 * `IndexCoordinator` without terminal output. Otherwise it registers CLI flags (`--help`, `--version`, `--build`,
 * `--mcp`, `--stop`), `daemon`, every operation in `map::Scopes`, and the default manifest LSP relay.
 */
class Application : public jam::ApplicationBase
#if JAM_USING_PROFILER
                  , private jam::Properties::Listener
#endif
{
public:
    /** @brief Creates the message attachment, which prints each overlay message as an error line. */
    Application()
        : message { model.getParameters(),
                    jam::Identifier::toType (Id::overlay),
                    Id::message,
                    [this] (const jam::PropertyValue& text)
                    {
                        printError (getCommandLineParameterArray().at (commandIndex), jam::PropertyConvert::toString (text));
                    } }
    {
    }

    /** @brief Removes the application from the listeners of the model. */
    ~Application() override
    {
#if JAM_USING_PROFILER
        model.getProperties().removeListener (this);
#endif
    }

    /**
     * @brief Returns the project name.
     *
     * @return The project name.
     */
    const jam::String getApplicationName() override { return ProjectInfo::projectName; }
    /**
     * @brief Returns the project version string.
     *
     * @return The project version string.
     */
    const jam::String getApplicationVersion() override { return ProjectInfo::versionString; }
    /**
     * @brief Allows more than one instance to run.
     *
     * @return @c true.
     */
    bool moreThanOneInstanceAllowed() override { return true; }

    /**
     * @brief Routes `commandLine` into `IndexWorker`, a registered CLI subcommand, or the default manifest LSP relay.
     *
     * Clears the terminal screen when standard output is a TTY outside `--index-worker:` mode, then dispatches through
     * `commands`. Sets the process exit code and quits immediately when command parsing or worker connection fails.
     *
     * @param commandLine  Full command-line string passed by `jam::ApplicationBase`.
     */
    void initialise (const jam::String& commandLine) override
    {
        const auto workerPrefix { jam::String { Chars::doubleDash } + Id::indexWorker.toString() + static_cast<char> (Chars::colon) };

        if (commandLine.contains (workerPrefix))
        {
            auto candidate { std::make_unique<IndexWorker>() };

            if (candidate->initialiseFromCommandLine (commandLine, Id::indexWorker.toString()))
            {
                indexWorker = std::move (candidate);
            }
            else
            {
                setApplicationReturnValue (EXIT_FAILURE);
                quit();
            }
        }
        else
        {
            if (jam::ConsoleApplication::isTerminalOutput())
            {
                const BinaryData::Raw erase { files::screenErase };
                EXPECT (erase.exists());
                writeBytes (stdout, erase.data, static_cast<size_t> (erase.size));
                fflush (stdout);
            }

            addCommands();

            if (const auto exitCode { commands.findAndRunCommand ({ ProjectInfo::projectName, getCommandLineParameterArray() }, true) }; exitCode != EXIT_SUCCESS)
            {
                setApplicationReturnValue (exitCode);
                quit();
            }
        }
    }

    /** @brief Does nothing. The members release their own resources. */
    void shutdown() override {}
    /** @brief Does nothing. */
    void anotherInstanceStarted (const jam::String&) override {}
    /** @brief Quits the application when the system requests a quit. */
    void systemRequestedQuit() override { quit(); }
    /** @brief Does nothing. */
    void suspended() override {}
    /** @brief Does nothing. */
    void resumed() override {}

    /** @brief Asserts on an exception that reaches the application. */
    void unhandledException (const std::exception*, const jam::String&, int) override
    {
        EXPECT (false);
    }

private:
    static constexpr int commandIndex { 0 };
    static constexpr int manifestIndex { 1 };

    class StopConnection final : public jam::InterprocessConnection
    {
    public:
        void connectionMade() override {}
        void connectionLost() override {}
        void messageReceived (const jam::MemoryBlock&) override {}
    };

    void addCommands()
    {
        commands.addCommand ({ jam::String { Chars::doubleDash } + Id::help.toString(), {}, {}, {}, [this] (const jam::ArgumentList&) { printBannerAndHelp(); quit(); } });
        commands.addCommand ({ jam::String { Chars::doubleDash } + Id::version.toString(), {}, {}, {}, [this] (const jam::ArgumentList&) { writeVersion(); quit(); } });
        commands.addCommand ({ jam::String { Chars::doubleDash } + Id::build.toString(), {}, {}, {}, [this] (const jam::ArgumentList& arguments) { runBuild (arguments); } });
        commands.addCommand ({ jam::String { Chars::doubleDash } + Id::mcp.toString(), {}, {}, {}, [this] (const jam::ArgumentList& arguments) { runToolRelay (arguments); } });
        commands.addCommand ({ jam::String { Chars::doubleDash } + Id::stop.toString(), {}, {}, {}, [this] (const jam::ArgumentList&) { runStop(); } });
        commands.addCommand ({ Id::daemon.toString(), {}, {}, {}, [this] (const jam::ArgumentList& arguments) { runDaemon (arguments); } });

        for (const auto& [word, scope] : *map::Scopes::getInstance())
            commands.addCommand ({ word.toString(), {}, {}, {}, [this] (const jam::ArgumentList& arguments) { runOperation (arguments); } });

        commands.addDefaultCommand ({ {}, {}, {}, {}, [this] (const jam::ArgumentList& arguments) { runManifest (arguments); } });
    }

    void stageBuildResources (const jam::File& folder)
    {
        for (const auto& fileName : { files::core, files::syntaxTree, files::lsp, files::languageInterface })
        {
            const BinaryData::Raw resource { fileName };
            [[maybe_unused]] const auto isWritten { folder.getChildFile (fileName.toString()).replaceWithData (jam::Span<const uint8_t> { reinterpret_cast<const uint8_t*> (resource.data), static_cast<size_t> (resource.size) }) };
            EXPECT (isWritten.wasOk());
        }

        for (const auto& file : Processor::getOrCreateLanguages().getChildFile (files::languageCore.toString()).findChildFiles (jam::File::TypesOfFileToFind::findFiles, false))
        {
            [[maybe_unused]] const auto isCopied { file.copyFileTo (folder.getChildFile (file.getFileName())) };
            EXPECT (isCopied);
        }
    }

    int launchBuild (const jam::File& folder)
    {
        jam::WaitableEvent finished {};
        int exitCode { EXIT_FAILURE };
        jam::Subprocess subprocess {};

        subprocess.launch (jam::Strings { jam::String { Id::cast.toString() }, files::languageSpell },
                           folder,
                           [&finished, &exitCode] (int processExitCode, const jam::String&)
                           {
                               exitCode = processExitCode;
                               finished.signal();
                           },
                           [] (std::string_view chunk, bool)
                           {
                               writeBytes (stdout, chunk.data(), chunk.size());
                               fflush (stdout);
                           });

        finished.wait();
        return exitCode;
    }

    void runBuild (const jam::ArgumentList& arguments)
    {
        arguments.checkMinNumArguments (commandIndex + 2);
        const auto folder { arguments[commandIndex + 1].resolveAsExistingFolder() };
        stageBuildResources (folder);
        setApplicationReturnValue (launchBuild (folder));
        quit();
    }

    void runStop()
    {
        static constexpr int stopPollMs { 20 };
        static constexpr int stopTimeoutMs { 2000 };

        const auto portFile { Server::getPortFile (LINGModel::getExecutableHash()) };

        if (portFile.existsAsFile())
        {
            const auto port { portFile.loadFileAsString().getIntValue() };
            StopConnection stopConnection;

            if (port > 0 and stopConnection.connectToSocket (jam::IPAddress::local().toString(), port, Client::connectTimeoutMs))
            {
                if (stopConnection.sendMessage (Client::getMessageData (jam::Properties { jam::Identifier::toType (Id::stop) })))
                {
                    for (int elapsedMs { 0 }; elapsedMs < stopTimeoutMs and portFile.existsAsFile(); elapsedMs += stopPollMs)
                        jam::Thread::sleep (stopPollMs);
                }

                stopConnection.disconnect();
            }

            if (portFile.existsAsFile())
                jam::Utilities::ignoreUnused (portFile.deleteFile());
        }

        setApplicationReturnValue (EXIT_SUCCESS);
        quit();
    }

    void runToolRelay (const jam::ArgumentList& arguments)
    {
        arguments.checkMinNumArguments (manifestIndex + 1);

        const auto manifestFile { getExistingManifestFile (arguments, manifestIndex) };
        const auto toolchainArgument { getToolchainArgument (arguments, manifestIndex) };

        toolRelay = std::make_unique<ToolRelay> (model, manifestFile, manifestFile.getFileName(), toolchainArgument);
        toolRelay->start();
    }

    void runManifestMode (const jam::File& manifestFile, std::string_view toolchainArgument)
    {
#if LING_USING_SCHEMA
        const auto document { getConfigDocument (manifestFile) };
        const auto folder { manifestFile.getParentDirectory() };
        const auto result { document->getTables (Id::stdioClient).size() > 0
                                ? StdioClientProbe::run (*document, folder)
                                : SchemaSuite::run (folder.getChildFile (jam::PropertyConvert::toString (document->getProperties (Id::manifest).getChildWithName (jam::Identifier::toType (Id::schema)).getProperty (jam::Identifier::toType (Id::suite))))) };

        profiler->drain();
        profiler->writeSamples (manifestFile, jam::Identifier::toType (ProjectInfo::projectName));
        setApplicationReturnValue (result.wasOk() ? EXIT_SUCCESS : EXIT_FAILURE);
        quit();
#elif JAM_USING_PROFILER
        processor = std::make_unique<Processor> (model);
        model.getProperties().addListener (this);
        manifest = std::make_unique<Manifest> (model);

        const auto document { getConfigDocument (manifestFile) };
        const auto profilerTable { document->getProperties (Id::manifest).getChildWithName (jam::Identifier::toType (Id::profiler)) };

        model.getProperties().setProperty (Id::toolchainArgument, profilerTable.getProperty (jam::Identifier::toType (Id::argument)));
        model.getProperties().setProperty (Id::manifest, manifestFile.getParentDirectory().getChildFile (jam::PropertyConvert::toString (profilerTable.getProperty (jam::Identifier::toType (Id::manifest)))).getFullPathName());
#else
        relay = std::make_unique<Relay> (model, manifestFile, toolchainArgument);
        relay->start();
#endif
    }

    void runManifest (const jam::ArgumentList& arguments)
    {
        if (arguments.size() == 0)
        {
            printBannerAndHelp();
            quit();
        }
        else
        {
            const auto manifestFile { getExistingManifestFile (arguments, commandIndex) };
            const auto toolchainArgument { getToolchainArgument (arguments, commandIndex) };
            const int numExpectedArguments { commandIndex + 1 + (toolchainArgument.isNotEmpty() ? 1 : 0) };

            if (arguments.size() == numExpectedArguments)
                runManifestMode (manifestFile, toolchainArgument);
            else
                jam::ConsoleApplication::fail (getErrorLine (arguments[numExpectedArguments].text, text::Diagnostics::failFlagUnknown), EXIT_FAILURE);
        }
    }

    /**
     * @brief Acquires the build-scoped daemon lock and starts `Server`, waiting across an exiting daemon's drain window.
     *
     * Polls `lock->enter (daemonLockPollMs)` up to `daemonLockTimeoutMs` while `Server::getPortFile()` is absent on
     * disk. If an idle daemon unlinked its `.port` file and is finishing its `50 ms` drain, the newly spawned daemon
     * waits for lock release and takes over cleanly; if a live daemon already published `.port`, this process quits.
     */
    void runDaemon (const jam::ArgumentList&)
    {
        static constexpr int daemonLockPollMs { 20 };
        static constexpr int daemonLockTimeoutMs { 5000 };

        lock = std::make_unique<jam::InterProcessLock> (LINGModel::getDaemonName (LINGModel::getBuildHash()));

        for (int elapsedMs { 0 }; elapsedMs < daemonLockTimeoutMs; elapsedMs += daemonLockPollMs)
        {
            if (lock->enter (daemonLockPollMs))
            {
                server = std::make_unique<Server>();
                server->start();
                break;
            }
            else if (Server::getPortFile (LINGModel::getBuildHash()).existsAsFile())
            {
                break;
            }
        }

        if (server == nullptr)
            quit();
    }

    /**
     * @brief Starts a client that sends one request to the daemon of the manifest.
     *
     * The request row holds the operation word, the working folder, the position encoding, and the arguments after the
     * manifest and the toolchain argument. The daemon reads relative paths from that working folder.
     * The client starts a daemon when no daemon answers, and it prints the reply.
     *
     * @param arguments  The command line arguments. Index manifestIndex names the manifest.
     */
    void runOperation (const jam::ArgumentList& arguments)
    {
        arguments.checkMinNumArguments (manifestIndex + 1);

        const auto manifestFile { getExistingManifestFile (arguments, manifestIndex) };
        const auto toolchainArgument { getToolchainArgument (arguments, manifestIndex) };
        const int index { manifestIndex + 1 + (toolchainArgument.isNotEmpty() ? 1 : 0) };
        jam::Strings requestArguments {};
        jam::Properties request { jam::Identifier::toType (Id::request) };

        for (int argumentIndex { index }; argumentIndex < arguments.size(); ++argumentIndex)
            requestArguments.add (arguments[argumentIndex].text);

        request.setProperty (Id::command, arguments[commandIndex].text);
        request.setProperty (Id::directory, jam::File::getCurrentWorkingDirectory().getFullPathName());
        request.setProperty (Id::positionEncoding, jam::String { lsp::PositionEncodingType::UTF16 });
        request.setProperty (Id::arguments, requestArguments);

        operation = std::make_unique<Operation> (model, manifestFile, toolchainArgument, Client::getMessageData (request));
        operation->start();
    }

#if JAM_USING_PROFILER
    /**
     * @brief Prints each stored document in path order, then the documents count, and quits.
     *
     * Each document prints as its path, its declaration count, and its reference count. The line of the
     * documents count follows the documents. The function acts only on Id::documents.
     *
     * @param property  The changed property. Only Id::documents acts.
     */
    void propertyChanged (jam::Properties&, const jam::Identifier& property) override
    {
        if (property == Id::documents)
        {
            jam::String rows {};

            processor->applyToDocuments ([&rows] (std::string_view path, const jam::Document& document, const Index& index) { appendDocument (rows, path, document, index); });
            jam::String::appendDecimal (rows, jam::PropertyConvert::toInt (model.getProperties().getProperty (Id::documents)));
            jam::Codec::Utf8::appendEncoded (rows, Chars::space);
            rows.append (Id::documents);
            jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
            writeBytes (stdout, rows.data(), rows.size());
            profiler->drain();
            profiler->writeSamples (getManifestFile ({ ProjectInfo::projectName, getCommandLineParameterArray() }, commandIndex), jam::Identifier::toType (ProjectInfo::projectName));
            quit();
        }
    }

    void childAdded (jam::Properties& parentTree, jam::Properties& childWhichHasBeenAdded) override
    {
        if (parentTree == model.getProperties() and childWhichHasBeenAdded.hasType (jam::Identifier::toType (Id::files)))
            processor->requestAllUnits();
    }
#endif

#if JAM_USING_PROFILER
    jam::SharedInstance<jam::Profiler> profiler { std::in_place, jam::Profiler::defaultCapacity };
#endif
    /** @brief The state model of the run. The application owns it. */
    LINGModel model {};
    /** @brief Command table dispatching CLI flags, `daemon`, query operations, and the default manifest mode. */
    jam::ConsoleApplication commands {};
    /** @brief The processor that parses the files of the model. It holds the model by reference. */
    std::unique_ptr<Processor> processor {};
    /** @brief The manifest reading. It reads the manifest when the manifest path changes. The manifest run and the daemon run create it. */
    std::unique_ptr<Manifest> manifest {};
    /** @brief The attachment that prints each change of the overlay message to stderr. */
    jam::Parameters::Attachment message;
    /** @brief The inter-process lock of the daemon name. The daemon run takes it, and it stays held while the daemon runs. */
    std::unique_ptr<jam::InterProcessLock> lock {};
    /** @brief The socket server of the daemon. The daemon run creates it. */
    std::unique_ptr<Server> server {};
    /** @brief The operation run. It sends the request to the daemon and prints the reply. */
    std::unique_ptr<Operation> operation {};
    /** @brief Standard-I/O LSP relay serving an editor session. */
    std::unique_ptr<Relay> relay {};
    /** @brief Standard-I/O MCP tool server routing agent queries across project daemons. */
    std::unique_ptr<ToolRelay> toolRelay {};
    /** @brief Out-of-process semantic indexing worker connected to `IndexCoordinator` over a named pipe. */
    std::unique_ptr<IndexWorker> indexWorker {};

    JAM_DECLARE_NON_COPYABLE (Application)
};

START_JAM_APPLICATION (Application)
