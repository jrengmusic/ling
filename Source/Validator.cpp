#include "Validator.h"

juce::String Validator::getFlagValue (const juce::String& flags, const juce::String& flagName)
{
    const jam::Strings arguments (jam::ChildProcess::getArguments (jam::Strings::getView (flags)));

    for (int argumentIndex { 0 }; argumentIndex + 1 < arguments.size(); ++argumentIndex)
        if (arguments.getView (argumentIndex).compare (jam::Strings::getView (flagName)) == 0)
            return jam::Strings::fromView (arguments.getView (argumentIndex + 1));

    return {};
}

static void addAliasFailures (const jam::MarkdownDocument& manifest, const juce::Identifier& tableId, const juce::Identifier& columnId, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (tableId))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto cell { manifest.getTableValue (*row, columnId) };

            if (cell.startsWithChar (Chars::at) and manifest.getTableValue (Id::index, Id::symbol, juce::Identifier { cell }).isEmpty())
                failures.add (jam::MarkdownValidator::getLocation (*table, *row, columnId.toString())
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failIndexAlias
                              + Id::diagnosticSeparator
                              + cell);
        }
    }
}

static void addColumnFailures (const jam::MarkdownDocument& manifest, const juce::Identifier& tableId, const juce::Identifier& columnId, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (tableId))
    {
        if (const auto* headerRow { manifest.getTableRow (*table, Id::headerRow) }; headerRow != nullptr)
        {
            if (manifest.getTableCell (*headerRow, columnId) == nullptr)
                failures.add (jam::MarkdownValidator::getLocation (*table, *headerRow, tableId.toString())
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failPatternColumn);
            else
                for (const auto* row : manifest.getTableRows (*table))
                    if (manifest.getTableValue (*row, columnId).isEmpty())
                        failures.add (jam::MarkdownValidator::getLocation (*table, *row, columnId.toString())
                                      + Id::diagnosticSeparator
                                      + text::Diagnostics::failPatternEmpty);
        }
    }
}

static void addToolchainRowFailures (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& table, jam::Strings& failures)
{
    for (const auto* row : manifest.getTableRows (table))
    {
        const auto command { manifest.getTableValue (*row, Id::command) };
        const auto flag { manifest.getTableValue (*row, Id::flag) };

        if (command.compare (files::ninjaCommand) == 0 and Validator::getFlagValue (flag, files::flagDependencyDirectory).isEmpty())
            failures.add (jam::MarkdownValidator::getLocation (table, *row, Id::flag.toString())
                          + Id::diagnosticSeparator
                          + text::Diagnostics::failToolchainFlag);
    }
}

static void addToolchainFailures (const jam::MarkdownDocument& manifest, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        if (const auto* headerRow { manifest.getTableRow (*table, Id::headerRow) }; headerRow != nullptr)
        {
            if (manifest.getTableCell (*headerRow, Id::command) == nullptr
                or manifest.getTableCell (*headerRow, Id::flag) == nullptr)
                failures.add (jam::MarkdownValidator::getLocation (*table, *headerRow, Id::toolchain.toString())
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failToolchainColumn);
            else
                addToolchainRowFailures (manifest, *table, failures);
        }
    }
}

static bool hasSelectedLane (const jam::MarkdownDocument& manifest, const juce::String& selectedLane)
{
    for (const auto* table : manifest.getTables (Id::toolchain))
        for (const auto* row : manifest.getTableRows (*table))
            if (manifest.getTableValue (*row, Id::argument).compare (selectedLane) == 0)
                return true;

    return false;
}

