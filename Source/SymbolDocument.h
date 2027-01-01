/**
 * @file SymbolDocument.h
 * @brief The symbols of one translation unit, in a file format that needs no parse.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"

/**
 * @class SymbolDocument
 * @brief Gives the symbols of one translation unit at the speed of a read-only memory map.
 *
 * The daemon of a large project holds millions of records and must answer soon after startup. The `.symbols` file on
 * disk therefore uses the exact in-memory table layout. `open()` maps the file read-only on every platform, copies no
 * records, and lets the OS page in only the blocks that a query touches.
 *
 * The buffer starts with `Header`, followed by aligned flat tables, a deduplicated UTF-8 `stringPool`, and
 * zlib-compressed hover blocks (`HoverBlockEntry` + `hoverData`):
 * - Per-file tables (`SymbolRecord`, `CompletionRecord`, `BaseEdge`, `InlayHintEntry`, `DiagnosticEntry`, `OutlineEntry`,
 *   `FixItEntry`, `DeclarationEntry`) group each file's records contiguously through `FileEntry`.
 * - Document-wide tables (`typeSymbols`, `uses`, `hovers`, `hoverBlocks`) deduplicate shared data across all files in
 *   the unit. `getString()` returns zero-copy views into `stringPool`, while `getHoverText()` inflates one 32 KiB
 *   hover block on demand.
 *
 * `open()` validates the complete buffer once with `isValidBuffer()`. Every reader afterward trusts the validated
 * offsets without bounds branches. A `SymbolDocument` never changes after creation. Build one with `Builder`.
 *
 * @code{.cpp}
 * if (const auto symbols { SymbolDocument::open (swapFile, hash, languageHash, family) }; symbols != nullptr)
 *     for (const auto& file : symbols->getFiles())
 *         for (const auto& record : symbols->getSymbols (file))
 *             printRecord (symbols->getString (file.pathOffset, file.pathLength), record.line, record.column);
 * @endcode
 *
 * @see Index, Builder
 */
class SymbolDocument
{
public:
    /** @brief Symbol number of the global scope, which has no symbol of its own. */
    static constexpr int64_t noSymbol { 0 };

    /** @brief Parent index of an outline entry at the top level. */
    static constexpr int noParent { -1 };
    /** @brief Declaration index of a record that names no declaration entry. */
    static constexpr int noDeclaration { -1 };
    /** @brief Bit in `CompletionRecord::flags` marking a private member hidden from derived-class completion scopes. */
    static constexpr uint32_t privateCompletionFlag { 1 };

    /**
     * @enum Tier
     * @brief States where the records come from, so that better data can replace weaker data and not the reverse.
     */
    enum class Tier : uint32_t
    {
        /** @brief No records. */
        none = 0,
        /** @brief Records from the text alone. They exist soon after the parse, but a name can match the wrong declaration. */
        syntactic = 1,
        /** @brief Final records: from the compiler with types and overloads, or from a built-in language, whose text holds everything. */
        semantic = 2
    };

    /**
     * @struct Header
     * @brief Identifies the buffer, and gives the place of each table.
     *
     * The stamps state the inputs: the text, the language library and the version of ling. A file with other stamps is
     * old, and `open()` rejects it. The padding fields are explicit, so that the file holds no undefined bytes and the
     * same input gives the same file.
     */
    struct Header
    {
        uint32_t magic { 0 };///< Magic tag identifying a SymbolDocument buffer (fileMagic).
        uint32_t formatVersion { 0 };///< Binary layout version (currentFormatVersion).
        uint64_t totalBytes { 0 };///< Expected total byte size of the serialized buffer.
        int64_t hash { 0 };///< Content hash of the translation unit inputs.
        int64_t languageHash { 0 };///< Content hash of the language library that produced the index.
        int32_t family { 0 };///< Language family identifier of the translation unit.
        uint32_t versionOffset { 0 };///< Byte offset of the producer version string in the string pool.
        uint32_t versionLength { 0 };///< Byte length of the producer version string.
        uint32_t tier { 0 };///< Provenance tier of the serialized index (Tier).
        uint64_t filesOffset { 0 };///< Byte offset of the FileEntry table.
        uint32_t filesCount { 0 };///< Total number of FileEntry records.
        uint32_t filesPadding { 0 };///< Alignment padding for filesCount.
        uint64_t symbolsOffset { 0 };///< Byte offset of the SymbolRecord table.
        uint32_t symbolsCount { 0 };///< Total number of SymbolRecord entries.
        uint32_t symbolsPadding { 0 };///< Alignment padding for symbolsCount.
        uint64_t typeSymbolsOffset { 0 };///< Byte offset of the int64_t type-symbol array.
        uint32_t typeSymbolsCount { 0 };///< Total number of int64_t type-symbol entries.
        uint32_t typeSymbolsPadding { 0 };///< Alignment padding for typeSymbolsCount.
        uint64_t completionsOffset { 0 };///< Byte offset of the CompletionRecord table.
        uint32_t completionsCount { 0 };///< Total number of CompletionRecord entries.
        uint32_t completionsPadding { 0 };///< Alignment padding for completionsCount.
        uint64_t basesOffset { 0 };///< Byte offset of the BaseEdge table.
        uint32_t basesCount { 0 };///< Total number of BaseEdge entries.
        uint32_t basesPadding { 0 };///< Alignment padding for basesCount.
        uint64_t hoversOffset { 0 };///< Byte offset of the document-wide deduplicated HoverEntry table.
        uint32_t hoversCount { 0 };///< Total number of deduplicated HoverEntry records in the unit.
        uint32_t hoversPadding { 0 };///< Alignment padding for hoversCount.
        uint64_t inlayHintsOffset { 0 };///< Byte offset of the InlayHintEntry table.
        uint32_t inlayHintsCount { 0 };///< Total number of InlayHintEntry records.
        uint32_t inlayHintsPadding { 0 };///< Alignment padding for inlayHintsCount.
        uint64_t diagnosticsOffset { 0 };///< Byte offset of the DiagnosticEntry table.
        uint32_t diagnosticsCount { 0 };///< Total number of DiagnosticEntry records.
        uint32_t diagnosticsPadding { 0 };///< Alignment padding for diagnosticsCount.
        uint64_t outlinesOffset { 0 };///< Byte offset of the OutlineEntry table.
        uint32_t outlinesCount { 0 };///< Total number of OutlineEntry records.
        uint32_t outlinesPadding { 0 };///< Alignment padding for outlinesCount.
        uint64_t fixItsOffset { 0 };///< Byte offset of the FixItEntry table.
        uint32_t fixItsCount { 0 };///< Total number of FixItEntry records.
        uint32_t fixItsPadding { 0 };///< Alignment padding for fixItsCount.
        uint64_t declarationsOffset { 0 };///< Byte offset of the DeclarationEntry table.
        uint32_t declarationsCount { 0 };///< Total number of DeclarationEntry records.
        uint32_t declarationsPadding { 0 };///< Alignment padding for declarationsCount.
        uint64_t usesOffset { 0 };///< Byte offset of the table with the symbols that the declarations use.
        uint32_t usesCount { 0 };///< Total number of entries in the uses table.
        uint32_t usesPadding { 0 };///< Alignment padding for usesCount.
        uint64_t stringPoolOffset { 0 };///< Byte offset of the deduplicated UTF-8 string pool.
        uint64_t stringPoolSize { 0 };///< Total byte size of the string pool, including the producer version suffix.
        uint64_t hoverBlocksOffset { 0 };///< Byte offset of the HoverBlockEntry directory table.
        uint32_t hoverBlocksCount { 0 };///< Number of independently compressed blocks in hoverData.
        uint32_t hoverBlocksPadding { 0 };///< Alignment padding for hoverBlocksCount.
        uint64_t hoverDataOffset { 0 };///< Byte offset of the concatenated zlib-compressed hover blocks.
        uint64_t hoverDataSize { 0 };///< Total byte size of the compressed hover data section.
    };

