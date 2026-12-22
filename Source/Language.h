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
     * @param callbacks      Receives the records.
     * @return Zero for success.
     */
    virtual int index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const jam::LanguageCallbacks& callbacks) const = 0;

    /**
     * @brief Tells whether `index()` gives more than `parse()`.
     *
     * @return `false` when the records of the parse are final.
     */
    virtual bool hasIndex() const = 0;

    /**
     * @brief Finds the files of this language in a project, and the units that must be indexed.
     *
     * The language gets the toolchain rows of the manifest and takes the rows that it knows. All languages get the same
     * rows.
     *
     * @param arguments       Words of all rows, one row after the other. The first word of a row is its command.
     * @param argumentCounts  Number of words of each row.
     * @param rowCount        Number of rows.
     * @param directory       Folder of the project.
     * @param cacheDirectory  Folder where the language can write files for the project.
     * @param callbacks       Receives each unit, each file whose change means a new search, and each message.
     * @return Zero for success.
     */
    virtual int addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const jam::LanguageCallbacks& callbacks) const = 0;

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
     * `parse()` calls it for a new tree. Call it for a tree from `read()`, because a swap file holds no symbols.
     *
     * @param document  Tree from this language.
     * @param path      Full path of the file.
     * @return Symbols of the file.
     */
    virtual std::unique_ptr<SymbolDocument> getSymbols (const jam::Document& document, std::string_view path) const = 0;

    /**
     * @brief Returns the index of the name itself in a qualified name.
     *
     * The tokens of the name `Processor::Events::add` are the scopes and then the name. The last one names the element.
     *
     * @param element  Element with name tokens.
     * @return Index in `Id::nameTokens`, or -1 when the list is empty.
     */
    static int getLastTokenIndex (const jam::Document::Element& element);

protected:
    /**
     * @brief Adds the outline of a file.
     *
     * Gives each declaration its number first, so that `addOutline()` can name a parent.
     *
     * @param builder       Receives the entries.
     * @param fileIndex     File in `builder`.
     * @param document      Tree of the file.
     * @param declarations  Declarations in the order of the text.
     */
    void addOutlines (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Array<const jam::Document::Element*>& declarations) const;

    /**
     * @brief Finds the declaration that contains an element.
     *
     * @param element             Element that needs a parent.
     * @param declarationIndices  Outline number of each declaration.
     * @return Number of the nearest declaration around the element, or `SymbolDocument::noParent`.
     */
    static int getParentIndex (const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices);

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
