#include "MarkdownLanguage.h"

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> MarkdownLanguage::parse (std::string_view text, std::string_view path) const
{
    return getParsed (jam::MarkdownDocument::parse (text, jam::String { path }), path);
}

std::unique_ptr<jam::Document> MarkdownLanguage::read (std::string_view text, std::string_view stored) const
{
    return jam::MarkdownDocument::read (text, stored);
}

int64_t MarkdownLanguage::getSymbol (std::string_view path, std::string_view name, int role) const
{
    return getLinkSymbol (path, name, role);
}
