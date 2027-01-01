#include "SymbolDocument.h"

static_assert (std::is_trivially_copyable_v<SymbolDocument::Header>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::FileEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::SymbolRecord>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::CompletionRecord>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::HoverEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::InlayHintEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::DiagnosticEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::OutlineEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::FixItEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::DeclarationEntry>);
static_assert (std::is_trivially_copyable_v<SymbolDocument::HoverBlockEntry>);
static_assert (sizeof (SymbolDocument::HoverEntry) == sizeof (uint32_t) * 4u + sizeof (int32_t) * 4u);
static_assert (std::is_trivially_copyable_v<SymbolDocument::BaseEdge>);
static_assert (sizeof (SymbolDocument::BaseEdge) == sizeof (int64_t) * 2u);
static_assert (alignof (SymbolDocument::BaseEdge) == 8u);
static_assert (sizeof (SymbolDocument::CompletionRecord) == 40u);

template <typename Entry>
static constexpr uint64_t alignOffset (uint64_t offset, uint32_t count, uint64_t alignment) noexcept
{
    return (offset + static_cast<uint64_t> (count) * sizeof (Entry) + alignment - 1) & ~ (alignment - 1);
}

template <typename Entry>
static bool isSectionValid (uint64_t offset, uint32_t count, uint64_t totalBytes) noexcept
{
    const auto bytes { static_cast<uint64_t> (count) * static_cast<uint64_t> (sizeof (Entry)) };

    return offset <= totalBytes and bytes <= totalBytes - offset and (count == 0 or (offset % alignof (Entry)) == 0);
}

static bool isRangeValid (uint32_t start, uint32_t count, uint64_t limit) noexcept
{
    return static_cast<uint64_t> (start) + static_cast<uint64_t> (count) <= limit;
}

static bool isPositionValid (int32_t line, int32_t column) noexcept
{
    return line > 0 and column > 0;
}

template <typename Entry, typename GetKey>
static void removeDuplicateEntries (jam::Array<Entry>& entries, const GetKey& getKey)
{
    entries.sort ([&getKey] (const Entry& left, const Entry& right)
    {
        return getKey (left) < getKey (right);
    });

    const auto duplicates { std::unique (entries.begin(), entries.end(), [&getKey] (const Entry& left, const Entry& right)
    {
        return getKey (left) == getKey (right);
    }) };

    entries.removeRange (static_cast<int> (std::distance (entries.begin(), duplicates)),
                         static_cast<int> (std::distance (duplicates, entries.end())));
}

static SymbolDocument::SymbolRecord getUnion (const SymbolDocument::SymbolRecord& record, const SymbolDocument::SymbolRecord& other) noexcept
{
    const auto& declared { (record.role & jam::LanguageRole::declaration) != 0 ? record : other };
    const auto& hovered { record.hover != jam::LanguageCallbacks::noHover ? record : other };
    const auto& typed { record.typeSymbolsCount > 0 ? record : other };
    auto joined { record };

    joined.role = record.role | other.role;
    joined.declaration = declared.declaration;
    joined.hover = hovered.hover;
    joined.typeSymbolsStart = typed.typeSymbolsStart;
    joined.typeSymbolsCount = typed.typeSymbolsCount;

    return joined;
}

static void removeDuplicateRecords (jam::Array<SymbolDocument::SymbolRecord>& records)
{
    auto positionStart { records.begin() };
    auto uniqueEnd { records.begin() };

    for (const auto& record : records)
    {
        if (positionStart != uniqueEnd and (positionStart->line != record.line or positionStart->column != record.column))
            positionStart = uniqueEnd;

        const auto stored { std::find_if (positionStart, uniqueEnd, [&record] (const SymbolDocument::SymbolRecord& candidate)
        {
            return candidate.symbol == record.symbol;
        }) };

        if (stored != uniqueEnd)
        {
            *stored = getUnion (*stored, record);
        }
        else
        {
            *uniqueEnd = record;
            ++uniqueEnd;
        }
    }

    records.removeRange (static_cast<int> (std::distance (records.begin(), uniqueEnd)),
                         static_cast<int> (std::distance (uniqueEnd, records.end())));
}

static jam::HashMap<int, jam::Array<int>> getOutlineChildren (const jam::Array<SymbolDocument::OutlineEntry>& outlines)
{
    jam::HashMap<int, jam::Array<int>> children;

    for (int outlineIndex { 0 }; outlineIndex < outlines.size(); ++outlineIndex)
    {
        const auto [childrenEntry, isChildrenAdded] { children.try_emplace (outlines.at (outlineIndex).parent) };
        auto& [parentIndex, parentChildren] { *childrenEntry };

        parentChildren.add (outlineIndex);
    }

    return children;
}

static void sortOutlineEntries (jam::Array<SymbolDocument::OutlineEntry>& outlines)
{
    const auto children (getOutlineChildren (outlines));
    jam::Array<SymbolDocument::OutlineEntry> sorted;
    jam::Array<std::pair<int, int>> pending;
    const auto addPending { [&children, &pending] (int parentIndex, int sortedParentIndex)
    {
        if (const auto entry { children.find (parentIndex) }; entry != children.end())
        {
            const auto& [entryParentIndex, parentChildren] { *entry };

            for (auto child { parentChildren.end() }; child != parentChildren.begin();)
                pending.add ({ *--child, sortedParentIndex });
        }
    } };

    sorted.ensureStorageAllocated (outlines.size());
    addPending (SymbolDocument::noParent, SymbolDocument::noParent);

    while (not pending.isEmpty())
    {
        const auto [outlineIndex, sortedParentIndex] { pending.last() };
        auto outline { outlines.at (outlineIndex) };

        pending.removeLast();
        outline.parent = sortedParentIndex;
        sorted.add (outline);
        addPending (outlineIndex, sorted.size() - 1);
    }

    EXPECT (sorted.size() == outlines.size());
    outlines = std::move (sorted);
}

template <typename Entry>
static uint32_t copyArray (uint8_t* destination, uint64_t sectionOffset, uint32_t start, const jam::Array<Entry>& entries)
{
    if (not entries.isEmpty())
        std::memcpy (destination + sectionOffset + static_cast<uint64_t> (start) * sizeof (Entry), entries.data(), static_cast<size_t> (entries.size()) * sizeof (Entry));

    return static_cast<uint32_t> (entries.size());
}

