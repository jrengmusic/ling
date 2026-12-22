#include "Legend.h"
#include "generated/Generated.h"

static int getNameIndex (const jam::Strings& names, std::string_view name)
{
    const auto index { names.indexOf (name) };

    EXPECT (index >= 0);
    return index;
}

const jam::Strings& Legend::getTypes()
{
    static const jam::Strings types (
        []
        {
            jam::Strings names;

            addNames (names, lsp::SemanticTokenType {});
            addNames (names, map::MarkdownTokenType {});
            addNames (names, map::DocumentTokenType {});
            addNames (names, map::MermaidTokenType {});
            addNames (names, map::JsonTokenType {});
            addNames (names, map::CssTokenType {});
            addNames (names, map::XmlTokenType {});
            addNames (names, map::HtmlTokenType {});

            return names;
        }()
    );
    return types;
}

const jam::Strings& Legend::getModifiers()
{
    static const jam::Strings modifiers (
        []
        {
            jam::Strings names;

            addNames (names, lsp::SemanticTokenModifier {});

            return names;
        }()
    );
    return modifiers;
}

int Legend::getTypeIndex (std::string_view name)
{
    return getNameIndex (getTypes(), name);
}

int Legend::getModifierBit (std::string_view name)
{
    return 1 << getNameIndex (getModifiers(), name);
}

void Legend::addNames (jam::Strings& names, const jam::Bimap<int>& tokenNames)
{
    for (const auto& [tokenKey, tokenName] : tokenNames.get())
        if (not names.contains (tokenName))
            names.add (tokenName);
}
