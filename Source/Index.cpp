#include "Index.h"

Index::Index (LINGModel& modelToUse)
    : model { modelToUse }
{
}

bool Index::isUnitRetained (int unitPathIndex, const jam::Properties& files) const
{
    const auto unitPath { paths.at (unitPathIndex) };

    if (symbolDocuments.at (unitPathIndex)->getTier() == SymbolDocument::Tier::syntactic)
        return pathRows.contains (unitPath);

    if (const auto rowEntry { pathRows.find (unitPath) }; rowEntry != pathRows.end())
    {
        const auto& [entryPath, unitRow] { *rowEntry };

        if (files.getChild (unitRow).hasProperty (Id::arguments))
        {
            return std::none_of (symbolFiles.begin(), symbolFiles.end(), [this, unitPathIndex, newUnitRow = unitRow] (const auto& entry)
            {
                const auto& [boundPathIndex, unitFile] { entry };
                const auto& [boundUnitPathIndex, file] { unitFile };
                const auto ownerRow { unitOwners->getRow (paths.at (boundPathIndex)) };

                return boundUnitPathIndex == unitPathIndex and ownerRow != UnitOwners::noRow and ownerRow != newUnitRow;
            });
        }
    }

    return false;
}

void Index::removeDocuments (const jam::Properties& files)
{
    for (auto entry { sourceHashes.begin() }; entry != sourceHashes.end();)
    {
        const auto& [pathIndex, sourceHash] { *entry };

        if (pathRows.contains (paths.at (pathIndex)))
        {
            ++entry;
        }
        else
        {
            documents.erase (pathIndex);
            removeCachedDocument (pathIndex);
            entry = sourceHashes.erase (entry);
        }
    }

    for (auto entry { symbolDocuments.begin() }; entry != symbolDocuments.end();)
    {
        const auto& [unitPathIndex, symbolDocument] { *entry };

        if (isUnitRetained (unitPathIndex, files))
        {
            ++entry;
        }
        else
        {
            removeBindings (unitPathIndex);
            entry = symbolDocuments.erase (entry);
        }
    }
}

jam::String Index::getDecodedText (jam::String text)
{
    const std::string_view bytes { text };

    return bytes.find (static_cast<char> (Chars::escapeCharacter)) == std::string_view::npos ? std::move (text) : jam::AnsiDocument::getText (bytes);
}

std::unique_ptr<jam::Document> Index::readSwapFile (const jam::File& swapFile, std::string_view sourceText, const std::shared_ptr<const Language>& language, int64_t hash, int64_t languageHash, int family)
{
    const jam::MemoryMappedFile mapped { swapFile, jam::MemoryMappedFile::AccessMode::readOnly };
    std::unique_ptr<jam::Document> document;

    if (mapped.getData() != nullptr)
    {
        if (auto read { language->read (sourceText, std::string_view { static_cast<const char*> (mapped.getData()), mapped.getSize() }) }; read != nullptr)
        {
            if (auto stored { jam::Document::getValid (std::move (read), SwapValidator {}) }; stored != nullptr and jam::Document::isStamped (*stored, hash, ProjectInfo::versionString) and *stored->getRoot()->get<int64_t> (Id::language) == languageHash and *stored->getRoot()->get<int> (Id::family) == family)
                document = std::move (stored);
        }
    }

    return document;
}

std::unique_ptr<SymbolDocument> Index::readSwapFile (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family)
{
    return SymbolDocument::open (swapFile, hash, languageHash, family);
}

void Index::addStamp (jam::Document& document, int64_t hash, int64_t languageHash, int family)
{
    jam::Document::addStamp (document, hash, ProjectInfo::versionString);
    document.getRoot()->add<int64_t> (Id::language, languageHash);
    document.getRoot()->add<int> (Id::family, family);
}

