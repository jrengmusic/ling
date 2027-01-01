/**
 * @file BuiltInLanguage.h
 * @brief The base of the markup languages that ling contains.
 */
#pragma once
#include <jam.h>
#include "generated/Generated.h"
#include "Language.h"
#include "Legend.h"

/**
 * @class BuiltInLanguage
 * @brief Makes a language from a parser and two tables.
 *
 * A markup file needs no compiler: its headings, keys, rules and links are all in the text. A language of this type
 * therefore gives final records with the parse, and has no index step. Its units come from the glob tables of the
 * manifest, because a markup file is in no compiler database.
 *
 * A subclass writes `parse()` and `read()`. The tables, which `cast` generates, state the rest:
 * - `Elements` maps an element to its role and its symbol type. The key is the identifier of the element, or the index of a
 *   name token for a grammar whose elements are all of one type.
 * - `TokenTypes` maps a token type to a name in `Legend`.
 *
 * Override `getSymbol()` when a name can refer to another file, such as a link.
 *
 * @code{.cpp}
 * class CssLanguage : public BuiltInLanguage<map::CssElements, map::CssTokenType>
 * {
 * public:
 *     using BuiltInLanguage<map::CssElements, map::CssTokenType>::BuiltInLanguage;
 *
 *     std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> parse (std::string_view text, std::string_view path) const override
 *     {
 *         return getParsed (jam::CssDocument::parse (text), path);
 *     }
 *
 *     std::unique_ptr<jam::Document> read (std::string_view text, std::string_view stored) const override
 *     {
 *         return jam::CssDocument::read (text, stored);
 *     }
 * };
 * @endcode
 *
 * @tparam Elements    Table from an element to its role and symbol type.
 * @tparam TokenTypes  Table from a token type to its name.
 */
template <typename Elements, typename TokenTypes>
class BuiltInLanguage : public Language
{
public:
    /**
     * @brief Creates the language for one file extension.
     *
     * @param extensionToUse  Extension without a dot, such as `md`.
     */
    explicit BuiltInLanguage (std::string_view extensionToUse) : extension { extensionToUse } {}

    /**
     * @brief Returns the general message for a text that cannot be parsed. These parsers give no reason.
     *
     * @return Failure with `text::Diagnostics::failLanguageParse`.
     */
    jam::Result isValid (std::string_view) const override
    {
        return jam::Result::fail (text::Diagnostics::failLanguageParse);
    }

    /**
     * @brief Does nothing, because the records of the parse are final.
     *
     * @return Zero.
     */
    int index (const char* const*, int, const char*, const char* const*, const char* const*, int, const char* const*, const int*, int, const jam::LanguageCallbacks&) const override
    {
        return 0;
    }

    /**
     * @brief Signals that `parse()` produces complete records without background semantic indexing.
     *
     * `Processor` promotes `parse()` symbols directly to the semantic tier and skips `IndexCoordinator` worker dispatch
     * for languages that return `false`.
     *
     * @return `false`.
     */
    bool hasIndex() const override
    {
        return false;
    }