int SymbolDocument::Builder::getOrCreateFile (std::string_view path)
{
    if (const auto entry { pathIndices.find (path) }; entry != pathIndices.end())
    {
        const auto& [entryPath, fileIndex] { *entry };

        return fileIndex;
    }

    const auto fileIndex { files.size() };
    const auto [pathOffset, pathLength] { addString (path) };
    FileBuilder file;

    file.pathOffset = pathOffset;
    file.pathLength = pathLength;
    files.add (std::move (file));
    pathIndices.try_emplace (jam::String { path }, fileIndex);

    return fileIndex;
}

void SymbolDocument::Builder::addSymbol (int fileIndex, int64_t symbol, int32_t line, int32_t column, int32_t nameLength, int32_t role, int32_t type, int32_t hover, const unsigned long long* newTypeSymbols, int typeCount, int32_t declaration)
{
    const auto typeSymbolsStart { static_cast<uint32_t> (typeSymbols.size()) };

    for (const auto typeSymbol : jam::Span<const unsigned long long> { newTypeSymbols, static_cast<size_t> (typeCount) })
        typeSymbols.add (static_cast<int64_t> (typeSymbol));

    SymbolRecord record {};

    record.symbol = symbol;
    record.line = line;
    record.column = column;
    record.nameLength = nameLength;
    record.role = role;
    record.type = type;
    record.hover = hover;
    record.typeSymbolsStart = typeSymbolsStart;
    record.typeSymbolsCount = static_cast<uint32_t> (typeCount);
    record.declaration = declaration;

    files.at (fileIndex).symbols.add (record);
}

int SymbolDocument::Builder::addHover (std::string_view text, std::string_view definitionPath, int32_t line, int32_t column, int32_t endLine, int32_t endColumn)
{
    const auto [hoverOffset, hoverLength] { addHoverString (text) };
    const jam::String canonicalDefinitionPath { not definitionPath.empty() ? jam::File { definitionPath }.getFullPathName() : jam::String {} };
    const auto [pathOffset, pathLength] { addString (canonicalDefinitionPath.view()) };
    HoverEntry entry {};

    entry.hoverOffset = hoverOffset;
    entry.hoverLength = hoverLength;
    entry.pathOffset = pathOffset;
    entry.pathLength = pathLength;
    entry.line = line;
    entry.column = column;
    entry.endLine = endLine;
    entry.endColumn = endColumn;

    const auto key { jam::Wyhash::hashBytes (&entry, sizeof (HoverEntry)) };

    if (const auto stored { hoverIndices.find (key) }; stored != hoverIndices.end())
    {
        const auto& [storedKey, existingIndex] { *stored };
        jam::Utilities::ignoreUnused (storedKey);

        if (std::memcmp (&hovers.at (existingIndex), &entry, sizeof (HoverEntry)) == 0)
            return existingIndex;
    }

    const auto hoverIndex { hovers.size() };

    hovers.add (entry);
    hoverIndices.try_emplace (key, hoverIndex);

    return hoverIndex;
}

void SymbolDocument::Builder::addInlayHint (int fileIndex, int32_t line, int32_t column, std::string_view label, int32_t type, bool paddingLeft, bool paddingRight)
{
    const auto [labelOffset, labelLength] { addString (label) };
    InlayHintEntry entry {};

    entry.line = line;
    entry.column = column;
    entry.type = type;
    entry.labelOffset = labelOffset;
    entry.labelLength = labelLength;
    entry.paddingLeft = paddingLeft ? 1 : 0;
    entry.paddingRight = paddingRight ? 1 : 0;

    files.at (fileIndex).inlayHints.add (entry);
}

void SymbolDocument::Builder::addDiagnostic (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, int32_t severity, std::string_view message)
{
    const auto [messageOffset, messageLength] { addString (message) };
    DiagnosticEntry entry {};

    entry.line = line;
    entry.column = column;
    entry.endLine = endLine;
    entry.endColumn = endColumn;
    entry.severity = severity;
    entry.messageOffset = messageOffset;
    entry.messageLength = messageLength;

    files.at (fileIndex).diagnostics.add (entry);
}

int SymbolDocument::Builder::addOutline (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, int32_t nameLength, int32_t qualifierLength, int32_t type, int32_t parent)
{
    auto& outlines { files.at (fileIndex).outlines };
    const auto outlineIndex { outlines.size() };
    OutlineEntry entry {};

    entry.line = line;
    entry.column = column;
    entry.endLine = endLine;
    entry.endColumn = endColumn;
    entry.nameLength = nameLength;
    entry.qualifierLength = qualifierLength;
    entry.type = type;
    entry.parent = parent;
    outlines.add (entry);

    return outlineIndex;
}

void SymbolDocument::Builder::addCompletion (int fileIndex, int64_t scopeSymbol, int64_t symbol, std::string_view label, std::string_view snippet, int32_t type, uint32_t flags)
{
    const auto [labelOffset, labelLength] { addString (label) };
    const auto [snippetOffset, snippetLength] { addString (snippet) };
    CompletionRecord record {};

    record.scope = scopeSymbol;
    record.symbol = symbol;
    record.labelOffset = labelOffset;
    record.labelLength = labelLength;
    record.snippetOffset = snippetOffset;
    record.snippetLength = snippetLength;
    record.type = type;
    record.flags = flags;

    files.at (fileIndex).completions.add (record);
}

void SymbolDocument::Builder::addBase (int fileIndex, int64_t derivedSymbol, int64_t baseSymbol)
{
    BaseEdge edge {};

    edge.derivedSymbol = derivedSymbol;
    edge.baseSymbol = baseSymbol;

    files.at (fileIndex).bases.add (edge);
}

void SymbolDocument::Builder::addFixIt (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, std::string_view text)
{
    const auto [textOffset, textLength] { addString (text) };
    FixItEntry entry {};

    entry.line = line;
    entry.column = column;
    entry.endLine = endLine;
    entry.endColumn = endColumn;
    entry.textOffset = textOffset;
    entry.textLength = textLength;

    files.at (fileIndex).fixIts.add (entry);
}

int SymbolDocument::Builder::addDeclaration (int fileIndex, int32_t line, int32_t column, int32_t nameLength)
{
    auto& declarations { files.at (fileIndex).declarations };
    const auto declarationIndex { declarations.size() };
    DeclarationEntry entry {};

    entry.line = line;
    entry.column = column;
    entry.nameLength = nameLength;
    declarations.add (entry);

    return declarationIndex;
}

