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
 * @file HashMaps.h
 * @brief ling's banner rows and indexing scope maps.
 */

#pragma once

namespace map
{
/*_____________________________________________________________________________*/

extern const jam::HashMap<jam::String, jam::String> banner;

//==============================================================================

/** @brief The indexing scope of each operation: the file row, the file row with the units that own its dependencies, or the files child. */
struct Scopes : public jam::HashMap<jam::Identifier, jam::Identifier>
{
    Scopes() : jam::HashMap<jam::Identifier, jam::Identifier> {
    { Id::documentSymbol,       Id::file },
    { Id::hover,                Id::file },
    { Id::inlayHint,            Id::file },
    { Id::switchSourceHeader,   Id::file },
    { Id::diagnostics,          Id::file },
    { Id::publishDiagnostics,   Id::file },
    { Id::goToDefinition,       Id::files },
    { Id::findReferences,       Id::files },
    { Id::workspaceSymbol,      Id::files },
    { Id::completion,           Id::dependencies },
    { Id::goToImplementation,   Id::files },
    { Id::prepareCallHierarchy, Id::files },
    { Id::incomingCalls,        Id::files },
    { Id::outgoingCalls,        Id::files },
    { Id::setBuffer,            Id::file },
    { Id::removeBuffer,         Id::file },
    { Id::semanticTokens,       Id::dependencies },
    { Id::semanticTokensRange,  Id::dependencies },
    { Id::selectionRange,       Id::file },
    { Id::textObject,           Id::file },
    { Id::documentHighlight,    Id::file },
    { Id::codeAction,           Id::file },
    { Id::typeDefinition,       Id::files },
    { Id::rename,               Id::files },
    { Id::impact,               Id::files },
    } {}