jam::Result Index::writeSwapFile (const jam::File& swapFile, jam::Document& document, int64_t hash, int64_t languageHash, int family)
{
    addStamp (document, hash, languageHash, family);

    const auto result { jam::Document::writeSwapFile (swapFile, document) };

    if (not result.wasOk())
        return jam::Result::fail (jam::String { text::Diagnostics::failSwapWrite } + Id::diagnosticSeparator + result.getErrorMessage());

    return result;
}

void Index::removeCachedDocument (int pathIndex) const
{
    if (const auto position { cachedDocuments.indexOf (pathIndex) }; position >= 0)
        cachedDocuments.remove (position);
}

Index::DocumentScope::DocumentScope (const Index& indexToUse)
    : index { indexToUse }
{
    ++index.evictionLockDepth;
}

Index::DocumentScope::~DocumentScope()
{
    EXPECT (index.evictionLockDepth > 0);
    --index.evictionLockDepth;
    index.evictCachedDocuments();
}

void Index::evictCachedDocuments() const
{
    if (evictionLockDepth == 0)
    {
        while (cachedDocuments.size() > maxCachedDocuments)
        {
            documents.erase (cachedDocuments.first());
            cachedDocuments.remove (0);
        }
    }
}

Index::DocumentJob::DocumentJob (int pathIndexToUse,
                                 const jam::File& fileToUse,
                                 const jam::File& swapFileToUse,
                                 std::shared_ptr<const Language> languageToUse,
                                 int64_t hashToUse,
                                 int64_t languageHashToUse,
                                 int familyToUse)
    : jam::ThreadPoolJob { jam::String { fileToUse.getFullPathName() } }
    , pathIndex { pathIndexToUse }
    , file { fileToUse }
    , swapFile { swapFileToUse }
    , language { std::move (languageToUse) }
    , hash { hashToUse }
    , languageHash { languageHashToUse }
    , family { familyToUse }
{
}

jam::ThreadPoolJob::JobStatus Index::DocumentJob::runJob()
{
    if (not isFinished)
    {
        try
        {
            document = getDocument();
        }
        catch (const std::exception& error)
        {
            result = jam::Result::fail (error.what());
        }

        isFinished = true;
    }

    return jam::ThreadPoolJob::JobStatus::jobHasFinished;
}

std::unique_ptr<jam::Document> Index::DocumentJob::getDocument()
{
    if (file.existsAsFile())
    {
        jam::String sourceText { file.loadFileAsString() };
        const std::string_view bytes { sourceText };
        const auto diskHash { static_cast<int64_t> (jam::Wyhash::hashBytes (bytes.data(), bytes.size())) };

        if (diskHash == hash)
        {
            sourceText = getDecodedText (std::move (sourceText));
            auto loaded { readSwapFile (swapFile, sourceText, language, hash, languageHash, family) };

            if (loaded == nullptr)
                result = jam::Result::fail (text::Diagnostics::failSwapRecord);

            return loaded;
        }
    }

    return nullptr;
}

std::unique_ptr<Index::DocumentJob> Index::getDocumentJob (int pathIndex, int64_t storedHash) const
{
    const auto path { paths.at (pathIndex) };

    if (const auto rowEntry { pathRows.find (path) }; rowEntry != pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *rowEntry };
        const auto files { model.getProperties().getChildWithName (jam::Identifier::toType (Id::files)) };
        const auto row { files.getChild (rowIndex) };
        const auto family { jam::PropertyConvert::toInt (row.getProperty (Id::family)) };

        if (languages.contains (family))
        {
            const auto languageRow { model.getProperties().getChildWithProperty (Id::family, family) };
            const auto languageHash { jam::PropertyConvert::toInt64 (languageRow.getProperty (Id::hash)) };
            const jam::File file { path };
            const auto swapFile { model.getSwapFile (file, files::lingSwap) };

            return std::make_unique<DocumentJob> (pathIndex, file, swapFile, languages.at (family), storedHash, languageHash, family);
        }
    }

    return nullptr;
}