    /**
     * @struct FileEntry
     * @brief The part of each table that belongs to one file.
     *
     * The records of a file are next to each other, so a query about one file reads one range.
     */
    struct FileEntry
    {
        uint32_t pathOffset { 0 };///< Byte offset of the file path in the string pool.
        uint32_t pathLength { 0 };///< Byte length of the file path.
        uint32_t symbolsStart { 0 };///< Start index in the SymbolRecord table.
        uint32_t symbolsCount { 0 };///< Number of SymbolRecord entries for this file.
        uint32_t completionsStart { 0 };///< Start index in the CompletionRecord table.
        uint32_t completionsCount { 0 };///< Number of CompletionRecord entries for this file.
        uint32_t basesStart { 0 };///< Start index in the BaseEdge table.
        uint32_t basesCount { 0 };///< Number of BaseEdge records for this file.
        uint32_t inlayHintsStart { 0 };///< Start index in the InlayHintEntry table.
        uint32_t inlayHintsCount { 0 };///< Number of InlayHintEntry records for this file.
        uint32_t diagnosticsStart { 0 };///< Start index in the DiagnosticEntry table.
        uint32_t diagnosticsCount { 0 };///< Number of DiagnosticEntry records for this file.
        uint32_t outlinesStart { 0 };///< Start index in the OutlineEntry table.
        uint32_t outlinesCount { 0 };///< Number of OutlineEntry records for this file.
        uint32_t fixItsStart { 0 };///< Start index in the FixItEntry table.
        uint32_t fixItsCount { 0 };///< Number of FixItEntry records for this file.
        uint32_t declarationsStart { 0 };///< Start index in the DeclarationEntry table.
        uint32_t declarationsCount { 0 };///< Number of DeclarationEntry records for this file.
    };

    /**
     * @struct SymbolRecord
     * @brief One place in the text that names a symbol: a declaration, a definition or a use.
     *
     * The records of a file are sorted by position. Two records can have the same position, when one name stands for two
     * symbols. One symbol has at most one record at a position, and that record holds all its roles.
     *
     * `declaration` connects a use to the declaration around it, so a query about users reads no syntax tree. When a
     * declaration uses a symbol many times, only the first use holds the index. A search over the uses of a symbol
     * therefore finds each declaration one time.
     */
    struct SymbolRecord
    {
        int64_t symbol { 0 };///< Unique symbol identifier.
        int32_t line { 0 };///< 1-based source line of the occurrence.
        int32_t column { 0 };///< 1-based byte column of the occurrence.
        int32_t nameLength { 0 };///< Byte length of the symbol name at this location.
        int32_t role { 0 };///< Bitmask of jam::LanguageRole flags for this occurrence.
        int32_t type { 0 };///< Type the language reports: the library token type, or the packed symbol type of a built-in grammar.
        int32_t hover { 0 };///< Index into the document-wide HoverEntry table (getHovers()), or jam::LanguageCallbacks::noHover.
        uint32_t typeSymbolsStart { 0 };///< Start index in the type-symbols table.
        uint32_t typeSymbolsCount { 0 };///< Number of associated type symbol identifiers.
        int32_t declaration { noDeclaration };///< Index into the file's DeclarationEntry slice: the entry of a declaration itself, or the entry around a use. Can be noDeclaration.
        uint32_t padding { 0 };///< Alignment padding to 8-byte record boundary.
    };

    /**
     * @struct CompletionRecord
     * @brief One member that the editor can offer inside a scope.
     */
    struct CompletionRecord
    {
        int64_t scope { 0 };///< Enclosing scope symbol identifier, or noSymbol for global scope.
        int64_t symbol { 0 };///< Candidate symbol identifier.
        uint32_t labelOffset { 0 };///< Byte offset of the display label in the string pool.
        uint32_t labelLength { 0 };///< Byte length of the display label.
        uint32_t snippetOffset { 0 };///< Byte offset of the insert text or snippet in the string pool.
        uint32_t snippetLength { 0 };///< Byte length of the insert text or snippet.
        int32_t type { 0 };///< Completion item kind index.
        uint32_t flags { 0 };///< Bitmask of member visibility flags (such as `privateCompletionFlag`).
    };

    /**
     * @struct BaseEdge
     * @brief Records one direct inheritance edge from a derived class symbol to a base class symbol.
     *
     * `Query::completion()` walks `Index::bases` transitively so member completion on a derived class offers public and
     * protected members inherited from base classes even when the base header belongs to another translation unit.
     *
     * @code{.cpp}
     * for (const auto& edge : symbols.getBases (file))
     *     registerBase (edge.derivedSymbol, edge.baseSymbol);
     * @endcode
     *
     * @see Builder::addBase, getBases, Index::bases
     */
    struct BaseEdge
    {
        int64_t derivedSymbol { 0 };///< Symbol identifier of the derived class or struct.
        int64_t baseSymbol { 0 };///< Symbol identifier of the direct base class or struct.
    };

    /**
     * @struct HoverEntry
     * @brief Signature text and definition span for a symbol, deduplicated across the entire unit.
     *
     * Included headers and repeated references across files share one `HoverEntry` in `getHovers()`. Pass the entry to
     * `getHoverText()` to inflate its signature from the compressed hover stream. Pass `pathOffset` and `pathLength`
     * to `getString()` to read the definition path without decompression.
     *
     * @see getHovers, getHoverText, HoverBlockEntry
     */
    struct HoverEntry
    {
        uint32_t hoverOffset { 0 };///< Byte offset of the hover signature in the uncompressed hover stream (read via getHoverText()).
        uint32_t hoverLength { 0 };///< Byte length of the hover signature in the uncompressed hover stream.
        uint32_t pathOffset { 0 };///< Byte offset of the canonical definition path in stringPool (read via getString()).
        uint32_t pathLength { 0 };///< Byte length of the canonical definition path in stringPool.
        int32_t line { 0 };///< 1-based start line of the definition range.
        int32_t column { 0 };///< 1-based start byte column of the definition range.
        int32_t endLine { 0 };///< 1-based end line of the definition range.
        int32_t endColumn { 0 };///< 1-based end byte column of the definition range.
    };

