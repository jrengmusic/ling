/**
 * @file LibraryLanguage.h
 * @brief A language that ling loads from a library file.
 */

#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "Language.h"

/**
 * @class LibraryLanguage
 * @brief Puts a loaded language library behind the `Language` interface.
 *
 * The library has a C interface and its own numbers for tokens, types and modifiers. This class converts the numbers to
 * those of LSP and `Legend`, and it makes the first symbols of a file, which the library does not.
 *
 * Those first symbols have no compiler behind them. Two functions with the same name get the same number, so a jump can
 * show more than one target. They are replaced when `index()` ends.
 *
 * @code{.cpp}
 * if (const auto library { jam::LanguageLibrary::getLanguageLibrary (file, entryName) }; library != nullptr)
 *     index.languages.set (family, std::make_shared<const LibraryLanguage> (library));
 * @endcode
 */
class LibraryLanguage : public Language
{
public:
    /**
     * @brief Creates the language on a loaded library.
     *
     * @param libraryToUse  Library. The object keeps it loaded.
     */
    explicit LibraryLanguage (std::shared_ptr<const jam::LanguageLibrary> libraryToUse);

    /**
     * @brief Parses a file with the tables of the library, and collects its first symbols.
     *
     * @param text  Text of the file, in UTF-8.
     * @param path  Full path of the file.
     * @return Syntax tree and symbols of the tier `syntactic`, or two `nullptr`.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, std::string_view path) const override;

    /**
     * @brief Validates syntax of `text` using the loaded language library.
     *
     * @param text  UTF-8 source text to validate.
     * @return Result indicating syntax validity or an error diagnostic.
     */
    jam::Result isValid (std::string_view text) const override;

    /**
     * @brief Reconstructs a `jam::Document` from `text` and cached swap bytes `stored`.
     *
     * @param text    Current UTF-8 source bytes.
     * @param stored  Serialized swap file bytes.
     * @return Validated `jam::Document`, or `nullptr` when incompatible.
     */
    std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override;

    /**
     * @brief Forwards unit indexing with compile arguments and unsaved buffers to the library.
     *
     * @param arguments      Compiler driver argument array.
     * @param argumentCount  Number of entries in `arguments`.
     * @param directory      Working directory for the unit.
     * @param bufferPaths    Paths of unsaved editor buffers overriding disk contents.
     * @param bufferTexts    UTF-8 texts aligned with `bufferPaths`.
     * @param bufferCount    Number of unsaved buffers in `bufferPaths` and `bufferTexts`.
     * @param configArguments  Flattened words of all custom manifest table descriptors (`header` and `row` entries).
     * @param configCounts     Argument count for each configuration descriptor.
     * @param configRowCount   Number of configuration descriptors in `configCounts`.
     * @param callbacks        Callback table receiving symbol, base-edge, outline, hover, hint, diagnostic, completion, and fix-it records.
     * @return Zero on success, or the library error code.
     */
    int index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const override;

    /**
     * @brief Returns `true`, because `parse()` emits syntactic symbols that `index()` refines semantically.
     *
     * @return `true`.
     */
    bool hasIndex() const override;

    /**
     * @brief Forwards compilation-unit discovery from manifest toolchain and configuration rows to the library.
     *
     * @param arguments          Flattened command argument strings across all toolchain rows.
     * @param argumentCounts     Argument count for each toolchain row.
     * @param rowCount           Number of toolchain rows in `argumentCounts`.
     * @param directory          Project root directory.
     * @param cacheDirectory     Project cache directory for build or compilation databases.
     * @param toolchainArgument  Active `--toolchain` selector value, or an empty string when no selector is active.
     * @param configDirectory    User configuration directory holding language construction files.
     * @param roots              Declared workspace root directory paths.
     * @param numRoots           Number of entries in `roots`.
     * @param configArguments    Flattened words of all custom manifest table descriptors (`header` and `row` entries).
     * @param configCounts       Argument count for each configuration descriptor.
     * @param configRowCount     Number of configuration descriptors in `configCounts`.
     * @param callbacks          Callbacks receiving discovered units, tracked build files, configuration hashes, and messages.
     * @return Zero on success, or the library error code.
     */
    int addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const char* toolchainArgument, const char* configDirectory, const char* const* roots, int numRoots, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const override;