const jam::Document* Index::getOrCreateDocument (int pathIndex) const
{
    if (const auto stored { documents.find (pathIndex) }; stored != documents.end())
    {
        const auto& [documentIndex, document] { *stored };

        if (const auto position { cachedDocuments.indexOf (pathIndex) }; position >= 0)
        {
            cachedDocuments.remove (position);
            cachedDocuments.add (pathIndex);
        }

        return document.get();
    }

    if (const auto hashEntry { sourceHashes.find (pathIndex) }; hashEntry != sourceHashes.end())
    {
        const auto& [hashedPathIndex, storedHash] { *hashEntry };

        if (auto job { getDocumentJob (pathIndex, storedHash) }; job != nullptr)
        {
            job->runJob();
            addCachedDocument (*job);
            evictCachedDocuments();

            if (const auto loaded { documents.find (pathIndex) }; loaded != documents.end())
            {
                const auto& [loadedPathIndex, loadedDocument] { *loaded };
                return loadedDocument.get();
            }
        }
    }

    return nullptr;
}

void Index::addCachedDocuments (jam::ThreadPool& pool) const
{
    EXPECT (evictionLockDepth > 0);

    jam::HashSet<int> pathIndices;
    jam::Array<std::unique_ptr<DocumentJob>> jobs;

    for (const auto& [symbol, symbolDeclarations] : declarations)
    {
        for (const auto& [declarationPathIndex, declarationRecord] : symbolDeclarations)
        {
            if (const auto [pathEntry, isInserted] { pathIndices.insert (declarationPathIndex) }; isInserted)
            {
                if (const auto hashEntry { sourceHashes.find (declarationPathIndex) }; hashEntry != sourceHashes.end() and not documents.contains (declarationPathIndex))
                {
                    const auto& [hashedPathIndex, storedHash] { *hashEntry };

                    if (auto job { getDocumentJob (hashedPathIndex, storedHash) }; job != nullptr)
                        jobs.add (std::move (job));
                }
            }
        }
    }

    for (const auto& job : jobs)
        pool.addJob (job.get(), false);

    for (int jobIndex { jobs.size() - 1 }; jobIndex >= 0; --jobIndex)
    {
        const auto& job { jobs.at (jobIndex) };
        pool.removeJob (job.get(), false, jam::ThreadPoolJobs<DocumentJob>::waitForJob);

        job->runJob();
        addCachedDocument (*job);
    }
}

void Index::addCachedDocument (DocumentJob& job) const
{
    if (job.document != nullptr)
    {
        documents.set (job.pathIndex, std::move (job.document));
        cachedDocuments.add (job.pathIndex);
    }

    if (not job.result.wasOk())
        model.setMessage (job.file.getFullPathName() + Id::diagnosticSeparator + job.result.getErrorMessage());
}

void Index::addDocument (std::string_view path, std::unique_ptr<jam::Document> document, int64_t sourceHash)
{
    const auto pathIndex { getOrCreatePathIndex (path) };

    removeSymbolFile (pathIndex, sourceHash);
    removeCachedDocument (pathIndex);

    if (document != nullptr)
    {
        sourceHashes.set (pathIndex, sourceHash);
        documents.set (pathIndex, std::move (document));
    }
    else
    {
        sourceHashes.erase (pathIndex);
        documents.erase (pathIndex);
    }
}

void Index::addSourceHash (std::string_view path, int64_t sourceHash)
{
    const auto pathIndex { getOrCreatePathIndex (path) };

    removeSymbolFile (pathIndex, sourceHash);
    sourceHashes.set (pathIndex, sourceHash);
    documents.erase (pathIndex);
    removeCachedDocument (pathIndex);
}