    static const Scopes* getInstance() noexcept
    {
        static const Scopes instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The argument shape of each operation: a position, a file, or a query. */
struct Parameters : public jam::HashMap<jam::Identifier, jam::Identifier>
{
    Parameters() : jam::HashMap<jam::Identifier, jam::Identifier> {
    { Id::goToDefinition,       Id::position },
    { Id::findReferences,       Id::position },
    { Id::hover,                Id::position },
    { Id::completion,           Id::position },
    { Id::goToImplementation,   Id::position },
    { Id::prepareCallHierarchy, Id::position },
    { Id::incomingCalls,        Id::position },
    { Id::outgoingCalls,        Id::position },
    { Id::selectionRange,       Id::position },
    { Id::textObject,           Id::position },
    { Id::typeDefinition,       Id::position },
    { Id::documentHighlight,    Id::position },
    { Id::rename,               Id::position },
    { Id::impact,               Id::position },
    { Id::codeAction,           Id::range },
    { Id::documentSymbol,       Id::file },
    { Id::switchSourceHeader,   Id::file },
    { Id::inlayHint,            Id::file },
    { Id::diagnostics,          Id::file },
    { Id::publishDiagnostics,   Id::file },
    { Id::semanticTokens,       Id::file },
    { Id::semanticTokensRange,  Id::range },
    { Id::workspaceSymbol,      Id::query },
    { Id::setBuffer,            Id::file },
    { Id::removeBuffer,         Id::file },
    } {}

    static const Parameters* getInstance() noexcept
    {
        static const Parameters instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The ling operation that answers each LSP request method. */
struct Operations : public jam::HashMap<jam::String, jam::Identifier>
{
    Operations() : jam::HashMap<jam::String, jam::Identifier> {
    { "textDocument/definition",           Id::goToDefinition },
    { "textDocument/references",           Id::findReferences },
    { "textDocument/hover",                Id::hover },
    { "textDocument/documentSymbol",       Id::documentSymbol },
    { "workspace/symbol",                  Id::workspaceSymbol },
    { "textDocument/completion",           Id::completion },
    { "textDocument/implementation",       Id::goToImplementation },
    { "textDocument/prepareCallHierarchy", Id::prepareCallHierarchy },
    { "callHierarchy/incomingCalls",       Id::incomingCalls },
    { "callHierarchy/outgoingCalls",       Id::outgoingCalls },
    { "textDocument/inlayHint",            Id::inlayHint },
    { "textDocument/semanticTokens/full",  Id::semanticTokens },
    { "textDocument/semanticTokens/range", Id::semanticTokensRange },
    { "textDocument/selectionRange",       Id::selectionRange },
    { "ling/textObject",                   Id::textObject },
    { "textDocument/declaration",          Id::goToDefinition },
    { "textDocument/typeDefinition",       Id::typeDefinition },
    { "textDocument/documentHighlight",    Id::documentHighlight },
    { "textDocument/rename",               Id::rename },
    { "textDocument/codeAction",           Id::codeAction },
    { "textDocument/switchSourceHeader",   Id::switchSourceHeader },
    } {}

    static const Operations* getInstance() noexcept
    {
        static const Operations instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The extension and the name of each built-in language. */
struct Languages : public jam::HashMap<jam::String, jam::String>
{
    Languages() : jam::HashMap<jam::String, jam::String> {
    { "md",   "markdown" },
    { "mmd",  "mermaid" },
    { "json", "json" },
    { "css",  "css" },
    { "xml",  "xml" },
    { "html", "html" },
    } {}

    static const Languages* getInstance() noexcept
    {
        static const Languages instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each markdown element that holds a name. A heading declares its text. A link refers to its destination. */
struct MarkdownElements : public jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>>
{
    MarkdownElements() : jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>> {
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h1), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h2), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h3), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h4), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h5), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { map::HeadingTag::getInstance()->get (map::HeadingTag::h6), jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::String) },
    { Id::a,                                                     jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::reference, lsp::SymbolType::String) },
    } {}

    static const MarkdownElements* getInstance() noexcept
    {
        static const MarkdownElements instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each mermaid element that holds a name. A node declares its id. An edge refers to the ids of its two ends. */
struct MermaidElements : public jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>>
{
    MermaidElements() : jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>> {
    { Id::node, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Object) },
    { Id::edge, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::reference, lsp::SymbolType::Object) },
    } {}

    static const MermaidElements* getInstance() noexcept
    {
        static const MermaidElements instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each json element that holds a name. A key declares its text. */
struct JsonElements : public jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>>
{
    JsonElements() : jam::HashMap<jam::Identifier, jam::Union<uint8_t, uint8_t>> {
    { Id::key, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Key) },
    } {}

    static const JsonElements* getInstance() noexcept
    {
        static const JsonElements instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each name token of a css element, by the position of the token. Token 0 is the selector. */
struct CssElements : public jam::HashMap<int, jam::Union<uint8_t, uint8_t>>
{
    CssElements() : jam::HashMap<int, jam::Union<uint8_t, uint8_t>> {
    { 0, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Class) },
    } {}

    static const CssElements* getInstance() noexcept
    {
        static const CssElements instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each name token of an xml element, by the position of the token. Token 0 is the tag. Token 1 is the value of the id attribute. */
struct XmlElements : public jam::HashMap<int, jam::Union<uint8_t, uint8_t>>
{
    XmlElements() : jam::HashMap<int, jam::Union<uint8_t, uint8_t>> {
    { 0, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Object) },
    { 1, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Constant) },
    } {}

    static const XmlElements* getInstance() noexcept
    {
        static const XmlElements instance;
        return &instance;
    }
};

//==============================================================================

/** @brief The role and the symbol type of each name token of an html element, by the position of the token. Token 0 is the tag. Token 1 is the value of the id attribute. Token 2 is the value of the href attribute. */
struct HtmlElements : public jam::HashMap<int, jam::Union<uint8_t, uint8_t>>
{
    HtmlElements() : jam::HashMap<int, jam::Union<uint8_t, uint8_t>> {
    { 0, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Object) },
    { 1, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::declaration, lsp::SymbolType::Constant) },
    { 2, jam::Union<uint8_t, uint8_t>::pack (jam::LanguageRole::reference, lsp::SymbolType::String) },
    } {}

    static const HtmlElements* getInstance() noexcept
    {
        static const HtmlElements instance;
        return &instance;
    }
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map
