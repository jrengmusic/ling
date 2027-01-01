#include "Manifest.h"
#include "Validator.h"

Manifest::Manifest (LINGModel& newModel)
    : model { newModel }
{
    model.getProperties().addListener (this);
}

Manifest::~Manifest()
{
    model.getProperties().removeListener (this);
    manifestJobs.removeAllJobs (pool);
}

void Manifest::propertyChanged (jam::Properties& tree, const jam::Identifier& property)
{
    if (property == Id::manifest and tree == model.getProperties())
        addJob();
}

static jam::Properties getRoot (const jam::File& folder, const jam::File& swapFolder)
{
    jam::Properties root { jam::Identifier::toType (Id::root) };

    root.setProperty (Id::path, folder.getFullPathName());
    root.setProperty (Id::swap, swapFolder.getFullPathName());

    return root;
}

static jam::Properties getProjectRoots (const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    jam::Properties roots { jam::Identifier::toType (Id::roots) };

    roots.appendChild (getRoot (project, project.getChildFile (files::lingCache)));

    return roots;
}

static jam::String expandValue (const jam::MarkdownDocument& manifest, std::string_view cell, const jam::File& project)
{
    const auto path { (not cell.empty() and cell.front() == static_cast<char> (Chars::at)) ? manifest.getTableValue (Id::index, Id::symbol, jam::Identifier { cell }) : jam::String { cell } };
    const std::string_view view { path };

    if (view.size() > 2 and view.at (0) == static_cast<char> (Chars::dollarSign) and view.at (1) == static_cast<char> (Chars::openBrace))
    {
        if (const auto closeBrace { view.find (static_cast<char> (Chars::closeBrace), 2) }; closeBrace != std::string_view::npos)
            return project.getFullPathName() + jam::String { view.substr (closeBrace + 1) };
    }

    return path;
}

static jam::File getFolder (const jam::MarkdownDocument& manifest, std::string_view cell, const jam::File& project)
{
    return project.getChildFile (expandValue (manifest, cell, project));
}

static jam::Properties getPatternRow (const jam::Identifier& command, std::string_view wildcard)
{
    jam::Properties row { jam::Identifier::toType (Id::row) };

    row.setProperty (Id::argument, jam::String {});
    row.setProperty (Id::command, command.toString());
    row.setProperty (Id::flag, jam::String { wildcard });

    return row;
}

static bool isCoreTable (const jam::Identifier& tableId)
{
    static const std::array<jam::Identifier, 7> coreTables { Id::index, Id::root, Id::toolchain, Id::daemon, Id::sourceGlob, Id::layoutGlob, Id::binary };
    return std::any_of (coreTables.begin(), coreTables.end(), [&tableId] (const jam::Identifier& id) { return id == tableId; });
}

void Manifest::addJob()
{
    manifestJobs.setJob (pool, manifestRow, std::make_unique<ManifestJob> (*this, jam::PropertyConvert::toString (model.getProperties().getProperty (Id::manifest))));
}

Manifest::ManifestJob::ManifestJob (Manifest& ownerToUse, std::string_view manifestPathToUse)
    : jam::ThreadPoolJob { jam::String { manifestPathToUse } }
    , owner { ownerToUse }
    , manifestPath { manifestPathToUse }
{
}

jam::ThreadPoolJob::JobStatus Manifest::ManifestJob::runJob()
{
    const jam::File manifestFile { manifestPath };

    if (manifestFile.isDirectory())
    {
        isDirectoryManifest = true;
    }
    else
    {
        const jam::String text { manifestFile.loadFileAsString() };
        manifest = jam::MarkdownDocument::parse (text, manifestFile.getFullPathName());
        validationResult = manifest != nullptr ? Validator {}.isValid (*manifest) : jam::MarkdownDocument::isValid (text, manifestFile.getFullPathName());

        if (validationResult.wasOk())
        {
            timeout = getDaemonValue (*manifest, Id::timeout, LINGModel::defaultTimeoutMs);
            coalesce = getDaemonValue (*manifest, Id::coalesce, LINGModel::defaultCoalesceMs);
        }
    }

    return jam::ThreadPoolJobs<ManifestJob>::setFinished (*this, owner);
}

void Manifest::handleAsyncUpdate()
{
    for (const auto row : manifestJobs.getFinishedRows())
    {
        if (not manifestJobs.hasNextJob (row))
        {
            const auto& job { manifestJobs.getJob (row) };
            const jam::File manifestFile { job.manifestPath };

            if (not job.isDirectoryManifest and job.validationResult.wasOk())
            {
                setToolchain (getToolchain (*job.manifest, manifestFile),
                              getRoots (*job.manifest, manifestFile),
                              job.timeout,
                              job.coalesce);
            }
            else
            {
                jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };

                if (job.validationResult.failed())
                    toolchain.setProperty (Id::message, job.validationResult.getErrorMessage());

                setToolchain (toolchain, getProjectRoots (manifestFile), job.timeout, job.coalesce);
            }
        }

        manifestJobs.removeJob (pool, row);
    }
}