int Index::getOrCreatePathIndex (std::string_view path)
{
    if (const auto pathIndex { paths.indexOf (path) }; pathIndex >= 0)
        return pathIndex;

    paths.add (path);

    const auto newPathIndex { paths.size() - 1 };
    const auto position { std::partition_point (pathOrder.begin(), pathOrder.end(), [this, newPathIndex] (int orderedPathIndex)
    {
        return paths.getView (orderedPathIndex).compare (paths.getView (newPathIndex)) < 0;
    }) };

    pathOrder.insert (static_cast<int> (std::distance (pathOrder.begin(), position)), newPathIndex);
    return newPathIndex;
}

void Index::addBindings (int rowIndex, std::unique_ptr<SymbolDocument> symbolDocument)
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::addSymbols };
#endif

    const auto row { model.getProperties().getChildWithName (jam::Identifier::toType (Id::files)).getChild (rowIndex) };
    const auto unitPathIndex { getOrCreatePathIndex (jam::PropertyConvert::toString (row.getProperty (Id::path))) };

    if (symbolDocument->getTier() == SymbolDocument::Tier::syntactic)
        addSyntacticBindings (unitPathIndex, std::move (symbolDocument));
    else
        addSemanticBindings (rowIndex, unitPathIndex, std::move (symbolDocument));
}

void Index::addSyntacticBindings (int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument)
{
    const auto stored { symbolDocuments.find (unitPathIndex) };
    bool hasSemanticUnit { false };

    if (stored != symbolDocuments.end())
    {
        const auto& [storedPathIndex, storedDocument] { *stored };

        hasSemanticUnit = storedDocument->getTier() == SymbolDocument::Tier::semantic;
    }

    if (not hasSemanticUnit and getTier (unitPathIndex) != SymbolDocument::Tier::semantic)
    {
        if (stored != symbolDocuments.end())
            removeBindings (unitPathIndex);

        for (const auto& file : symbolDocument->getFiles())
        {
            const auto path { jam::File { jam::String { symbolDocument->getString (file.pathOffset, file.pathLength) } }.getFullPathName() };
            const auto pathIndex { getOrCreatePathIndex (path) };

            if (getTier (pathIndex) != SymbolDocument::Tier::semantic)
            {
                if (symbolFiles.contains (pathIndex))
                    removeSymbols (pathIndex);

                symbolFiles.set (pathIndex, std::make_pair (unitPathIndex, &file));
                addSymbols (pathIndex, *symbolDocument, file);
            }
        }

        symbolDocuments.set (unitPathIndex, std::move (symbolDocument));
    }
}

void Index::addSemanticBindings (int rowIndex, int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument)
{
    const auto row { model.getProperties().getChildWithName (jam::Identifier::toType (Id::files)).getChild (rowIndex) };

    removeBindings (unitPathIndex);

    const jam::File directory { jam::PropertyConvert::toString (row.getProperty (Id::directory)) };

    for (const auto& file : symbolDocument->getFiles())
    {
        const jam::String path { directory.getChildFile (jam::String { symbolDocument->getString (file.pathOffset, file.pathLength) }).getFullPathName() };
        const auto pathIndex { getOrCreatePathIndex (path) };
        const auto ownerRow { unitOwners->getRow (path) };
        const bool isOwner { ownerRow != UnitOwners::noRow ? ownerRow == rowIndex : (not symbolFiles.contains (pathIndex) or getTier (pathIndex) == SymbolDocument::Tier::syntactic) };

        if (isOwner)
        {
            if (const auto existing { symbolFiles.find (pathIndex) }; existing != symbolFiles.end())
            {
                const auto& [existingPathIndex, existingUnitFile] { *existing };
                const auto& [previousUnitPathIndex, previousFile] { existingUnitFile };

                removeSymbols (pathIndex);

                if (previousUnitPathIndex != unitPathIndex)
                {
                    if (const auto previousDocument { symbolDocuments.find (previousUnitPathIndex) }; previousDocument != symbolDocuments.end())
                    {
                        const auto& [documentPathIndex, document] { *previousDocument };

                        if (document->getTier() == SymbolDocument::Tier::syntactic)
                            symbolDocuments.erase (previousUnitPathIndex);
                    }
                }
            }

            symbolFiles.set (pathIndex, std::make_pair (unitPathIndex, &file));
            addSymbols (pathIndex, *symbolDocument, file);
        }
    }

    symbolDocuments.set (unitPathIndex, std::move (symbolDocument));
}

