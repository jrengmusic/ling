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
#include "Generated.h"

namespace Id
{
/*_____________________________________________________________________________*/

/** @brief LING vocabulary — the words of the ling command line and of the state tree. */

    const jam::Identifier addSymbols           { "addSymbols" };
    const jam::Identifier affected             { "affected" };
    const jam::Identifier argument             { "argument" };
    const jam::Identifier arguments            { "arguments" };
    const jam::Identifier binary               { "binary" };
    const jam::Identifier buffer               { "buffer" };
    const jam::Identifier buffers              { "buffers" };
    const jam::Identifier build                { "build" };
    const jam::Identifier buildFiles           { "buildFiles" };
    const jam::Identifier cancel               { "cancel" };
    const jam::Identifier cast                 { "cast" };
    const jam::Identifier cmake                { "cmake" };
    const jam::Identifier coalesce             { "coalesce" };
    const jam::Identifier codeAction           { "codeAction" };
    const jam::Identifier column               { "column" };
    const jam::Identifier completion           { "completion" };
    const jam::Identifier completions          { "completions" };
    const jam::Identifier connection           { "connection" };
    const jam::Identifier connections          { "connections" };
    const jam::Identifier daemon               { "daemon" };
    const jam::Identifier declarations         { "declarations" };
    const jam::Identifier dependencies         { "dependencies" };
    const jam::Identifier diagnostics          { "diagnostics" };
    const jam::Identifier documentHighlight    { "documentHighlight" };
    const jam::Identifier documentSymbol       { "documentSymbol" };
    const jam::Identifier documents            { "documents" };
    const jam::Identifier endColumn            { "endColumn" };
    const jam::Identifier extension            { "extension" };
    const jam::Identifier extensions           { "extensions" };
    const jam::Identifier family               { "family" };
    const jam::Identifier files                { "files" };
    const jam::Identifier findReferences       { "findReferences" };
    const jam::Identifier fixIts               { "fixIts" };
    const jam::Identifier flag                 { "flag" };
    const jam::Identifier getFiles             { "getFiles" };
    const jam::Identifier goToDefinition       { "goToDefinition" };
    const jam::Identifier goToImplementation   { "goToImplementation" };
    const jam::Identifier help                 { "help" };
    const jam::Identifier hover                { "hover" };
    const jam::Identifier hovers               { "hovers" };
    const jam::Identifier impact               { "impact" };
    const jam::Identifier incomingCalls        { "incomingCalls" };
    const jam::Identifier initialized          { "initialized" };
    const jam::Identifier inlayHint            { "inlayHint" };
    const jam::Identifier inlayHints           { "inlayHints" };
    const jam::Identifier isIndexed            { "isIndexed" };
    const jam::Identifier isInitialized        { "isInitialized" };
    const jam::Identifier isParsed             { "isParsed" };
    const jam::Identifier isRequested          { "isRequested" };
    const jam::Identifier isShutDown           { "isShutDown" };
    const jam::Identifier jobCount             { "jobCount" };
    const jam::Identifier jucePath             { "jucePath" };
    const jam::Identifier juceVersion          { "juceVersion" };
    const jam::Identifier language             { "language" };
    const jam::Identifier layoutGlob           { "layout_glob" };
    const jam::Identifier ling                 { "ling" };
    const jam::Identifier mcp                  { "mcp" };
    const jam::Identifier module               { "module" };
    const jam::Identifier nameLength           { "nameLength" };
    const jam::Identifier newName              { "newName" };
    const jam::Identifier outgoingCalls        { "outgoingCalls" };
    const jam::Identifier outline              { "outline" };
    const jam::Identifier output               { "output" };
    const jam::Identifier paddingLeft          { "paddingLeft" };
    const jam::Identifier paddingRight         { "paddingRight" };
    const jam::Identifier patch                { "patch" };
    const jam::Identifier pendingJobCount      { "pendingJobCount" };
    const jam::Identifier port                 { "port" };
    const jam::Identifier positionEncoding     { "positionEncoding" };
    const jam::Identifier prepareCallHierarchy { "prepareCallHierarchy" };
    const jam::Identifier prerequisites        { "prerequisites" };
    const jam::Identifier profiler             { "profiler" };
    const jam::Identifier publishDiagnostics   { "publishDiagnostics" };
    const jam::Identifier qualifierLength      { "qualifierLength" };
    const jam::Identifier query                { "query" };
    const jam::Identifier references           { "references" };
    const jam::Identifier removeBuffer         { "removeBuffer" };
    const jam::Identifier rename               { "rename" };
    const jam::Identifier request              { "request" };
    const jam::Identifier result               { "result" };
    const jam::Identifier role                 { "role" };
    const jam::Identifier roots                { "roots" };
    const jam::Identifier runIndexJob          { "runIndexJob" };
    const jam::Identifier runParseJob          { "runParseJob" };
    const jam::Identifier schema               { "schema" };
    const jam::Identifier scope                { "scope" };
    const jam::Identifier selectionRange       { "selectionRange" };
    const jam::Identifier semantic             { "semantic" };
    const jam::Identifier semanticTokens       { "semanticTokens" };
    const jam::Identifier semanticTokensRange  { "semanticTokensRange" };
    const jam::Identifier setBuffer            { "setBuffer" };
    const jam::Identifier setDocuments         { "setDocuments" };
    const jam::Identifier severity             { "severity" };
    const jam::Identifier snippet              { "snippet" };
    const jam::Identifier sourceGlob           { "source_glob" };
    const jam::Identifier stdioClient          { "stdio_client" };
    const jam::Identifier streams              { "streams" };
    const jam::Identifier submodule            { "submodule" };
    const jam::Identifier suite                { "suite" };
    const jam::Identifier swap                 { "swap" };
    const jam::Identifier switchSourceHeader   { "switchSourceHeader" };
    const jam::Identifier symbol               { "symbol" };
    const jam::Identifier symbols              { "symbols" };
    const jam::Identifier syntactic            { "syntactic" };
    const jam::Identifier textObject           { "textObject" };
    const jam::Identifier threads              { "threads" };
    const jam::Identifier tier                 { "tier" };
    const jam::Identifier timeout              { "timeout" };
    const jam::Identifier toolchain            { "toolchain" };
    const jam::Identifier toolchainArgument    { "toolchainArgument" };
    const jam::Identifier typeDefinition       { "typeDefinition" };
    const jam::Identifier typeSymbols          { "typeSymbols" };
    const jam::Identifier userModule           { "@user-module" };
    const jam::Identifier workspaceSymbol      { "workspaceSymbol" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id
namespace files
{
/*_____________________________________________________________________________*/

/** @brief File, folder, and variable names that ling reads or writes, such as the help and the language files. */

const jam::Identifier archiveExtension        { "zip" };
const jam::Identifier buildLog                { ".ninja_log" };
const jam::Identifier castJuceCache           { ".cache/cast/juce" };
const jam::Identifier castJuceLocalCache      { "cast/juce" };
const jam::Identifier compilerManifest        { "compile_commands.json" };
const jam::Identifier core                    { "core.md" };
const jam::Identifier debugLane               { "debug" };
const jam::Identifier defaultLanguage         { "cLang" };
const jam::Identifier dependencyRecord        { ".ninja_deps" };
const jam::Identifier flagBuildDirectory      { "-B" };
const jam::Identifier flagDependencyDirectory { "-C" };
const jam::Identifier ninjaCommand            { "ninja" };
const jam::Identifier language                { "language" };
const jam::Identifier languageConstruction    { "construction.md" };
const jam::Identifier languageCore            { "core" };
const jam::Identifier languageInterface       { "jam_LanguageInterface.h" };
const jam::Identifier languageLibrary         { "build/liblanguage.dylib" };
const jam::Identifier languageLibraryWindows  { "build/language.dll" };
const jam::Identifier languageSpell           { "spell.md" };
const jam::Identifier languageTemplate        { "language.cast" };
const jam::Identifier lingCache               { ".cache/ling" };
const jam::Identifier lingConfig              { ".config/ling" };
const jam::Identifier lingHelp                { "HELP.frame" };
const jam::Identifier lingLocalCache          { "ling" };
const jam::Identifier lingPort                { "port" };
const jam::Identifier lingSwap                { "swap" };
const jam::Identifier lingSymbols             { "symbols" };
const jam::Identifier lingTools               { "tools.json" };
const jam::Identifier lsp                     { "lsp.md" };
const jam::Identifier screenErase             { "erase.frame" };
const jam::Identifier sourceDirectoryVariable { "${CMAKE_CURRENT_SOURCE_DIR}" };
const jam::Identifier syntaxTree              { "syntax_tree.md" };
const jam::Identifier userModulePathVariable  { "${CAST_USER_MODULE_PATH}" };
const jam::Identifier userModulesInfo         { "user-modules-info.md" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files
namespace map
{
/*_____________________________________________________________________________*/

const jam::HashMap<jam::String, jam::String> banner
{
    { jam::String { "creamyMint"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88                            " } },
    { jam::String { "grapeGreen"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91                            " } },
    { jam::String { "sweetMintPesto" }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88      \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "leek"           }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "snarkyMint"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "herbivore"      }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "jovialJade"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "basilSmash"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "lima"           }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "lightMint"      }, jam::String { "\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91    \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91    \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "bigSpender"     }, jam::String { "                                  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "pastelPea"      }, jam::String { "                            \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91" } },
    { jam::String { "feijoa"         }, jam::String { "                            \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91" } },
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map
