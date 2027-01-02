#include "IndexWorker.h"
#include "Client.h"
#include "Index.h"
#include "LINGModel.h"

static void addPaths (jam::HashSet<jam::String>& target, const jam::Strings& values)
{
    for (int index { 0 }; index < values.size(); ++index)
        target.insert (values.at (index));
}

static void addArguments (jam::Array<char>& storage, const jam::Strings& values)
{
    for (int index { 0 }; index < values.size(); ++index)
        Processor::addArgument (storage, values.getView (index));
}

IndexWorker::WorkerJob::WorkerJob (IndexWorker& ownerToUse,
                                   jam::Properties requestToUse,
                                   std::shared_ptr<const LibraryLanguage> languageToUse)
    : jam::ThreadPoolJob { jam::PropertyConvert::toString (requestToUse.getProperty (Id::path)) }
    , reply { jam::Identifier::toType (Id::result) }
    , owner { ownerToUse }
    , request { std::move (requestToUse) }
    , language { std::move (languageToUse) }
    , directory { jam::PropertyConvert::toString (request.getProperty (Id::directory)) }
{
    addPaths (ownedPaths, jam::PropertyConvert::fromProperty<jam::Strings> (request.getProperty (Id::dependencies), {}));
    addPaths (foreignPaths, jam::PropertyConvert::fromProperty<jam::Strings> (request.getProperty (Id::prerequisites), {}));

    const auto rootPaths (jam::PropertyConvert::fromProperty<jam::Strings> (request.getProperty (Id::roots), {}));

    for (int index { 0 }; index < rootPaths.size(); ++index)
        roots.add (jam::File { rootPaths.at (index) });
}

jam::ThreadPoolJob::JobStatus IndexWorker::WorkerJob::runJob()
{
    if (request.hasType (jam::Identifier::toType (Id::language)))
    {
        if (language != nullptr)
        {
            jam::Array<char> argumentStorage {};
            addArguments (argumentStorage, jam::PropertyConvert::fromProperty<jam::Strings> (request.getProperty (Id::arguments), {}));
            const auto argumentPointers (Processor::getArgumentPointers (argumentStorage));

            if (not argumentPointers.isEmpty())
            {
                jam::LanguageCallbacks callbacks {};
                callbacks.context = this;
                callbacks.addMessage = [] (void*, const char*) {};
                callbacks.shouldExit = [] (void*) { return 1; };
                jam::Utilities::ignoreUnused (language->index (argumentPointers.data(),
                                                               argumentPointers.size(),
                                                               directory.c_str(),
                                                               nullptr,
                                                               nullptr,
                                                               0,
                                                               nullptr,
                                                               nullptr,
                                                               0,
                                                               callbacks));
            }
        }
    }
    else
    {
        reply.setProperty (Id::id, jam::PropertyConvert::toInt (request.getProperty (Id::id)));

        try
        {
            if (language != nullptr)
                runLanguageIndex (request.getChildWithName (jam::Identifier::toType (Id::buffers)),
                                  request.getChildWithName (jam::Identifier::toType (Id::language)));
            else
                reply.setProperty (Id::message, jam::String { text::Diagnostics::failUnitIndex });
        }
        catch (const std::exception& error)
        {
            reply.setProperty (Id::message, jam::String { error.what() });
        }
    }

    return jam::ThreadPoolJobs<WorkerJob>::setFinished (*this, owner);
}