jam::Span<const SymbolDocument::SymbolRecord> SymbolDocument::Builder::getSymbols (int fileIndex) const
{
    return files.at (fileIndex).symbols;
}

jam::Span<const SymbolDocument::SymbolRecord> SymbolDocument::Builder::getSymbols (int fileIndex, int32_t line, int32_t column) const
{
    const auto symbols { getSymbols (fileIndex) };
    const auto* last { std::partition_point (symbols.begin(), symbols.end(), [line, column] (const SymbolRecord& record)
    {
        return std::make_tuple (record.line, record.column) <= std::make_tuple (line, column);
    }) };

    if (last != symbols.begin())
    {
        const auto& candidate { *std::prev (last) };

        if (candidate.line == line and column < candidate.column + jam::Utilities::findMaximum (candidate.nameLength, 1))
        {
            const auto* first { std::partition_point (symbols.begin(), last, [&candidate] (const SymbolRecord& record)
            {
                return std::make_tuple (record.line, record.column) < std::make_tuple (candidate.line, candidate.column);
            }) };

            return { first, last };
        }
    }

    return {};
}

bool SymbolDocument::Builder::isDefinedOutside (int fileIndex, const SymbolRecord& record) const
{
    if (record.hover != jam::LanguageCallbacks::noHover)
    {
        const auto& hover { hovers.at (record.hover) };

        if (hover.pathLength > 0)
        {
            const auto entry { pathIndices.find (getString (hover.pathOffset, hover.pathLength)) };

            if (entry == pathIndices.end()) return true;

            const auto& [definitionPath, definitionFileIndex] { *entry };

            return definitionFileIndex != fileIndex;
        }
    }

    return false;
}

int64_t SymbolDocument::Builder::getNameHash (std::string_view name) noexcept
{
    return static_cast<int64_t> (jam::Wyhash::hashBytes (name.data(), name.size()));
}

void SymbolDocument::Builder::addName (int fileIndex, int symbolIndex, std::string_view name)
{
    names.add ({ getNameHash (name), fileIndex, symbolIndex });
}

void SymbolDocument::Builder::addInnerName (std::string_view name)
{
    innerNames.insert (getNameHash (name));
}

void SymbolDocument::Builder::addNamedUse (int fileIndex, std::string_view name, int32_t line, int32_t column, int32_t role, int32_t declaration)
{
    SymbolRecord use {};

    use.symbol = getNameHash (name);
    use.line = line;
    use.column = column;
    use.nameLength = static_cast<int32_t> (name.size());
    use.role = role;
    use.declaration = declaration;

    files.at (fileIndex).namedUses.add (use);
}

jam::Span<const std::tuple<int64_t, int, int>> SymbolDocument::Builder::getNames (int64_t name, int fileIndex) const
{
    const auto* first { std::partition_point (names.begin(), names.end(), [name] (const std::tuple<int64_t, int, int>& entry)
    {
        const auto& [entryName, entryFileIndex, entrySymbolIndex] { entry };

        return entryName < name;
    }) };
    const auto* last { std::partition_point (first, names.end(), [name] (const std::tuple<int64_t, int, int>& entry)
    {
        const auto& [entryName, entryFileIndex, entrySymbolIndex] { entry };

        return entryName == name;
    }) };
    const auto* fileFirst { std::partition_point (first, last, [fileIndex] (const std::tuple<int64_t, int, int>& entry)
    {
        const auto& [entryName, entryFileIndex, entrySymbolIndex] { entry };

        return entryFileIndex < fileIndex;
    }) };
    const auto* fileLast { std::partition_point (fileFirst, last, [fileIndex] (const std::tuple<int64_t, int, int>& entry)
    {
        const auto& [entryName, entryFileIndex, entrySymbolIndex] { entry };

        return entryFileIndex == fileIndex;
    }) };

    if (fileFirst != fileLast) return { fileFirst, fileLast };

    return { first, last };
}

void SymbolDocument::Builder::addNamedSymbols (int fileIndex)
{
    auto& file { files.at (fileIndex) };

    for (const auto& use : file.namedUses)
    {
        const auto declared { getNames (use.symbol, fileIndex) };
        const auto records { getSymbols (fileIndex, use.line, use.column) };
        const bool isDeclared { not records.empty() and std::any_of (declared.begin(), declared.end(), [this, &records] (const std::tuple<int64_t, int, int>& entry)
        {
            const auto& [name, declaredFileIndex, symbolIndex] { entry };

            return files.at (declaredFileIndex).symbols.at (symbolIndex).symbol == records.front().symbol;
        }) };

        if (not declared.empty() and not isDeclared and not innerNames.contains (use.symbol))
        {
            for (const auto& [name, declaredFileIndex, symbolIndex] : declared)
            {
                auto named { files.at (declaredFileIndex).symbols.at (symbolIndex) };
                named.line = use.line;
                named.column = use.column;
                named.nameLength = use.nameLength;
                named.role = use.role;
                named.declaration = use.declaration;
                file.namedSymbols.add (named);
            }

            if (not records.empty())
                file.symbols.at (static_cast<int> (std::distance (getSymbols (fileIndex).begin(), records.begin()))).symbol = file.namedSymbols.last().symbol;
        }
    }
}

void SymbolDocument::Builder::addNamedSymbols()
{
    names.sort();

    for (int fileIndex { 0 }; fileIndex < files.size(); ++fileIndex)
        addNamedSymbols (fileIndex);

    for (int fileIndex { 0 }; fileIndex < files.size(); ++fileIndex)
        if (auto& file { files.at (fileIndex) }; not file.namedSymbols.isEmpty())
        {
            for (const auto& named : file.namedSymbols)
                file.symbols.add (named);

            sortAndDeduplicate (fileIndex);
        }
}

jam::Span<const SymbolDocument::OutlineEntry> SymbolDocument::Builder::getOutlines (int fileIndex) const
{
    return files.at (fileIndex).outlines;
}

void SymbolDocument::Builder::setDeclaration (int fileIndex, int symbolIndex, int declarationIndex)
{
    files.at (fileIndex).symbols.at (symbolIndex).declaration = declarationIndex;
}

