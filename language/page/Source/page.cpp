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

#include <JuceHeader.h>

static constexpr std::string_view baseSheet { "style.css" };
static constexpr std::string_view pageSheet { "page.css" };
static constexpr std::string_view sheetSeparator { "/" };

static int getTerminalColumns()
{
    static constexpr int defaultColumns { 80 };
    const auto columns { jam::TerminalReader {}.getBounds().getWidth() };
    return columns > 0 ? columns : defaultColumns;
}

static void addStyleSheet (jam::Strings& names, std::string_view folder, const jam::String& text)
{
    jam::String name;
    jam::String::appendBytes (name, folder);
    jam::String::appendBytes (name, sheetSeparator);
    jam::String::appendBytes (name, baseSheet);

    if (jam::CssDocument::getOrCreate (jam::Identifier { name }, [text] { return text; }) != nullptr)
        names.add (name);
}

static jam::Strings getStyleSheets (std::string_view themeSheet, std::string_view gridSheet)
{
    static constexpr std::string_view themeFolder { "theme" };
    static constexpr std::string_view gridFolder { "grid" };
    jam::Strings names;
    names.add (baseSheet);
    addStyleSheet (names, pageSheet, BinaryData::getString (jam::Strings::fromView (pageSheet)));

    if (not themeSheet.empty())
        addStyleSheet (names, themeFolder, jam::String { themeSheet });

    if (not gridSheet.empty())
        addStyleSheet (names, gridFolder, jam::String { gridSheet });

    return names;
}

static jam::Properties<jam::PropertyValue> getProperties (const juce::StringPairArray& properties)
{
    jam::Properties<jam::PropertyValue> named;
    const auto& keys { properties.getAllKeys() };
    const auto& values { properties.getAllValues() };

    for (int index { 0 }; index < properties.size(); ++index)
        if (values[index].isNotEmpty())
            named.set (jam::Identifier { jam::String { keys[index] } }, jam::String { values[index] });

    return named;
}

static bool isCallToken (std::string_view text, const jam::Document::Token& token)
{
    const auto nextIndex { token.span.getEnd() };
    return nextIndex < text.size() and text.at (nextIndex) == '(';
}

static jam::Document::Tokens getSyntax (std::string_view text, const jam::Document::Tokens& tokens, juce::Range<size_t> span)
{
    static constexpr int noColour { -1 };
    static const jam::LookupTable<int, int, map::SyntaxTokenType::base + 1> colours
    {
        { map::SyntaxTokenType::base, noColour },
        { map::SyntaxTokenType::keyword, static_cast<int> (map::ColourId::markdownSyntaxKeywordColourId) },
        { map::SyntaxTokenType::string, static_cast<int> (map::ColourId::markdownSyntaxStringColourId) },
        { map::SyntaxTokenType::comment, static_cast<int> (map::ColourId::markdownSyntaxCommentColourId) },
        { map::SyntaxTokenType::number, static_cast<int> (map::ColourId::markdownSyntaxNumberColourId) },
        { map::SyntaxTokenType::punctuation, static_cast<int> (map::ColourId::markdownSyntaxPunctuationColourId) },
        { map::SyntaxTokenType::identifier, static_cast<int> (map::ColourId::markdownCodeTextColourId) }
    };

    jam::Document::Tokens syntax;

    for (const auto& token : tokens)
    {
        const auto colour { colours[token.type] };
        const auto start { jam::Math::max (token.span.getStart(), span.getStart()) };
        const auto end { jam::Math::min (token.span.getEnd(), span.getEnd()) };

        if (colour != noColour and start < end and (token.type != map::SyntaxTokenType::identifier or isCallToken (text, token)))
            syntax.add (jam::Document::Token { start - span.getStart(), end - span.getStart(), colour });
    }

    return syntax;
}

static jam::Document::Numbers getNumbers (juce::Span<const int> values, juce::Range<int> lineIndexes)
{
    jam::Document::Numbers numbers;

    if (not values.empty())
    {
        assert (lineIndexes.getEnd() <= static_cast<int> (values.size()) and "getNumbers: the line indexes lie within the values");

        for (int index { lineIndexes.getStart() }; index < lineIndexes.getEnd(); ++index)
            numbers.add (static_cast<double> (values[static_cast<size_t> (index)]));
    }

    return numbers;
}

static jam::Document::Tokens getHighlights (juce::Span<const juce::Range<int>> highlights, juce::Range<int> lines)
{
    jam::Document::Tokens highlightTokens;

    for (const auto& highlight : highlights)
    {
        const auto start { jam::Math::max (highlight.getStart(), lines.getStart()) };
        const auto end { jam::Math::min (highlight.getEnd(), lines.getEnd()) };

        if (start < end)
            highlightTokens.add (jam::Document::Token { static_cast<size_t> (start - lines.getStart()), static_cast<size_t> (end - lines.getStart()) });
    }

    return highlightTokens;
}