void IndexWorker::WorkerJob::runLanguageIndex (const jam::Properties& buffers, const jam::Properties& languageInfo)
{
    jam::Array<char> argumentStorage {};
    jam::Array<char> configStorage {};
    jam::Array<int> configCounts {};
    jam::Array<char> bufferPathStorage {};
    jam::Array<char> bufferTextStorage {};

    addArguments (argumentStorage, jam::PropertyConvert::fromProperty<jam::Strings> (request.getProperty (Id::arguments), {}));

    const auto config { request.getChildWithName (jam::Identifier::toType (Id::config)) };

    for (int index { 0 }; index < config.getNumChildren(); ++index)
    {
        const auto rowArguments { jam::PropertyConvert::fromProperty<jam::Strings> (config.getChild (index).getProperty (Id::arguments), {}) };
        addArguments (configStorage, rowArguments);
        configCounts.add (rowArguments.size());
    }

    for (int index { 0 }; index < buffers.getNumChildren(); ++index)
    {
        const auto buffer { buffers.getChild (index) };
        Processor::addArgument (bufferPathStorage, jam::PropertyConvert::toString (buffer.getProperty (Id::path)));
        Processor::addArgument (bufferTextStorage, jam::PropertyConvert::toString (buffer.getProperty (Id::text)));
    }

    const auto argumentPointers { Processor::getArgumentPointers (argumentStorage) };
    const auto configPointers { Processor::getArgumentPointers (configStorage) };
    const auto bufferPathPointers { Processor::getArgumentPointers (bufferPathStorage) };
    const auto bufferTextPointers { Processor::getArgumentPointers (bufferTextStorage) };
    const auto callbacks { makeCallbacks() };

    result = jam::Result::fail (text::Diagnostics::failUnitIndex);

    const auto indexStatus { language->index (argumentPointers.data(),
                                              argumentPointers.size(),
                                              directory.c_str(),
                                              bufferPathPointers.data(),
                                              bufferTextPointers.data(),
                                              bufferPathPointers.size(),
                                              configPointers.data(),
                                              configCounts.data(),
                                              configCounts.size(),
                                              callbacks) };
    const auto output { jam::PropertyConvert::toString (request.getProperty (Id::output)) };
    const auto outputFile { output.isNotEmpty() ? jam::File { output } : jam::File {} };
    const auto finalHash { Processor::getUnitStamp (jam::PropertyConvert::toInt64 (request.getProperty (Id::hash)), outputFile) };

    if (shouldExit())
    {
        reply.setProperty (Id::cancel, true);
    }
    else if (indexStatus == 0)
    {
        finalizeResult (buffers, languageInfo, finalHash);
    }
    else
    {
        reply.setProperty (Id::hash, finalHash);
        reply.setProperty (Id::message, result.getErrorMessage());
    }
}

void IndexWorker::WorkerJob::finalizeResult (const jam::Properties& buffers, const jam::Properties& languageInfo, int64_t finalHash)
{
    const auto languageHash { jam::PropertyConvert::toInt64 (languageInfo.getProperty (Id::hash)) };
    const auto family { jam::PropertyConvert::toInt (request.getProperty (Id::family)) };
    const auto symbolSwapFile { jam::PropertyConvert::toString (request.getProperty (Id::swap)) };
    const auto documents { request.getChildWithName (jam::Identifier::toType (Id::documents)) };

    builder.sortAndDeduplicate();
    const auto hasDocuments { addDeclarations (buffers, documents, languageHash, family) };
    reply.setProperty (Id::hash, finalHash);

    if (shouldExit())
    {
        reply.setProperty (Id::cancel, true);
    }
    else if (buffers.getNumChildren() == 0 and hasDocuments and symbolSwapFile.isNotEmpty())
    {
        const auto targetFile { LINGModel::getSwapFile (jam::File { symbolSwapFile }, finalHash) };
        jam::TemporaryFile temporary { targetFile };

        result = builder.writeSwapFile (temporary.getFile(), finalHash, languageHash, family);

        if (result.wasOk())
        {
            const auto isReplaced { temporary.overwriteTargetFileWithTemporary() };

            if (not isReplaced and not SymbolDocument::isCurrentFormatVersion (targetFile))
                result = jam::Result::fail (jam::String { text::Diagnostics::failSwapWrite } + Id::diagnosticSeparator + targetFile.getFullPathName());
        }

        reply.setProperty (Id::swap, targetFile.getFullPathName());

        if (result.failed())
            reply.setProperty (Id::message, result.getErrorMessage());
    }
    else
    {
        auto bytes { std::make_shared<const jam::MemoryBlock> (builder.serialize (finalHash, languageHash, family, SymbolDocument::Tier::semantic)) };
        reply.setProperty (Id::result, jam::PropertyValue { std::move (bytes) });
    }
}