    /**
     * @brief Reports each file of this extension matched by manifest glob rows.
     *
     * Ignores compiler toolchain rows and custom configuration tables. Each matched file becomes a standalone unit with
     * no dependencies.
     *
     * @param arguments       Flattened words of all toolchain rows (`[argument, command, wildcard]` per glob row).
     * @param argumentCounts  Number of words in each toolchain row.
     * @param rowCount        Number of toolchain rows in `argumentCounts`.
     * @param directory       Project root directory.
     * @param callbacks       Callback table that receives each matched file as a standalone unit.
     * @return Zero.
     */
    int addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char*, const char*, const char*, const char* const*, int, const char* const*, const int*, int, const jam::LanguageCallbacks& callbacks) const override
    {
        const jam::Span<const int> counts { argumentCounts, static_cast<size_t> (rowCount) };
        size_t wordCount { 0 };

        for (const auto count : counts)
            wordCount += static_cast<size_t> (count);

        const jam::Span<const char* const> words { arguments, wordCount };
        size_t offset { 0 };

        for (const auto count : counts)
        {
            if (count >= 3)
            {
                const jam::Identifier command { words.at (offset + 1) };

                if (command == Id::sourceGlob or command == Id::layoutGlob or command == Id::binary)
                    addUnits (jam::File { std::string_view { words.at (offset + 2) } }, directory, callbacks);
            }

            offset += static_cast<size_t> (count);
        }

        return 0;
    }

    /**
     * @brief Returns an empty list, because a markup file has no pair.
     *
     * @return Empty list.
     */
    jam::Strings getCounterparts (std::string_view) const override
    {
        return {};
    }

    /**
     * @brief Tells whether an element has a role in the `Elements` table.
     *
     * @param element  Element of the tree. One that is not in the table has no role.
     * @param role     Bits from `jam::LanguageRole`.
     * @return `true` when the element has one of the roles.
     */
    bool hasRole (const jam::Document::Element& element, int role) const override
    {
        const auto& elements { getElements() };
        const auto row { elements.find (getKey (element, getLastTokenIndex (element), static_cast<const typename Elements::key_type*> (nullptr))) };

        if (row != elements.end())
        {
            const auto& [key, roleType] { *row };
            return (roleType.template unpack<0>() & role) != 0;
        }

        return false;
    }

    /**
     * @brief Returns the symbol type of an element from the `Elements` table.
     *
     * @param element  Element that is in the table. Test it with `hasRole()` first.
     * @return Number of the LSP symbol kind.
     */
    int getSymbolType (const jam::Document::Element& element) const override
    {
        const auto& elements { getElements() };
        const auto key { getKey (element, getLastTokenIndex (element), static_cast<const typename Elements::key_type*> (nullptr)) };

        return static_cast<int> (elements.at (key).template unpack<1>());
    }

    /**
     * @brief Returns the color class of a token, by its name in the `TokenTypes` table.
     *
     * @param tokenType  Token type of the grammar.
     * @return Index in `Legend::getTypes()`.
     */
    int getSemanticType (int tokenType) const override
    {
        static const TokenTypes tokenTypes;

        return Legend::getTypeIndex (tokenTypes.get (tokenType));
    }

    /**
     * @brief Returns no modifiers, because a markup token has none.
     *
     * @return Zero.
     */
    int getSemanticModifiers (int) const override
    {
        return noModifiers;
    }

    /**
     * @brief Returns the completion type for plain text.
     *
     * @return `lsp::CompletionItemType::Text`.
     */
    int getCompletionType (int) const override
    {
        return lsp::CompletionItemType::Text;
    }

protected:
    /**
     * @brief Returns the symbol number of a name.
     *
     * The number depends on the file, so the same heading in two files gives two symbols. Override it with a call to
     * `getLinkSymbol()` for a language with links.
     *
     * @param path  Full path of the file that holds the name.
     * @param name  Text of the name.
     * @return Symbol number.
     */
    virtual int64_t getSymbol (std::string_view path, std::string_view name, int) const
    {
        return getSymbolHash (path, name);
    }

    /**
     * @brief Returns the symbol number of the target of a link, so that a jump from the link goes to the target.
     *
     * A link has the form `path#anchor`. The target can be in a file that ling has not parsed, and this is no problem: the
     * number is a hash of the path and the anchor, so both sides compute the same one. A relative path starts at the folder
     * of the file. An empty path is the file itself. A name that is not a link gets its own number.
     *
     * @param path  Full path of the file that holds the token.
     * @param name  Text of the token.
     * @param role  Roles of the token. Only `jam::LanguageRole::reference` is a link.
     * @return Symbol number.
     */
    int64_t getLinkSymbol (std::string_view path, std::string_view name, int role) const
    {
        static constexpr const char* anchorSeparator { "#" };

        if ((role & jam::LanguageRole::reference) != 0)
        {
            const jam::String destination { name };
            const jam::String target { destination.upTo (anchorSeparator, false) };
            const jam::String anchor { destination.from (anchorSeparator, false) };

            if (target.isEmpty())
                return getSymbolHash (path, anchor);

            return getSymbolHash (jam::File { path }.getParentDirectory().getChildFile (target).getFullPathName(), anchor);
        }

        return BuiltInLanguage::getSymbol (path, name, role);
    }

    /**
     * @brief Returns the number of an anchor in a file.
     *
     * The anchor is converted to an identifier first, so a heading `My Title` and its anchor in a link give one number.
     *
     * @param path    Full path of the file that holds the anchor.
     * @param anchor  Heading, identifier or anchor.
     * @return Symbol number.
     */
    static int64_t getSymbolHash (std::string_view path, std::string_view anchor)
    {
        const jam::String text { jam::String::toValidId (anchor, true) };

        return static_cast<int64_t> (jam::Wyhash::fold (jam::Wyhash::hashBytes (path.data(), path.size()), jam::Wyhash::hashBytes (text.data(), text.size())));
    }