void SymbolDocument::Builder::addUses (int fileIndex)
{
    auto& file { files.at (fileIndex) };
    jam::Array<std::tuple<int, int64_t, int>> fileUses;
    fileUses.ensureStorageAllocated (file.symbols.size());

    for (int symbolIndex { 0 }; symbolIndex < file.symbols.size(); ++symbolIndex)
        if (const auto& record { file.symbols.at (symbolIndex) }; (record.role & jam::LanguageRole::declaration) == 0 and record.declaration != noDeclaration)
            fileUses.add ({ record.declaration, record.symbol, symbolIndex });

    fileUses.sort();

    for (const auto& [declarationIndex, symbol, symbolIndex] : fileUses)
    {
        auto& declaration { file.declarations.at (declarationIndex) };

        if (declaration.usesCount > 0 and uses.last() == symbol)
        {
            file.symbols.at (symbolIndex).declaration = noDeclaration;
        }
        else
        {
            if (declaration.usesCount == 0)
                declaration.usesStart = static_cast<uint32_t> (uses.size());

            uses.add (symbol);
            ++declaration.usesCount;
        }
    }
}

int SymbolDocument::Builder::getNumFiles() const noexcept
{
    return files.size();
}

std::string_view SymbolDocument::Builder::getPath (int fileIndex) const
{
    const auto& file { files.at (fileIndex) };

    return getString (file.pathOffset, file.pathLength);
}

void SymbolDocument::Builder::setPath (int fileIndex, std::string_view path)
{
    auto& file { files.at (fileIndex) };
    const auto oldPath { getString (file.pathOffset, file.pathLength) };

    if (oldPath.compare (path) != 0)
    {
        pathIndices.erase (oldPath);
        const auto [pathOffset, pathLength] { addString (path) };

        file.pathOffset = pathOffset;
        file.pathLength = pathLength;
        pathIndices.set (jam::String { path }, fileIndex);
    }
}

void SymbolDocument::Builder::sortAndDeduplicate()
{
    for (int fileIndex { 0 }; fileIndex < files.size(); ++fileIndex)
        sortAndDeduplicate (fileIndex);
}

void SymbolDocument::Builder::sortAndDeduplicate (int fileIndex)
{
    auto& file { files.at (fileIndex) };

    std::stable_sort (file.symbols.begin(), file.symbols.end(), [] (const SymbolRecord& left, const SymbolRecord& right)
    {
        return std::make_tuple (left.line, left.column, right.nameLength) < std::make_tuple (right.line, right.column, left.nameLength);
    });
    removeDuplicateRecords (file.symbols);

    sortOutlineEntries (file.outlines);

    removeDuplicateEntries (file.inlayHints, [this] (const InlayHintEntry& entry)
    {
        return std::make_tuple (entry.line, entry.column, getString (entry.labelOffset, entry.labelLength));
    });

    removeDuplicateEntries (file.fixIts, [this] (const FixItEntry& entry)
    {
        return std::make_tuple (entry.line, entry.column, entry.endLine, entry.endColumn, getString (entry.textOffset, entry.textLength));
    });

    removeDuplicateEntries (file.bases, [] (const BaseEdge& entry)
    {
        return std::make_tuple (entry.derivedSymbol, entry.baseSymbol);
    });
}

std::pair<uint32_t, uint32_t> SymbolDocument::Builder::addString (std::string_view text)
{
    if (not text.empty())
    {
        if (const auto stored { stringIndices.find (text) }; stored != stringIndices.end())
        {
            const auto& [key, range] { *stored };
            jam::Utilities::ignoreUnused (key);
            return range;
        }

        const auto offset { static_cast<uint32_t> (stringPool.size()) };
        const auto length { static_cast<uint32_t> (text.size()) };

        stringPool.append (text);
        stringIndices.try_emplace (jam::String { text }, std::make_pair (offset, length));

        return { offset, length };
    }

    return { 0u, 0u };
}

std::pair<uint32_t, uint32_t> SymbolDocument::Builder::addHoverString (std::string_view text)
{
    static constexpr uint32_t hoverBlockSize { 32768u };

    if (not text.empty())
    {
        if (const auto stored { hoverStringIndices.find (text) }; stored != hoverStringIndices.end())
        {
            const auto& [key, range] { *stored };
            jam::Utilities::ignoreUnused (key);
            return range;
        }

        const auto offset { static_cast<uint32_t> (hoverPool.size()) };
        const auto length { static_cast<uint32_t> (text.size()) };

        if (hoverRanges.isEmpty())
        {
            hoverRanges.add ({ offset, 0u });
        }
        else
        {
            const auto& [uncompressedOffset, uncompressedLength] { hoverRanges.last() };
            jam::Utilities::ignoreUnused (uncompressedOffset);

            if (uncompressedLength > 0u and static_cast<uint64_t> (uncompressedLength) + length > hoverBlockSize)
                hoverRanges.add ({ offset, 0u });
        }

        auto& [uncompressedOffset, uncompressedLength] { hoverRanges.last() };
        jam::Utilities::ignoreUnused (uncompressedOffset);

        hoverPool.append (text);
        uncompressedLength += length;
        hoverStringIndices.try_emplace (jam::String { text }, std::make_pair (offset, length));

        return { offset, length };
    }

    return { 0u, 0u };
}

std::string_view SymbolDocument::Builder::getString (uint32_t offset, uint32_t length) const noexcept
{
    return std::string_view { stringPool.data() + offset, length };
}