bool IndexWorker::WorkerJob::addDeclarations (const jam::Properties& buffers, const jam::Properties& documents, int64_t languageHash, int family)
{
    const jam::File unitDirectory { directory };
    bool hasDocuments { true };

    for (int fileIndex { 0 }; fileIndex < builder.getNumFiles() and not shouldExit(); ++fileIndex)
    {
        const jam::String filePath { unitDirectory.getChildFile (jam::String { builder.getPath (fileIndex) }).getFullPathName() };
        builder.setPath (fileIndex, filePath);

        const auto documentInfo { documents.getChildWithProperty (Id::path, filePath) };

        if (documentInfo.isValid())
        {
            auto document { loadDocument (buffers, documentInfo, languageHash, family) };

            if (document != nullptr)
                language->addDeclarations (builder, fileIndex, *document, filePath);
            else
                hasDocuments = false;
        }
    }

    builder.addNamedSymbols();

    for (int fileIndex { 0 }; fileIndex < builder.getNumFiles(); ++fileIndex)
        builder.addUses (fileIndex);

    return hasDocuments;
}

std::unique_ptr<jam::Document> IndexWorker::WorkerJob::loadDocument (const jam::Properties& buffers, const jam::Properties& documentInfo, int64_t languageHash, int family) const
{
    const auto filePath { jam::PropertyConvert::toString (documentInfo.getProperty (Id::path)) };
    const auto buffer { buffers.getChildWithProperty (Id::path, filePath) };

    if (buffer.isValid())
    {
        const jam::String text { Index::getDecodedText (jam::PropertyConvert::toString (buffer.getProperty (Id::text))) };
        auto [parsedDocument, parsedSymbols] { language->parse (text, filePath) };
        return std::move (parsedDocument);
    }

    const jam::File file { filePath };

    if (file.existsAsFile())
    {
        jam::String sourceText { file.loadFileAsString() };
        const std::string_view bytes { sourceText };
        const auto diskHash { static_cast<int64_t> (jam::Wyhash::hashBytes (bytes.data(), bytes.size())) };
        const auto sourceHash { jam::PropertyConvert::toInt64 (documentInfo.getProperty (Id::hash)) };

        if (diskHash == sourceHash)
        {
            sourceText = Index::getDecodedText (std::move (sourceText));
            const jam::File swapFile { jam::PropertyConvert::toString (documentInfo.getProperty (Id::swap)) };
            auto document { Index::readSwapFile (swapFile, sourceText, language, sourceHash, languageHash, family) };

            if (document == nullptr)
            {
                auto [parsedDocument, parsedSymbols] { language->parse (sourceText, filePath) };
                document = std::move (parsedDocument);

                if (document != nullptr)
                    jam::Utilities::ignoreUnused (Index::writeSwapFile (swapFile, *document, sourceHash, languageHash, family));
            }

            return document;
        }
    }

    return nullptr;
}

bool IndexWorker::WorkerJob::isForeign (const char* recordPath) const
{
    const jam::File file { jam::File { directory }.getChildFile (std::string_view { recordPath }) };
    const auto fullPath { file.getFullPathName() };

    if (ownedPaths.contains (fullPath))
        return false;

    if (foreignPaths.contains (fullPath))
        return true;

    return not LINGModel::isWithinRoots (roots, file);
}

int IndexWorker::WorkerJob::getOutlineParent (int parent, int pathIndex) const
{
    if (parent >= 0)
    {
        const auto& [parentPathIndex, parentTokenIndex] { outlineSlots.at (parent) };

        if (parentPathIndex == pathIndex)
            return parentTokenIndex;
    }

    return SymbolDocument::noParent;
}

