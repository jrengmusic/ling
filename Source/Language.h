/**
 * @file Language.h
 * @brief What ling needs from a language.
 */

#pragma once
#include <jam.h>
#include "SymbolDocument.h"

/**
 * @class Language
 * @brief Lets the index work with every language in the same way.
 *
 * `Processor` and `Index` know no language. They call this interface, and the language decides what a declaration is, how
 * a file is parsed and which units a project has. A new language needs no change in the engine.
 *
 * There are two ways to add one:
 * - `LibraryLanguage` loads a library that `cast` generates from tables. Use it for a programming language. The library is
 *   a separate file, so a user can change the tables and build it without a build of ling.
 * - `BuiltInLanguage` is a template for a markup language. Use it when the text alone gives all symbols.
 *
 * A language gives data in two steps. `parse()` sees one file and answers at once. `index()` sees a complete unit with its
 * compiler flags and takes longer. A markup language has only the first step, and `hasIndex()` returns `false`.
 *
 * All functions are `const`, and workers call them at the same time. A language must hold no state that changes.
 *
 * @code{.cpp}
 * const auto [document, symbols] { language.parse (text, path) };
 *
 * if (document == nullptr)
 *     model.setMessage (language.isValid (text).getErrorMessage());
 * @endcode
 *
 * @see BuiltInLanguage, LibraryLanguage
 */
class Language
{
public:
    /** @brief Lets the owner delete a language through this interface. */
    virtual ~Language() = default;