    /**
     * @struct HoverBlockEntry
     * @brief Maps one uncompressed slice of the hover text stream to its zlib-compressed bytes in `hoverData`.
     *
     * Hover signatures dominate `.symbols` size on header-heavy translation units, yet an editor hover query reads
     * only one signature at a time. `Builder` partitions deduplicated hover text into contiguous ~32 KiB chunks and
     * compresses each chunk independently. `getHoverText()` binary-searches `uncompressedOffset` and inflates only
     * the matching block.
     *
     * @see HoverEntry, getHoverText
     */
    struct HoverBlockEntry
    {
        uint32_t uncompressedOffset { 0 };///< Start byte offset of this block in the logical uncompressed hover stream.
        uint32_t uncompressedLength { 0 };///< Uncompressed byte length of this block (nonzero, contiguous across blocks).
        uint32_t compressedOffset { 0 };///< Start byte offset of the zlib stream inside the hoverData section.
        uint32_t compressedLength { 0 };///< Byte length of the zlib stream inside the hoverData section.
    };

    /**
     * @struct InlayHintEntry
     * @brief A label that the editor shows between two characters, such as the name of a parameter.
     */
    struct InlayHintEntry
    {
        int32_t line { 0 };///< 1-based anchor line.
        int32_t column { 0 };///< 1-based anchor column.
        int32_t type { 0 };///< LSP inlay hint kind.
        uint32_t labelOffset { 0 };///< Byte offset of the hint label in the string pool.
        uint32_t labelLength { 0 };///< Byte length of the hint label.
        uint8_t paddingLeft { 0 };///< Nonzero when LSP paddingLeft is requested.
        uint8_t paddingRight { 0 };///< Nonzero when LSP paddingRight is requested.
        uint16_t padding { 0 };///< Alignment padding to 4-byte record boundary.
    };

    /**
     * @struct DiagnosticEntry
     * @brief An error or a warning of the compiler, with its range.
     */
    struct DiagnosticEntry
    {
        int32_t line { 0 };///< 1-based start line of the diagnostic span.
        int32_t column { 0 };///< 1-based start column of the diagnostic span.
        int32_t endLine { 0 };///< 1-based end line of the diagnostic span.
        int32_t endColumn { 0 };///< 1-based end column of the diagnostic span.
        int32_t severity { 0 };///< LSP diagnostic severity level.
        uint32_t messageOffset { 0 };///< Byte offset of the diagnostic text in the string pool.
        uint32_t messageLength { 0 };///< Byte length of the diagnostic text.
        uint32_t padding { 0 };///< Alignment padding to 8-byte record boundary.
    };

    /**
     * @struct OutlineEntry
     * @brief A declaration in the tree of a file.
     *
     * A parent always comes before its children, so one pass over the table builds the tree.
     */
    struct OutlineEntry
    {
        int32_t line { 0 };///< 1-based start line of the symbol range.
        int32_t column { 0 };///< 1-based start column of the symbol range.
        int32_t endLine { 0 };///< 1-based end line of the symbol range.
        int32_t endColumn { 0 };///< 1-based end column of the symbol range.
        int32_t nameLength { 0 };///< Byte length of the symbol name.
        int32_t qualifierLength { 0 };///< Byte length of the leading scope qualifier.
        int32_t type { 0 };///< LSP symbol kind.
        int32_t parent { 0 };///< Index of the parent OutlineEntry in the file's slice, or noParent.
    };

    /**
     * @struct FixItEntry
     * @brief An edit that the compiler proposes for a diagnostic.
     */
    struct FixItEntry
    {
        int32_t line { 0 };///< 1-based start line of the replaced range.
        int32_t column { 0 };///< 1-based start column of the replaced range.
        int32_t endLine { 0 };///< 1-based end line of the replaced range.
        int32_t endColumn { 0 };///< 1-based end column of the replaced range.
        uint32_t textOffset { 0 };///< Byte offset of the replacement text in the string pool.
        uint32_t textLength { 0 };///< Byte length of the replacement text.
    };

    /**
     * @struct DeclarationEntry
     * @brief A declaration of a file, and the symbols that it uses.
     *
     * `Query::impact()` asks which declarations use a symbol. This entry gives the answer from the index alone. The name is
     * only a position, because the text and the syntax tree already hold the rest.
     *
     * The uses of an entry are sorted and have no duplicate, so `Query` finds one with a binary search.
     */
    struct DeclarationEntry
    {
        int32_t line { 0 };///< 1-based line of the name.
        int32_t column { 0 };///< 1-based byte column of the name.
        int32_t nameLength { 0 };///< Byte length of the name.
        uint32_t usesStart { 0 };///< Start index in the uses table.
        uint32_t usesCount { 0 };///< Number of different symbols that the declaration uses.
    };

    /**
     * @class Builder
     * @brief Collects the records of a unit in any order, and writes them as one document.
     *
     * A compiler front end reports records as it finds them, and it jumps between files. The builder keeps file-scoped
     * tables separate per file while deduplicating strings and `HoverEntry` records across the unit. It belongs to one
     * worker thread and needs no lock.
     *
     * Use it in this order:
     * 1. `getOrCreateFile()`, then the `add` functions.
     * 2. `sortAndDeduplicate()`, one time, after the last record of the front end.
     * 3. `Language::addDeclarations()` for each file with a syntax tree. It can add records of its own, and then it puts that
     *    file in order again. It also collects the names for step 4.
     * 4. `addNamedSymbols()`, one time, after step 3 of the last file. A name can have its declaration in any file.
     * 5. `addUses()` for each file, after its last record.
     * 6. `writeSwapFile()` for a document on the disk, or `buildInMemory()`.
     *
     * A parse sees one file and gives each record its declaration in step 1. It has no steps 3 and 4.
     *
     * @code{.cpp}
     * SymbolDocument::Builder builder;
     * const auto file { builder.getOrCreateFile (path) };
     *
     * builder.addSymbol (file, symbol, 12, 5, 7, jam::LanguageRole::declaration, type, jam::LanguageCallbacks::noHover, nullptr, 0, SymbolDocument::noDeclaration);
     * builder.sortAndDeduplicate();
     * language.addDeclarations (builder, file, *document, path);
     * builder.addNamedSymbols();
     * builder.addUses (file);
     *
     * const auto symbols { builder.buildInMemory (hash, languageHash, family) };
     * @endcode
     */
    class Builder
    {
    public:
        /**
         * @brief Returns the number of a file, for the `add` functions.
         *
         * @param path  Path of the file.
         * @return Index of the file in this builder.
         */
        int getOrCreateFile (std::string_view path);