jam::LanguageCallbacks IndexWorker::WorkerJob::makeCallbacks()
{
    jam::LanguageCallbacks callbacks {};
    callbacks.context = this;
    callbacks.addSymbol = &WorkerJob::addSymbol;
    callbacks.addHover = &WorkerJob::addHover;
    callbacks.addInlayHint = &WorkerJob::addInlayHint;
    callbacks.addDiagnostic = &WorkerJob::addDiagnostic;
    callbacks.addOutline = &WorkerJob::addOutline;
    callbacks.addCompletion = &WorkerJob::addCompletion;
    callbacks.addFixIt = &WorkerJob::addFixIt;
    callbacks.addBase = &WorkerJob::addBase;
    callbacks.addMessage = &WorkerJob::addMessage;
    callbacks.shouldExit = [] (void* context) { return static_cast<WorkerJob*> (context)->shouldExit() ? 1 : 0; };
    callbacks.isForeign = [] (void* context, const char* recordPath) { return static_cast<WorkerJob*> (context)->isForeign (recordPath) ? 1 : 0; };
    return callbacks;
}

void IndexWorker::WorkerJob::addSymbol (void* context, const char* recordPath, int line, int column, unsigned long long symbol, int nameLength, int role, int type, int hover, const unsigned long long* typeSymbols, int typeCount)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    EXPECT (line > 0 and column > 0);
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    job.builder.addSymbol (fileIndex, static_cast<int64_t> (symbol), line, column, nameLength, role, type, hover, typeSymbols, typeCount, SymbolDocument::noDeclaration);
}

int IndexWorker::WorkerJob::addHover (void* context, const char* recordPath, const char* text, const char* definitionPath, int line, int column, int endLine, int endColumn)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    EXPECT (definitionPath == nullptr or (line > 0 and column > 0 and endLine > 0 and endColumn > 0));
    jam::Utilities::ignoreUnused (recordPath);
    return job.builder.addHover (std::string_view { text }, definitionPath != nullptr ? std::string_view { definitionPath } : std::string_view {}, line, column, endLine, endColumn);
}

void IndexWorker::WorkerJob::addInlayHint (void* context, const char* recordPath, int line, int column, const char* label, int type, int paddingLeft, int paddingRight)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    job.builder.addInlayHint (fileIndex, line, column, std::string_view { label }, type, paddingLeft != 0, paddingRight != 0);
}

void IndexWorker::WorkerJob::addDiagnostic (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int severity, const char* message)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    job.builder.addDiagnostic (fileIndex, line, column, endLine, endColumn, severity, std::string_view { message });
}

int IndexWorker::WorkerJob::addOutline (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, int nameLength, int qualifierLength, int type, int parent)
{
    static constexpr int numOutlineFields { 8 };
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    const std::array<int, numOutlineFields> keyFields { fileIndex, line, column, endLine, endColumn, nameLength, qualifierLength, type };
    std::uint64_t keyHash { 0 };

    for (const auto keyField : keyFields)
        keyHash = jam::Wyhash::fold (keyHash, static_cast<std::uint64_t> (keyField));

    if (const auto known { job.outlineKeys.find (static_cast<int64_t> (keyHash)) }; known != job.outlineKeys.end())
    {
        const auto& [knownKey, knownOutlineIndex] { *known };
        job.outlineSlots.add ({ fileIndex, knownOutlineIndex });
    }
    else
    {
        const auto outlineIndex { job.builder.addOutline (fileIndex, line, column, endLine, endColumn, nameLength, qualifierLength, type, job.getOutlineParent (parent, fileIndex)) };
        job.outlineKeys.set (static_cast<int64_t> (keyHash), outlineIndex);
        job.outlineSlots.add ({ fileIndex, outlineIndex });
    }

    return job.outlineSlots.size() - 1;
}

void IndexWorker::WorkerJob::addCompletion (void* context, const char* recordPath, unsigned long long scopeSymbol, unsigned long long symbol, const char* label, const char* insertText, int type, int flags)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto key { static_cast<int64_t> (jam::Wyhash::fold (static_cast<std::uint64_t> (scopeSymbol), static_cast<std::uint64_t> (symbol))) };
    const auto [keyEntry, isInserted] { job.completionKeys.insert (key) };

    if (isInserted)
    {
        const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
        job.builder.addCompletion (fileIndex, static_cast<int64_t> (scopeSymbol), static_cast<int64_t> (symbol), std::string_view { label }, std::string_view { insertText }, type, static_cast<uint32_t> (flags));
    }
}

