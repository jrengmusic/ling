/*******************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
********************************************************************************/

/**
 * @file ling_LanguageCore.h
 * @brief ABI-stable C++ support facade shielding dynamically loaded language plugins from internal JAM headers.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "jam_LanguageInterface.h"

namespace ling
{
class Words
{
public:
    Words();
    Words (std::initializer_list<unsigned long long> words);
    Words (Words&& other) noexcept;
    Words& operator= (Words&& other) noexcept;
    Words (const Words&) = delete;
    Words& operator= (const Words&) = delete;
    ~Words();

    void add (unsigned long long word);
    void set (int index, unsigned long long word);
    unsigned long long at (int index) const;
    int size() const;
    const unsigned long long* begin() const;
    const unsigned long long* end() const;
    void sort (const std::function<bool (unsigned long long first, unsigned long long second)>& isBefore);

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class WordLists
{
public:
    WordLists();
    WordLists (WordLists&& other) noexcept;
    WordLists& operator= (WordLists&& other) noexcept;
    WordLists (const WordLists&) = delete;
    WordLists& operator= (const WordLists&) = delete;
    ~WordLists();

    void add (unsigned long long key, unsigned long long word);
    void insert (unsigned long long key, int index, unsigned long long word);
    void removeRange (unsigned long long key, int start, int count);
    void set (unsigned long long key, int index, unsigned long long word);
    bool contains (unsigned long long key) const;
    int getSize (unsigned long long key) const;
    unsigned long long at (unsigned long long key, int index) const;
    bool isEmpty() const;
    void sort (unsigned long long key, const std::function<bool (unsigned long long first, unsigned long long second)>& isBefore);
    void applyToKeys (const std::function<void (unsigned long long key)>& function) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class WordMap
{
public:
    WordMap();
    WordMap (std::initializer_list<std::pair<int, const void*>> entries);
    WordMap (WordMap&& other) noexcept;
    WordMap& operator= (WordMap&& other) noexcept;
    WordMap (const WordMap&) = delete;
    WordMap& operator= (const WordMap&) = delete;
    ~WordMap();

    void add (unsigned long long key, unsigned long long word);
    void set (unsigned long long key, unsigned long long word);
    bool contains (unsigned long long key) const;
    unsigned long long at (unsigned long long key) const;
    const void* getAddress (unsigned long long key) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class WordSet
{
public:
    WordSet();
    WordSet (WordSet&& other) noexcept;
    WordSet& operator= (WordSet&& other) noexcept;
    WordSet (const WordSet&) = delete;
    WordSet& operator= (const WordSet&) = delete;
    ~WordSet();

    void add (unsigned long long word);
    bool contains (unsigned long long word) const;
    void applyToKeys (const std::function<void (unsigned long long key)>& function) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class TextMap
{
public:
    TextMap();
    TextMap (std::initializer_list<std::pair<std::string_view, int>> entries);
    TextMap (std::initializer_list<std::pair<std::string_view, const void*>> entries);
    TextMap (TextMap&& other) noexcept;
    TextMap& operator= (TextMap&& other) noexcept;
    TextMap (const TextMap&) = delete;
    TextMap& operator= (const TextMap&) = delete;
    ~TextMap();

    void add (std::string_view key, unsigned long long word);
    bool contains (std::string_view key) const;
    unsigned long long at (std::string_view key) const;
    const void* getAddress (std::string_view key) const;
    void applyToEntries (const std::function<void (std::string_view key, unsigned long long word)>& function) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class Texts
{
public:
    Texts();
    Texts (Texts&& other) noexcept;
    Texts& operator= (Texts&& other) noexcept;
    Texts (const Texts&) = delete;
    Texts& operator= (const Texts&) = delete;
    ~Texts();

    int add (std::string_view text);
    bool contains (std::string_view text) const;
    std::string_view get (int index) const;
    const char* getPointer (int index) const;
    int size() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class Pointers
{
public:
    Pointers();
    Pointers (Pointers&& other) noexcept;
    Pointers& operator= (Pointers&& other) noexcept;
    Pointers (const Pointers&) = delete;
    Pointers& operator= (const Pointers&) = delete;
    ~Pointers();

    void add (const char* pointer);
    const char* at (int index) const;
    int size() const;
    const char* const* begin() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class Tokens
{
public:
    Tokens();
    Tokens (Tokens&& other) noexcept;
    Tokens& operator= (Tokens&& other) noexcept;
    Tokens (const Tokens&) = delete;
    Tokens& operator= (const Tokens&) = delete;
    ~Tokens();

    void add (const jam::LanguageToken& token);
    const jam::LanguageToken& at (int index) const;
    int size() const;
    const jam::LanguageToken* begin() const;
    const jam::LanguageToken* end() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class LookupTable
{
public:
    LookupTable (std::initializer_list<std::pair<int, int>> entries);
    LookupTable (const LookupTable&) = delete;
    LookupTable& operator= (const LookupTable&) = delete;
    ~LookupTable();

    int operator[] (int key) const;
    const int* begin() const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class AddressTable
{
public:
    AddressTable (std::initializer_list<std::pair<int, const void*>> entries);
    AddressTable (const AddressTable&) = delete;
    AddressTable& operator= (const AddressTable&) = delete;
    ~AddressTable();

    const void* operator[] (int key) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class HalfWords
{
public:
    static unsigned long long pack (int first, int second);
    static int unpackFirst (unsigned long long bits);
    static int unpackSecond (unsigned long long bits);
};

class Wyhash
{
public:
    static unsigned long long hashBytes (const void* key, std::size_t length);
    static unsigned long long mix (unsigned long long first, unsigned long long second);
};

class Subprocess
{
public:
    static std::optional<std::string> getOutput (std::string_view commandLine, const char* workingDirectory);
};

class DynamicLibrary
{
public:
    explicit DynamicLibrary (const char* path);
    DynamicLibrary (const DynamicLibrary&) = delete;
    DynamicLibrary& operator= (const DynamicLibrary&) = delete;
    ~DynamicLibrary();

    void* getFunction (const char* name) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

class File
{
public:
    explicit File (const char* path);
    File (const File&) = delete;
    File& operator= (const File&) = delete;
    ~File();

    std::string loadFileAsString() const;
    void replaceWithText (std::string_view text) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation;
};

/**
 * @class JsonDocument
 * @brief Validates JSON array payloads inside language plugins without exposing internal JAM headers.
 *
 * Language plugins inspect compilation databases such as `compile_commands.json` before invoking external build tools.
 * This thin facade delegates to `jam::JsonDocument` behind the `languageCore` ABI boundary.
 *
 * @code{.cpp}
 * if (ling::JsonDocument::isValidArray (databaseBytes))
 *     loadCompilationDatabase (databasePath);
 * @endcode
 */