        /**
         * @brief Adds one place that names a symbol.
         *
         * @param fileIndex       File from `getOrCreateFile()`.
         * @param symbol          Number of the symbol. The same symbol has the same number in all units.
         * @param line            Line, from 1.
         * @param column          Byte column, from 1.
         * @param nameLength      Length of the name in bytes.
         * @param role            Bits from `jam::LanguageRole`.
         * @param type            Token type that the language reports.
         * @param hover           Document-wide index from `addHover()`, or `jam::LanguageCallbacks::noHover`.
         * @param newTypeSymbols  Symbols of the types of this name, for "go to type definition". Can be `nullptr` when `typeCount` is 0.
         * @param typeCount       Number of entries in `newTypeSymbols`.
         * @param declaration     Index from `addDeclaration()` for the same file, or `noDeclaration` when `setDeclaration()` gives it later.
         */
        void addSymbol (int fileIndex, int64_t symbol, int32_t line, int32_t column, int32_t nameLength, int32_t role, int32_t type, int32_t hover, const unsigned long long* newTypeSymbols, int typeCount, int32_t declaration);

        /**
         * @brief Interns a hover signature and definition location into the document-wide `HoverEntry` table.
         *
         * Deduplicates both the signature text (in the compressed hover stream) and the resulting `HoverEntry` across
         * all files in the unit, so repeated header declarations share one index. Call this function before passing
         * the returned index to `addSymbol()`.
         *
         * @param text            Hover signature text for the editor.
         * @param definitionPath  File that holds the definition, or empty text when none exists.
         * @param line            1-based start line of the definition when `definitionPath` is non-empty.
         * @param column          1-based start byte column of the definition when `definitionPath` is non-empty.
         * @param endLine         1-based end line of the definition when `definitionPath` is non-empty.
         * @param endColumn       1-based end byte column of the definition when `definitionPath` is non-empty.
         * @return Document-wide `HoverEntry` index for the `hover` parameter of `addSymbol()`.
         * @see addSymbol, SymbolDocument::getHovers, SymbolDocument::getHoverText
         */
        int addHover (std::string_view text, std::string_view definitionPath, int32_t line, int32_t column, int32_t endLine, int32_t endColumn);

        /**
         * @brief Adds a label that the editor shows in the text.
         *
         * A front end can visit one place more than one time. Add each label as it comes: `sortAndDeduplicate()` keeps one
         * of the equal ones.
         *
         * @param fileIndex     File from `getOrCreateFile()`.
         * @param line          Line, from 1.
         * @param column        Byte column, from 1. The label comes before this character.
         * @param label         Text of the label.
         * @param type          LSP inlay hint kind.
         * @param paddingLeft   Asks the editor for a space before the label.
         * @param paddingRight  Asks the editor for a space after the label.
         */
        void addInlayHint (int fileIndex, int32_t line, int32_t column, std::string_view label, int32_t type, bool paddingLeft, bool paddingRight);

        /**
         * @brief Adds an error or a warning of the compiler.
         *
         * `sortAndDeduplicate()` does not change these entries, so the user sees them in the order of the compiler.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @param line       First line, from 1.
         * @param column     First byte column, from 1.
         * @param endLine    Last line, from 1.
         * @param endColumn  Last byte column, from 1.
         * @param severity   LSP diagnostic severity.
         * @param message    Text of the compiler.
         */
        void addDiagnostic (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, int32_t severity, std::string_view message);

        /**
         * @brief Adds one declaration to the outline of a file.
         *
         * @param fileIndex        File from `getOrCreateFile()`.
         * @param line             First line, from 1.
         * @param column           First column, from 1.
         * @param endLine          Last line, from 1.
         * @param endColumn        Last column, from 1.
         * @param nameLength       Length of the name in bytes.
         * @param qualifierLength  Length of the scope in front of the name, such as `Index::`, in bytes.
         * @param type             LSP symbol kind.
         * @param parent           Index that an earlier call returned for the same file, or `noParent`.
         * @return Index for the `parent` argument. It is not valid after `sortAndDeduplicate()`.
         */
        int addOutline (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, int32_t nameLength, int32_t qualifierLength, int32_t type, int32_t parent);

        /**
         * @brief Adds a member that the editor can offer inside a scope.
         *
         * The builder does not remove equal entries. The caller tests the pair of scope and symbol first, so the text of an
         * equal entry never enters the pool.
         *
         * @param fileIndex    File from `getOrCreateFile()`.
         * @param scopeSymbol  Symbol of the class or namespace, or `noSymbol` for the global scope.
         * @param symbol       Symbol of the member.
         * @param label        Text that the editor shows, and that the typed prefix must match.
         * @param snippet      Text that the editor inserts.
         * @param type         Token type that the language reports. `Language::getCompletionType()` gives the LSP number.
         * @param flags        Visibility bitmask (for example `privateCompletionFlag` on private class members).
         */
        void addCompletion (int fileIndex, int64_t scopeSymbol, int64_t symbol, std::string_view label, std::string_view snippet, int32_t type, uint32_t flags = 0);

        /**
         * @brief Records a direct inheritance edge from `derivedSymbol` to `baseSymbol` in `fileIndex`.
         *
         * `sortAndDeduplicate()` orders and deduplicates base edges per file so inherited member completion visits each
         * base class in deterministic order.
         *
         * @param fileIndex      File from `getOrCreateFile()`.
         * @param derivedSymbol  Symbol identifier of the derived class.
         * @param baseSymbol     Symbol identifier of the direct base class.
         * @see BaseEdge, getBases
         */
        void addBase (int fileIndex, int64_t derivedSymbol, int64_t baseSymbol);

        /**
         * @brief Adds a correction that the compiler proposes for a diagnostic.
         *
         * `sortAndDeduplicate()` keeps one of the equal ones.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @param line       First line of the replaced text, from 1.
         * @param column     First byte column, from 1.
         * @param endLine    Last line, from 1.
         * @param endColumn  Byte column after the last replaced character, from 1.
         * @param text       New text.
         */
        void addFixIt (int fileIndex, int32_t line, int32_t column, int32_t endLine, int32_t endColumn, std::string_view text);