void IndexWorker::WorkerJob::addFixIt (void* context, const char* recordPath, int line, int column, int endLine, int endColumn, const char* text)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    job.builder.addFixIt (fileIndex, line, column, endLine, endColumn, std::string_view { text });
}

void IndexWorker::WorkerJob::addBase (void* context, const char* recordPath, unsigned long long derivedSymbol, unsigned long long baseSymbol)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    const auto fileIndex { job.builder.getOrCreateFile (std::string_view { recordPath }) };
    job.builder.addBase (fileIndex, static_cast<int64_t> (derivedSymbol), static_cast<int64_t> (baseSymbol));
}

void IndexWorker::WorkerJob::addMessage (void* context, const char* messageText)
{
    auto& job { *static_cast<WorkerJob*> (context) };
    job.result = jam::Result::fail (jam::String { text::Diagnostics::failUnitIndex } + Id::diagnosticSeparator + (messageText != nullptr ? std::string_view { messageText } : std::string_view {}));
}

IndexWorker::IndexWorker()
    : pool { Processor::getPoolOptions (1) }
{
}

IndexWorker::~IndexWorker()
{
    jobs.removeAllJobs (pool);
    cancelPendingUpdate();
}

void IndexWorker::handleConnectionMade()
{
    jam::Utilities::ignoreUnused (sendMessageToCoordinator (Client::getMessageData (jam::Properties { jam::Identifier::toType (Id::indexWorker) })));
}

void IndexWorker::handleMessageFromCoordinator (const jam::MemoryBlock& message)
{
    const auto tree (jam::Properties::readFromData (message.getData(), message.getSize()));

    if (tree.hasType (jam::Identifier::toType (Id::cancel)))
    {
        pool.removeAllJobs (true, jam::ThreadPoolJobs<WorkerJob>::noWait);
    }
    else if (tree.hasType (jam::Identifier::toType (Id::request)))
    {
        const auto languageInfo (tree.getChildWithName (jam::Identifier::toType (Id::language)));
        auto language { getOrLoadLanguage (jam::PropertyConvert::toString (languageInfo.getProperty (Id::path))) };
        jobs.setJob (pool, workerJobRow, std::make_unique<WorkerJob> (*this, tree, std::move (language)));
    }
    else if (tree.hasType (jam::Identifier::toType (Id::language)))
    {
        auto language { getOrLoadLanguage (jam::PropertyConvert::toString (tree.getProperty (Id::path))) };

        if (jobs.isEmpty())
            jobs.setJob (pool, workerJobRow, std::make_unique<WorkerJob> (*this, tree, std::move (language)));
    }
}

void IndexWorker::handleConnectionLost()
{
    jobs.removeAllJobs (pool);
    jam::ApplicationBase::quit();
}

void IndexWorker::handleAsyncUpdate()
{
    for (const auto rowIndex : jobs.getFinishedRows())
    {
        auto& job { jobs.getJob (rowIndex) };
        const bool hasReply { not jobs.hasNextJob (rowIndex) and job.reply.hasProperty (Id::id) };
        const bool isSent { not hasReply or sendMessageToCoordinator (Client::getMessageData (job.reply)) };
        jobs.removeJob (pool, rowIndex);

        if (not isSent)
        {
            handleConnectionLost();
            break;
        }
    }
}

std::shared_ptr<const LibraryLanguage> IndexWorker::getOrLoadLanguage (const jam::String& libraryPath)
{
    if (const auto stored { languages.find (libraryPath) }; stored != languages.end())
    {
        const auto& [storedPath, storedLanguage] { *stored };
        return storedLanguage;
    }

    const auto entryName { files::languageEntry.toString() };

    if (const auto library { jam::LanguageLibrary::getLanguageLibrary (jam::File { libraryPath }, entryName.c_str()) }; library != nullptr)
    {
        auto language { std::make_shared<const LibraryLanguage> (library) };
        languages.set (libraryPath, language);
        return language;
    }

    return nullptr;
}