jam::MemoryBlock SymbolDocument::Builder::serialize (int64_t hash, int64_t languageHash, int family, Tier tier) const
{
    static constexpr int hoverCompressionLevel { 1 };

    Header header {};
    const std::string_view version { ProjectInfo::versionString };
    jam::Array<HoverBlockEntry> hoverBlocks;
    jam::MemoryBlock hoverData;

    for (const auto& [uncompressedOffset, uncompressedLength] : hoverRanges)
    {
        const jam::Span<const uint8_t> chunk { reinterpret_cast<const uint8_t*> (hoverPool.data()) + uncompressedOffset, uncompressedLength };
        const auto compressed (jam::Codec::Deflate::compress (chunk, jam::Codec::Deflate::Format::zlib, hoverCompressionLevel));
        HoverBlockEntry block {};

        block.uncompressedOffset = uncompressedOffset;
        block.uncompressedLength = uncompressedLength;
        block.compressedOffset = static_cast<uint32_t> (hoverData.getSize());
        block.compressedLength = static_cast<uint32_t> (compressed.getSize());
        hoverData.append (compressed.getData(), compressed.getSize());
        hoverBlocks.add (block);
    }

    header.magic = fileMagic;
    header.formatVersion = currentFormatVersion;
    header.hash = hash;
    header.languageHash = languageHash;
    header.family = family;
    header.tier = static_cast<uint32_t> (tier);
    header.filesCount = static_cast<uint32_t> (files.size());
    header.hoversCount = static_cast<uint32_t> (hovers.size());
    header.typeSymbolsCount = static_cast<uint32_t> (typeSymbols.size());
    header.usesCount = static_cast<uint32_t> (uses.size());
    header.hoverBlocksCount = static_cast<uint32_t> (hoverBlocks.size());

    for (const auto& file : files)
    {
        header.symbolsCount += static_cast<uint32_t> (file.symbols.size());
        header.completionsCount += static_cast<uint32_t> (file.completions.size());
        header.basesCount += static_cast<uint32_t> (file.bases.size());
        header.inlayHintsCount += static_cast<uint32_t> (file.inlayHints.size());
        header.diagnosticsCount += static_cast<uint32_t> (file.diagnostics.size());
        header.outlinesCount += static_cast<uint32_t> (file.outlines.size());
        header.fixItsCount += static_cast<uint32_t> (file.fixIts.size());
        header.declarationsCount += static_cast<uint32_t> (file.declarations.size());
    }

    uint64_t cursor { alignOffset<Header> (0, 1, sectionAlignment) };

    header.filesOffset = cursor;
    cursor = alignOffset<FileEntry> (cursor, header.filesCount, sectionAlignment);

    header.symbolsOffset = cursor;
    cursor = alignOffset<SymbolRecord> (cursor, header.symbolsCount, sectionAlignment);

    header.typeSymbolsOffset = cursor;
    cursor = alignOffset<int64_t> (cursor, header.typeSymbolsCount, sectionAlignment);

    header.completionsOffset = cursor;
    cursor = alignOffset<CompletionRecord> (cursor, header.completionsCount, sectionAlignment);

    header.basesOffset = cursor;
    cursor = alignOffset<BaseEdge> (cursor, header.basesCount, sectionAlignment);

    header.hoversOffset = cursor;
    cursor = alignOffset<HoverEntry> (cursor, header.hoversCount, sectionAlignment);

    header.inlayHintsOffset = cursor;
    cursor = alignOffset<InlayHintEntry> (cursor, header.inlayHintsCount, sectionAlignment);

    header.diagnosticsOffset = cursor;
    cursor = alignOffset<DiagnosticEntry> (cursor, header.diagnosticsCount, sectionAlignment);

    header.outlinesOffset = cursor;
    cursor = alignOffset<OutlineEntry> (cursor, header.outlinesCount, sectionAlignment);

    header.fixItsOffset = cursor;
    cursor = alignOffset<FixItEntry> (cursor, header.fixItsCount, sectionAlignment);

    header.declarationsOffset = cursor;
    cursor = alignOffset<DeclarationEntry> (cursor, header.declarationsCount, sectionAlignment);

    header.usesOffset = cursor;
    cursor = alignOffset<int64_t> (cursor, header.usesCount, sectionAlignment);

    header.stringPoolOffset = cursor;
    header.versionOffset = static_cast<uint32_t> (stringPool.size());
    header.versionLength = static_cast<uint32_t> (version.size());
    header.stringPoolSize = static_cast<uint64_t> (stringPool.size() + version.size());

    const uint64_t afterStringPool { alignOffset<uint8_t> (header.stringPoolOffset + header.stringPoolSize, 0u, sectionAlignment) };

    header.hoverBlocksOffset = afterStringPool;
    cursor = alignOffset<HoverBlockEntry> (afterStringPool, header.hoverBlocksCount, sectionAlignment);
    header.hoverDataOffset = cursor;
    header.hoverDataSize = static_cast<uint64_t> (hoverData.getSize());
    header.totalBytes = header.hoverDataOffset + header.hoverDataSize;

    jam::MemoryBlock bytes { static_cast<size_t> (header.totalBytes), true };
    auto* destination { static_cast<uint8_t*> (bytes.getData()) };

    std::memcpy (destination, &header, sizeof (Header));

    uint64_t fileWriteOffset { header.filesOffset };

    uint32_t symbolsCursor { 0 };
    uint32_t completionsCursor { 0 };
    uint32_t basesCursor { 0 };
    uint32_t inlayHintsCursor { 0 };
    uint32_t diagnosticsCursor { 0 };
    uint32_t outlinesCursor { 0 };
    uint32_t fixItsCursor { 0 };
    uint32_t declarationsCursor { 0 };

    for (const auto& file : files)
    {
        FileEntry entry {};

        entry.pathOffset = file.pathOffset;
        entry.pathLength = file.pathLength;
        entry.symbolsStart = symbolsCursor;
        entry.symbolsCount = static_cast<uint32_t> (file.symbols.size());
        entry.completionsStart = completionsCursor;
        entry.completionsCount = static_cast<uint32_t> (file.completions.size());
        entry.basesStart = basesCursor;
        entry.basesCount = static_cast<uint32_t> (file.bases.size());
        entry.inlayHintsStart = inlayHintsCursor;
        entry.inlayHintsCount = static_cast<uint32_t> (file.inlayHints.size());
        entry.diagnosticsStart = diagnosticsCursor;
        entry.diagnosticsCount = static_cast<uint32_t> (file.diagnostics.size());
        entry.outlinesStart = outlinesCursor;
        entry.outlinesCount = static_cast<uint32_t> (file.outlines.size());
        entry.fixItsStart = fixItsCursor;
        entry.fixItsCount = static_cast<uint32_t> (file.fixIts.size());
        entry.declarationsStart = declarationsCursor;
        entry.declarationsCount = static_cast<uint32_t> (file.declarations.size());

        std::memcpy (destination + fileWriteOffset, &entry, sizeof (FileEntry));
        fileWriteOffset += sizeof (FileEntry);

        symbolsCursor += copyArray (destination, header.symbolsOffset, symbolsCursor, file.symbols);
        completionsCursor += copyArray (destination, header.completionsOffset, completionsCursor, file.completions);
        basesCursor += copyArray (destination, header.basesOffset, basesCursor, file.bases);
        inlayHintsCursor += copyArray (destination, header.inlayHintsOffset, inlayHintsCursor, file.inlayHints);
        diagnosticsCursor += copyArray (destination, header.diagnosticsOffset, diagnosticsCursor, file.diagnostics);
        outlinesCursor += copyArray (destination, header.outlinesOffset, outlinesCursor, file.outlines);
        fixItsCursor += copyArray (destination, header.fixItsOffset, fixItsCursor, file.fixIts);
        declarationsCursor += copyArray (destination, header.declarationsOffset, declarationsCursor, file.declarations);
    }

    copyArray (destination, header.hoversOffset, 0, hovers);
    copyArray (destination, header.typeSymbolsOffset, 0, typeSymbols);
    copyArray (destination, header.usesOffset, 0, uses);

    if (not stringPool.isEmpty())
        std::memcpy (destination + header.stringPoolOffset, stringPool.data(), stringPool.size());

    if (not version.empty())
        std::memcpy (destination + header.stringPoolOffset + header.versionOffset, version.data(), version.size());

    copyArray (destination, header.hoverBlocksOffset, 0, hoverBlocks);

    if (hoverData.getSize() > 0)
        std::memcpy (destination + header.hoverDataOffset, hoverData.getData(), hoverData.getSize());

    return bytes;
}

