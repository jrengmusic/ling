#include "HtmlLanguage.h"

std::pair<std::unique_ptr<jam::Document>, std::unique_ptr<SymbolDocument>> HtmlLanguage::parse (std::string_view text, std::string_view path) const
{
    return getParsed (jam::HtmlDocument::parse (text), path);
}

std::unique_ptr<jam::Document> HtmlLanguage::read (std::string_view text, std::string_view stored) const
{
    return jam::HtmlDocument::read (text, stored);
}

int64_t HtmlLanguage::getSymbol (std::string_view path, std::string_view name, int role) const
{
    return getLinkSymbol (path, name, role);
}