    /**
     * @brief Builds the syntax tree of a file, and the symbols that the text alone gives.
     *
     * The symbols make a jump to a name and an outline possible before the first `index()` ends.
     *
     * @param text  Text of the file, in UTF-8. The tree points into it.
     * @param path  Full path of the file.
     * @return Syntax tree and symbols, or two `nullptr` when the text cannot be parsed.
     */
    virtual std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, std::string_view path) const = 0;

    /**
     * @brief Returns the reason that a text cannot be parsed, for the message to the user.
     *
     * `parse()` gives no reason, so call this only after a failure.
     *
     * @param text  Text of the file, in UTF-8.
     * @return Failure with the reason, or success.
     */
    virtual jam::Result isValid (std::string_view text) const = 0;

    /**
     * @brief Builds the syntax tree from the bytes of a swap file, which is faster than a parse.
     *
     * The bytes hold positions and not text. Pass the same text that the tree was made from, or the tree is wrong.
     *
     * @param text    Text of the file, in UTF-8. The tree points into it.
     * @param stored  Bytes of the swap file.
     * @return The syntax tree, or `nullptr` when the bytes are not a tree of this language.
     */
    virtual std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const = 0;

    /**
     * @brief Runs the compiler front end on one unit, and reports each symbol, type and diagnostic.
     *
     * It is a C interface with callbacks and not a return value, because the code can be in a library from another
     * compiler. The callbacks run on the calling thread, before the function returns.
     *
     * @param arguments      Command line of the compiler for the unit.
     * @param argumentCount  Number of entries in `arguments`.
     * @param directory      Working folder of the compiler.
     * @param bufferPaths    Files that an editor has open. Their text replaces the text on the disk.
     * @param bufferTexts    Text of each file in `bufferPaths`, in UTF-8.
     * @param bufferCount    Number of entries in `bufferPaths` and in `bufferTexts`.
     * @param configArguments  Flattened words of all custom manifest table descriptors (`header` and `row` entries).
     * @param configCounts     Number of words in each configuration descriptor.
     * @param configRowCount   Number of configuration descriptors in `configCounts`.
     * @param callbacks        Callback table that receives symbol, base-edge, outline, hover, hint, diagnostic, completion, and fix-it records.
     * @return Zero for success, or a non-zero language error code.
     */
    virtual int index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const = 0;

    /**
     * @brief Tells whether `index()` produces semantic records beyond `parse()`.
     *
     * When this function returns `false`, `Processor` treats `parse()` records as final semantic data and skips
     * `IndexCoordinator` worker dispatch.
     *
     * @return `true` when units require background semantic indexing, or `false` when `parse()` records are final.
     */
    virtual bool hasIndex() const = 0;

    /**
     * @brief Discovers project files and compilation units belonging to this language.
     *
     * `Processor` passes every toolchain row and every custom configuration table descriptor from the manifest to each
     * registered language. Each language inspects only the commands and configuration tables that it owns and ignores
     * foreign rows.
     *
     * @param arguments          Flattened words of all toolchain rows. Each row starts with its selector argument, then its command, then its command flags.
     * @param argumentCounts     Number of words in each toolchain row.
     * @param rowCount           Number of toolchain rows in `argumentCounts`.
     * @param directory          Project root directory.
     * @param cacheDirectory     Project cache directory where the language can write build or database artifacts.
     * @param toolchainArgument  Active `--toolchain` selector value, or an empty string when no selector is active.
     * @param configDirectory    User configuration directory containing language construction files.
     * @param roots              Declared workspace root directory paths.
     * @param numRoots           Number of entries in `roots`.
     * @param configArguments    Flattened words of all custom manifest table descriptors (`header` and `row` entries).
     * @param configCounts       Number of words in each configuration descriptor.
     * @param configRowCount     Number of configuration descriptors in `configCounts`.
     * @param callbacks          Callback table that receives discovered units, tracked build files, configuration hashes, and status messages.
     * @return Zero for success, or a non-zero language error code.
     */
    virtual int addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const char* toolchainArgument, const char* configDirectory, const char* const* roots, int numRoots, const char* const* configArguments, const int* configCounts, int configRowCount, const jam::LanguageCallbacks& callbacks) const = 0;

    /**
     * @brief Tells whether an element has a role, such as a declaration or a call.
     *
     * @param element  Element of a tree from this language.
     * @param role     Bits from `jam::LanguageRole`.
     * @return `true` when the element has one of the roles.
     */
    virtual bool hasRole (const jam::Document::Element& element, int role) const = 0;

    /**
     * @brief Returns the symbol type that an editor shows for a declaration, such as class or function.
     *
     * @param element  Element of a tree from this language.
     * @return Number of the LSP symbol kind.
     */
    virtual int getSymbolType (const jam::Document::Element& element) const = 0;

    /**
     * @brief Returns the color class of a token.
     *
     * LSP lets a server send its list of types one time, so all languages share the list in `Legend`.
     *
     * @param tokenType  Token type of this language.
     * @return Index in `Legend::getTypes()`.
     */
    virtual int getSemanticType (int tokenType) const = 0;

    /**
     * @brief Returns what is special about a token, such as a declaration or a constant.
     *
     * @param tokenType  Token type of this language.
     * @return Bits, one for each name in `Legend::getModifiers()`.
     */
    virtual int getSemanticModifiers (int tokenType) const = 0;

    /**
     * @brief Returns the symbol that an editor shows next to a completion.
     *
     * @param tokenType  Token type of this language.
     * @return Number of the LSP completion item kind.
     */
    virtual int getCompletionType (int tokenType) const = 0;

    /**
     * @brief Returns the extensions of the other file of a pair, such as `cpp` for `h`.
     *
     * @param extension  Extension without a dot.
     * @return Extensions in the order of preference. Empty when the language has no pairs.
     */
    virtual jam::Strings getCounterparts (std::string_view extension) const = 0;

    /**
     * @brief Collects the symbols of a syntax tree.
     *
     * `parse()` calls it for a new tree. Call it for a tree from `read()`, because a swap file holds no symbols. The tier
     * of the result is `syntactic` when the language also has an index step, and `semantic` when it does not.
     *
     * @param document  Tree from this language.
     * @param path      Full path of the file.
     * @return Symbols of the file.
     */
    std::unique_ptr<SymbolDocument> getSymbols (const jam::Document& document, std::string_view path) const;

    /**
     * @brief Returns the index of the name itself in a qualified name.
     *
     * The tokens of the name `Processor::Events::add` are the scopes and then the name. The last one names the element.
     *
     * @param element  Element with name tokens.
     * @return Index in `Id::nameTokens`, or -1 when the list is empty.
     */
    static int getLastTokenIndex (const jam::Document::Element& element);

    /**
     * @brief Finds the name at a position. A record of the index gives only a position, and the tree gives the rest.
     *
     * @param document  Tree of the file.
     * @param line      Line, from 1. It can be after the end of the text.
     * @param column    Byte column, from 1.
     * @return Element and index in its `Id::nameTokens`, or `{ nullptr, -1 }` when no name is there.
     */
    static std::pair<const jam::Document::Element*, int> getElement (const jam::Document& document, int line, int column);

    /**
     * @brief Connects the records of the compiler to the declarations of the syntax tree, and adds what the compiler skipped.
     *
     * A compiler library reports where a name is, and not in which declaration. The tree of the file knows that. The tree
     * also holds the text that no compiler command reads. The function adds from it:
     * - The declarations that the compiler skipped. Refer to `addSyntacticSymbols()`.
     * - The uses that the tree itself connects to a declaration of the file. Refer to `addLinkedSymbols()`.
     * - The names for `SymbolDocument::Builder::addNamedSymbols()`, which connects the rest over all files of the unit.
     *
     * Call the function for each file of a unit after `SymbolDocument::Builder::sortAndDeduplicate()`. Call
     * `addNamedSymbols()` of the builder after the last file.
     *
     * @param builder    Holds the records, and receives the declarations and their uses.
     * @param fileIndex  File in `builder`.
     * @param document   Tree of the same text that the compiler read.
     * @param path       Full path of the file.
     */
    void addDeclarations (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, std::string_view path) const;