jam::Result Index::addBindings (int rowIndex, const jam::TemporaryFile& temporary, int64_t hash, int64_t languageHash, int family)
{
    const auto row { model.getProperties().getChildWithName (jam::Identifier::toType (Id::files)).getChild (rowIndex) };
    const auto unitPathIndex { getOrCreatePathIndex (jam::PropertyConvert::toString (row.getProperty (Id::path))) };

    removeBindings (unitPathIndex);
    symbolDocuments.erase (unitPathIndex);

    if (temporary.overwriteTargetFileWithTemporary())
    {
        if (auto symbolDocument { readSwapFile (temporary.getTargetFile(), hash, languageHash, family) }; symbolDocument != nullptr)
        {
            addBindings (rowIndex, std::move (symbolDocument));
            return jam::Result::ok();
        }
    }

    return jam::Result::fail (jam::String { text::Diagnostics::failSwapWrite } + Id::diagnosticSeparator + temporary.getTargetFile().getFullPathName());
}

void Index::addPathRows (const jam::Properties& files)
{
    pathRows.clear();
    stemRows.clear();

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        const auto rowPath { jam::PropertyConvert::toString (files.getChild (rowIndex).getProperty (Id::path)) };
        const auto [stemEntry, isStemAdded] { stemRows.try_emplace (jam::String { jam::File { rowPath }.getFileNameWithoutExtension() }) };
        auto& [stem, stemRowIndices] { *stemEntry };

        pathRows.try_emplace (jam::String { rowPath }, rowIndex);
        stemRowIndices.add (rowIndex);
    }
}

jam::Span<const int> Index::getIntSpan (const jam::PropertyValue& value) noexcept
{
    if (const auto* block { std::get_if<std::shared_ptr<const jam::MemoryBlock>> (&value) }; block != nullptr and *block != nullptr)
        return { static_cast<const int*> ((*block)->getData()), (*block)->getSize() / sizeof (int32_t) };

    return {};
}

void Index::addUnitRows (const jam::Properties& files)
{
    auto owners { std::make_shared<UnitOwners>() };

    for (const auto& root : model.getProperties().getChildWithName (jam::Identifier::toType (Id::roots)))
        owners->roots.add (jam::File { jam::PropertyConvert::toString (root.getProperty (Id::path)) });

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (const auto unit { files.getChild (unitIndex) }; unit.hasProperty (Id::arguments))
            owners->addIfAbsent (jam::PropertyConvert::toString (unit.getProperty (Id::path)), unitIndex);

    jam::Array<int> prerequisiteRows;

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
    {
        const auto value { files.getChild (unitIndex).getProperty (Id::prerequisites) };

        for (const auto prerequisite : getIntSpan (value))
            prerequisiteRows.addIfNotAlreadyThere (prerequisite);
    }

    const auto addLocalDependencyRows { [&owners, &files] (int unitIndex)
    {
        const auto unit { files.getChild (unitIndex) };
        const auto unitDirectory { jam::File { jam::PropertyConvert::toString (unit.getProperty (Id::path)) }.getParentDirectory() };
        const auto value { unit.getProperty (Id::dependencies) };

        for (const auto dependency : getIntSpan (value))
            if (const auto dependencyPath { jam::PropertyConvert::toString (files.getChild (dependency).getProperty (Id::path)) }; jam::File { dependencyPath }.isAChildOf (unitDirectory))
                owners->addIfAbsent (dependencyPath, unitIndex);
    } };

    const auto addDependencyRows { [&owners, &files] (int unitIndex)
    {
        const auto value { files.getChild (unitIndex).getProperty (Id::dependencies) };

        for (const auto dependency : getIntSpan (value))
            owners->addIfAbsent (jam::PropertyConvert::toString (files.getChild (dependency).getProperty (Id::path)), unitIndex);
    } };

    const auto hasPrerequisites { [&files] (int unitIndex)
    {
        const auto value { files.getChild (unitIndex).getProperty (Id::prerequisites) };

        return not getIntSpan (value).empty();
    } };

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (files.getChild (unitIndex).hasProperty (Id::arguments))
            addLocalDependencyRows (unitIndex);

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (files.getChild (unitIndex).hasProperty (Id::arguments) and not prerequisiteRows.contains (unitIndex) and not hasPrerequisites (unitIndex))
            addDependencyRows (unitIndex);

    for (const auto prerequisite : prerequisiteRows)
        addDependencyRows (prerequisite);

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
        if (files.getChild (unitIndex).hasProperty (Id::arguments) and hasPrerequisites (unitIndex))
            addDependencyRows (unitIndex);

    unitOwners = std::move (owners);
}