        /**
         * @brief Adds one declaration, which `addUses()` later connects to the symbols that it uses.
         *
         * @param fileIndex   File from `getOrCreateFile()`.
         * @param line        Line of the name, from 1.
         * @param column      Byte column of the name, from 1.
         * @param nameLength  Length of the name in bytes.
         * @return Index for the `declaration` argument of `addSymbol()` and for `setDeclaration()`.
         */
        int addDeclaration (int fileIndex, int32_t line, int32_t column, int32_t nameLength);

        /**
         * @brief Returns the records of a file, so that a language can find the declaration of each one.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @return Records in their present order. The next `addSymbol()` or `sortAndDeduplicate()` makes the span invalid.
         */
        jam::Span<const SymbolRecord> getSymbols (int fileIndex) const;

        /**
         * @brief Returns the records of the name that covers a position, so that a language can find what the compiler said about an element.
         *
         * The tree and the compiler can start one name at different columns. The function therefore accepts each position
         * inside the name.
         *
         * @pre The records of the file are in order. Refer to `sortAndDeduplicate()`.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @param line       Line, from 1.
         * @param column     Byte column, from 1.
         * @return Records with one start position, or an empty span when no name covers the position. The next `addSymbol()`
         *         or `sortAndDeduplicate()` makes the span invalid.
         */
        jam::Span<const SymbolRecord> getSymbols (int fileIndex, int32_t line, int32_t column) const;

        /**
         * @brief Tells whether a name is defined in another file, so that a link inside this file adds nothing to what the compiler said.
         *
         * The definition path of the hover text gives the answer.
         *
         * @param fileIndex  File of the record, from `getOrCreateFile()`.
         * @param record     Record of that file.
         * @return `false` also for a record with no hover text and for one whose hover text has no definition.
         */
        bool isDefinedOutside (int fileIndex, const SymbolRecord& record) const;

        /**
         * @brief Registers a declaration at file scope as a target for the names that the compiler did not connect.
         *
         * A compiler gives no record for a name in an `#if` region that no command selects, or in the body of a macro that
         * no unit uses. A search for the uses of a declaration would then miss these places. The builder connects such a
         * name to a declaration with the same text.
         *
         * This works in two steps, because a name can come before its declaration or in another file. `addName()`,
         * `addInnerName()` and `addNamedUse()` collect the names of all files, and then `addNamedSymbols()` connects them.
         *
         * @code{.cpp}
         * builder.addName (header, declarationIndex, "bufferSize");
         * builder.addNamedUse (source, "bufferSize", 12, 5, jam::LanguageRole::reference, SymbolDocument::noDeclaration);
         * builder.addNamedSymbols();
         * @endcode
         *
         * @param fileIndex    File from `getOrCreateFile()`.
         * @param symbolIndex  Index of the declaration in `getSymbols()`. The records of the file must keep their order until
         *                     `addNamedSymbols()`.
         * @param name         Name with no scope. The builder keeps only its hash.
         */
        void addName (int fileIndex, int symbolIndex, std::string_view name);
        /**
         * @brief Registers the name of a declaration that is not at file scope, which makes the name ambiguous.
         *
         * The text alone does not tell whether a use means the member of a class or the declaration at file scope. A wrong
         * connection is worse than none, so `addNamedSymbols()` connects no use of such a name.
         *
         * @param name  Name with no scope.
         */
        void addInnerName (std::string_view name);
        /**
         * @brief Registers a use that has no record of the compiler.
         *
         * It gets no record now, because its declaration can still be missing. A name with no declaration never gets one.
         *
         * @param fileIndex    File from `getOrCreateFile()`.
         * @param name         Name with no scope. Leave out a member access: its class decides the declaration.
         * @param line         Line, from 1.
         * @param column       Byte column, from 1.
         * @param role         Bits from `jam::LanguageRole` for the record.
         * @param declaration  Index from `addDeclaration()` of the declaration around the use, or `noDeclaration`.
         */
        void addNamedUse (int fileIndex, std::string_view name, int32_t line, int32_t column, int32_t role, int32_t declaration);
        /**
         * @brief Gives each registered use the symbol of the declaration with its name.
         *
         * A declaration in the same file comes before one in another file. A name with more than one declaration, such as an
         * overloaded function, gets a record for each of them.
         *
         * Call it one time, after the names of all files are registered, and before `addUses()`: the new records are uses
         * of the declaration around them.
         */
        void addNamedSymbols();

        /**
         * @brief Returns the outline of a file, so that a language can add an entry below one that the compiler gave.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @return Entries in their present order. The next `addOutline()` or `sortAndDeduplicate()` makes the span invalid.
         */
        jam::Span<const OutlineEntry> getOutlines (int fileIndex) const;

        /**
         * @brief Gives a record its declaration.
         *
         * A compiler front end reports a record with no syntax tree, so the declaration comes later than the record. Call it
         * after `sortAndDeduplicate()`, because the sort changes the index of a record.
         *
         * @param fileIndex         File from `getOrCreateFile()`.
         * @param symbolIndex       Index in `getSymbols()`.
         * @param declarationIndex  Index from `addDeclaration()` for the same file, or `noDeclaration`.
         */
        void setDeclaration (int fileIndex, int symbolIndex, int declarationIndex);

        /**
         * @brief Writes the list of used symbols for each declaration of a file.
         *
         * Call it one time for a file, after each record has its declaration and after `sortAndDeduplicate()`. When a
         * declaration uses one symbol again, the record of the later use loses its declaration index. Refer to `SymbolRecord`.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         */
        void addUses (int fileIndex);

        /**
         * @brief Returns the number of files, for a loop over all file indices.
         *
         * @return Number of files.
         */
        int getNumFiles() const noexcept;

        /**
         * @brief Returns the path of a file.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @return View of the path. The next function that adds a text makes it invalid.
         */
        std::string_view getPath (int fileIndex) const;

        /**
         * @brief Gives a file its full path.
         *
         * A compiler can report a path that is relative to its working folder. All other parts of ling use full paths, so the
         * path is corrected here before the document is written.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         * @param path       Full path. It must not point into the builder.
         */
        void setPath (int fileIndex, std::string_view path);

        /**
         * @brief Puts the records of all files in the order that the readers expect. Call it one time, after the last record of the front end.
         *
         * The symbols are sorted by position, for a binary search. The outline gets each parent before its children.
         *
         * A front end can visit one place more than one time. Records of one symbol at one position therefore become one
         * record with the roles of all of them, and equal inlay hints and equal fix-its are removed.
         */
        void sortAndDeduplicate();

        /**
         * @brief Puts the records of one file in order again.
         *
         * `Language::addDeclarations()` adds records to a file that is already in order. Only that file needs a new sort, and
         * a sort of the complete unit for each file would make the cost grow with the square of the number of files.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         */
        void sortAndDeduplicate (int fileIndex);