protected:
    /**
     * @brief Adds the symbols to a new tree. Call it at the end of `parse()`.
     *
     * @param document  Tree from the parser, or `nullptr`.
     * @param path      Full path of the file.
     * @return Tree and symbols, or two `nullptr`.
     */
    std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> getParsed (std::unique_ptr<jam::Document> document, std::string_view path) const;

    /**
     * @brief Adds the outline of a file.
     *
     * Gives each declaration its number first, so that `addOutline()` can name a parent. The outline that the compiler
     * already gave stays, and a new entry can have one of its entries as the parent.
     *
     * @param builder       Receives the entries.
     * @param fileIndex     File in `builder`.
     * @param document      Tree of the file.
     * @param declarations  Declarations in the order of the text.
     */
    void addOutlines (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Array<const jam::Document::Element*>& declarations) const;

    /**
     * @brief Adds the declarations that the compiler did not report, with all names in them.
     *
     * A compiler skips the text in an `#if` region that no command selects, and the body of a macro that no unit uses. A
     * search for a name in that text would give no result, and the user would conclude that the name does not exist.
     *
     * A declaration is added in one of these cases:
     * - No declaration is around it.
     * - The nearest declaration around it is itself added.
     * - The compiler reported the nearest declaration around it, and the name is in the body of that declaration.
     *
     * The last case excludes a parameter of a prototype. The compiler read that parameter and gives no record for it.
     *
     * @param builder             Holds the records of the compiler, in order, and receives the new ones.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param path                Full path of the file.
     * @param declarationIndices  Result of `addDeclarationEntries()`.
     */
    void addSyntacticSymbols (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, std::string_view path, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const;

    /**
     * @brief Adds the uses that the syntax tree connects to a declaration of the same file.
     *
     * The parser can connect a name to its declarations, and the element of the name then holds them in `Id::to`. A place
     * that the compiler did not read has no record, but this link is still correct. The place becomes a use of the
     * declaration.
     *
     * A record of the compiler knows more than a link. The function adds nothing where such a record has another type than
     * the declaration, a declaration of its own in this file, or a definition in another file.
     *
     * @param builder    Holds the records, in order, and receives the new ones. The file is in order again at the end.
     * @param fileIndex  File in `builder`.
     * @param document   Tree of the file.
     */
    void addLinkedSymbols (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document) const;

    /**
     * @brief Gives the builder each use that neither the compiler nor the tree connects to a declaration.
     *
     * The declaration can be in another file, and this function sees one tree. It therefore only registers the name with
     * `SymbolDocument::Builder::addNamedUse()`.
     *
     * A qualified name and a member access are left out, because their scope decides the declaration and the text of the
     * name does not.
     *
     * @param builder             Holds the records of the compiler, in order, and receives the names.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param declarationIndices  Result of `addDeclarationEntries()`.
     */
    void addNamedUses (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const;

    /**
     * @brief Returns the declaration that a link of the tree means at one place.
     *
     * A link can hold more than one declaration of a name. The nearest one before the place is the correct one.
     *
     * @param element  Element of the tree.
     * @return Declaration, or `nullptr` for an element with no link and for one before its first declaration.
     */
    static const jam::Document::Element* getLinkedElement (const jam::Document::Element& element);

    /**
     * @brief Returns the declaration record behind the link of an element.
     *
     * @param builder    Holds the records, in order.
     * @param fileIndex  File in `builder`.
     * @param document   Tree of the file.
     * @param element    Element of the tree.
     * @return Record of the declaration, or `nullptr` when there is no link or the target has no declaration record. The next
     *         change of the records in `builder` makes the pointer invalid.
     * @see getLinkedElement
     */
    static const SymbolDocument::SymbolRecord* getLinkedDeclaration (const SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element);

    /**
     * @brief Returns what the compiler said about the name of an element.
     *
     * @param builder    Holds the records, in order.
     * @param fileIndex  File in `builder`.
     * @param document   Tree of the file.
     * @param element    Element with a name. Its last name token counts, because it names the element itself.
     * @return Records of the name, or an empty span when the compiler did not read the place.
     */
    static jam::Span<const SymbolDocument::SymbolRecord> getSymbols (const SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element);

    /**
     * @brief Finds the nearest declaration around an element.
     *
     * @param element             Element that needs a parent.
     * @param declarationIndices  Declarations of the file.
     * @return The declaration, or `nullptr` for an element outside each declaration.
     */
    static const jam::Document::Element* getParentDeclaration (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices);

    /**
     * @brief Finds the declaration that contains an element.
     *
     * @param element             Element that needs a parent.
     * @param declarationIndices  Number of each declaration, in the outline or in the declaration table.
     * @return Number of the nearest declaration around the element, or `SymbolDocument::noParent`. `SymbolDocument::noDeclaration` has the same value.
     */
    static int getParentIndex (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices);

    /**
     * @brief Adds an entry for each declaration of a file that has a name.
     *
     * Call it before the records get their declaration, because `getDeclarationIndex()` looks up each one in the result.
     *
     * @param builder    Receives the entries.
     * @param fileIndex  File in `builder`.
     * @param document   Tree of the file.
     * @return Entry number of each declaration, for `getDeclarationIndex()`.
     */
    jam::HashMap<const jam::Document::Element*, int> addDeclarationEntries (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document) const;

    /**
     * @brief Returns the declaration that a record belongs to.
     *
     * A declaration belongs to its own entry. A use belongs to the nearest declaration around it. All languages and both
     * sources of records use this one rule.
     *
     * @param element             Element that holds the name.
     * @param tokenIndex          Index of the name in `Id::nameTokens`.
     * @param role                Roles of the record.
     * @param declarationIndices  Result of `addDeclarationEntries()`.
     * @return Entry number, or `SymbolDocument::noDeclaration` when the record has none.
     */
    static int getDeclarationIndex (const jam::Document::Element& element, int tokenIndex, int role, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices);

    /**
     * @brief Adds the records of one element. The language selects the names, the roles and the symbol numbers.
     *
     * `getSymbols()` calls it for each element of the tree. An element without a role adds nothing.
     *
     * @param builder             Receives the records.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param element             Element of the tree.
     * @param path                Full path of the file, for a language whose symbol numbers depend on it.
     * @param declarationIndices  Entry number of each declaration, for `getDeclarationIndex()`.
     */
    virtual void addRecords (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, std::string_view path, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const = 0;

    /**
     * @brief Adds the outline entry of one declaration. The language selects the name and the range.
     *
     * @param builder             Receives the entry.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param element             Declaration.
     * @param declarationIndices  Outline number of each declaration, for `getParentIndex()`.
     */
    virtual void addOutline (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const = 0;
};
