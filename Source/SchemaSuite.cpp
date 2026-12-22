#include "SchemaSuite.h"

#if LING_USING_SCHEMA
static constexpr std::string_view caseUri { "urn:jam:suite:case" };
static constexpr std::string_view tests { "tests" };

jam::Result SchemaSuite::run (const jam::File& folder)
{
    static constexpr std::string_view failed { " failed" };

    auto files (folder.findChildFiles (jam::File::TypesOfFileToFind::findFiles, false, jam::String { static_cast<char> (Chars::asterisk) } + Id::jsonExtension));
    files.sort();
    int numFailures { 0 };

    for (const jam::File& file : files)
    {
        const jam::String fileText { file.loadFileAsString() };
        const auto suite { jam::JsonDocument::read (fileText) };
        EXPECT (suite != nullptr);
        const jam::Document::Element& rootElement { *suite->getChildByToken (*suite->getRoot(), suite->getValue()) };
        const jam::Document::Element& casesElement { *suite->getChildByToken (rootElement, tests) };
        const jam::Document::Tokens& caseTokens { *casesElement.get<jam::Document::Tokens> (Id::tokens) };

        for (int caseIndex { 0 }; caseIndex < caseTokens.size(); ++caseIndex)
        {
            const jam::Document::Element& testCase { *suite->getChildByToken (casesElement, caseTokens.at (caseIndex)) };

            if (isApplicable (*suite, testCase))
                numFailures += runCase (file.getFileName(), fileText, caseIndex);
        }
    }

    return numFailures == 0 ? jam::Result::ok() : jam::Result::fail (jam::String { numFailures } + failed);
}

int SchemaSuite::runCase (std::string_view fileName, std::string_view fileText, int caseIndex)
{
    static constexpr std::string_view externalSchemas { "externalSchemas" };
    static constexpr std::string_view schema { "schema" };

    jam::JsonSchema schemas;
    const int index { schemas.add (jam::JsonDocument::read (fileText)) };
    const jam::JsonDocument& document { schemas.getDocument (index) };
    const auto casePointer { getPointer (getPointer ({}, tests), jam::String { caseIndex }) };
    const auto [caseParent, caseToken] { jam::JsonPointer::get (document, *document.getRoot(), document.getValue(), casePointer) };
    const jam::Document::Element& testCase { *document.getChildByToken (*caseParent, *caseToken) };

    if (const auto* externalElement { document.getChildByToken (testCase, externalSchemas) }; externalElement != nullptr)
    {
        const jam::Document::Tokens& keyTokens { *externalElement->get<jam::Document::Tokens> (Id::tokens) };

        for (int keyIndex { 0 }; keyIndex < keyTokens.size(); keyIndex += jam::JsonDocument::numMemberTokens)
        {
            const jam::String key { document.getString (keyTokens.at (keyIndex)) };
            const auto externalPointer { getPointer (getPointer (casePointer, externalSchemas), jam::JsonPointer::getEscapedText (key)) };
            schemas.addSchema (index, externalPointer, key);
        }
    }

    schemas.addSchema (index, getPointer (casePointer, schema), caseUri);

    return runTests (schemas, document, fileName, *caseParent, *caseToken);
}

int SchemaSuite::runTests (const jam::JsonSchema& schemas, const jam::JsonDocument& document, std::string_view fileName, const jam::Document::Element& caseParent, const jam::Document::Token& caseToken)
{
    static constexpr std::string_view valid { "valid" };

    const jam::Document::Element& testCase { *document.getChildByToken (caseParent, caseToken) };
    const jam::Document::Element& testsElement { *document.getChildByToken (testCase, tests) };
    const jam::Document::Tokens& testTokens { *testsElement.get<jam::Document::Tokens> (Id::tokens) };
    const jam::Document::Token& caseDescriptionToken { document.get (testCase, Id::description) };
    int numFailures { 0 };

    for (int testIndex { 0 }; testIndex < testTokens.size(); ++testIndex)
    {
        const jam::Document::Element& testElement { *document.getChildByToken (testsElement, testTokens.at (testIndex)) };
        const jam::Document::Token& dataToken { document.get (testElement, Id::data) };
        const jam::Document::Token& validToken { document.get (testElement, valid) };
        const jam::Document::Token& testDescriptionToken { document.get (testElement, Id::description) };
        const jam::Result result { schemas.isValid (document, testElement, dataToken, caseUri) };

        if (result.wasOk() != document.getBoolean (validToken))
        {
            printFailure (fileName, document, caseDescriptionToken, testDescriptionToken);
            ++numFailures;
        }
    }

    return numFailures;
}