jam::Result SymbolDocument::Builder::writeSwapFile (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family, Tier tier) const
{
    const auto bytes (serialize (hash, languageHash, family, tier));
    jam::FileOutputStream stream { swapFile };

    if (stream.openedOk())
    {
        stream.write (bytes.getData(), bytes.getSize());
        stream.flush();
    }

    const auto status { stream.getStatus() };

    return status.wasOk() ? status
                          : jam::Result::fail (jam::String { text::Diagnostics::failSwapWrite } + Id::diagnosticSeparator + swapFile.getFullPathName() + Id::diagnosticSeparator + status.getErrorMessage());
}

std::unique_ptr<SymbolDocument> SymbolDocument::Builder::buildInMemory (int64_t hash, int64_t languageHash, int family, Tier tier) const
{
    return std::make_unique<SymbolDocument> (Access {}, serialize (hash, languageHash, family, tier));
}

SymbolDocument::SymbolDocument (Access, std::unique_ptr<jam::MemoryMappedFile> mappedFile)
    : mapped { std::move (mappedFile) },
      base { static_cast<const uint8_t*> (mapped->getData()) }
{
}

SymbolDocument::SymbolDocument (Access, jam::MemoryBlock ownedBlock)
    : owned { std::move (ownedBlock) },
      base { static_cast<const uint8_t*> (owned.getData()) }
{
}

SymbolDocument::SymbolDocument (Access, std::shared_ptr<const jam::MemoryBlock> ownedBlock)
    : sharedBytes { std::move (ownedBlock) },
      base { static_cast<const uint8_t*> (sharedBytes->getData()) }
{
}

