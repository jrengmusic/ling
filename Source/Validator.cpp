#include "Validator.h"

jam::String Validator::getFlagValue (std::string_view flags, std::string_view flagName)
{
    const jam::Strings arguments (jam::ChildProcess::getArguments (flags));

    for (int argumentIndex { 0 }; argumentIndex + 1 < arguments.size(); ++argumentIndex)
        if (arguments.getView (argumentIndex).compare (flagName) == 0)
            return arguments.at (argumentIndex + 1);

    return {};
}

static void addAliasFailures (const jam::MarkdownDocument& manifest, const jam::Identifier& tableId, const jam::Identifier& columnId, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (tableId))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto cell { manifest.getTableValue (*row, columnId) };

            if (not cell.isEmpty() and cell.front() == static_cast<char> (Chars::at) and manifest.getTableValue (Id::index, Id::symbol, jam::Identifier { cell }).isEmpty())
                failures.add (jam::MarkdownValidator::getLocation (*table, *row, columnId)
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failIndexAlias
                              + Id::diagnosticSeparator
                              + cell);
        }
    }
}

static void addColumnFailures (const jam::MarkdownDocument& manifest, const jam::Identifier& tableId, const jam::Identifier& columnId, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (tableId))
    {
        if (const auto* headerRow { manifest.getTableRow (*table, Id::headerRow) }; headerRow != nullptr)
        {
            if (manifest.getTableCell (*headerRow, columnId) == nullptr)
                failures.add (jam::MarkdownValidator::getLocation (*table, *headerRow, tableId)
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failPatternColumn);
            else
                for (const auto* row : manifest.getTableRows (*table))
                    if (manifest.getTableValue (*row, columnId).isEmpty())
                        failures.add (jam::MarkdownValidator::getLocation (*table, *row, columnId)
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
            failures.add (jam::MarkdownValidator::getLocation (table, *row, Id::flag)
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
                failures.add (jam::MarkdownValidator::getLocation (*table, *headerRow, Id::toolchain)
                              + Id::diagnosticSeparator
                              + text::Diagnostics::failToolchainColumn);
            else
                addToolchainRowFailures (manifest, *table, failures);
        }
    }
}

static bool hasSelectedLane (const jam::MarkdownDocument& manifest, std::string_view selectedLane)
{
    for (const auto* table : manifest.getTables (Id::toolchain))
        for (const auto* row : manifest.getTableRows (*table))
            if (manifest.getTableValue (*row, Id::argument).compare (selectedLane) == 0)
                return true;

    return false;
}

static jam::Result isValidRowBuild (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& row, const jam::File& project)
{
    const auto command { manifest.getTableValue (row, Id::command) };
    const auto flag { manifest.getTableValue (row, Id::flag) };

    if (command.compare (Id::cmake) == 0)
    {
        if (const auto directoryFlag { Validator::getFlagValue (flag, files::flagBuildDirectory) }; directoryFlag.isNotEmpty())
        {
            const auto compilerManifest { project.getChildFile (directoryFlag).getChildFile (files::compilerManifest) };

            if (not compilerManifest.existsAsFile())
                return jam::Result::fail (text::Diagnostics::failNoBuild);

            const jam::String text { compilerManifest.loadFileAsString() };

            if (jam::JsonDocument::read (text) == nullptr)
                return jam::Result::fail (text::Diagnostics::failBuildManifestInvalid);
        }
    }
    else if (command.compare (files::ninjaCommand) == 0)
    {
        if (const auto directoryFlag { Validator::getFlagValue (flag, files::flagDependencyDirectory) }; directoryFlag.isNotEmpty())
            if (not project.getChildFile (directoryFlag).getChildFile (files::dependencyRecord).existsAsFile())
                return jam::Result::fail (text::Diagnostics::failNoBuild);
    }

    return jam::Result::ok();
}

void Validator::addRules (Rules& rules)
{
    jam::MarkdownValidator::addRules (rules);

    rules.add (Id::index,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addAliasFailures (manifest, Id::cmake, Id::value, failures);
            addAliasFailures (manifest, Id::root, Id::value, failures);
            addAliasFailures (manifest, Id::sourceGlob, Id::path, failures);
            addAliasFailures (manifest, Id::layoutGlob, Id::value, failures);
            addAliasFailures (manifest, Id::binary, Id::value, failures);
            addAliasFailures (manifest, Id::modulePaths, Id::path, failures);

            return getFailures (failures);
        });

    rules.add (Id::sourceGlob,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addColumnFailures (manifest, Id::root, Id::name, failures);
            addColumnFailures (manifest, Id::root, Id::value, failures);
            addColumnFailures (manifest, Id::sourceGlob, Id::path, failures);
            addColumnFailures (manifest, Id::sourceGlob, Id::extension, failures);
            addColumnFailures (manifest, Id::layoutGlob, Id::value, failures);
            addColumnFailures (manifest, Id::binary, Id::value, failures);
            addColumnFailures (manifest, Id::moduleDeclarations, Id::begin, failures);
            addColumnFailures (manifest, Id::moduleDeclarations, Id::end, failures);
            addColumnFailures (manifest, Id::moduleDeclarations, Id::available, failures);
            addColumnFailures (manifest, Id::modulePaths, Id::prefix, failures);
            addColumnFailures (manifest, Id::modulePaths, Id::path, failures);
            addColumnFailures (manifest, Id::platformMacros, Id::name, failures);
            addColumnFailures (manifest, Id::platformMacros, Id::platform, failures);
            addColumnFailures (manifest, Id::ignoredMacros, Id::value, failures);
            addColumnFailures (manifest, Id::ignoredUnits, Id::value, failures);

            return getFailures (failures);
        });

    rules.add (Id::toolchain,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addToolchainFailures (manifest, failures);
            return getFailures (failures);
        });

    rules.add (Id::daemon,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            static const std::array<std::pair<jam::Identifier, const char*>, 2> positiveRows { { { Id::timeout, text::Diagnostics::failDaemonTimeout },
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

                        if (const auto parsed { value.getIntValue() }; jam::String { parsed }.compare (value) != 0 or parsed <= 0)
                            failures.add (getLocation (*table, *row, Id::value)
                                          + Id::diagnosticSeparator
                                          + diagnostic);
                    }
                }
            }

            return getFailures (failures);
        });

    rules.add (Id::platformMacros,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            for (const auto* table : manifest.getTables (Id::platformMacros))
            {
                for (const auto* row : manifest.getTableRows (*table))
                {
                    const auto cell { manifest.getTableValue (*row, Id::platform) };

                    if (not cell.isEmpty())
                    {
                        const jam::Identifier platform { cell };

                        if (platform != Id::platformMac and platform != Id::platformWindows and platform != Id::platformLinux)
                            failures.add (jam::MarkdownValidator::getLocation (*table, *row, Id::platform) + Id::diagnosticSeparator + text::Diagnostics::failPlatformUnknown + Id::diagnosticSeparator + cell);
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

jam::Result Validator::isValidBuild (const jam::MarkdownDocument& manifest, const jam::File& project, std::string_view toolchainArgument, std::string_view selectedLane)
{
    if (not toolchainArgument.empty() and not hasSelectedLane (manifest, selectedLane))
        return jam::Result::fail (jam::String { toolchainArgument } + Id::diagnosticSeparator + text::Diagnostics::failToolchainArgument);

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

    return jam::Result::ok();
}