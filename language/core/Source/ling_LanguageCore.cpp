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

#include "ling_LanguageCore.h"
#include <jam.h>

static constexpr int capacity { 512 };

namespace ling
{
struct Words::Implementation
{
    jam::Array<unsigned long long> words;
};

Words::Words()
    : implementation { std::make_unique<Implementation>() }
{
}

Words::Words (std::initializer_list<unsigned long long> words)
    : implementation { std::make_unique<Implementation>() }
{
    implementation->words.insertArray (0, words.begin(), static_cast<int> (words.size()));
}

Words::Words (Words&& other) noexcept = default;
Words& Words::operator= (Words&& other) noexcept = default;
Words::~Words() = default;

void Words::add (unsigned long long word)
{
    implementation->words.add (word);
}

void Words::set (int index, unsigned long long word)
{
    implementation->words.set (index, word);
}

unsigned long long Words::at (int index) const
{
    return implementation->words.at (index);
}

int Words::size() const
{
    return implementation->words.size();
}

const unsigned long long* Words::begin() const
{
    return implementation->words.data();
}

const unsigned long long* Words::end() const
{
    return implementation->words.data() + implementation->words.size();
}

void Words::sort (const std::function<bool (unsigned long long first, unsigned long long second)>& isBefore)
{
    std::stable_sort (implementation->words.data(), implementation->words.data() + implementation->words.size(), isBefore);
}

struct WordLists::Implementation
{
    jam::HashMap<unsigned long long, jam::Array<unsigned long long>> lists;
};

WordLists::WordLists()
    : implementation { std::make_unique<Implementation>() }
{
}

WordLists::WordLists (WordLists&& other) noexcept = default;
WordLists& WordLists::operator= (WordLists&& other) noexcept = default;
WordLists::~WordLists() = default;

void WordLists::add (unsigned long long key, unsigned long long word)
{
    const auto [listEntry, isListAdded] { implementation->lists.try_emplace (key) };
    auto& [listKey, words] { *listEntry };

    words.add (word);
}

void WordLists::insert (unsigned long long key, int index, unsigned long long word)
{
    const auto [listEntry, isListAdded] { implementation->lists.try_emplace (key) };
    auto& [listKey, words] { *listEntry };

    words.insert (index, word);
}

void WordLists::removeRange (unsigned long long key, int start, int count)
{
    implementation->lists.at (key).removeRange (start, count);
}

void WordLists::set (unsigned long long key, int index, unsigned long long word)
{
    implementation->lists.at (key).set (index, word);
}

bool WordLists::contains (unsigned long long key) const
{
    return implementation->lists.contains (key);
}

int WordLists::getSize (unsigned long long key) const
{
    if (const auto found { implementation->lists.find (key) }; found != implementation->lists.end())
    {
        const auto& [foundKey, words] { *found };
        return words.size();
    }

    return 0;
}

bool WordLists::isEmpty() const
{
    return implementation->lists.empty();
}

unsigned long long WordLists::at (unsigned long long key, int index) const
{
    return implementation->lists.at (key).at (index);
}

void WordLists::sort (unsigned long long key, const std::function<bool (unsigned long long first, unsigned long long second)>& isBefore)
{
    auto& found { implementation->lists.at (key) };
    std::stable_sort (found.data(), found.data() + found.size(), isBefore);
}

void WordLists::applyToKeys (const std::function<void (unsigned long long key)>& function) const
{
    for (const auto& [key, words] : implementation->lists)
        function (key);
}

struct WordMap::Implementation
{
    jam::HashMap<unsigned long long, unsigned long long> map;
};

WordMap::WordMap()
    : implementation { std::make_unique<Implementation>() }
{
}

WordMap::WordMap (std::initializer_list<std::pair<int, const void*>> entries)
    : implementation { std::make_unique<Implementation>() }
{
    for (const auto& [key, pointer] : entries)
        implementation->map.emplace (static_cast<unsigned long long> (key), reinterpret_cast<std::uintptr_t> (pointer));
}

WordMap::WordMap (WordMap&& other) noexcept = default;
WordMap& WordMap::operator= (WordMap&& other) noexcept = default;
WordMap::~WordMap() = default;

void WordMap::add (unsigned long long key, unsigned long long word)
{
    implementation->map.try_emplace (key, word);
}

void WordMap::set (unsigned long long key, unsigned long long word)
{
    implementation->map.set (key, word);
}

bool WordMap::contains (unsigned long long key) const
{
    return implementation->map.contains (key);
}

unsigned long long WordMap::at (unsigned long long key) const
{
    return implementation->map.at (key);
}

const void* WordMap::getAddress (unsigned long long key) const
{
    return reinterpret_cast<const void*> (static_cast<std::uintptr_t> (at (key)));
}

struct WordSet::Implementation
{
    jam::HashSet<unsigned long long> set;
};

WordSet::WordSet()
    : implementation { std::make_unique<Implementation>() }
{
}

WordSet::WordSet (WordSet&& other) noexcept = default;
WordSet& WordSet::operator= (WordSet&& other) noexcept = default;
WordSet::~WordSet() = default;

void WordSet::add (unsigned long long word)
{
    implementation->set.emplace (word);
}

bool WordSet::contains (unsigned long long word) const
{
    return implementation->set.contains (word);
}

void WordSet::applyToKeys (const std::function<void (unsigned long long key)>& function) const
{
    for (const auto& key : implementation->set)
        function (key);
}

struct TextMap::Implementation
{
    jam::HashMap<jam::String, unsigned long long> map;
};

TextMap::TextMap()
    : implementation { std::make_unique<Implementation>() }
{
}

TextMap::TextMap (std::initializer_list<std::pair<std::string_view, int>> entries)
    : implementation { std::make_unique<Implementation>() }
{
    for (const auto& [key, word] : entries)
        implementation->map.emplace (jam::String { key }, static_cast<unsigned long long> (word));
}

TextMap::TextMap (std::initializer_list<std::pair<std::string_view, const void*>> entries)
    : implementation { std::make_unique<Implementation>() }
{
    for (const auto& [key, pointer] : entries)
        implementation->map.emplace (jam::String { key }, reinterpret_cast<std::uintptr_t> (pointer));
}

TextMap::TextMap (TextMap&& other) noexcept = default;
TextMap& TextMap::operator= (TextMap&& other) noexcept = default;
TextMap::~TextMap() = default;

void TextMap::add (std::string_view key, unsigned long long word)
{
    implementation->map.try_emplace (jam::String { key }, word);
}

bool TextMap::contains (std::string_view key) const
{
    return implementation->map.contains (key);
}

unsigned long long TextMap::at (std::string_view key) const
{
    return implementation->map.at (key);
}

const void* TextMap::getAddress (std::string_view key) const
{
    return reinterpret_cast<const void*> (static_cast<std::uintptr_t> (at (key)));
}

void TextMap::applyToEntries (const std::function<void (std::string_view key, unsigned long long word)>& function) const
{
    for (const auto& [key, word] : implementation->map)
        function (key, word);
}

struct Texts::Implementation
{
    jam::Array<jam::String> texts;
    jam::HashSet<unsigned long long> present;
};

Texts::Texts()
    : implementation { std::make_unique<Implementation>() }
{
}

Texts::Texts (Texts&& other) noexcept = default;
Texts& Texts::operator= (Texts&& other) noexcept = default;
Texts::~Texts() = default;

int Texts::add (std::string_view text)
{
    implementation->present.emplace (jam::Wyhash::hashBytes (text.data(), text.size()));
    implementation->texts.add (jam::String { text });
    return implementation->texts.size() - 1;
}

bool Texts::contains (std::string_view text) const
{
    return implementation->present.contains (jam::Wyhash::hashBytes (text.data(), text.size()));
}

std::string_view Texts::get (int index) const
{
    return implementation->texts.at (index).view();
}

const char* Texts::getPointer (int index) const
{
    return implementation->texts.at (index).c_str();
}

int Texts::size() const
{
    return implementation->texts.size();
}

struct Pointers::Implementation
{
    jam::Array<const char*> pointers;
};

Pointers::Pointers()
    : implementation { std::make_unique<Implementation>() }
{
}

Pointers::Pointers (Pointers&& other) noexcept = default;
Pointers& Pointers::operator= (Pointers&& other) noexcept = default;
Pointers::~Pointers() = default;

void Pointers::add (const char* pointer)
{
    implementation->pointers.add (pointer);
}

const char* Pointers::at (int index) const
{
    return implementation->pointers.at (index);
}

int Pointers::size() const
{
    return implementation->pointers.size();
}

const char* const* Pointers::begin() const
{
    return implementation->pointers.data();
}

struct Tokens::Implementation
{
    jam::Array<jam::LanguageToken> tokens;
};

Tokens::Tokens()
    : implementation { std::make_unique<Implementation>() }
{
}

Tokens::Tokens (Tokens&& other) noexcept = default;
Tokens& Tokens::operator= (Tokens&& other) noexcept = default;
Tokens::~Tokens() = default;

void Tokens::add (const jam::LanguageToken& token)
{
    implementation->tokens.add (token);
}

const jam::LanguageToken& Tokens::at (int index) const
{
    return implementation->tokens.at (index);
}

int Tokens::size() const
{
    return implementation->tokens.size();
}

const jam::LanguageToken* Tokens::begin() const
{
    return implementation->tokens.data();
}

const jam::LanguageToken* Tokens::end() const
{
    return implementation->tokens.data() + implementation->tokens.size();
}

template <typename Value>
static jam::LookupTable<int, Value, capacity> getLookupTable (std::initializer_list<std::pair<int, Value>> entries)
{
    EXPECT (entries.size() > 0 and entries.size() <= static_cast<std::size_t> (capacity));

    jam::LookupEntry<int, Value> rows[capacity] {};
    jam::Span<jam::LookupEntry<int, Value>> rowSpan { rows };
    int index { 0 };

    for (const auto& [key, value] : entries)
    {
        rowSpan.at (static_cast<std::size_t> (index)) = { key, value };
        ++index;
    }

    for (; index < capacity; ++index)
        rowSpan.at (static_cast<std::size_t> (index)) = rowSpan.at (0);

    return jam::LookupTable<int, Value, capacity> (rows);
}

struct LookupTable::Implementation
{
    jam::LookupTable<int, int, capacity> table;
};

LookupTable::LookupTable (std::initializer_list<std::pair<int, int>> entries)
    : implementation { std::make_unique<Implementation> (Implementation { getLookupTable (entries) }) }
{
}

LookupTable::~LookupTable() = default;

int LookupTable::operator[] (int key) const
{
    return implementation->table[key];
}

const int* LookupTable::begin() const
{
    return &*implementation->table.begin();
}

struct AddressTable::Implementation
{
    jam::LookupTable<int, const void*, capacity> table;
};

AddressTable::AddressTable (std::initializer_list<std::pair<int, const void*>> entries)
    : implementation { std::make_unique<Implementation> (Implementation { getLookupTable (entries) }) }
{
}

AddressTable::~AddressTable() = default;

const void* AddressTable::operator[] (int key) const
{
    return implementation->table[key];
}

unsigned long long HalfWords::pack (int first, int second)
{
    return jam::Union<std::int32_t, std::int32_t>::pack (first, second).bits;
}

int HalfWords::unpackFirst (unsigned long long bits)
{
    return jam::Union<std::int32_t, std::int32_t> { bits }.unpack<0>();
}

int HalfWords::unpackSecond (unsigned long long bits)
{
    return jam::Union<std::int32_t, std::int32_t> { bits }.unpack<1>();
}

unsigned long long Wyhash::hashBytes (const void* key, std::size_t length)
{
    return jam::Wyhash::hashBytes (key, length);
}

unsigned long long Wyhash::mix (unsigned long long first, unsigned long long second)
{
    return jam::Wyhash::mix (first, second);
}

std::optional<std::string> Subprocess::getOutput (std::string_view commandLine, const char* workingDirectory)
{
    jam::ChildProcess process;

    if (process.start (jam::ChildProcess::getArguments (commandLine), jam::File { std::string_view { workingDirectory } }))
    {
        const auto output { process.readAllProcessOutput() };

        process.waitForProcessToFinish (jam::ChildProcess::waitForever);

        if (process.getExitCode() == 0)
            return std::string { output.view() };
    }

    return std::nullopt;
}

struct DynamicLibrary::Implementation
{
    jam::DynamicLibrary library;
};

DynamicLibrary::DynamicLibrary (const char* path)
    : implementation { std::make_unique<Implementation> (Implementation { jam::DynamicLibrary { std::string_view { path } } }) }
{
}

DynamicLibrary::~DynamicLibrary() = default;

void* DynamicLibrary::getFunction (const char* name) const
{
    return implementation->library.getFunction (std::string_view { name });
}

struct File::Implementation
{
    jam::File file;
};

File::File (const char* path)
    : implementation { std::make_unique<Implementation> (Implementation { jam::File { std::string_view { path } } }) }
{
}

File::~File() = default;

std::string File::loadFileAsString() const
{
    return std::string { implementation->file.loadFileAsString().view() };
}

void File::replaceWithText (std::string_view text) const
{
    [[maybe_unused]] const auto result { implementation->file.replaceWithText (text) };
    EXPECT (result.wasOk());
}
bool JsonDocument::isValidArray (std::string_view text)
{
    const auto document { jam::JsonDocument::read (text) };
    return document != nullptr and document->getValue().type == ::map::JsonTokenType::array;
}

struct MarkdownDocument::Implementation
{
    std::unique_ptr<jam::MarkdownDocument> document;
    jam::Array<const jam::Document::Element*> tables;
};

MarkdownDocument::MarkdownDocument()
    : implementation { std::make_unique<Implementation>() }
{
}

MarkdownDocument::MarkdownDocument (MarkdownDocument&& other) noexcept = default;
MarkdownDocument& MarkdownDocument::operator= (MarkdownDocument&& other) noexcept = default;
MarkdownDocument::~MarkdownDocument() = default;

MarkdownDocument MarkdownDocument::parse (std::string_view text, std::string_view path)
{
    MarkdownDocument result;
    result.implementation->document = jam::MarkdownDocument::parse (text, jam::String { path });

    if (result.implementation->document != nullptr)
        result.implementation->tables = result.implementation->document->getTables();

    return result;
}

bool MarkdownDocument::isValid() const noexcept
{
    return implementation->document != nullptr;
}

int MarkdownDocument::getNumTables() const
{
    return implementation->tables.size();
}

std::string MarkdownDocument::getTableId (int tableIndex) const
{
    return std::string { implementation->tables.at (tableIndex)->id.toString().view() };
}

std::string MarkdownDocument::getHeaderLocation (int tableIndex) const
{
    const auto* table { implementation->tables.at (tableIndex) };
    return std::string { jam::MarkdownValidator::getLocation (*table, *table, std::string_view {}).view() };
}

int MarkdownDocument::getNumHeaders (int tableIndex) const
{
    return implementation->document->getTableHeaders (*implementation->tables.at (tableIndex)).size();
}

std::string MarkdownDocument::getHeader (int tableIndex, int columnIndex) const
{
    const auto headers { implementation->document->getTableHeaders (*implementation->tables.at (tableIndex)) };
    return std::string { headers.at (columnIndex).toString().view() };
}

int MarkdownDocument::getNumRows (int tableIndex) const
{
    return implementation->document->getTableRows (*implementation->tables.at (tableIndex)).size();
}

std::string MarkdownDocument::getCellValue (int tableIndex, int rowIndex, std::string_view column) const
{
    const auto* table { implementation->tables.at (tableIndex) };
    const auto rows { implementation->document->getTableRows (*table) };
    return std::string { implementation->document->getTableValue (*rows.at (rowIndex), jam::Identifier { column }).view() };
}

std::string MarkdownDocument::getCellLocation (int tableIndex, int rowIndex, std::string_view column) const
{
    const auto* table { implementation->tables.at (tableIndex) };
    const auto rows { implementation->document->getTableRows (*table) };
    return std::string { jam::MarkdownValidator::getLocation (*table, *rows.at (rowIndex), column).view() };
}
}