static juce::Result isValidRowBuild (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& row, const juce::File& project)
{
    const auto command { manifest.getTableValue (row, Id::command) };
    const auto flag { manifest.getTableValue (row, Id::flag) };

    if (command.compare (Id::cmake.toString()) == 0)
    {
        if (const auto directoryFlag { Validator::getFlagValue (flag, files::flagBuildDirectory) }; directoryFlag.isNotEmpty())
        {
            const auto compilerManifest { project.getChildFile (directoryFlag).getChildFile (files::compilerManifest) };

            if (not compilerManifest.existsAsFile())
                return juce::Result::fail (text::Diagnostics::failNoBuild);

            const auto text { compilerManifest.loadFileAsString() };

            if (jam::JsonDocument::read (jam::Strings::getView (text)) == nullptr)
                return juce::Result::fail (text::Diagnostics::failBuildManifestInvalid);
        }
    }
    else if (command.compare (files::ninjaCommand) == 0)
    {
        if (const auto directoryFlag { Validator::getFlagValue (flag, files::flagDependencyDirectory) }; directoryFlag.isNotEmpty())
            if (not project.getChildFile (directoryFlag).getChildFile (files::dependencyRecord).existsAsFile())
                return juce::Result::fail (text::Diagnostics::failNoBuild);
    }

    return juce::Result::ok();
}

void Validator::addRules (Rules& rules)
{
    jam::MarkdownValidator::addRules (rules);

    rules.add (Id::index.toString(),
        [] (const juce::String&, const jam::Document& document) -> juce::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addAliasFailures (manifest, Id::cmake, Id::value, failures);
            addAliasFailures (manifest, Id::sourceGlob, Id::path, failures);
            addAliasFailures (manifest, Id::layoutGlob, Id::value, failures);
            addAliasFailures (manifest, Id::binary, Id::value, failures);

            return getFailures (failures);
        });

    rules.add (Id::sourceGlob.toString(),
        [] (const juce::String&, const jam::Document& document) -> juce::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addColumnFailures (manifest, Id::sourceGlob, Id::path, failures);
            addColumnFailures (manifest, Id::sourceGlob, Id::extension, failures);
            addColumnFailures (manifest, Id::layoutGlob, Id::value, failures);
            addColumnFailures (manifest, Id::binary, Id::value, failures);

            return getFailures (failures);
        });

    rules.add (Id::toolchain.toString(),
        [] (const juce::String&, const jam::Document& document) -> juce::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addToolchainFailures (manifest, failures);
            return getFailures (failures);
        });

    rules.add (Id::daemon.toString(),
        [] (const juce::String&, const jam::Document& document) -> juce::Result
        {
            static const std::array<std::pair<juce::Identifier, const char*>, 3> positiveRows { { { Id::timeout, text::Diagnostics::failDaemonTimeout },
                                                                                                    { Id::threads, text::Diagnostics::failDaemonThreads },
                                                                                                    { Id::coalesce, text::Diagnostics::failDaemonCoalesce } } };
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            for (const auto* table : manifest.getTables (Id::daemon))
            {
                for (const auto& [rowId, diagnostic] : positiveRows)
                {
                    if (const auto* row { manifest.getTableRow (*table, rowId) }; row != nullptr)
                    {
                        const auto value { manifest.getTableValue (*row, Id::value) };

                        if (juce::String (value.getIntValue()).compare (value) != 0 or value.getIntValue() <= 0)
                            failures.add (getLocation (*table, *row, Id::value.toString())
                                          + Id::diagnosticSeparator
                                          + diagnostic);
                    }
                }
            }

            return getFailures (failures);
        });
}

const Validator::Rules& Validator::getRules() const
{
    static const auto rules (
        []
        {
            Rules rules;
            addRules (rules);
            return rules;
        }()
    );

    return rules;
}

juce::Result Validator::isValidBuild (const jam::MarkdownDocument& manifest, const juce::File& project, const juce::String& toolchainArgument, const juce::String& selectedLane)
{
    if (toolchainArgument.isNotEmpty() and not hasSelectedLane (manifest, selectedLane))
        return juce::Result::fail (toolchainArgument + Id::diagnosticSeparator + text::Diagnostics::failToolchainArgument);

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            if (manifest.getTableValue (*row, Id::argument).compare (selectedLane) == 0)
            {
                if (const auto result { isValidRowBuild (manifest, *row, project) }; result.failed())
                    return result;
            }
        }
    }

    return juce::Result::ok();
}