static size_t getLinesEnd (std::string_view text, size_t offset, int numLines)
{
    static constexpr char newlineByte { '\n' };
    size_t end { offset };

    for (int count { 0 }; count < numLines; ++count)
        end = jam::Math::min (jam::simd::findByte (text.data(), text.size(), end, newlineByte) + 1, text.size());

    return end;
}

static void addBlocks (jam::TerminalPage& page, std::string_view text, const jam::Document::Tokens& tokens, const juce::StringPairArray& properties,
                       juce::Span<const juce::Range<int>> lines, juce::Span<const int> numbers, juce::Span<const int> changes,
                       juce::Span<const juce::Range<int>> highlights)
{
    static constexpr int firstLineNumber { 1 };
    size_t lineOffset { 0 };
    int lineNumber { firstLineNumber };

    for (size_t index { 0 }; index < lines.size(); ++index)
    {
        const auto& range { lines[index] };
        assert (range.getStart() >= lineNumber and "addBlocks: the range starts at or after the current line");

        const auto blockStart { getLinesEnd (text, lineOffset, range.getStart() - lineNumber) };
        const auto blockEnd { getLinesEnd (text, blockStart, range.getLength()) };
        const juce::Range<int> lineIndexes { range.getStart() - firstLineNumber, range.getEnd() - firstLineNumber };

        page.addFile (text.substr (blockStart, blockEnd - blockStart),
                      index == 0 ? getProperties (properties) : jam::Properties<jam::PropertyValue> {},
                      getSyntax (text, tokens, juce::Range<size_t> { blockStart, blockEnd }),
                      getNumbers (numbers, lineIndexes),
                      getNumbers (changes, lineIndexes),
                      getHighlights (highlights, range));

        lineOffset = blockEnd;
        lineNumber = range.getEnd();
    }
}

static void setPage (jam::TerminalPage& page, std::string_view text, const jam::Document::Tokens& tokens, const juce::StringPairArray& properties,
                     int columns, bool isWrapping, juce::Span<const juce::Range<int>> lines, juce::Span<const int> numbers,
                     juce::Span<const int> changes, juce::Span<const juce::Range<int>> highlights)
{
    page.setSize (columns > 0 ? columns : getTerminalColumns(), 0);
    page.setLineNumbersShown (not numbers.empty());
    page.setLineChangesShown (not changes.empty());
    page.setWordWrap (isWrapping);
    addBlocks (page, text, tokens, properties, lines, numbers, changes, highlights);
    page.setFiles();
}

static std::unique_ptr<jam::TerminalPage> getTerminalPage (std::string_view themeSheet, std::string_view gridSheet)
{
    return std::make_unique<jam::TerminalPage> (jam::ResourceFetchers { BinaryData::fetcher }, getStyleSheets (themeSheet, gridSheet));
}

#if defined (_WIN32)
extern "C" __declspec (dllexport)
#else
extern "C" __attribute__ ((visibility ("default")))
#endif
int ling_write_page (std::string_view text, const jam::Document::Tokens& tokens, const juce::StringPairArray& properties,
                     std::string_view themeSheet, std::string_view gridSheet, int columns, bool isWrapping,
                     juce::Span<const juce::Range<int>> lines, juce::Span<const int> numbers, juce::Span<const int> changes,
                     juce::Span<const juce::Range<int>> highlights, juce::OutputStream& output)
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };
    auto page { getTerminalPage (themeSheet, gridSheet) };

    setPage (*page, text, tokens, properties, columns, isWrapping, lines, numbers, changes, highlights);

    if (not isWrapping)
        page->setSize (jam::Math::max (page->getWidth(), page->getContentWidth()), 0);

    page->writeToStream (output);
    return 1;
}

#if defined (_WIN32)
extern "C" __declspec (dllexport)
#else
extern "C" __attribute__ ((visibility ("default")))
#endif
int ling_run_page (std::string_view text, const jam::Document::Tokens& tokens, const juce::StringPairArray& properties,
                   std::string_view themeSheet, std::string_view gridSheet, int columns, bool isWrapping,
                   juce::Span<const juce::Range<int>> lines, juce::Span<const int> numbers, juce::Span<const int> changes,
                   juce::Span<const juce::Range<int>> highlights, bool isAlwaysShown)
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    jam::SharedInstance<jam::SharedDocuments> documents { std::in_place };
    auto page { getTerminalPage (themeSheet, gridSheet) };

    setPage (*page, text, tokens, properties, columns, isWrapping, lines, numbers, changes, highlights);

    jam::TerminalReader reader;
    const auto bounds { reader.getBounds() };

    if ((isAlwaysShown or page->getContentHeight() > bounds.getHeight()) and reader.open())
    {
        reader.run (std::move (page));
        return 1;
    }

    return 0;
}