        /**
         * @brief Writes the document to a file, for `open()`.
         *
         * Write to a temporary file and move it to its place, so that no reader maps a file that is not complete.
         *
         * @param swapFile      File to write.
         * @param hash          Hash of the inputs of the unit.
         * @param languageHash  Hash of the language library.
         * @param family        Family number of the language.
         * @param tier          Source of the records.
         * @return Success, or a failure with the path and the text of the system.
         */
        jam::Result writeSwapFile (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family, Tier tier = Tier::semantic) const;

        /**
         * @brief Returns the document without a file, for records that the next start of ling must not read.
         *
         * The records of a parse follow from the syntax tree, which has its own swap file, so they need no second file. A unit
         * with a file that has no syntax tree is not complete. With no file on the disk, the next start indexes it again.
         *
         * @param hash          Hash of the inputs of the unit.
         * @param languageHash  Hash of the language library.
         * @param family        Family number of the language.
         * @param tier          Source of the records.
         * @return The document, which owns its bytes.
         */
        std::unique_ptr<SymbolDocument> buildInMemory (int64_t hash, int64_t languageHash, int family, Tier tier = Tier::semantic) const;

        /**
         * @brief Serializes the collected tables, string pool, and compressed hover blocks into one owned `jam::MemoryBlock`.
         *
         * `IndexWorker` calls `serialize()` when unsaved editor buffers are active so the out-of-process worker can
         * transmit the semantic `.symbols` image across IPC without writing unsaved state into the shared on-disk cache.
         * `writeSwapFile()` and `buildInMemory()` delegate to this function.
         *
         * @param hash          Content hash of the unit inputs.
         * @param languageHash  Hash of the language library that produced the records.
         * @param family        Language family number.
         * @param tier          Provenance tier of the serialized records.
         * @return Complete validated binary `.symbols` image.
         * @see SymbolDocument::read, writeSwapFile, buildInMemory
         */
        jam::MemoryBlock serialize (int64_t hash, int64_t languageHash, int family, Tier tier = Tier::semantic) const;

    private:
        /**
         * @struct FileBuilder
         * @brief The records of one file, while the front end jumps between the files of the unit.
         *
         * A document needs the records of a file next to each other. One set of tables for each file gives that order.
         */
        struct FileBuilder
        {
            uint32_t pathOffset { 0 };///< Byte offset of this file's canonical UTF-8 path in `Builder::stringPool`.
            uint32_t pathLength { 0 };///< Byte length of this file's canonical UTF-8 path in `Builder::stringPool`.
            jam::Array<SymbolRecord> symbols;///< Symbol occurrences for this file before `sortAndDeduplicate()` orders them.
            jam::Array<CompletionRecord> completions;///< Scope completion candidates collected for declarations in this file.
            jam::Array<BaseEdge> bases;///< Direct inheritance edges collected for classes declared in this file.
            jam::Array<InlayHintEntry> inlayHints;///< Parameter and deduced-type inlay hints collected for this file.
            jam::Array<DiagnosticEntry> diagnostics;///< Compiler diagnostics collected in emission order for this file.
            jam::Array<OutlineEntry> outlines;///< Hierarchical document-outline entries collected for this file.
            jam::Array<FixItEntry> fixIts;///< Compiler quick-fix replacement spans attached to diagnostics in this file.
            jam::Array<DeclarationEntry> declarations;///< Declaration dependency entries tracking outgoing symbol uses for `impact()`.
            jam::Array<SymbolRecord> namedUses;///< Uses from `addNamedUse()`. The member `symbol` holds the hash of the name.
            jam::Array<SymbolRecord> namedSymbols;///< Records from `addNamedSymbols()`. They wait here, because `names` holds indices of `symbols`.
        };

        /**
         * @brief Hashes an unqualified identifier so `names` and `innerNames` store 64-bit keys without copying text.
         *
         * @param name  Unqualified symbol name.
         * @return 64-bit Wyhash digest of `name`.
         */
        static int64_t getNameHash (std::string_view name) noexcept;
        /**
         * @brief Returns the declarations at file scope with one name.
         *
         * @pre `names` is sorted.
         *
         * @param name       Result of `getNameHash()`.
         * @param fileIndex  File of the use. When this file has declarations of the name, only these are in the result.
         * @return Entries of `names`.
         */
        jam::Span<const std::tuple<int64_t, int, int>> getNames (int64_t name, int fileIndex) const;
        /**
         * @brief Collects the new records of one file in `namedSymbols`.
         *
         * It does not add them to `symbols`, because an index in `names` must stay correct until the last file is complete.
         *
         * @param fileIndex  File from `getOrCreateFile()`.
         */
        void addNamedSymbols (int fileIndex);

        /**
         * @brief Interns `text` into `stringPool` once and returns its byte offset and length.
         *
         * Deduplicates identical strings through `stringIndices` so repeated paths, labels, and snippets occupy one
         * slice. Empty text returns `{ 0, 0 }` without growing `stringPool`.
         *
         * @param text  UTF-8 text to store in the uncompressed string pool.
         * @return Pair of `(byteOffset, byteLength)` in `stringPool`.
         */
        std::pair<uint32_t, uint32_t> addString (std::string_view text);
        /**
         * @brief Interns `text` into `hoverPool` once and assigns new text to ~32 KiB compression blocks.
         *
         * Hover signatures stay out of `stringPool` so `serialize()` can compress them into `HoverBlockEntry` chunks
         * while keeping paths and completion labels zero-copy. Identical signatures share one slice via
         * `hoverStringIndices`. Empty text returns `{ 0, 0 }`.
         *
         * @param text  UTF-8 hover signature text.
         * @return Pair of `(uncompressedOffset, uncompressedLength)` in `hoverPool`.
         */
        std::pair<uint32_t, uint32_t> addHoverString (std::string_view text);
        /**
         * @brief Returns a temporary view over a slice of `stringPool` during build phases.
         *
         * @param offset  Byte offset in `stringPool` from `addString()`.
         * @param length  Byte length in `stringPool` from `addString()`.
         * @return Borrowed UTF-8 view. The next `addString()` call invalidates it.
         */
        std::string_view getString (uint32_t offset, uint32_t length) const noexcept;
        jam::Array<FileBuilder> files;///< Per-file record builders in the order of their first `getOrCreateFile()` call.
        jam::Array<int64_t> typeSymbols;///< Flat array of associated type symbol IDs sliced by `SymbolRecord`.
        jam::Array<int64_t> uses;///< Flat array of deduplicated outgoing symbol IDs sliced by `DeclarationEntry`.
        jam::String stringPool;///< Deduplicated uncompressed UTF-8 pool for paths, labels, hints, diagnostics, and fix-its.
        jam::Array<HoverEntry> hovers;///< Document-wide deduplicated `HoverEntry` table indexed by `SymbolRecord::hover`.
        jam::HashMap<uint64_t, int> hoverIndices;///< Maps the 64-bit Wyhash of a `HoverEntry` to its index in `hovers`.
        jam::HashMap<jam::String, std::pair<uint32_t, uint32_t>> stringIndices;///< Maps interned text to its `(offset, length)` slice in `stringPool`.
        jam::String hoverPool;///< Uncompressed UTF-8 hover stream that `serialize()` compresses by `hoverRanges`.
        jam::HashMap<jam::String, std::pair<uint32_t, uint32_t>> hoverStringIndices;///< Maps interned hover text to its `(offset, length)` slice in `hoverPool`.
        jam::Array<std::pair<uint32_t, uint32_t>> hoverRanges;///< Contiguous `(offset, length)` chunks of `hoverPool` for `HoverBlockEntry` rows.
        jam::HashMap<jam::String, int> pathIndices;///< Maps each registered file path to its index in `files`.
        jam::Array<std::tuple<int64_t, int, int>> names;///< File-scope declarations as `(nameHash, fileIndex, symbolIndex)`.
        jam::HashSet<int64_t> innerNames;///< Name hashes declared inside an inner scope, excluded from `addNamedSymbols()`.
    };