void Index::UnitOwners::addIfAbsent (std::string_view path, int unitRow)
{
    rows.try_emplace (jam::String { path }, unitRow);
}

int Index::UnitOwners::getRow (std::string_view path) const
{
    if (const auto rowEntry { rows.find (jam::String { path }) }; rowEntry != rows.end())
    {
        const auto& [rowPath, rowIndex] { *rowEntry };
        return rowIndex;
    }

    return noRow;
}

bool Index::UnitOwners::isForeign (const char* recordPath, int unitRow) const
{
#if JAM_WINDOWS
    const jam::File recordFile { std::string_view { recordPath } };
    const auto ownerRow { getRow (recordFile.getFullPathName()) };

    return ownerRow != noRow ? ownerRow != unitRow : not LINGModel::isWithinRoots (roots, recordFile);
#else
    const auto ownerRow { getRow (std::string_view { recordPath }) };

    return ownerRow != noRow ? ownerRow != unitRow : not LINGModel::isWithinRoots (roots, jam::File { std::string_view { recordPath } });
#endif
}

std::pair<const jam::Document::Element*, int> Index::getElement (const jam::Document& document, int line, int column)
{
    const auto lineCount { static_cast<int> (document.getLineNumber (document.getSource().size())) };

    if (line <= lineCount) return document.getNameToken (document.getByteOffset (static_cast<uint32_t> (line), static_cast<uint32_t> (column)));

    return { nullptr, -1 };
}

std::pair<const jam::Document::Element*, int> Index::getElement (const std::pair<int, const SymbolDocument::SymbolRecord*>& occurrence) const
{
    const auto& [pathIndex, record] { occurrence };

    if (const auto* document { getOrCreateDocument (pathIndex) }; document != nullptr)
        return getElement (*document, record->line, record->column);

    return { nullptr, -1 };
}

int Index::getCharacter (const jam::Document& document, size_t offset, std::string_view encoding)
{
    const auto lineStart { document.getByteOffset (document.getLineNumber (offset), 1) };

    if (encoding.compare (lsp::PositionEncodingType::UTF8) == 0)
        return static_cast<int> (offset - lineStart);

    return static_cast<int> (jam::Codec::Utf16::getEncodedSize (document.getSource().substr (lineStart, offset - lineStart)));
}

int Index::getByteColumn (const jam::Document& document, int line, int column, std::string_view encoding)
{
    const auto lineCount { static_cast<int> (document.getLineNumber (document.getSource().size())) };
    int byteColumn { column };

    if (encoding.compare (lsp::PositionEncodingType::UTF8) != 0 and line <= lineCount)
    {
        const auto lineStart { document.getByteOffset (static_cast<uint32_t> (line), 1) };
        const auto remaining { document.getSource().substr (lineStart) };
        const auto targetUnitCount { static_cast<size_t> (column - 1) };
        size_t byteOffset { 0 };
        size_t unitCount { 0 };

        while (unitCount < targetUnitCount and byteOffset < remaining.size())
        {
            const auto [codepoint, consumed] { jam::Codec::Utf8::getDecoded (remaining.substr (byteOffset)) };
            byteOffset += consumed;
            unitCount += jam::Codec::Utf16::getEncodedSize (codepoint);
        }

        byteColumn = static_cast<int> (byteOffset) + 1;
    }

    return byteColumn;
}

