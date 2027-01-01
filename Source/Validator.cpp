#include "Validator.h"

static void addAliasFailures (const jam::MarkdownDocument& manifest, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables())
    {
        if (table->id != Id::index)
        {
            const auto headers (manifest.getTableHeaders (*table));

            for (const auto* row : manifest.getTableRows (*table))
            {
                for (const auto& columnId : headers)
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
        }
    }
}

static void addDaemonRowFailure (const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& table, const jam::Identifier& rowId, int minimumValue, const char* diagnostic, jam::Strings& failures)
{
    if (const auto* row { manifest.getTableRow (table, rowId) }; row != nullptr)
    {
        const auto value { manifest.getTableValue (*row, Id::value) };

        if (const auto parsed { value.getIntValue() }; jam::String { parsed }.compare (value) != 0 or parsed < minimumValue)
            failures.add (jam::MarkdownValidator::getLocation (table, *row, Id::value)
                          + Id::diagnosticSeparator
                          + diagnostic);
    }
}

static void addDaemonFailures (const jam::MarkdownDocument& manifest, jam::Strings& failures)
{
    for (const auto* table : manifest.getTables (Id::daemon))
    {
        addDaemonRowFailure (manifest, *table, Id::timeout, 0, text::Diagnostics::failDaemonTimeout, failures);
        addDaemonRowFailure (manifest, *table, Id::coalesce, 1, text::Diagnostics::failDaemonCoalesce, failures);
    }
}

void Validator::addRules (Rules& rules)
{
    jam::MarkdownValidator::addRules (rules);

    rules.add (Id::index,
        [] (const jam::String&, const jam::Document& document) -> jam::Result
        {
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addAliasFailures (manifest, failures);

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
            const auto& manifest { static_cast<const jam::MarkdownDocument&> (document) };
            jam::Strings failures;

            addDaemonFailures (manifest, failures);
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