    /**
     * @brief Queries the library's role flags for `element`'s token type.
     *
     * @param element  Document element carrying `Id::type`.
     * @param role     Bitmask of `jam::LanguageRole` flags to test.
     * @return `true` when the element's type carries any bit of `role`.
     */
    bool hasRole (const jam::Document::Element& element, int role) const override;

    /**
     * @brief Returns the library's LSP `SymbolKind` integer for `element`'s token type.
     *
     * @param element  Document element carrying `Id::type`.
     * @return LSP `SymbolKind` integer value.
     */
    int getSymbolType (const jam::Document::Element& element) const override;

    /**
     * @brief Maps the library's semantic token type for `tokenType` into `Legend::getTypes()`.
     *
     * @param tokenType  Library token type integer.
     * @return Zero-based index in `Legend::getTypes()`.
     */
    int getSemanticType (int tokenType) const override;

    /**
     * @brief Returns the modifiers of a token in the numbers of `Legend`.
     *
     * The library numbers its modifiers in the order of its own table, so each bit is moved by its name.
     *
     * @param tokenType  Token type of the library.
     * @return Bits, one for each name in `Legend::getModifiers()`.
     */
    int getSemanticModifiers (int tokenType) const override;

    /**
     * @brief Returns the library's LSP `CompletionItemKind` integer for `tokenType`.
     *
     * @param tokenType  Library token type integer.
     * @return LSP `CompletionItemKind` integer value.
     */
    int getCompletionType (int tokenType) const override;

    /**
     * @brief Looks up paired counterpart extensions for `extension` in the library's counterparts table.
     *
     * @param extension  Source file extension without a leading dot.
     * @return Paired extensions as `jam::Strings`, or empty when `extension` is unpaired.
     */
    jam::Strings getCounterparts (std::string_view extension) const override;

private:
    /**
     * @enum SyntacticGroup
     * @brief Separates a function from a type or a variable with the same name, which the text alone can do.
     */
    enum class SyntacticGroup : std::uint64_t
    {
        symbol = 1,   ///< Non-callable syntactic symbols.
        callable = 2  ///< Callable syntactic symbols (functions/methods).
    };

    /**
     * @brief Returns a symbol number that depends only on the name, so that all files give the same one.
     *
     * @param group  Group of the name.
     * @param name   Name without its scope.
     * @return Symbol number.
     */
    static int64_t getSyntacticSymbol (SyntacticGroup group, std::string_view name) noexcept;

    /**
     * @brief Adds a record for each part of the name of an element.
     *
     * The scopes of a qualified name are references. Only the last part has the role of the element.
     *
     * @param builder             Receives the records.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param element             Element. One without a name or without a role gives no record.
     * @param path                Full path of the file. Not used, because these symbol numbers depend only on the name.
     * @param declarationIndices  Entry number of each declaration, for `getDeclarationIndex()`.
     */
    void addRecords (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, std::string_view path, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const override;

    /**
     * @brief Emits a syntactic outline entry for `element` into `builder`.
     *
     * @param builder             Symbol document builder receiving the outline entry.
     * @param fileIndex           File table index associated with `document`.
     * @param document            Parsed document owning `element`.
     * @param element             Declaration element to emit.
     * @param declarationIndices  Map from declaration element pointer to outline index for parent lookup.
     */
    void addOutline (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const override;

    std::shared_ptr<const jam::LanguageLibrary> library;///< Library that does the work. It stays loaded as long as an object uses it.

    JAM_DECLARE_NON_COPYABLE (LibraryLanguage)
};