class JsonDocument
{
public:
    /**
     * @brief Checks whether `text` parses as a valid top-level JSON array.
     *
     * @param text  UTF-8 JSON text to validate.
     * @return `true` when `text` is syntactically valid JSON whose root value is an array.
     */
    static bool isValidArray (std::string_view text);
};

/**
 * @class MarkdownDocument
 * @brief Parses Markdown tables and formats cell diagnostics for language plugins behind an ABI-stable PIMPL facade.
 *
 * Language plugins validate and read custom manifest configuration tables or construction files without compiling
 * against `jam::MarkdownDocument`. Cell locations match `jam::MarkdownValidator::getLocation()` so plugin errors carry
 * identical `path:line:column` diagnostics.
 *
 * @code{.cpp}
 * const auto document { ling::MarkdownDocument::parse (markdownText, manifestPath) };
 *
 * if (document.isValid())
 *     for (int tableIndex { 0 }; tableIndex < document.getNumTables(); ++tableIndex)
 *         inspectTable (document.getTableId (tableIndex));
 * @endcode
 */
class MarkdownDocument
{
public:
    /** @brief Constructs an empty, invalid document wrapper. */
    MarkdownDocument();
    /**
     * @brief Moves ownership of the parsed Markdown AST from `other`.
     *
     * @param other  Source wrapper left empty after transfer.
     */
    MarkdownDocument (MarkdownDocument&& other) noexcept;
    /**
     * @brief Replaces this wrapper with the parsed Markdown AST from `other`.
     *
     * @param other  Source wrapper left empty after transfer.
     * @return Reference to `*this`.
     */
    MarkdownDocument& operator= (MarkdownDocument&& other) noexcept;
    /** @brief Non-copyable because the wrapper owns its `Implementation`. */
    MarkdownDocument (const MarkdownDocument&) = delete;
    /** @brief Non-copyable because the wrapper owns its `Implementation`. */
    MarkdownDocument& operator= (const MarkdownDocument&) = delete;
    /** @brief Releases the underlying `jam::MarkdownDocument` implementation. */
    ~MarkdownDocument();