    /**
     * @brief Maps a `.symbols` file read-only and validates its stamps, section alignments, and index bounds.
     *
     * Uses `jam::MemoryMappedFile` on every platform over immutable content-addressed `<stem>.<hash>.symbols` files.
     * It allocates no private heap copy. The OS page cache shares and evicts pages on demand.
     *
     * @param swapFile      Content-addressed `.symbols` file to map. May be absent on disk.
     * @param hash          Expected content stamp of the translation unit.
     * @param languageHash  Expected hash of the language library.
     * @param family        Expected language family number.
     * @return Validated memory-mapped document, or `nullptr` when missing, stale, or damaged.
     * @see Builder::writeSwapFile, LINGModel::getSwapFile
     */
    static std::unique_ptr<SymbolDocument> open (const jam::File& swapFile, int64_t hash, int64_t languageHash, int family);

    /**
     * @brief Validates a shared in-memory `.symbols` block and wraps it without copying bytes.
     *
     * `Processor` uses this entry point when `IndexWorker` returns an in-memory buffer for a unit with unsaved editor
     * overlays, avoiding disk I/O while applying the exact `isValidBuffer()` checks used for mapped files.
     *
     * @param ownedBlock    Shared immutable buffer produced by `Builder::serialize()`. May be `nullptr`.
     * @param hash          Expected content stamp of the translation unit.
     * @param languageHash  Expected hash of the language library.
     * @param family        Expected language family number.
     * @return Validated `SymbolDocument` sharing `ownedBlock`, or `nullptr` when `ownedBlock` is null or invalid.
     * @see Builder::serialize, open
     */
    static std::unique_ptr<SymbolDocument> read (std::shared_ptr<const jam::MemoryBlock> ownedBlock, int64_t hash, int64_t languageHash, int family);

    /**
     * @brief Checks whether `swapFile` begins with a `Header` matching `fileMagic` and `currentFormatVersion`.
     *
     * Reads only `sizeof (Header)` bytes from `swapFile` so `LINGModel` cache maintenance can purge `.symbols` files
     * written by older binary layouts without mapping entire files.
     *
     * @param swapFile  Candidate `.symbols` file on disk.
     * @return `true` when `swapFile` opens cleanly and carries the current magic tag and format version.
     * @see LINGModel::prepareProjectCaches, LINGModel::pruneStaleSwapFiles
     */
    static bool isCurrentFormatVersion (const jam::File& swapFile) noexcept;

    /**
     * @brief Returns an entry for each file with records. Start here, and pass an entry to the file-scoped readers.
     *
     * @return Zero-copy span of file entries in `Builder` registration order, valid for the lifetime of this document.
     */
    jam::Span<const FileEntry> getFiles() const noexcept;