void SchemaSuite::printFailure (std::string_view fileName, const jam::JsonDocument& document, const jam::Document::Token& caseDescription, const jam::Document::Token& testDescription)
{
    jam::String rows;
    rows.append (fileName);
    rows.append (Id::diagnosticSeparator);
    rows.append (document.getString (caseDescription));
    rows.append (Id::diagnosticSeparator);
    rows.append (document.getString (testDescription));
    jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
    [[maybe_unused]] const auto written { fwrite (rows.data(), sizeof (char), rows.size(), stdout) };
    EXPECT (written == rows.size());
}

jam::String SchemaSuite::getPointer (std::string_view parentPointer, std::string_view member)
{
    return jam::String { parentPointer } + static_cast<char> (Chars::slash) + member;
}

bool SchemaSuite::isApplicable (const jam::JsonDocument& suite, const jam::Document::Element& testCase)
{
    static constexpr std::string_view formatAssertion { "format-assertion" };
    static constexpr std::string_view compatibility { "compatibility" };
    static constexpr std::string_view tags { "tags" };

    if (const auto* tagsElement { suite.getChildByToken (testCase, tags) }; tagsElement != nullptr)
    {
        const jam::Document::Tokens& tagTokens { *tagsElement->get<jam::Document::Tokens> (Id::tokens) };

        for (int tagIndex { 0 }; tagIndex < tagTokens.size(); ++tagIndex)
        {
            if (suite.getString (tagTokens.at (tagIndex)).compare (formatAssertion) == 0)
                return false;
        }
    }

    if (suite.contains (testCase, compatibility))
    {
        const auto& compatibilityToken { suite.get (testCase, compatibility) };

        return isCompatible (suite.getString (compatibilityToken));
    }

    return true;
}

bool SchemaSuite::isCompatible (std::string_view constraints)
{
    static constexpr int versionUnderTest { 2020 };
    static constexpr std::array<char, 2> atMostChars { static_cast<char> (Chars::lessThan), static_cast<char> (Chars::equals) };
    static constexpr std::string_view atMost { atMostChars.data(), atMostChars.size() };
    static constexpr char exactlyChar { static_cast<char> (Chars::equals) };
    static constexpr std::string_view exactly { &exactlyChar, 1 };

    bool isCompatibleVersion { true };

    for (size_t start { 0 }; start <= constraints.size();)
    {
        const size_t end { jam::Utilities::findMinimum (constraints.find (static_cast<char> (Chars::comma), start), constraints.size()) };
        const std::string_view constraint { constraints.substr (start, end - start) };
        const bool isAtMost { constraint.compare (0, atMost.size(), atMost) == 0 };
        const bool isExactly { not isAtMost and constraint.compare (0, exactly.size(), exactly) == 0 };
        const int version { jam::String::getNumber<int> (constraint.substr (isAtMost ? atMost.size() : (isExactly ? exactly.size() : 0))) };
        isCompatibleVersion = isAtMost ? versionUnderTest <= version : (isExactly ? versionUnderTest == version : versionUnderTest >= version);

        if (versionUnderTest <= version)
            return isCompatibleVersion;

        start = end + 1;
    }

    return isCompatibleVersion;
}
#endif