    /**
     * @brief Parses UTF-8 Markdown `text` into an indexed table facade.
     *
     * @param text  UTF-8 Markdown source text.
     * @param path  Source file path embedded into cell location strings.
     * @return Wrapper whose `isValid()` returns `true` when parsing succeeded.
     */
    static MarkdownDocument parse (std::string_view text, std::string_view path);

    /**
     * @brief Checks whether `parse()` produced a valid Markdown AST.
     *
     * @return `true` when a parsed document is held; `false` on default-constructed or failed parses.
     */
    bool isValid() const noexcept;
    /**
     * @brief Returns the number of Markdown tables discovered in the document.
     *
     * @pre `isValid()` is `true`.
     * @return Count of tables in document order.
     */
    int getNumTables() const;
    /**
     * @brief Returns the section heading identifier owning table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()`.
     * @param tableIndex  Zero-based table index.
     * @return UTF-8 table identifier string.
     */
    std::string getTableId (int tableIndex) const;
    /**
     * @brief Formats the `path:line:column` diagnostic location of table `tableIndex`'s header.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()`.
     * @param tableIndex  Zero-based table index.
     * @return Formatted diagnostic location string.
     */
    std::string getHeaderLocation (int tableIndex) const;
    /**
     * @brief Returns the number of header columns in table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()`.
     * @param tableIndex  Zero-based table index.
     * @return Header column count.
     */
    int getNumHeaders (int tableIndex) const;
    /**
     * @brief Returns the normalized identifier of header column `columnIndex` in table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()` and `0 <= columnIndex and columnIndex < getNumHeaders (tableIndex)`.
     * @param tableIndex   Zero-based table index.
     * @param columnIndex  Zero-based column index.
     * @return UTF-8 column header name.
     */
    std::string getHeader (int tableIndex, int columnIndex) const;
    /**
     * @brief Returns the number of data rows in table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()`.
     * @param tableIndex  Zero-based table index.
     * @return Data row count excluding the header row.
     */
    int getNumRows (int tableIndex) const;
    /**
     * @brief Reads the trimmed text value of cell `(rowIndex, column)` in table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()` and `0 <= rowIndex and rowIndex < getNumRows (tableIndex)`.
     * @param tableIndex  Zero-based table index.
     * @param rowIndex    Zero-based data row index.
     * @param column      Column header identifier.
     * @return UTF-8 cell value, or empty string when `column` is absent.
     */
    std::string getCellValue (int tableIndex, int rowIndex, std::string_view column) const;
    /**
     * @brief Formats the `path:line:column` diagnostic location of cell `(rowIndex, column)` in table `tableIndex`.
     *
     * @pre `0 <= tableIndex and tableIndex < getNumTables()` and `0 <= rowIndex and rowIndex < getNumRows (tableIndex)`.
     * @param tableIndex  Zero-based table index.
     * @param rowIndex    Zero-based data row index.
     * @param column      Column header identifier.
     * @return Formatted diagnostic location string.
     */
    std::string getCellLocation (int tableIndex, int rowIndex, std::string_view column) const;

private:
    struct Implementation;
    /** @brief Opaque PIMPL storage owning the parsed `jam::MarkdownDocument` and table pointers. */
    std::unique_ptr<Implementation> implementation;
};
}