void Manifest::setToolchain (const jam::Properties& toolchain, const jam::Properties& roots, int timeout, int coalesce)
{
    if (toolchain.hasProperty (Id::message))
        model.setMessage (jam::PropertyConvert::toString (toolchain.getProperty (Id::message)));

    model.getProperties().setProperty (Id::timeout, timeout);
    model.getProperties().setProperty (Id::coalesce, coalesce);

    model.getProperties().removeChild (model.getTree (Id::roots));
    model.getProperties().appendChild (roots);
    model.getProperties().removeChild (model.getTree (Id::toolchain));
    model.getProperties().appendChild (toolchain);
}

int Manifest::getDaemonValue (const jam::MarkdownDocument& manifest, const jam::Identifier& rowId, int defaultValue)
{
    for (const auto* table : manifest.getTables (Id::daemon))
        if (const auto* row { manifest.getTableRow (*table, rowId) }; row != nullptr)
            return manifest.getTableValue (*row, Id::value).getIntValue();

    return defaultValue;
}

jam::Properties Manifest::getRoots (const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    auto roots { getProjectRoots (manifestFile) };

    for (const auto* table : manifest.getTables (Id::root))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            const auto rootFolder { getFolder (manifest, manifest.getTableValue (*row, Id::value), project) };

            if (not roots.getChildWithProperty (Id::path, rootFolder.getFullPathName()).isValid())
                roots.appendChild (getRoot (rootFolder, rootFolder.getChildFile (files::lingCache)));
        }
    }

    return roots;
}

jam::Properties Manifest::getToolchain (const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    jam::Properties toolchain { jam::Identifier::toType (Id::toolchain) };

    for (const auto* table : manifest.getTables (Id::toolchain))
    {
        for (const auto* row : manifest.getTableRows (*table))
        {
            jam::Properties toolchainRow { jam::Identifier::toType (Id::row) };

            toolchainRow.setProperty (Id::argument, manifest.getTableValue (*row, Id::argument));
            toolchainRow.setProperty (Id::command, manifest.getTableValue (*row, Id::command));
            toolchainRow.setProperty (Id::flag, manifest.getTableValue (*row, Id::flag));
            toolchain.appendChild (toolchainRow);
        }
    }

    addPatternRows (toolchain, manifest, manifestFile);
    addConfigRows (toolchain, manifest, manifestFile);

    return toolchain;
}

void Manifest::addPatternRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };

    for (const auto* table : manifest.getTables (Id::sourceGlob))
        for (const auto* row : manifest.getTableRows (*table))
            toolchain.appendChild (getPatternRow (Id::sourceGlob, getFolder (manifest, manifest.getTableValue (*row, Id::path), project).getChildFile (jam::String::toFileExtension (manifest.getTableValue (*row, Id::extension))).getFullPathName()));

    for (const auto& pattern : { Id::layoutGlob, Id::binary })
        for (const auto* table : manifest.getTables (pattern))
            for (const auto* row : manifest.getTableRows (*table))
                toolchain.appendChild (getPatternRow (pattern, getFolder (manifest, manifest.getTableValue (*row, Id::value), project).getFullPathName()));
}

static void addConfigHeaderRow (jam::Properties& config, const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& table, const jam::Array<jam::Identifier>& headers)
{
    if (const auto* headerRow { manifest.getTableRow (table, Id::headerRow) }; headerRow != nullptr)
    {
        jam::Strings headerDescriptor { table.id.toString(), Id::header.toString(), jam::MarkdownValidator::getLocation (table, *headerRow, table.id) };

        for (const auto& columnId : headers)
            headerDescriptor.add (columnId.toString());

        jam::Properties row { jam::Identifier::toType (Id::row) };
        row.setProperty (Id::arguments, headerDescriptor);
        config.appendChild (row);
    }
}

static void addConfigDataRow (jam::Properties& config, const jam::MarkdownDocument& manifest, const jam::MarkdownDocument::Element& table, const jam::MarkdownDocument::Element& tableRow, const jam::Array<jam::Identifier>& headers, const jam::File& project)
{
    jam::Strings dataDescriptor { table.id.toString(), Id::row.toString() };

    for (const auto& columnId : headers)
    {
        dataDescriptor.add (columnId.toString());
        dataDescriptor.add (jam::MarkdownValidator::getLocation (table, tableRow, columnId));
        dataDescriptor.add (expandValue (manifest, manifest.getTableValue (tableRow, columnId), project));
    }

    jam::Properties row { jam::Identifier::toType (Id::row) };
    row.setProperty (Id::arguments, dataDescriptor);
    config.appendChild (row);
}

void Manifest::addConfigRows (jam::Properties& toolchain, const jam::MarkdownDocument& manifest, const jam::File& manifestFile)
{
    const auto project { LINGModel::getProjectDirectory (manifestFile) };
    jam::Properties config { jam::Identifier::toType (Id::config) };

    for (const auto* table : manifest.getTables())
    {
        if (not isCoreTable (table->id))
        {
            const auto headers (manifest.getTableHeaders (*table));

            addConfigHeaderRow (config, manifest, *table, headers);

            for (const auto* tableRow : manifest.getTableRows (*table))
                addConfigDataRow (config, manifest, *table, *tableRow, headers, project);
        }
    }

    toolchain.appendChild (config);
}