bool Index::hasRole (const jam::Document& document, const jam::Document::Element& element, int role) const
{
    const auto family { *document.getRoot()->get<int> (Id::family) };

    return languages.at (family)->hasRole (element, role);
}

bool Index::hasIndex (int family) const
{
    return languages.contains (family) and languages.at (family)->hasIndex();
}

int Index::getSymbolType (const jam::Document& document, const jam::Document::Element& element) const
{
    const auto family { *document.getRoot()->get<int> (Id::family) };

    return languages.at (family)->getSymbolType (element);
}

void Index::removeBindings (int unitPathIndex)
{
    for (auto entry { symbolFiles.begin() }; entry != symbolFiles.end();)
    {
        const auto& [pathIndex, unitFile] { *entry };
        const auto& [boundUnitPathIndex, file] { unitFile };

        if (boundUnitPathIndex == unitPathIndex)
        {
            removeSymbols (pathIndex);
            entry = symbolFiles.erase (entry);
        }
        else
        {
            ++entry;
        }
    }
}

void Index::removeSymbols (int pathIndex)
{
    const auto& [unitPathIndex, file] { symbolFiles.at (pathIndex) };

    removeCompletions (pathIndex, *symbolDocuments.at (unitPathIndex), *file);

    jam::HashSet<int64_t> removedSymbols;

    for (const auto& record : symbolDocuments.at (unitPathIndex)->getSymbols (*file))
    {
        const auto symbol { record.symbol };

        if (const auto [symbolEntry, isInserted] { removedSymbols.insert (symbol) }; isInserted)
        {
            removeOccurrences (declarations, symbol, pathIndex);
            removeOccurrences (references, symbol, pathIndex);
        }
    }
}

void Index::removeSymbolFile (int pathIndex, int64_t sourceHash)
{
    if (const auto stored { sourceHashes.find (pathIndex) }; stored != sourceHashes.end())
    {
        const auto& [storedIndex, storedHash] { *stored };

        if (storedHash != sourceHash and symbolFiles.contains (pathIndex))
        {
            removeSymbols (pathIndex);
            symbolFiles.erase (pathIndex);
        }
    }
}

void Index::removeOccurrences (jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& symbols,
                               int64_t symbol,
                               int pathIndex)
{
    if (auto stored { symbols.find (symbol) }; stored != symbols.end())
    {
        auto& [storedSymbol, occurrences] { *stored };
        const auto pathRange { getPathRange (occurrences, pathIndex) };

        occurrences.removeRange (pathRange.getStart(), pathRange.getLength());

        if (occurrences.isEmpty())
            symbols.erase (symbol);
    }
}

void Index::removeCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    jam::HashSet<int64_t> removedScopes;

    for (const auto& completion : symbolDocument.getCompletions (file))
    {
        const auto scopeSymbol { completion.scope };

        if (const auto [scopeEntry, isInserted] { removedScopes.insert (scopeSymbol) }; isInserted)
        {
            if (const auto entry { completions.find (scopeSymbol) }; entry != completions.end())
            {
                auto& [entrySymbol, scopeCompletions] { *entry };
                const auto pathRange { getPathRange (scopeCompletions, pathIndex) };

                scopeCompletions.removeRange (pathRange.getStart(), pathRange.getLength());

                if (scopeCompletions.isEmpty())
                    completions.erase (scopeSymbol);
            }
        }
    }
}