    /**
     * @brief Returns the position-sorted symbol occurrences in `file`.
     *
     * `Builder::sortAndDeduplicate()` orders these records by `(line, column)` so `Index::getRecords()` locates any
     * line range with two binary searches and zero copies.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of symbol records, valid for the lifetime of this document.
     */
    jam::Span<const SymbolRecord> getSymbols (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the type symbol identifiers of `record` for `typeDefinition` and member completion.
     *
     * @param record  Record from `getSymbols()` of this document.
     * @return Zero-copy span of 64-bit type symbol numbers, valid for the lifetime of this document.
     */
    jam::Span<const int64_t> getTypeSymbols (const SymbolRecord& record) const noexcept;

    /**
     * @brief Returns the scope-completion candidates declared in `file`.
     *
     * `Index` groups these records by `CompletionRecord::scope`. Pass `labelOffset` and `snippetOffset` to
     * `getString()`.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of completion records, valid for the lifetime of this document.
     */
    jam::Span<const CompletionRecord> getCompletions (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the direct base-class edges declared in `file`.
     *
     * `Index` indexes these records by `BaseEdge::derivedSymbol` so `Query::completion()` can walk base classes
     * transitively across translation units.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of base edges, valid for the lifetime of this document.
     * @see BaseEdge, Builder::addBase
     */
    jam::Span<const BaseEdge> getBases (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the document-wide deduplicated hover table indexed by `SymbolRecord::hover`.
     *
     * Shared header declarations and repeated uses across files in one unit point into this single table rather than
     * repeating per-file copies. Read signature text with `getHoverText()` and definition paths with `getString()`.
     *
     * @return Zero-copy span of hover entries, valid for the lifetime of this document.
     * @see getHoverText, HoverEntry
     */
    jam::Span<const HoverEntry> getHovers() const noexcept;

    /**
     * @brief Returns the deduplicated inlay hints in `file`, sorted by position.
     *
     * Pass `labelOffset` and `labelLength` to `getString()` to read each hint's display text.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of inlay hint entries, valid for the lifetime of this document.
     */
    jam::Span<const InlayHintEntry> getInlayHints (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the compiler diagnostics in `file` in compiler emission order.
     *
     * Pass `messageOffset` and `messageLength` to `getString()` to read each diagnostic message.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of diagnostic entries, valid for the lifetime of this document.
     */
    jam::Span<const DiagnosticEntry> getDiagnostics (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the hierarchical outline declarations of `file`, with every parent preceding its children.
     *
     * `OutlineEntry::parent` indexes directly into this span (or equals `noParent` at the top level), so `Query`
     * emits nested `DocumentSymbol` trees in one forward pass.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of outline entries, valid for the lifetime of this document.
     */
    jam::Span<const OutlineEntry> getOutlines (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the deduplicated compiler fix-it edits for diagnostics in `file`.
     *
     * Pass `textOffset` and `textLength` to `getString()` to read each replacement string.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of fix-it entries, valid for the lifetime of this document.
     */
    jam::Span<const FixItEntry> getFixIts (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the declarations of `file` whose outgoing symbol uses power `Query::impact()`.
     *
     * `SymbolRecord::declaration` indexes into this span (or equals `noDeclaration`). Pass an entry to `getUses()`
     * to inspect the symbols that the declaration references.
     *
     * @param file  Entry from `getFiles()` of this document.
     * @return Zero-copy span of declaration entries, valid for the lifetime of this document.
     */
    jam::Span<const DeclarationEntry> getDeclarations (const FileEntry& file) const noexcept;

    /**
     * @brief Returns the sorted, unique symbol identifiers referenced inside `declaration`.
     *
     * Sorted ascending without duplicates so `Query::impact()` tests membership via binary search without loading
     * syntax trees.
     *
     * @param declaration  Entry from `getDeclarations()` of this document.
     * @return Zero-copy span of 64-bit symbol numbers, valid for the lifetime of this document.
     */
    jam::Span<const int64_t> getUses (const DeclarationEntry& declaration) const noexcept;

    /**
     * @brief Returns a zero-copy UTF-8 view into the uncompressed `stringPool`.
     *
     * Use this function for file paths, completion labels and snippets, inlay labels, diagnostic messages, fix-its,
     * and `HoverEntry::pathOffset`. Do not pass `HoverEntry::hoverOffset` here; call `getHoverText()` instead.
     *
     * @param offset  Byte offset in `stringPool` from a record.
     * @param length  Byte length in `stringPool` from a record.
     * @return Zero-copy UTF-8 view, valid for the lifetime of this document.
     * @see getHoverText
     */
    std::string_view getString (uint32_t offset, uint32_t length) const noexcept;

    /**
     * @brief Inflates the single compressed hover block covering `hover` and returns its UTF-8 signature text.
     *
     * Binary-searches `HoverBlockEntry::uncompressedOffset` to locate the ~32 KiB block containing
     * `hover.hoverOffset`, decompresses only that block with `jam::Codec::Deflate`, and copies out the requested
     * slice. Returns an empty `jam::String` without decompression when `hover.hoverLength` is zero.
     *
     * @code{.cpp}
     * if (record.hover != jam::LanguageCallbacks::noHover)
     * {
     *     const auto& hoverEntry { symbols.getHovers().at (static_cast<uint32_t> (record.hover)) };
     *     const auto signature { symbols.getHoverText (hoverEntry) };
     *     const auto definitionPath { symbols.getString (hoverEntry.pathOffset, hoverEntry.pathLength) };
     * }
     * @endcode
     *
     * @param hover  Entry from `getHovers()` of this document.
     * @return Owned UTF-8 hover signature text, or an empty string when `hover.hoverLength == 0`.
     * @see getHovers, getString
     */
    jam::String getHoverText (const HoverEntry& hover) const;
    /**
     * @brief Returns the hash of the inputs, to find out whether a unit is old.
     *
     * @return Hash that the builder got.
     */
    int64_t getHash() const noexcept;

    /**
     * @brief Returns the source of the records.
     *
     * @return `Tier::syntactic` or `Tier::semantic`.
     */
    Tier getTier() const noexcept;

private:
    /**
     * @struct Access
     * @brief Lets only `open()` and `Builder` call the public constructors, which `std::make_unique` needs.
     *
     * A document from another source would skip `isValidBuffer()`.
     */
    struct Access {};

    /** @brief First bytes of each symbol file: `LING` in ASCII. */
    static constexpr uint32_t fileMagic { 0x4c494e47 };
    /** @brief Version of the layout. Increase it with each change of a record, so that older files are not read. */
    static constexpr uint32_t currentFormatVersion { 7 };
    /** @brief Alignment of each table, the largest alignment of a record. The reader can then use the records in place. */
    static constexpr uint64_t sectionAlignment { 8 };

public:
    /**
     * @brief Creates a document on a mapped file. Call `open()`.
     *
     * @param mappedFile  File that `isValidBuffer()` accepted.
     */
    SymbolDocument (Access, std::unique_ptr<jam::MemoryMappedFile> mappedFile);

    /**
     * @brief Creates a document on its own memory. Call `Builder::buildInMemory()`.
     *
     * @param ownedBlock  Buffer from `Builder::serialize()`.
     */
    SymbolDocument (Access, jam::MemoryBlock ownedBlock);
    /**
     * @brief Creates a document backed by a shared immutable buffer. Call `read()`.
     *
     * @param ownedBlock  Shared buffer accepted by `isValidBuffer()`.
     */
    SymbolDocument (Access, std::shared_ptr<const jam::MemoryBlock> ownedBlock);

private:
    /**
     * @brief Checks a buffer completely, so that no later function has to.
     *
     * A cache file can be old, cut off or damaged. The function compares the stamps first, which is fast and rejects most
     * files. It then checks that each table, each index and each text is inside the buffer.
     *
     * @param data          First byte of the buffer. Can be `nullptr`.
     * @param size          Size of the buffer in bytes.
     * @param hash          Hash that the file must have.
     * @param languageHash  Hash of the language library that the file must have.
     * @param family        Family number that the file must have.
     * @return `true` when every offset in the buffer is safe to use.
     */
    static bool isValidBuffer (const uint8_t* data, size_t size, int64_t hash, int64_t languageHash, int family) noexcept;

    /**
     * @brief Returns the header in its place in the buffer, with no copy.
     *
     * @return Header. It stays valid as long as the document.
     */
    const Header& getHeader() const noexcept;

    /**
     * @brief Returns a part of a table in its place in the buffer, with no copy.
     *
     * @tparam Record  Record type of the table.
     * @param offset   Offset of the table from the header.
     * @param start    Index of the first record.
     * @param count    Number of records.
     * @return Records. They stay valid as long as the document.
     */
    template <typename Record>
    jam::Span<const Record> getTable (uint64_t offset, uint32_t start, uint32_t count) const noexcept
    {
        // The buffer is raw bytes, so a cast is the only way to a record without a copy. The builder aligns each
        // table to sectionAlignment, and isValidBuffer() checks the alignment and the bounds of a mapped file.
        return { reinterpret_cast<const Record*> (base + offset) + start, static_cast<size_t> (count) };
    }

    /** @brief Memory map, for a document from `open()`. */
    std::unique_ptr<jam::MemoryMappedFile> mapped;
    /** @brief Own memory, for a document from the builder. */
    jam::MemoryBlock owned;
    /** @brief Shared immutable buffer, for a document from `read()`. */
    std::shared_ptr<const jam::MemoryBlock> sharedBytes;
    /** @brief First byte of the buffer, in the map or in the own memory. */
    const uint8_t* base { nullptr };

    JAM_DECLARE_NON_COPYABLE (SymbolDocument)
};