private:
    static constexpr int noModifiers { 0 };///< Modifier bits of each token.
    static constexpr int noQualifierLength { 0 };///< Length of the scope of each name. A markup name has none.

    const jam::String extension;///< Extension of the files, without a dot.

    /**
     * @brief Reports each file that a wildcard names, in sorted order.
     *
     * The order of a folder differs between file systems, and the order of the units is part of the result.
     *
     * @param wildcard   Folder and pattern of a glob row.
     * @param directory  Folder of the project.
     * @param callbacks  Receives each file as a unit.
     */
    void addUnits (const jam::File& wildcard, const char* directory, const jam::LanguageCallbacks& callbacks) const
    {
        if (wildcard.hasFileExtension (extension))
        {
            const auto files (wildcard.getParentDirectory().findChildFiles (jam::File::TypesOfFileToFind::findFiles, false, wildcard.getFileName()));
            jam::Strings paths;

            for (const auto& file : files)
                paths.add (file.getFullPathName());

            paths.sort();

            for (const auto& path : paths)
                callbacks.addUnit (callbacks.context, path.c_str(), directory, "", nullptr, 0, nullptr, 0, nullptr, 0);
        }
    }

    /**
     * @brief Returns the table, which the first call builds.
     *
     * @return Table from an element to its role and symbol type.
     */
    static const Elements& getElements()
    {
        static const Elements elements;
        return elements;
    }

    /**
     * @brief Returns the key for a table whose keys are element identifiers.
     *
     * The type of the last argument selects the overload, so a language states its key only in its table.
     *
     * @param element  Element of the tree.
     * @return Identifier of the element.
     */
    static jam::Identifier getKey (const jam::Document::Element& element, int, const jam::Identifier*)
    {
        return element.id;
    }

    /**
     * @brief Returns the key for a table whose keys are the indices of name tokens.
     *
     * @param tokenIndex  Index of the name token in its element.
     * @return The same index.
     */
    static int getKey (const jam::Document::Element&, int tokenIndex, const int*)
    {
        return tokenIndex;
    }

    /**
     * @brief Adds a record for each name of an element.
     *
     * A parser keeps an empty token for an optional part that is absent, so that the other parts keep their index. An
     * empty token gets no record.
     *
     * @param builder             Receives the records.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param element             Element of the tree.
     * @param path                Full path of the file, for the symbol numbers.
     * @param declarationIndices  Entry number of each declaration, for `getDeclarationIndex()`.
     */
    void addRecords (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, std::string_view path, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const override
    {
        const auto* names { element.get<jam::Document::Tokens> (Id::nameTokens) };
        const auto& elements { getElements() };

        for (int tokenIndex { 0 }; tokenIndex < names->size(); ++tokenIndex)
        {
            const auto& token { names->at (tokenIndex) };

            if (token.length() > 0)
            {
                if (const auto row { elements.find (getKey (element, tokenIndex, static_cast<const typename Elements::key_type*> (nullptr))) }; row != elements.end())
                {
                    const auto& [key, roleType] { *row };
                    const auto role { static_cast<int> (roleType.template unpack<0>()) };

                    builder.addSymbol (fileIndex,
                                       getSymbol (path, document.getView (token), role),
                                       static_cast<int32_t> (document.getLineNumber (token.offset())),
                                       static_cast<int32_t> (document.getColumnNumber (token.offset())),
                                       static_cast<int32_t> (token.length()),
                                       role,
                                       static_cast<int32_t> (roleType.template unpack<1>()),
                                       jam::LanguageCallbacks::noHover,
                                       nullptr,
                                       0,
                                       getDeclarationIndex (element, tokenIndex, role, declarationIndices));
                }
            }
        }
    }

    /**
     * @brief Adds the outline entry of a declaration, from its name to the end of its range.
     *
     * @param builder             Receives the entry.
     * @param fileIndex           File in `builder`.
     * @param document            Tree of the file.
     * @param element             Declaration.
     * @param declarationIndices  Outline number of each declaration.
     */
    void addOutline (SymbolDocument::Builder& builder, int fileIndex, const jam::Document& document, const jam::Document::Element& element, const jam::HashMap<const jam::Document::Element*, int>& declarationIndices) const override
    {
        const auto& name { element.get<jam::Document::Tokens> (Id::nameTokens)->last() };
        const auto& range { element.get<jam::Document::Tokens> (Id::range)->at (0) };
        const auto rangeEnd { range.offset() + range.length() };

        builder.addOutline (fileIndex,
                            static_cast<int32_t> (document.getLineNumber (name.offset())),
                            static_cast<int32_t> (document.getColumnNumber (name.offset())),
                            static_cast<int32_t> (document.getLineNumber (rangeEnd)),
                            static_cast<int32_t> (document.getColumnNumber (rangeEnd)),
                            static_cast<int32_t> (name.length()),
                            noQualifierLength,
                            getSymbolType (element),
                            getParentIndex (element, declarationIndices));
    }
};
