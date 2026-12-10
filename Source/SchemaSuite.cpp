#include "SchemaSuite.h"

#if LING_USING_SCHEMA
static constexpr std::string_view caseUri { "urn:jam:suite:case" };
static constexpr std::string_view tests { "tests" };

juce::Result SchemaSuite::run (const juce::File& folder)
{
    static constexpr std::string_view failed { " failed" };

    auto files (folder.findChildFiles (juce::File::findFiles, false, "*.json"));
    files.sort();
    int numFailures { 0 };

    for (const juce::File& file : files)
    {
        const jam::String fileText { file.loadFileAsString() };
        const auto suite { jam::JsonDocument::read (fileText) };
        jassert (suite != nullptr);
        const auto [casesParent, cases] { jam::JsonPointer::get (*suite, *suite->getRoot(), suite->getValue(), getPointer ({}, tests)) };
        const jam::Document::Element& casesElement { *suite->getChildByToken (*casesParent, *cases) };
        const jam::Document::Tokens& caseTokens { *casesElement.get<jam::Document::Tokens> (Id::tokens) };

        for (int caseIndex { 0 }; caseIndex < caseTokens.size(); ++caseIndex)
        {
            const jam::Document::Element& testCase { *suite->getChildByToken (casesElement, caseTokens.at (caseIndex)) };

            if (isApplicable (*suite, testCase))
                numFailures += runCase (jam::String { file.getFileName() }, fileText, caseIndex);
        }
    }

    return numFailures == 0 ? juce::Result::ok() : juce::Result::fail ((jam::String { numFailures } + failed).toJuceString());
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

    if (document.contains (testCase, externalSchemas))
    {
        const auto& externalToken { document.get (testCase, externalSchemas) };
        const jam::Document::Tokens& keyTokens { *document.getChildByToken (testCase, externalToken)->get<jam::Document::Tokens> (Id::tokens) };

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
    static constexpr std::string_view data { "data" };
    static constexpr std::string_view valid { "valid" };
    static constexpr std::string_view description { "description" };

    const auto [testsParent, testsToken] { jam::JsonPointer::get (document, caseParent, caseToken, getPointer ({}, tests)) };
    const jam::Document::Element& testsElement { *document.getChildByToken (*testsParent, *testsToken) };
    const jam::Document::Tokens& testTokens { *testsElement.get<jam::Document::Tokens> (Id::tokens) };
    const auto [caseDescriptionParent, caseDescriptionToken] { jam::JsonPointer::get (document, caseParent, caseToken, getPointer ({}, description)) };
    int numFailures { 0 };

    for (int testIndex { 0 }; testIndex < testTokens.size(); ++testIndex)
    {
        const auto [dataParent, dataToken] { jam::JsonPointer::get (document, testsElement, testTokens.at (testIndex), getPointer ({}, data)) };
        const auto [validParent, validToken] { jam::JsonPointer::get (document, testsElement, testTokens.at (testIndex), getPointer ({}, valid)) };
        const auto [testDescriptionParent, testDescriptionToken] { jam::JsonPointer::get (document, testsElement, testTokens.at (testIndex), getPointer ({}, description)) };
        const juce::Result result { schemas.isValid (document, *dataParent, *dataToken, caseUri) };

        if (result.wasOk() != document.getBoolean (*validToken))
        {
            printFailure (fileName, document, *caseDescriptionToken, *testDescriptionToken);
            ++numFailures;
        }
    }

    return numFailures;
}

void SchemaSuite::printFailure (std::string_view fileName, const jam::JsonDocument& document, const jam::Document::Token& caseDescription, const jam::Document::Token& testDescription)
{
    static constexpr std::string_view lineSeparator { ": " };

    jam::String rows;
    rows.append (fileName);
    rows.append (lineSeparator);
    rows.append (document.getString (caseDescription));
    rows.append (lineSeparator);
    rows.append (document.getString (testDescription));
    jam::Codec::Utf8::appendEncoded (rows, Chars::newline);
    fwrite (rows.data(), sizeof (char), rows.size(), stdout);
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

    if (suite.contains (testCase, tags))
    {
        const auto& tagsToken { suite.get (testCase, tags) };
        const jam::Document::Tokens& tagTokens { *suite.getChildByToken (testCase, tagsToken)->get<jam::Document::Tokens> (Id::tokens) };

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
    static constexpr std::string_view atMost { "<=" };
    static constexpr std::string_view exactly { "=" };

    bool isCompatibleVersion { true };

    for (size_t start { 0 }; start <= constraints.size();)
    {
        const size_t end { jam::Math::min (constraints.find (static_cast<char> (Chars::comma), start), constraints.size()) };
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