bool SymbolDocument::isValidBuffer (const uint8_t* data, size_t size, int64_t hash, int64_t languageHash, int family) noexcept
{
    if (data == nullptr or size < sizeof (Header))
        return false;

    Header header {};
    std::memcpy (&header, data, sizeof (Header));

    if (header.magic != fileMagic
        or header.formatVersion != currentFormatVersion
        or header.totalBytes != static_cast<uint64_t> (size)
        or header.hash != hash
        or header.languageHash != languageHash
        or header.family != family
        or header.tier > static_cast<uint32_t> (Tier::semantic))
        return false;

    const auto totalBytes { header.totalBytes };

    if (header.filesPadding != 0
        or header.symbolsPadding != 0
        or header.typeSymbolsPadding != 0
        or header.completionsPadding != 0
        or header.basesPadding != 0
        or header.hoversPadding != 0
        or header.inlayHintsPadding != 0
        or header.diagnosticsPadding != 0
        or header.outlinesPadding != 0
        or header.fixItsPadding != 0
        or header.declarationsPadding != 0
        or header.usesPadding != 0
        or header.hoverBlocksPadding != 0
        or not isSectionValid<FileEntry> (header.filesOffset, header.filesCount, totalBytes)
        or not isSectionValid<SymbolRecord> (header.symbolsOffset, header.symbolsCount, totalBytes)
        or not isSectionValid<int64_t> (header.typeSymbolsOffset, header.typeSymbolsCount, totalBytes)
        or not isSectionValid<CompletionRecord> (header.completionsOffset, header.completionsCount, totalBytes)
        or not isSectionValid<BaseEdge> (header.basesOffset, header.basesCount, totalBytes)
        or not isSectionValid<HoverEntry> (header.hoversOffset, header.hoversCount, totalBytes)
        or not isSectionValid<InlayHintEntry> (header.inlayHintsOffset, header.inlayHintsCount, totalBytes)
        or not isSectionValid<DiagnosticEntry> (header.diagnosticsOffset, header.diagnosticsCount, totalBytes)
        or not isSectionValid<OutlineEntry> (header.outlinesOffset, header.outlinesCount, totalBytes)
        or not isSectionValid<FixItEntry> (header.fixItsOffset, header.fixItsCount, totalBytes)
        or not isSectionValid<DeclarationEntry> (header.declarationsOffset, header.declarationsCount, totalBytes)
        or not isSectionValid<int64_t> (header.usesOffset, header.usesCount, totalBytes)
        or header.stringPoolOffset > totalBytes
        or header.stringPoolSize > totalBytes - header.stringPoolOffset
        or not isSectionValid<HoverBlockEntry> (header.hoverBlocksOffset, header.hoverBlocksCount, totalBytes)
        or header.hoverDataOffset > totalBytes
        or header.hoverDataSize > totalBytes - header.hoverDataOffset)
        return false;

    if (not isRangeValid (header.versionOffset, header.versionLength, header.stringPoolSize))
        return false;

    // The mapped file is raw bytes. The section checks above prove the bounds and the alignment of each table,
    // and the static_asserts at the top of this file prove that each record is trivially copyable.
    const std::string_view storedVersion { reinterpret_cast<const char*> (data + header.stringPoolOffset + header.versionOffset), header.versionLength };

    if (storedVersion.compare (ProjectInfo::versionString) != 0)
        return false;

    const jam::Span<const FileEntry> files { reinterpret_cast<const FileEntry*> (data + header.filesOffset), static_cast<size_t> (header.filesCount) };
    const jam::Span<const SymbolRecord> symbols { reinterpret_cast<const SymbolRecord*> (data + header.symbolsOffset), static_cast<size_t> (header.symbolsCount) };
    const jam::Span<const CompletionRecord> completions { reinterpret_cast<const CompletionRecord*> (data + header.completionsOffset), static_cast<size_t> (header.completionsCount) };
    const jam::Span<const HoverEntry> hovers { reinterpret_cast<const HoverEntry*> (data + header.hoversOffset), static_cast<size_t> (header.hoversCount) };
    const jam::Span<const InlayHintEntry> inlayHints { reinterpret_cast<const InlayHintEntry*> (data + header.inlayHintsOffset), static_cast<size_t> (header.inlayHintsCount) };
    const jam::Span<const DiagnosticEntry> diagnostics { reinterpret_cast<const DiagnosticEntry*> (data + header.diagnosticsOffset), static_cast<size_t> (header.diagnosticsCount) };
    const jam::Span<const FixItEntry> fixIts { reinterpret_cast<const FixItEntry*> (data + header.fixItsOffset), static_cast<size_t> (header.fixItsCount) };
    const jam::Span<const OutlineEntry> outlines { reinterpret_cast<const OutlineEntry*> (data + header.outlinesOffset), static_cast<size_t> (header.outlinesCount) };
    const jam::Span<const DeclarationEntry> declarations { reinterpret_cast<const DeclarationEntry*> (data + header.declarationsOffset), static_cast<size_t> (header.declarationsCount) };
    const jam::Span<const HoverBlockEntry> hoverBlocks { reinterpret_cast<const HoverBlockEntry*> (data + header.hoverBlocksOffset), static_cast<size_t> (header.hoverBlocksCount) };

    for (const auto& file : files)
    {
        if (not isRangeValid (file.pathOffset, file.pathLength, header.stringPoolSize)
            or not isRangeValid (file.symbolsStart, file.symbolsCount, header.symbolsCount)
            or not isRangeValid (file.completionsStart, file.completionsCount, header.completionsCount)
            or not isRangeValid (file.basesStart, file.basesCount, header.basesCount)
            or not isRangeValid (file.inlayHintsStart, file.inlayHintsCount, header.inlayHintsCount)
            or not isRangeValid (file.diagnosticsStart, file.diagnosticsCount, header.diagnosticsCount)
            or not isRangeValid (file.outlinesStart, file.outlinesCount, header.outlinesCount)
            or not isRangeValid (file.fixItsStart, file.fixItsCount, header.fixItsCount)
            or not isRangeValid (file.declarationsStart, file.declarationsCount, header.declarationsCount))
            return false;

        for (uint32_t symbolOffset { 0 }; symbolOffset < file.symbolsCount; ++symbolOffset)
        {
            const auto& record { symbols.at (file.symbolsStart + symbolOffset) };

            if (not isRangeValid (record.typeSymbolsStart, record.typeSymbolsCount, header.typeSymbolsCount) or not isPositionValid (record.line, record.column))
                return false;

            if (record.hover != jam::LanguageCallbacks::noHover and (record.hover < 0 or static_cast<uint32_t> (record.hover) >= header.hoversCount))
                return false;

            if (record.declaration != noDeclaration and (record.declaration < 0 or static_cast<uint32_t> (record.declaration) >= file.declarationsCount))
                return false;
        }

        for (uint32_t outlineOffset { 0 }; outlineOffset < file.outlinesCount; ++outlineOffset)
        {
            const auto& outline { outlines.at (file.outlinesStart + outlineOffset) };

            if (not isPositionValid (outline.line, outline.column) or not isPositionValid (outline.endLine, outline.endColumn))
                return false;

            if (outline.parent != noParent and (outline.parent < 0 or static_cast<uint32_t> (outline.parent) >= outlineOffset))
                return false;
        }
    }

    for (const auto& completion : completions)
        if (not isRangeValid (completion.labelOffset, completion.labelLength, header.stringPoolSize)
            or not isRangeValid (completion.snippetOffset, completion.snippetLength, header.stringPoolSize))
            return false;

    uint64_t expectedUncompressedOffset { 0 };

    for (const auto& block : hoverBlocks)
    {
        if (block.uncompressedOffset != expectedUncompressedOffset
            or block.uncompressedLength == 0u
            or not isRangeValid (block.compressedOffset, block.compressedLength, header.hoverDataSize)
            or expectedUncompressedOffset + block.uncompressedLength > std::numeric_limits<uint32_t>::max())
            return false;

        expectedUncompressedOffset += block.uncompressedLength;
    }

    for (const auto& hover : hovers)
    {
        if (not isRangeValid (hover.pathOffset, hover.pathLength, header.stringPoolSize)
            or (hover.pathLength > 0 and (not isPositionValid (hover.line, hover.column) or not isPositionValid (hover.endLine, hover.endColumn))))
            return false;

        if (hover.hoverLength > 0u)
        {
            if (hoverBlocks.empty())
                return false;

            const auto* after { std::partition_point (hoverBlocks.begin(), hoverBlocks.end(), [&hover] (const HoverBlockEntry& block)
            {
                return block.uncompressedOffset <= hover.hoverOffset;
            }) };

            if (after == hoverBlocks.begin())
                return false;

            const auto& block { *std::prev (after) };

            if (static_cast<uint64_t> (hover.hoverOffset - block.uncompressedOffset) + static_cast<uint64_t> (hover.hoverLength) > static_cast<uint64_t> (block.uncompressedLength))
                return false;
        }
    }

    for (const auto& inlayHint : inlayHints)
        if (not isRangeValid (inlayHint.labelOffset, inlayHint.labelLength, header.stringPoolSize) or not isPositionValid (inlayHint.line, inlayHint.column))
            return false;

    for (const auto& diagnostic : diagnostics)
        if (not isRangeValid (diagnostic.messageOffset, diagnostic.messageLength, header.stringPoolSize) or not isPositionValid (diagnostic.line, diagnostic.column) or not isPositionValid (diagnostic.endLine, diagnostic.endColumn))
            return false;

    for (const auto& fixIt : fixIts)
        if (not isRangeValid (fixIt.textOffset, fixIt.textLength, header.stringPoolSize) or not isPositionValid (fixIt.line, fixIt.column) or not isPositionValid (fixIt.endLine, fixIt.endColumn))
            return false;

    for (const auto& declaration : declarations)
        if (not isRangeValid (declaration.usesStart, declaration.usesCount, header.usesCount) or not isPositionValid (declaration.line, declaration.column))
            return false;

    return true;
}