void Index::addCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::CompletionRecord*>>> completionBlocks;

    for (const auto& completion : symbolDocument.getCompletions (file))
    {
        const auto [blockEntry, isBlockAdded] { completionBlocks.try_emplace (completion.scope) };
        auto& [blockScope, block] { *blockEntry };

        block.add ({ pathIndex, &completion });
    }

    for (const auto& [scopeSymbol, block] : completionBlocks)
    {
        const auto [scopeEntry, isScopeAdded] { completions.try_emplace (scopeSymbol) };
        auto& [entryScope, scopeCompletions] { *scopeEntry };

        scopeCompletions.insertArray (getPathRange (scopeCompletions, pathIndex).getStart(), block.begin(), block.size());
    }
}

void Index::addOccurrences (jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& symbols,
                            int pathIndex,
                            const jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>>& blocks)
{
    for (const auto& [symbol, block] : blocks)
    {
        const auto [occurrencesEntry, isOccurrencesAdded] { symbols.try_emplace (symbol) };
        auto& [occurrencesSymbol, occurrences] { *occurrencesEntry };

        occurrences.insertArray (getPathRange (occurrences, pathIndex).getStart(), block.begin(), block.size());
    }
}

bool Index::isRecordBefore (const SymbolDocument::SymbolRecord& record, const SymbolDocument::SymbolRecord& otherRecord)
{
    return std::make_pair (record.line, record.column) < std::make_pair (otherRecord.line, otherRecord.column);
}

bool Index::isOccurrenceBefore (int leftPathIndex, const SymbolDocument::SymbolRecord& left, int rightPathIndex, const SymbolDocument::SymbolRecord& right) const
{
    const auto order { paths.getView (leftPathIndex).compare (paths.getView (rightPathIndex)) };

    return order != 0 ? order < 0 : isRecordBefore (left, right);
}

const SymbolDocument& Index::getSymbolDocument (int pathIndex) const
{
    const auto& [unitPathIndex, file] { symbolFiles.at (pathIndex) };

    return *symbolDocuments.at (unitPathIndex);
}

SymbolDocument::Tier Index::getTier (int pathIndex) const noexcept
{
    if (const auto stored { symbolFiles.find (pathIndex) }; stored != symbolFiles.end())
    {
        const auto& [storedPathIndex, unitFile] { *stored };
        const auto& [unitPathIndex, file] { unitFile };

        return symbolDocuments.at (unitPathIndex)->getTier();
    }

    return SymbolDocument::Tier::none;
}

void Index::addSymbols (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    addCompletions (pathIndex, symbolDocument, file);

    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>> declarationBlocks;
    jam::HashMap<int64_t, jam::Array<std::pair<int, const SymbolDocument::SymbolRecord*>>> referenceBlocks;

    for (const auto& record : symbolDocument.getSymbols (file))
    {
        const auto symbol { record.symbol };
        auto& blocks { (record.role & jam::LanguageRole::declaration) != 0 ? declarationBlocks : referenceBlocks };
        const auto [blockEntry, isBlockAdded] { blocks.try_emplace (symbol) };
        auto& [blockSymbol, block] { *blockEntry };

        if (block.isEmpty())
        {
            block.add ({ pathIndex, &record });
        }
        else
        {
            const auto& [lastPathIndex, lastRecord] { block.last() };

            if (isRecordBefore (*lastRecord, record))
                block.add ({ pathIndex, &record });
        }
    }

    addOccurrences (declarations, pathIndex, declarationBlocks);
    addOccurrences (references, pathIndex, referenceBlocks);
}

void Index::setDocuments()
{
#if JAM_USING_PROFILER
    const jam::Profiler::Zone zone { Id::setDocuments };
#endif

    const int count { static_cast<int> (sourceHashes.size()) };
    const auto current { model.getProperties().getProperty (Id::documents) };

    if (not jam::PropertyConvert::isVoid (current) and jam::PropertyConvert::toInt (current) == count)
        model.getProperties().sendPropertyChangeMessage (Id::documents);
    else
        model.getProperties().setProperty (Id::documents, count);
}
