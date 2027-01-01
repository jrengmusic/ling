#include "Index.h"

Index::Index (LINGModel& modelToUse)
    : model { modelToUse }
{
}

bool Index::isUnitRetained (int unitPathIndex, const jam::Properties& files) const
{
    const auto unitPath { paths.getView (unitPathIndex) };

    if (symbolDocuments.at (unitPathIndex)->getTier() == SymbolDocument::Tier::syntactic)
        return model.pathRows.contains (unitPath);

    if (const auto rowEntry { model.pathRows.find (unitPath) }; rowEntry != model.pathRows.end())
    {
        const auto& [entryPath, unitRow] { *rowEntry };

        if (files.getChild (unitRow).hasProperty (Id::arguments))
        {
            const auto& symbolDocument { *symbolDocuments.at (unitPathIndex) };
            const auto unitFiles { symbolDocument.getFiles() };

            return std::none_of (unitFiles.begin(), unitFiles.end(), [this, unitPathIndex, newUnitRow = unitRow, &symbolDocument] (const SymbolDocument::FileEntry& file)
            {
                const auto path { symbolDocument.getString (file.pathOffset, file.pathLength) };
                const auto ownerRow { unitOwners->getRow (path) };

                if (ownerRow == UnitOwners::noRow or ownerRow == newUnitRow)
                    return false;

                const auto boundFile { symbolFiles.find (paths.indexOf (path)) };

                if (boundFile == symbolFiles.end())
                    return false;

                const auto& [boundPathIndex, unitFile] { *boundFile };
                const auto& [boundUnitPathIndex, entry] { unitFile };

                return boundUnitPathIndex == unitPathIndex;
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

        if (model.pathRows.contains (paths.getView (pathIndex)))
        {
            ++entry;
        }
        else
        {
            documents.erase (pathIndex);
            cachedDocuments.erase (pathIndex);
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

    if (mapped.isValid())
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

Index::DocumentScope::DocumentScope (const Index& indexToUse, jam::ThreadPool& poolToUse)
    : index { indexToUse }
    , pool { poolToUse }
{
    ++index.evictionLockDepth;
}

Index::DocumentScope::~DocumentScope()
{
    EXPECT (index.evictionLockDepth > 0);
    --index.evictionLockDepth;

    if (auto removedDocuments (index.evictCachedDocuments()); not removedDocuments.isEmpty())
        pool.addJob ([evictedDocuments = std::move (removedDocuments)] {});
}

jam::Array<std::unique_ptr<jam::Document>> Index::evictCachedDocuments() const
{
    jam::Array<std::unique_ptr<jam::Document>> removedDocuments;

    if (evictionLockDepth == 0)
        failedDocuments.clear();

    const auto numEvicted { static_cast<int> (cachedDocuments.size()) - maxCachedDocuments };

    if (evictionLockDepth == 0 and numEvicted > 0)
    {
        jam::Array<std::pair<int64_t, int>> uses;

        for (const auto& [pathIndex, lastUse] : cachedDocuments)
            uses.add ({ lastUse, pathIndex });

        std::nth_element (uses.begin(), uses.begin() + numEvicted, uses.end());

        for (int position { 0 }; position < numEvicted; ++position)
        {
            const auto& [lastUse, pathIndex] { uses.at (position) };

            removedDocuments.add (std::move (documents.at (pathIndex)));
            documents.erase (pathIndex);
            cachedDocuments.erase (pathIndex);
        }
    }

    return removedDocuments;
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
            if (file.existsAsFile())
            {
                jam::String sourceText { file.loadFileAsString() };
                const std::string_view bytes { sourceText };
                const auto diskHash { static_cast<int64_t> (jam::Wyhash::hashBytes (bytes.data(), bytes.size())) };

                if (diskHash == hash)
                {
                    sourceText = getDecodedText (std::move (sourceText));
                    document = readSwapFile (swapFile, sourceText, language, hash, languageHash, family);

                    if (document == nullptr)
                    {
                        auto [parsedDocument, parsedSymbols] { language->parse (sourceText, file.getFullPathName()) };

                        document = std::move (parsedDocument);
                        result = document == nullptr ? language->isValid (sourceText) : writeSwapFile (swapFile, *document, hash, languageHash, family);
                    }
                }
            }
        }
        catch (const std::exception& error)
        {
            result = jam::Result::fail (error.what());
        }

        isFinished = true;
    }

    return jam::ThreadPoolJob::JobStatus::jobHasFinished;
}

std::unique_ptr<Index::DocumentJob> Index::getDocumentJob (int pathIndex, int64_t storedHash) const
{
    const auto path { paths.getView (pathIndex) };

    if (const auto rowEntry { model.pathRows.find (path) }; rowEntry != model.pathRows.end())
    {
        const auto& [rowPath, rowIndex] { *rowEntry };
        const auto files { model.getTree (Id::files) };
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

        if (const auto cached { cachedDocuments.find (pathIndex) }; cached != cachedDocuments.end())
        {
            auto& [cachedIndex, lastUse] { *cached };

            lastUse = ++numDocumentUses;
        }

        return document.get();
    }

    if (const auto hashEntry { sourceHashes.find (pathIndex) }; hashEntry != sourceHashes.end() and not failedDocuments.contains (pathIndex))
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

    jam::Array<std::unique_ptr<DocumentJob>> jobs;

    for (const auto& [filePathIndex, unitFile] : symbolFiles)
    {
        if (const auto hashEntry { sourceHashes.find (filePathIndex) }; hashEntry != sourceHashes.end() and not documents.contains (filePathIndex))
        {
            const auto& [unitPathIndex, file] { unitFile };
            const auto symbols { symbolDocuments.at (unitPathIndex)->getSymbols (*file) };

            if (std::any_of (symbols.begin(), symbols.end(), [] (const SymbolDocument::SymbolRecord& record) { return (record.role & jam::LanguageRole::declaration) != 0; }))
            {
                const auto& [hashedPathIndex, storedHash] { *hashEntry };

                if (auto job { getDocumentJob (hashedPathIndex, storedHash) }; job != nullptr)
                    jobs.add (std::move (job));
            }
        }
    }

    runDocumentJobs (pool, jobs);
}

void Index::addCachedDocuments (jam::ThreadPool& pool, int64_t symbol) const
{
    EXPECT (evictionLockDepth > 0);

    jam::HashSet<int> pathIndices;
    jam::Array<std::unique_ptr<DocumentJob>> jobs;

    for (const auto* occurrences : { &declarations, &references })
    {
        if (const auto entry { occurrences->find (symbol) }; entry != occurrences->end())
        {
            const auto& [entrySymbol, symbolOccurrences] { *entry };

            for (const auto& [pathIndex, record] : symbolOccurrences)
            {
                if (const auto hashEntry { sourceHashes.find (pathIndex) }; hashEntry != sourceHashes.end() and not documents.contains (pathIndex) and not pathIndices.contains (pathIndex))
                {
                    const auto& [hashedPathIndex, storedHash] { *hashEntry };

                    pathIndices.insert (hashedPathIndex);

                    if (auto job { getDocumentJob (hashedPathIndex, storedHash) }; job != nullptr)
                        jobs.add (std::move (job));
                }
            }
        }
    }

    runDocumentJobs (pool, jobs);
}

void Index::runDocumentJobs (jam::ThreadPool& pool, const jam::Array<std::unique_ptr<DocumentJob>>& jobs) const
{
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
        addCachedDocument (job.pathIndex, std::move (job.document));
    }
    else
    {
        auto file { model.getTree (Id::files).getChild (model.pathRows.at (paths.getView (job.pathIndex))) };

        failedDocuments.insert (job.pathIndex);
        file.removeProperty (Id::modificationTime);
    }

    if (not job.result.wasOk())
        model.setMessage (job.file.getFullPathName() + Id::diagnosticSeparator + job.result.getErrorMessage());
}

void Index::addCachedDocument (int pathIndex, std::unique_ptr<jam::Document> document) const
{
    documents.set (pathIndex, std::move (document));
    cachedDocuments.set (pathIndex, ++numDocumentUses);
}

void Index::addDocument (std::string_view path, std::unique_ptr<jam::Document> document, int64_t sourceHash)
{
    const auto pathIndex { getOrCreatePathIndex (path) };

    removeSymbolFile (pathIndex, sourceHash);
    cachedDocuments.erase (pathIndex);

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
    cachedDocuments.erase (pathIndex);
}

void Index::addCachedDocument (std::string_view path, std::unique_ptr<jam::Document> document, int64_t sourceHash)
{
    EXPECT (document != nullptr);

    addSourceHash (path, sourceHash);
    addCachedDocument (getOrCreatePathIndex (path), std::move (document));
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

    const auto row { model.getTree (Id::files).getChild (rowIndex) };
    const auto unitPathIndex { getOrCreatePathIndex (jam::PropertyConvert::toString (row.getProperty (Id::path))) };

    if (symbolDocument->getTier() == SymbolDocument::Tier::syntactic)
        addSyntacticBindings (unitPathIndex, std::move (symbolDocument));
    else
        addSemanticBindings (rowIndex, unitPathIndex, std::move (symbolDocument));
}

void Index::addSyntacticBindings (int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument)
{
    if (not hasSemanticSymbols (unitPathIndex) and getTier (unitPathIndex) != SymbolDocument::Tier::semantic)
    {
        removeBindings (unitPathIndex);

        for (const auto& file : symbolDocument->getFiles())
        {
            const auto pathIndex { getOrCreatePathIndex (symbolDocument->getString (file.pathOffset, file.pathLength)) };

            symbolFiles.set (pathIndex, std::make_pair (unitPathIndex, &file));
            addSymbols (pathIndex, *symbolDocument, file);
        }

        symbolDocuments.set (unitPathIndex, std::move (symbolDocument));
    }
}

void Index::addSemanticBindings (int rowIndex, int unitPathIndex, std::unique_ptr<SymbolDocument> symbolDocument)
{
    removeBindings (unitPathIndex);

    for (const auto& file : symbolDocument->getFiles())
    {
        const auto path { symbolDocument->getString (file.pathOffset, file.pathLength) };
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
    const auto row { model.getTree (Id::files).getChild (rowIndex) };
    const auto unitPath { jam::PropertyConvert::toString (row.getProperty (Id::path)) };
    const auto unitPathIndex { getOrCreatePathIndex (unitPath) };

    removeBindings (unitPathIndex);
    symbolDocuments.erase (unitPathIndex);

    jam::Utilities::ignoreUnused (temporary.overwriteTargetFileWithTemporary());

    if (auto symbolDocument { readSwapFile (temporary.getTargetFile(), hash, languageHash, family) }; symbolDocument != nullptr)
    {
        addBindings (rowIndex, std::move (symbolDocument));
        LINGModel::pruneStaleSwapFiles (model.getSwapFile (jam::File { unitPath }, files::lingSymbols), temporary.getTargetFile());
        return jam::Result::ok();
    }

    return jam::Result::fail (jam::String { text::Diagnostics::failSwapWrite } + Id::diagnosticSeparator + temporary.getTargetFile().getFullPathName());
}

void Index::addPathRows (const jam::Properties& files)
{
    rowPaths.clear();
    stemRows.clear();

    for (int rowIndex { 0 }; rowIndex < files.getNumChildren(); ++rowIndex)
    {
        const auto rowPath { jam::PropertyConvert::toString (files.getChild (rowIndex).getProperty (Id::path)) };
        const auto [stemEntry, isStemAdded] { stemRows.try_emplace (jam::String { jam::File { rowPath }.getFileNameWithoutExtension() }) };
        auto& [stem, stemRowIndices] { *stemEntry };

        stemRowIndices.add (rowIndex);
        rowPaths.add (getOrCreatePathIndex (rowPath));
    }
}

jam::Span<const int> Index::getIntSpan (const jam::PropertyValue& value) noexcept
{
    if (const auto* block { std::get_if<std::shared_ptr<const jam::MemoryBlock>> (&value) }; block != nullptr and *block != nullptr)
        return { static_cast<const int*> ((*block)->getData()), (*block)->getSize() / sizeof (int32_t) };

    return {};
}

int64_t Index::getModificationTime (int rowIndex) const
{
    return jam::File::createFileWithoutCheckingPath (paths.getView (rowPaths.at (rowIndex))).getLastModificationTime().toMilliseconds();
}

void Index::addUnitRows (const jam::Properties& files)
{
    auto owners { std::make_shared<UnitOwners>() };

    for (const auto& root : model.getTree (Id::roots))
        owners->roots.add (jam::File { jam::PropertyConvert::toString (root.getProperty (Id::path)) });

    unitRows.clear();
    unitRows.resize (files.getNumChildren());

    for (int unitIndex { 0 }; unitIndex < files.getNumChildren(); ++unitIndex)
    {
        if (const auto unit { files.getChild (unitIndex) }; unit.hasProperty (Id::arguments))
        {
            const auto value { unit.getProperty (Id::dependencies) };

            owners->addIfAbsent (jam::PropertyConvert::toString (unit.getProperty (Id::path)), unitIndex, unitIndex);
            unitRows.at (unitIndex).add (unitIndex);

            for (const auto dependency : getIntSpan (value))
                if (auto& units { unitRows.at (dependency) }; units.isEmpty() or units.last() != unitIndex)
                    units.add (unitIndex);
        }
    }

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
                owners->addIfAbsent (dependencyPath, dependency, unitIndex);
    } };

    const auto addDependencyRows { [&owners, &files] (int unitIndex)
    {
        const auto value { files.getChild (unitIndex).getProperty (Id::dependencies) };

        for (const auto dependency : getIntSpan (value))
            owners->addIfAbsent (jam::PropertyConvert::toString (files.getChild (dependency).getProperty (Id::path)), dependency, unitIndex);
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

void Index::UnitOwners::addIfAbsent (std::string_view path, int fileRow, int unitRow)
{
    if (const auto [rowEntry, isRowAdded] { rows.try_emplace (jam::String { path }, unitRow) }; isRowAdded)
    {
        const auto [filesEntry, isFilesAdded] { files.try_emplace (unitRow) };
        auto& [ownerRow, fileRows] { *filesEntry };

        fileRows.add (fileRow);
    }
}

int Index::UnitOwners::getRow (std::string_view path) const
{
    if (const auto rowEntry { rows.find (path) }; rowEntry != rows.end())
    {
        const auto& [rowPath, rowIndex] { *rowEntry };
        return rowIndex;
    }

    return noRow;
}

bool Index::UnitOwners::isForeign (const jam::File& file, int unitRow) const
{
    const auto ownerRow { getRow (file.getFullPathName()) };

    return ownerRow != noRow ? ownerRow != unitRow : not LINGModel::isWithinRoots (roots, file);
}

std::pair<const jam::Document::Element*, int> Index::getElement (const Occurrence& occurrence) const
{
    const auto& [pathIndex, record] { occurrence };

    if (const auto* document { getOrCreateDocument (pathIndex) }; document != nullptr)
        return Language::getElement (*document, record->line, record->column);

    return { nullptr, -1 };
}

jam::Span<const SymbolDocument::SymbolRecord> Index::getRecords (int pathIndex, int line, int column, int length) const
{
    if (const auto stored { symbolFiles.find (pathIndex) }; stored != symbolFiles.end())
    {
        const auto& [storedPathIndex, unitFile] { *stored };
        const auto& [unitPathIndex, file] { unitFile };
        const auto fileSymbols { symbolDocuments.at (unitPathIndex)->getSymbols (*file) };
        const auto isBefore { [] (const SymbolDocument::SymbolRecord& record, const std::pair<int, int>& position)
        {
            return std::make_pair (record.line, record.column) < position;
        } };
        const auto* firstRecord { std::lower_bound (fileSymbols.begin(), fileSymbols.end(), std::make_pair (line, column), isBefore) };
        const auto* endRecord { std::lower_bound (firstRecord, fileSymbols.end(), std::make_pair (line, column + length), isBefore) };

        return { firstRecord, endRecord };
    }

    return {};
}

jam::Span<const SymbolDocument::SymbolRecord> Index::getNameRecords (int pathIndex, const jam::Document& document, const jam::Document::Element& element, int tokenIndex) const
{
    const auto& token { element.get<jam::Document::Tokens> (Id::nameTokens)->at (tokenIndex) };
    const auto line { static_cast<int> (document.getLineNumber (token.offset())) };
    const auto column { static_cast<int> (document.getColumnNumber (token.offset())) };
    const auto length { static_cast<int> (token.length()) };
    const auto records { getRecords (pathIndex, line, column, length) };
    const auto isNamed { [column, length] (const SymbolDocument::SymbolRecord& record)
    {
        return record.column == column and record.nameLength == length;
    } };
    const auto* firstRecord { std::find_if (records.begin(), records.end(), isNamed) };
    const auto* endRecord { std::find_if_not (firstRecord, records.end(), isNamed) };

    if (firstRecord != endRecord)
        return { firstRecord, endRecord };

    return records;
}

const SymbolDocument::DeclarationEntry* Index::getDeclaration (const Occurrence& occurrence) const
{
    const auto& [pathIndex, record] { occurrence };

    if (record->declaration != SymbolDocument::noDeclaration)
    {
        const auto& [unitPathIndex, file] { symbolFiles.at (pathIndex) };

        return &symbolDocuments.at (unitPathIndex)->getDeclarations (*file).at (static_cast<size_t> (record->declaration));
    }

    return nullptr;
}

jam::Span<const int64_t> Index::getUses (const Occurrence& occurrence) const
{
    if (const auto* declaration { getDeclaration (occurrence) }; declaration != nullptr)
    {
        const auto& [pathIndex, record] { occurrence };

        return getSymbolDocument (pathIndex).getUses (*declaration);
    }

    return {};
}

int Index::getCharacter (const jam::Document& document, size_t offset, std::string_view encoding)
{
    const auto lineStart { document.getByteOffset (document.getLineNumber (offset), 1) };

    return getCharacter (document.getSource().substr (lineStart, offset - lineStart), encoding);
}

int Index::getCharacter (std::string_view text, std::string_view encoding)
{
    if (encoding.compare (lsp::PositionEncodingType::UTF8) == 0)
        return static_cast<int> (text.size());

    return static_cast<int> (jam::Codec::Utf16::getEncodedSize (text));
}

int Index::getCharacter (std::string_view source, int line, int column, std::string_view encoding)
{
    EXPECT (line > 0 and column > 0);

    const auto newline { static_cast<char> (Chars::newline) };
    size_t lineStart { 0 };

    for (int lineNumber { 1 }; lineNumber < line and lineStart < source.size(); ++lineNumber)
        lineStart = jam::simd::findByte (source.data(), source.size(), lineStart, newline) + 1;

    return getCharacter (source.substr (jam::Utilities::findMinimum (lineStart, source.size()), static_cast<size_t> (column - 1)), encoding);
}

int Index::getByteColumn (const jam::Document& document, int line, int column, std::string_view encoding)
{
    const auto sourceSize { document.getSource().size() };
    const auto lineCount { static_cast<int> (document.getLineNumber (sourceSize)) };

    if (line > lineCount)
        return column;

    const auto lineStart { document.getByteOffset (static_cast<uint32_t> (line), 1) };
    const auto lineEnd { line < lineCount ? document.getByteOffset (static_cast<uint32_t> (line + 1), 1) - 1 : sourceSize };
    const auto text { document.getSource().substr (lineStart, lineEnd - lineStart) };

    if (encoding.compare (lsp::PositionEncodingType::UTF8) == 0)
        return jam::Utilities::findMinimum (column, static_cast<int> (text.size()) + 1);

    const auto targetUnitCount { static_cast<size_t> (column - 1) };
    size_t byteOffset { 0 };
    size_t unitCount { 0 };

    while (unitCount < targetUnitCount and byteOffset < text.size())
    {
        const auto [codepoint, consumed] { jam::Codec::Utf8::getDecoded (text.substr (byteOffset)) };
        byteOffset += consumed;
        unitCount += jam::Codec::Utf16::getEncodedSize (codepoint);
    }

    return static_cast<int> (byteOffset) + 1;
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

bool Index::hasSemanticSymbols (int unitPathIndex) const
{
    if (const auto stored { symbolDocuments.find (unitPathIndex) }; stored != symbolDocuments.end())
    {
        const auto& [storedPathIndex, storedDocument] { *stored };

        return storedDocument->getTier() == SymbolDocument::Tier::semantic;
    }

    return false;
}

bool Index::hasSymbolFiles (int unitRow, int unitPathIndex) const
{
    const auto& symbolDocument { *symbolDocuments.at (unitPathIndex) };
    const auto unitFiles { symbolDocument.getFiles() };

    return std::all_of (unitFiles.begin(), unitFiles.end(), [this, unitRow, &symbolDocument] (const SymbolDocument::FileEntry& file)
    {
        const auto path { symbolDocument.getString (file.pathOffset, file.pathLength) };

        return unitOwners->getRow (path) != unitRow or getTier (paths.indexOf (path)) == SymbolDocument::Tier::semantic;
    });
}

int Index::getSymbolType (const jam::Document& document, const jam::Document::Element& element) const
{
    const auto family { *document.getRoot()->get<int> (Id::family) };

    return languages.at (family)->getSymbolType (element);
}

void Index::removeBindings (int unitPathIndex)
{
    if (const auto stored { symbolDocuments.find (unitPathIndex) }; stored != symbolDocuments.end())
    {
        const auto& [storedPathIndex, symbolDocument] { *stored };

        for (const auto& file : symbolDocument->getFiles())
        {
            const auto pathIndex { paths.indexOf (symbolDocument->getString (file.pathOffset, file.pathLength)) };

            if (const auto entry { symbolFiles.find (pathIndex) }; entry != symbolFiles.end())
            {
                const auto& [boundPathIndex, unitFile] { *entry };
                const auto& [boundUnitPathIndex, boundFile] { unitFile };

                if (boundUnitPathIndex == unitPathIndex)
                {
                    removeSymbols (pathIndex);
                    symbolFiles.erase (pathIndex);
                }
            }
        }
    }
}

void Index::removeSymbols (int pathIndex)
{
    const auto& [unitPathIndex, file] { symbolFiles.at (pathIndex) };

    removeCompletions (pathIndex, *symbolDocuments.at (unitPathIndex), *file);
    removeBases (pathIndex, *symbolDocuments.at (unitPathIndex), *file);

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

void Index::removeOccurrences (jam::HashMap<int64_t, Occurrences>& symbols,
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

template <typename Record, typename GetKey>
void Index::removeIndexedRecords (jam::HashMap<int64_t, jam::Array<std::pair<int, const Record*>>>& target,
                                  int pathIndex,
                                  jam::Span<const Record> records,
                                  const GetKey& getKey)
{
    jam::HashSet<int64_t> removedKeys;

    for (const auto& record : records)
    {
        const auto key { getKey (record) };

        if (const auto [keyEntry, isInserted] { removedKeys.insert (key) }; isInserted)
        {
            if (const auto entry { target.find (key) }; entry != target.end())
            {
                auto& [entryKey, entries] { *entry };
                const auto pathRange { getPathRange (entries, pathIndex) };

                entries.removeRange (pathRange.getStart(), pathRange.getLength());

                if (entries.isEmpty())
                    target.erase (key);
            }
        }
    }
}

template <typename Record, typename GetKey>
void Index::addIndexedRecords (jam::HashMap<int64_t, jam::Array<std::pair<int, const Record*>>>& target,
                               int pathIndex,
                               jam::Span<const Record> records,
                               const GetKey& getKey)
{
    jam::HashMap<int64_t, jam::Array<std::pair<int, const Record*>>> blocks;

    for (const auto& record : records)
    {
        const auto [blockEntry, isBlockAdded] { blocks.try_emplace (getKey (record)) };
        auto& [blockKey, block] { *blockEntry };

        block.add ({ pathIndex, &record });
    }

    for (const auto& [key, block] : blocks)
    {
        const auto [targetEntry, isTargetAdded] { target.try_emplace (key) };
        auto& [entryKey, entries] { *targetEntry };

        entries.insertArray (getPathRange (entries, pathIndex).getStart(), block.begin(), block.size());
    }
}

void Index::removeCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    removeIndexedRecords (completions, pathIndex, symbolDocument.getCompletions (file), [] (const SymbolDocument::CompletionRecord& record) { return record.scope; });
}

void Index::addCompletions (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    addIndexedRecords (completions, pathIndex, symbolDocument.getCompletions (file), [] (const SymbolDocument::CompletionRecord& record) { return record.scope; });
}

void Index::removeBases (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    removeIndexedRecords (bases, pathIndex, symbolDocument.getBases (file), [] (const SymbolDocument::BaseEdge& edge) { return edge.derivedSymbol; });
}

void Index::addBases (int pathIndex, const SymbolDocument& symbolDocument, const SymbolDocument::FileEntry& file)
{
    addIndexedRecords (bases, pathIndex, symbolDocument.getBases (file), [] (const SymbolDocument::BaseEdge& edge) { return edge.derivedSymbol; });
}

void Index::addOccurrences (jam::HashMap<int64_t, Occurrences>& symbols,
                            int pathIndex,
                            const jam::HashMap<int64_t, Occurrences>& blocks)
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
    addBases (pathIndex, symbolDocument, file);

    jam::HashMap<int64_t, Occurrences> declarationBlocks;
    jam::HashMap<int64_t, Occurrences> referenceBlocks;

    for (const auto& record : symbolDocument.getSymbols (file))
    {
        const auto symbol { record.symbol };
        auto& blocks { (record.role & jam::LanguageRole::declaration) != 0 ? declarationBlocks : referenceBlocks };
        const auto [blockEntry, isBlockAdded] { blocks.try_emplace (symbol) };
        auto& [blockSymbol, block] { *blockEntry };

        block.add ({ pathIndex, &record });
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