std::unique_ptr<SymbolDocument> SymbolDocument::open (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family)
{
    auto mapped { std::make_unique<jam::MemoryMappedFile> (swapFile, jam::MemoryMappedFile::AccessMode::readOnly) };

    if (mapped->isValid()
        and isValidBuffer (static_cast<const uint8_t*> (mapped->getData()), mapped->getSize(), hash, languageHash, family))
        return std::make_unique<SymbolDocument> (Access {}, std::move (mapped));

    return nullptr;
}

std::unique_ptr<SymbolDocument> SymbolDocument::read (std::shared_ptr<const jam::MemoryBlock> ownedBlock, int64_t hash, int64_t languageHash, int family)
{
    if (ownedBlock != nullptr and isValidBuffer (static_cast<const uint8_t*> (ownedBlock->getData()), ownedBlock->getSize(), hash, languageHash, family))
        return std::make_unique<SymbolDocument> (Access {}, std::move (ownedBlock));

    return nullptr;
}

bool SymbolDocument::isCurrentFormatVersion (const jam::File& swapFile) noexcept
{
    jam::FileInputStream stream { swapFile };

    if (stream.openedOk())
    {
        Header header {};

        if (stream.read (&header, static_cast<int> (sizeof (Header))) == static_cast<int> (sizeof (Header)))
            return header.magic == fileMagic and header.formatVersion == currentFormatVersion;
    }

    return false;
}

const SymbolDocument::Header& SymbolDocument::getHeader() const noexcept
{
    return *reinterpret_cast<const Header*> (base);
}

int64_t SymbolDocument::getHash() const noexcept
{
    return getHeader().hash;
}

SymbolDocument::Tier SymbolDocument::getTier() const noexcept
{
    return static_cast<Tier> (getHeader().tier);
}

jam::Span<const SymbolDocument::FileEntry> SymbolDocument::getFiles() const noexcept
{
    const auto& header { getHeader() };

    return getTable<FileEntry> (header.filesOffset, 0, header.filesCount);
}

jam::Span<const SymbolDocument::SymbolRecord> SymbolDocument::getSymbols (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<SymbolRecord> (header.symbolsOffset, file.symbolsStart, file.symbolsCount);
}

jam::Span<const int64_t> SymbolDocument::getTypeSymbols (const SymbolRecord& record) const noexcept
{
    const auto& header { getHeader() };

    return getTable<int64_t> (header.typeSymbolsOffset, record.typeSymbolsStart, record.typeSymbolsCount);
}

jam::Span<const SymbolDocument::CompletionRecord> SymbolDocument::getCompletions (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<CompletionRecord> (header.completionsOffset, file.completionsStart, file.completionsCount);
}

jam::Span<const SymbolDocument::BaseEdge> SymbolDocument::getBases (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<BaseEdge> (header.basesOffset, file.basesStart, file.basesCount);
}

jam::Span<const SymbolDocument::HoverEntry> SymbolDocument::getHovers() const noexcept
{
    const auto& header { getHeader() };

    return getTable<HoverEntry> (header.hoversOffset, 0, header.hoversCount);
}

jam::Span<const SymbolDocument::InlayHintEntry> SymbolDocument::getInlayHints (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<InlayHintEntry> (header.inlayHintsOffset, file.inlayHintsStart, file.inlayHintsCount);
}

jam::Span<const SymbolDocument::DiagnosticEntry> SymbolDocument::getDiagnostics (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<DiagnosticEntry> (header.diagnosticsOffset, file.diagnosticsStart, file.diagnosticsCount);
}

jam::Span<const SymbolDocument::OutlineEntry> SymbolDocument::getOutlines (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<OutlineEntry> (header.outlinesOffset, file.outlinesStart, file.outlinesCount);
}

jam::Span<const SymbolDocument::FixItEntry> SymbolDocument::getFixIts (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<FixItEntry> (header.fixItsOffset, file.fixItsStart, file.fixItsCount);
}

jam::Span<const SymbolDocument::DeclarationEntry> SymbolDocument::getDeclarations (const FileEntry& file) const noexcept
{
    const auto& header { getHeader() };

    return getTable<DeclarationEntry> (header.declarationsOffset, file.declarationsStart, file.declarationsCount);
}

jam::Span<const int64_t> SymbolDocument::getUses (const DeclarationEntry& declaration) const noexcept
{
    const auto& header { getHeader() };

    return getTable<int64_t> (header.usesOffset, declaration.usesStart, declaration.usesCount);
}

std::string_view SymbolDocument::getString (uint32_t offset, uint32_t length) const noexcept
{
    const auto& header { getHeader() };

    return std::string_view { reinterpret_cast<const char*> (base + header.stringPoolOffset + offset), length };
}

jam::String SymbolDocument::getHoverText (const HoverEntry& hover) const
{
    if (hover.hoverLength > 0u)
    {
        const auto& header { getHeader() };
        const auto hoverBlocks { getTable<HoverBlockEntry> (header.hoverBlocksOffset, 0, header.hoverBlocksCount) };
        const auto* after { std::partition_point (hoverBlocks.begin(), hoverBlocks.end(), [&hover] (const HoverBlockEntry& block)
        {
            return block.uncompressedOffset <= hover.hoverOffset;
        }) };
        const auto& block { *std::prev (after) };
        const jam::Span<const uint8_t> packed { base + header.hoverDataOffset + block.compressedOffset, static_cast<size_t> (block.compressedLength) };
        const auto [unpacked, result] { jam::Codec::Deflate::decompress (packed, jam::Codec::Deflate::Format::zlib, static_cast<size_t> (block.uncompressedLength)) };

        EXPECT (result.wasOk() and unpacked.getSize() == static_cast<size_t> (block.uncompressedLength));
        return jam::String { std::string_view { static_cast<const char*> (unpacked.getData()) + (hover.hoverOffset - block.uncompressedOffset), static_cast<size_t> (hover.hoverLength) } };
    }

    return jam::String {};
}
