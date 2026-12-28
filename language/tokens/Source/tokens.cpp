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

#include <algorithm>
#include <array>
#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "jam_LanguageInterface.h"

namespace jam
{

namespace map::SyntaxTokenType
{
    static constexpr int keyword        { 0 };
    static constexpr int string         { 1 };
    static constexpr int comment        { 2 };
    static constexpr int number         { 3 };
    static constexpr int punctuation    { 4 };
    static constexpr int identifier     { 5 };
    static constexpr int namespaceToken { 6 };
    static constexpr int classToken     { 7 };
    static constexpr int structToken    { 8 };
    static constexpr int enumToken      { 9 };
    static constexpr int enumConstant   { 10 };
    static constexpr int function       { 11 };
    static constexpr int instanceMethod { 12 };
    static constexpr int staticMethod   { 13 };
    static constexpr int constructor    { 14 };
    static constexpr int destructor     { 15 };
    static constexpr int variable       { 16 };
    static constexpr int staticVariable { 17 };
    static constexpr int field          { 18 };
    static constexpr int macro          { 19 };
    static constexpr int reference      { 20 };
    static constexpr int call           { 21 };
    static constexpr int loop           { 22 };
    static constexpr int conditional    { 23 };
    static constexpr int base           { 24 };
}

namespace map::Byte
{
    static constexpr int text        { 0 };
    static constexpr int operators   { 1 };
    static constexpr int regionOpen  { 2 };
    static constexpr int regionClose { 3 };
    static constexpr int quote       { 4 };
}

static constexpr std::array<int, map::SyntaxTokenType::base + 1> zeroTypeTable {};
static constexpr const char* const nullStrings[] { nullptr };
static constexpr int byteCount { 256 };

static constexpr std::array<int, byteCount> getClasses (std::initializer_list<std::pair<int, int>> rows)
{
    std::array<int, byteCount> classes {};

    for (const auto& [key, value] : rows)
    {
        if (key == 0)
        {
            for (auto& classValue : classes)
                classValue = value;
        }
    }

    for (const auto& [key, value] : rows)
        classes.at (key) = value;

    return classes;
}

class Keywords
{
public:
    explicit Keywords (std::string_view newText)
        : text (newText)
    {
        std::replace (text.begin(), text.end(), ' ', '\0');

        for (std::size_t start { 0 }; start < text.size(); start += std::char_traits<char>::length (text.data() + start) + 1)
            words.push_back (text.data() + start);

        words.push_back (nullptr);
    }

    Keywords (const Keywords&) = delete;
    Keywords& operator= (const Keywords&) = delete;

    const char* const* getWords() const noexcept
    {
        return words.data();
    }

private:
    std::string text;
    std::vector<const char*> words;
};

static constexpr auto code { getClasses ({
        { 0x0,  map::Byte::text },
        { 0x3c, map::Byte::operators },
        { 0x3e, map::Byte::operators },
        { 0x7b, map::Byte::operators },
        { 0x7d, map::Byte::operators },
        { 0x28, map::Byte::operators },
        { 0x29, map::Byte::operators },
        { 0x5b, map::Byte::operators },
        { 0x5d, map::Byte::operators },
        { 0x3b, map::Byte::operators },
        { 0x3a, map::Byte::operators },
        { 0x2c, map::Byte::operators },
        { 0x40, map::Byte::operators },
        { 0x23, map::Byte::operators },
        { 0x25, map::Byte::operators },
        { 0x21, map::Byte::operators },
        { 0x2e, map::Byte::operators },
        { 0x2b, map::Byte::operators },
        { 0x2d, map::Byte::operators },
        { 0x2a, map::Byte::operators },
        { 0x2f, map::Byte::operators },
        { 0x3d, map::Byte::operators },
        { 0x7e, map::Byte::operators },
        { 0x7c, map::Byte::operators },
        { 0x5e, map::Byte::operators },
        { 0x22, map::Byte::quote },
        { 0x27, map::Byte::quote },
        { 0x26, map::Byte::operators },
        { 0x3f, map::Byte::operators },
}) };

static constexpr auto markup { getClasses ({
        { 0x0,  map::Byte::text },
        { 0x3c, map::Byte::operators },
        { 0x3e, map::Byte::operators },
        { 0x2f, map::Byte::operators },
        { 0x3d, map::Byte::operators },
        { 0x22, map::Byte::quote },
        { 0x27, map::Byte::quote },
}) };

static constexpr auto data { getClasses ({
        { 0x0,  map::Byte::text },
        { 0x7b, map::Byte::operators },
        { 0x7d, map::Byte::operators },
        { 0x5b, map::Byte::operators },
        { 0x5d, map::Byte::operators },
        { 0x3a, map::Byte::operators },
        { 0x2c, map::Byte::operators },
        { 0x3d, map::Byte::operators },
        { 0x22, map::Byte::quote },
}) };

static constexpr auto plain { getClasses ({
        { 0x0, map::Byte::text },
}) };

static int build (const char*, int, const LanguageToken*, int, const LanguageCallbacks&)
{
    return 1;
}

static int index (const char* const*, int, const char*, const char* const*, const char* const*, int, const char* const*, const int*, int, const LanguageCallbacks&)
{
    return 1;
}

static int addUnits (const char* const*, const int*, int, const char*, const char*, const char* const*, const int*, int, const LanguageCallbacks&)
{
    return 1;
}

    static constexpr int actionScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_actionScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_actionScript (const char* name);
    #endif

    extern "C" const void* ling_get_actionScript (const char* name)
    {
        static const Keywords keywords { "" "as break case catch class const continue default delete do dynamic each else extends false final finally for function get if implements import in include instanceof interface internal is native new null override package private protected public return set static super switch this throw true try typeof use var void while with" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &actionScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int adaEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ada (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ada (const char* name);
    #endif

    extern "C" const void* ling_get_ada (const char* name)
    {
        static const Keywords keywords { "" "abort abs abstract accept access aliased all and array at begin body case constant declare delay delta digits do else elsif end entry exception exit for function generic goto if in interface is limited loop mod new not null of or others out overriding package pragma private procedure protected raise range record rem renames requeue return reverse select separate some subtype synchronized tagged task terminate then type until use when while with xor" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &adaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int apacheConfEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_apacheConf (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_apacheConf (const char* name);
    #endif

    extern "C" const void* ling_get_apacheConf (const char* name)
    {
        static const Keywords keywords { "" "AccessFileName Alias Allow AllowOverride AddHandler AddType Deny Directory DirectoryIndex DocumentRoot ErrorLog CustomLog Group Header Include IfModule Listen LoadModule LogFormat Options Order PassEnv Redirect Require RewriteEngine RewriteRule ScriptAlias ServerAdmin ServerName ServerRoot SetEnv TypesConfig User VirtualHost" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &apacheConfEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int appleScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_appleScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_appleScript (const char* name);
    #endif

    extern "C" const void* ling_get_appleScript (const char* name)
    {
        static const Keywords keywords { "" "about above after against and apart around as at back before beginning behind below beneath beside between but by considering contain contains continue copy div do else end eq equal equals error every false for from front get given global if ignoring in into is it its last local me middle mod my not of on onto or over prop property put ref reference repeat return returning script set some tell tenth that the then through thru timeout times to true try until where while whose with without" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "(*" },
            { LanguageEntry::commentClose, "" "*)" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &appleScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int armAssemblyEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_armAssembly (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_armAssembly (const char* name);
    #endif

    extern "C" const void* ling_get_armAssembly (const char* name)
    {
        static const Keywords keywords { "" "adr adrl b bl bx blx ldr ldrb ldrh str strb strh ldm stm push pop mov mvn add adc sub sbc rsb mul mla and orr eor bic cmp cmn tst teq lsl lsr asr ror svc nop text data bss global globl align byte hword word ascii asciz space equ section" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "@" },
            { LanguageEntry::escape, &armAssemblyEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int asciiDocEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_asciiDoc (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_asciiDoc (const char* name);
    #endif

    extern "C" const void* ling_get_asciiDoc (const char* name)
    {
        static const Keywords keywords { "" "include ifdef ifndef ifeval endif" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "////" },
            { LanguageEntry::commentClose, "" "////" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &asciiDocEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int aspEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_asp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_asp (const char* name);
    #endif

    extern "C" const void* ling_get_asp (const char* name)
    {
        static const Keywords keywords { "" "and as byval byref call case class const continue dim do each else elseif end erase error exit false for function get if in is let loop mod new next not nothing null on option or private public redim rem resume select set stop sub then to true until wend while with xor" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "'" },
            { LanguageEntry::escape, &aspEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int authorizedKeysEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_authorizedKeys (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_authorizedKeys (const char* name);
    #endif

    extern "C" const void* ling_get_authorizedKeys (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &authorizedKeysEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int awkEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_awk (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_awk (const char* name);
    #endif

    extern "C" const void* ling_get_awk (const char* name)
    {
        static const Keywords keywords { "" "BEGIN END BEGINFILE ENDFILE function func if else while for do break continue next nextfile exit return delete getline print printf in and or not length index substr split sub gsub match sprintf tolower toupper system close fflush rand srand int sqrt log exp sin cos atan2" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &awkEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int batchFileEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_batchFile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_batchFile (const char* name);
    #endif

    extern "C" const void* ling_get_batchFile (const char* name)
    {
        static const Keywords keywords { "" "if else for in do goto call echo set setlocal endlocal exit pause rem shift cd dir del copy move mkdir rmdir type not exist defined errorlevel equ neq lss leq gtr geq" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "REM" },
            { LanguageEntry::escape, &batchFileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int bibTeXEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_bibTeX (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_bibTeX (const char* name);
    #endif

    extern "C" const void* ling_get_bibTeX (const char* name)
    {
        static const Keywords keywords { "" "string preamble comment article book booklet conference inbook incollection inproceedings manual mastersthesis misc phdthesis proceedings techreport unpublished" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &bibTeXEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int bourneAgainShellEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_bourneAgainShell (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_bourneAgainShell (const char* name);
    #endif

    extern "C" const void* ling_get_bourneAgainShell (const char* name)
    {
        static const Keywords keywords { "" "case do done elif else esac fi for function if in select then until while time coproc local declare export readonly return shift source unset" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &bourneAgainShellEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_c (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_c (const char* name);
    #endif

    extern "C" const void* ling_get_c (const char* name)
    {
        static const Keywords keywords { "" "auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Complex _Imaginary _Alignas _Alignof _Atomic _Generic _Noreturn _Static_assert _Thread_local" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cSharpEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cSharp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cSharp (const char* name);
    #endif

    extern "C" const void* ling_get_cSharp (const char* name)
    {
        static const Keywords keywords { "" "abstract add as async await base bool break byte case catch char checked class const continue decimal default delegate do double dynamic else enum event explicit extern false finally fixed float for foreach get goto if implicit in int interface internal is lock long namespace new null object operator out override params partial private protected public readonly ref return sbyte sealed set short sizeof stackalloc static string struct switch this throw true try typeof uint ulong unchecked unsafe ushort using value var virtual void volatile where while yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cSharpEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cPlusPlusEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cPlusPlus (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cPlusPlus (const char* name);
    #endif

    extern "C" const void* ling_get_cPlusPlus (const char* name)
    {
        static const Keywords keywords { "" "alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue co_await co_return co_yield decltype default delete do double dynamic_cast else enum explicit export extern false final float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq override private protected public register reinterpret_cast requires return short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cPlusPlusEscape },
            { LanguageEntry::rawStringOpen, "" "R\"" },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cabalEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cabal (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cabal (const char* name);
    #endif

    extern "C" const void* ling_get_cabal (const char* name)
    {
        static const Keywords keywords { "" "name version synopsis description category author maintainer license library executable benchmark flag manual if else" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &cabalEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cfmlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cfml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cfml (const char* name);
    #endif

    extern "C" const void* ling_get_cfml (const char* name)
    {
        static const Keywords keywords { "" "cfif cfelse cfelseif cfloop cfset cfoutput cffunction cfcomponent cfargument cfreturn cfquery cfinclude cfscript cfmodule cfparam cftry cfcatch cfthrow cfabort cfdump var function component property return if else for while switch case default break continue true false null new" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<!---" },
            { LanguageEntry::commentClose, "" "--->" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cfmlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int clojureEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_clojure (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_clojure (const char* name);
    #endif

    extern "C" const void* ling_get_clojure (const char* name)
    {
        static const Keywords keywords { "" "def defn defmacro defmulti defmethod defprotocol defrecord deftype if do let fn loop recur quote var throw try catch finally new nil true false ns require import use refer defonce binding letfn when cond case and or not" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &clojureEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cmakeEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cmake (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cmake (const char* name);
    #endif

    extern "C" const void* ling_get_cmake (const char* name)
    {
        static const Keywords keywords { "" "cmake_minimum_required project set add_library add_executable target_include_directories target_link_libraries target_compile_definitions target_compile_options target_sources install include find_package add_subdirectory option message if elseif else endif foreach endforeach while endwhile function endfunction macro endmacro return list string file configure_file execute_process include_directories link_directories add_definitions enable_testing add_test" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "#[[" },
            { LanguageEntry::commentClose, "" "]]" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &cmakeEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cmakeCHeaderEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cmakeCHeader (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cmakeCHeader (const char* name);
    #endif

    extern "C" const void* ling_get_cmakeCHeader (const char* name)
    {
        static const Keywords keywords { "" "auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Complex _Imaginary _Alignas _Alignof _Atomic _Generic _Noreturn _Static_assert _Thread_local" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cmakeCHeaderEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cmakeCPlusPlusHeaderEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cmakeCPlusPlusHeader (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cmakeCPlusPlusHeader (const char* name);
    #endif

    extern "C" const void* ling_get_cmakeCPlusPlusHeader (const char* name)
    {
        static const Keywords keywords { "" "alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue co_await co_return co_yield decltype default delete do double dynamic_cast else enum explicit export extern false final float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq override private protected public register reinterpret_cast requires return short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &cmakeCPlusPlusHeaderEscape },
            { LanguageEntry::rawStringOpen, "" "R\"" },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cmakeCacheEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cmakeCache (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cmakeCache (const char* name);
    #endif

    extern "C" const void* ling_get_cmakeCache (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &cmakeCacheEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int coffeeScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_coffeeScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_coffeeScript (const char* name);
    #endif

    extern "C" const void* ling_get_coffeeScript (const char* name)
    {
        static const Keywords keywords { "" "and break by case catch class const continue debugger default delete do else extends false finally for from if import in instanceof is isnt let loop new no not null of off on or own return super switch then this throw to true try typeof undefined unless until var void when while with yes yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "###" },
            { LanguageEntry::commentClose, "" "###" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &coffeeScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int commandHelpEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_commandHelp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_commandHelp (const char* name);
    #endif

    extern "C" const void* ling_get_commandHelp (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &commandHelpEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cpuInfoEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_cpuInfo (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_cpuInfo (const char* name);
    #endif

    extern "C" const void* ling_get_cpuInfo (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &cpuInfoEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int crontabEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_crontab (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_crontab (const char* name);
    #endif

    extern "C" const void* ling_get_crontab (const char* name)
    {
        static const Keywords keywords { "" "MAILTO SHELL PATH HOME reboot yearly annually monthly weekly daily midnight hourly" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &crontabEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int crystalEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_crystal (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_crystal (const char* name);
    #endif

    extern "C" const void* ling_get_crystal (const char* name)
    {
        static const Keywords keywords { "" "abstract alias annotation as asm begin break case class def do else elsif end ensure enum extend false for fun if in include instance_sizeof is_a nil next out private protected require return self sizeof struct super then true type typeof union unless until when while with yield module lib macro pointerof" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &crystalEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int cssEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_css (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_css (const char* name);
    #endif

    extern "C" const void* ling_get_css (const char* name)
    {
        static const Keywords keywords { "" "charset import namespace media supports page keyframes document viewport inherit initial unset revert none auto important" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &cssEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int dLanguageEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_dLanguage (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_dLanguage (const char* name);
    #endif

    extern "C" const void* ling_get_dLanguage (const char* name)
    {
        static const Keywords keywords { "" "abstract alias align asm assert auto body bool break byte case cast catch char class const continue dchar debug default delegate delete deprecated do double else enum export extern false final finally float for foreach function goto if immutable import in inout int interface invariant is lazy long macro mixin module new nothrow null out override package pragma private protected public pure real ref return scope shared short static struct super switch synchronized template this throw true try typedef typeid typeof ubyte ucent uint ulong union unittest ushort version void volatile wchar while with" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &dLanguageEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int dartEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_dart (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_dart (const char* name);
    #endif

    extern "C" const void* ling_get_dart (const char* name)
    {
        static const Keywords keywords { "" "abstract as assert async await break case catch class const continue covariant default deferred do dynamic else enum export extends extension external factory false final finally for Function get hide if implements import in interface is late library mixin new null on operator part required rethrow return set show static super switch sync this throw true try typedef var void while with yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &dartEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int debsourcesEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_debsources (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_debsources (const char* name);
    #endif

    extern "C" const void* ling_get_debsources (const char* name)
    {
        static const Keywords keywords { "" "deb arch trusted" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &debsourcesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int diffEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_diff (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_diff (const char* name);
    #endif

    extern "C" const void* ling_get_diff (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &diffEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int dockerfileEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_dockerfile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_dockerfile (const char* name);
    #endif

    extern "C" const void* ling_get_dockerfile (const char* name)
    {
        static const Keywords keywords { "" "FROM RUN CMD LABEL EXPOSE ENV ADD COPY ENTRYPOINT VOLUME USER WORKDIR ARG ONBUILD STOPSIGNAL HEALTHCHECK SHELL MAINTAINER AS NONE INTERVAL TIMEOUT RETRIES START_PERIOD" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &dockerfileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int dotEnvEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_dotEnv (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_dotEnv (const char* name);
    #endif

    extern "C" const void* ling_get_dotEnv (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &dotEnvEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int elixirEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_elixir (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_elixir (const char* name);
    #endif

    extern "C" const void* ling_get_elixir (const char* name)
    {
        static const Keywords keywords { "" "after alias and case catch cond def defp defmodule defmacro defmacrop defstruct defprotocol defimpl defdelegate defguard do else end fn for if import in quote receive require rescue try unless unquote use when with raise nil true false not or is_nil super" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &elixirEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int elmEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_elm (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_elm (const char* name);
    #endif

    extern "C" const void* ling_get_elm (const char* name)
    {
        static const Keywords keywords { "" "alias as case else exposing if import in infix infixl infixr let module of port then type where effect True False Int Float String Bool Char List Maybe Result" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &elmEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int emailEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_email (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_email (const char* name);
    #endif

    extern "C" const void* ling_get_email (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &emailEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int erlangEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_erlang (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_erlang (const char* name);
    #endif

    extern "C" const void* ling_get_erlang (const char* name)
    {
        static const Keywords keywords { "" "after and andalso band begin bnot bor bsl bsr bxor case catch cond div end fun if let not of or orelse receive rem try when xor module export import define include record spec type opaque undefined true false ok error" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &erlangEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fSharpEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fSharp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fSharp (const char* name);
    #endif

    extern "C" const void* ling_get_fSharp (const char* name)
    {
        static const Keywords keywords { "" "abstract and as assert base begin class default delegate do done downcast downto elif else end exception extern false finally fixed for fun function global if in inherit inline interface internal lazy let match member module mutable namespace new not null of open or override private public rec return select sig static struct then to true try type upcast use val void when while with yield const" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "(*" },
            { LanguageEntry::commentClose, "" "*)" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &fSharpEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fishEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fish (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fish (const char* name);
    #endif

    extern "C" const void* ling_get_fish (const char* name)
    {
        static const Keywords keywords { "" "and begin break case continue else end false for function if in not or return switch true while command builtin set status test" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &fishEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fortranFixedFormEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fortranFixedForm (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fortranFixedForm (const char* name);
    #endif

    extern "C" const void* ling_get_fortranFixedForm (const char* name)
    {
        static const Keywords keywords { "" "program end subroutine function module contains use implicit none integer real double precision complex logical character dimension allocatable intent in out inout if then else elseif endif do while enddo call return print write read open close stop continue goto select case default where forall parameter data common save external interface type class procedure pure elemental recursive allocate deallocate public private target pointer" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "!" },
            { LanguageEntry::escape, &fortranFixedFormEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fortranModernEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fortranModern (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fortranModern (const char* name);
    #endif

    extern "C" const void* ling_get_fortranModern (const char* name)
    {
        static const Keywords keywords { "" "program end subroutine function module contains use implicit none integer real double precision complex logical character dimension allocatable intent in out inout if then else elseif endif do while enddo call return print write read open close stop continue goto select case default where forall parameter data common save external interface type class procedure pure elemental recursive allocate deallocate public private target pointer" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "!" },
            { LanguageEntry::escape, &fortranModernEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fortranNamelistEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fortranNamelist (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fortranNamelist (const char* name);
    #endif

    extern "C" const void* ling_get_fortranNamelist (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "!" },
            { LanguageEntry::escape, &fortranNamelistEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int fstabEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_fstab (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_fstab (const char* name);
    #endif

    extern "C" const void* ling_get_fstab (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &fstabEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gdScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gdScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gdScript (const char* name);
    #endif

    extern "C" const void* ling_get_gdScript (const char* name)
    {
        static const Keywords keywords { "" "and as assert await break breakpoint case class class_name const continue elif else enum extends false for func if in is match not null or pass preload return self signal static super true var while yield onready export tool" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gdScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitAttributesEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitAttributes (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitAttributes (const char* name);
    #endif

    extern "C" const void* ling_get_gitAttributes (const char* name)
    {
        static const Keywords keywords { "" "text eol crlf ident filter diff merge whitespace binary" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitAttributesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitCommitEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitCommit (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitCommit (const char* name);
    #endif

    extern "C" const void* ling_get_gitCommit (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitCommitEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitConfigEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitConfig (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitConfig (const char* name);
    #endif

    extern "C" const void* ling_get_gitConfig (const char* name)
    {
        static const Keywords keywords { "" "core user branch remote alias color diff merge push pull fetch rebase commit status log url submodule credential http gc init transfer include filter help sendemail safe" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitConfigEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitIgnoreEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitIgnore (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitIgnore (const char* name);
    #endif

    extern "C" const void* ling_get_gitIgnore (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitIgnoreEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitLinkEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitLink (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitLink (const char* name);
    #endif

    extern "C" const void* ling_get_gitLink (const char* name)
    {
        static const Keywords keywords { "" "gitdir" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &gitLinkEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitLogEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitLog (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitLog (const char* name);
    #endif

    extern "C" const void* ling_get_gitLog (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &gitLogEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitMailmapEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitMailmap (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitMailmap (const char* name);
    #endif

    extern "C" const void* ling_get_gitMailmap (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitMailmapEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gitRebaseTodoEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gitRebaseTodo (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gitRebaseTodo (const char* name);
    #endif

    extern "C" const void* ling_get_gitRebaseTodo (const char* name)
    {
        static const Keywords keywords { "" "pick reword edit squash fixup exec break drop label reset merge noop" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gitRebaseTodoEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int glslEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_glsl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_glsl (const char* name);
    #endif

    extern "C" const void* ling_get_glsl (const char* name)
    {
        static const Keywords keywords { "" "attribute const uniform varying buffer shared coherent volatile restrict readonly writeonly atomic_uint layout centroid flat smooth noperspective patch sample subroutine in out inout float double int uint bool void vec2 vec3 vec4 mat2 mat3 mat4 sampler2D if else for while do switch case default break continue return discard struct true false precision highp mediump lowp invariant" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &glslEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gnuplotEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gnuplot (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gnuplot (const char* name);
    #endif

    extern "C" const void* ling_get_gnuplot (const char* name)
    {
        static const Keywords keywords { "" "set unset plot splot replot print pause if else do while call cd clear fit reset load save show test using with title notitle linetype lt lw linewidth lc linecolor pt pointtype ps pointsize index every smooth" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &gnuplotEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int goEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_go (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_go (const char* name);
    #endif

    extern "C" const void* ling_get_go (const char* name)
    {
        static const Keywords keywords { "" "break case chan const continue default defer else fallthrough for func go goto if import interface map package range return select struct switch type var bool byte complex64 complex128 error float32 float64 int int8 int16 int32 int64 rune string uint uint8 uint16 uint32 uint64 uintptr true false iota nil append cap close complex copy delete imag len make new panic print println real recover" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &goEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gomodEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gomod (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gomod (const char* name);
    #endif

    extern "C" const void* ling_get_gomod (const char* name)
    {
        static const Keywords keywords { "" "module go require replace exclude retract toolchain use godebug" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &gomodEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int gosumEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_gosum (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_gosum (const char* name);
    #endif

    extern "C" const void* ling_get_gosum (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &gosumEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int graphQLEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_graphQL (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_graphQL (const char* name);
    #endif

    extern "C" const void* ling_get_graphQL (const char* name)
    {
        static const Keywords keywords { "" "query mutation subscription fragment on type interface union enum input scalar schema extend directive implements repeatable true false null" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &graphQLEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int graphvizEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_graphviz (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_graphviz (const char* name);
    #endif

    extern "C" const void* ling_get_graphviz (const char* name)
    {
        static const Keywords keywords { "" "graph digraph subgraph node edge strict label shape color style fontname rankdir rank arrowhead arrowtail dir weight" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &graphvizEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int groffEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_groff (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_groff (const char* name);
    #endif

    extern "C" const void* ling_get_groff (const char* name)
    {
        static const Keywords keywords { "" "TH SH SS TP PP IP LP RS RE nf fi sp br de am ds nr ft bp" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &groffEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int groovyEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_groovy (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_groovy (const char* name);
    #endif

    extern "C" const void* ling_get_groovy (const char* name)
    {
        static const Keywords keywords { "" "abstract as assert boolean break byte case catch char class const continue def default do double else enum extends false final finally float for goto if implements import in instanceof int interface long native new null package private protected public return short static strictfp super switch synchronized this threadsafe throw throws trait transient true try void volatile while" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &groovyEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int groupEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_group (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_group (const char* name);
    #endif

    extern "C" const void* ling_get_group (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &groupEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int haskellEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_haskell (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_haskell (const char* name);
    #endif

    extern "C" const void* ling_get_haskell (const char* name)
    {
        static const Keywords keywords { "" "case class data default deriving do else foreign if import in infix infixl infixr instance let module newtype of then type where forall family mdo rec proc qualified as hiding True False Maybe Just Nothing Int Integer Char String Bool Double" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &haskellEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int highlightNonPrintablesEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_highlightNonPrintables (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_highlightNonPrintables (const char* name);
    #endif

    extern "C" const void* ling_get_highlightNonPrintables (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &highlightNonPrintablesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int hostsFileEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_hostsFile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_hostsFile (const char* name);
    #endif

    extern "C" const void* ling_get_hostsFile (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &hostsFileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_html (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_html (const char* name);
    #endif

    extern "C" const void* ling_get_html (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlAspEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlAsp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlAsp (const char* name);
    #endif

    extern "C" const void* ling_get_htmlAsp (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlAspEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlEExEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlEEx (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlEEx (const char* name);
    #endif

    extern "C" const void* ling_get_htmlEEx (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlEExEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlErlangEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlErlang (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlErlang (const char* name);
    #endif

    extern "C" const void* ling_get_htmlErlang (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlErlangEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlJinja2Escape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlJinja2 (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlJinja2 (const char* name);
    #endif

    extern "C" const void* ling_get_htmlJinja2 (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlJinja2Escape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlRailsEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlRails (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlRails (const char* name);
    #endif

    extern "C" const void* ling_get_htmlRails (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlRailsEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlTclEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlTcl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlTcl (const char* name);
    #endif

    extern "C" const void* ling_get_htmlTcl (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlTclEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int htmlTwigEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_htmlTwig (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_htmlTwig (const char* name);
    #endif

    extern "C" const void* ling_get_htmlTwig (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &htmlTwigEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int httpRequestAndResponseEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_httpRequestAndResponse (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_httpRequestAndResponse (const char* name);
    #endif

    extern "C" const void* ling_get_httpRequestAndResponse (const char* name)
    {
        static const Keywords keywords { "" "GET POST PUT DELETE PATCH HEAD OPTIONS CONNECT TRACE HTTP" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &httpRequestAndResponseEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int idrisEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_idris (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_idris (const char* name);
    #endif

    extern "C" const void* ling_get_idris (const char* name)
    {
        static const Keywords keywords { "" "as case class data do else export if implicit import in infix infixl infixr let of module mutual namespace parameters public private partial rewrite then total using where with abstract constructor record interface implementation impossible proof auto default Type" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &idrisEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int iniEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ini (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ini (const char* name);
    #endif

    extern "C" const void* ling_get_ini (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &iniEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_java (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_java (const char* name);
    #endif

    extern "C" const void* ling_get_java (const char* name)
    {
        static const Keywords keywords { "" "abstract assert boolean break byte case catch char class const continue default do double else enum extends final finally float for goto if implements import instanceof int interface long native new package private protected public record return sealed short static strictfp super switch synchronized this throw throws transient try var void volatile while yield true false null" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &javaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaPropertiesEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_javaProperties (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_javaProperties (const char* name);
    #endif

    extern "C" const void* ling_get_javaProperties (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &javaPropertiesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaServerPageEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_javaServerPage (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_javaServerPage (const char* name);
    #endif

    extern "C" const void* ling_get_javaServerPage (const char* name)
    {
        static const Keywords keywords { "" "abstract assert boolean break byte case catch char class const continue default do double else enum extends final finally float for goto if implements import instanceof int interface long native new package private protected public record return sealed short static strictfp super switch synchronized this throw throws transient try var void volatile while yield true false null" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<%--" },
            { LanguageEntry::commentClose, "" "--%>" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &javaServerPageEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_javaScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_javaScript (const char* name);
    #endif

    extern "C" const void* ling_get_javaScript (const char* name)
    {
        static const Keywords keywords { "" "await break case catch class const continue debugger default delete do else enum export extends false finally for function get if implements import in instanceof interface let new null of package private protected public return set static super switch this throw true try typeof undefined var void while with yield async" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &javaScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaScriptBabelEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_javaScriptBabel (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_javaScriptBabel (const char* name);
    #endif

    extern "C" const void* ling_get_javaScriptBabel (const char* name)
    {
        static const Keywords keywords { "" "await break case catch class const continue debugger default delete do else enum export extends false finally for function get if implements import in instanceof interface let new null of package private protected public return set static super switch this throw true try typeof undefined var void while with yield async" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &javaScriptBabelEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int javaScriptRailsEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_javaScriptRails (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_javaScriptRails (const char* name);
    #endif

    extern "C" const void* ling_get_javaScriptRails (const char* name)
    {
        static const Keywords keywords { "" "await break case catch class const continue debugger default delete do else enum export extends false finally for function get if implements import in instanceof interface let new null of package private protected public return set static super switch this throw true try typeof undefined var void while with yield async" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &javaScriptRailsEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int jinja2Escape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_jinja2 (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_jinja2 (const char* name);
    #endif

    extern "C" const void* ling_get_jinja2 (const char* name)
    {
        static const Keywords keywords { "" "if elif else endif for endfor in block endblock extends include import from macro endmacro set endset with endwith filter endfilter raw endraw call endcall and or not is true false none" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{#" },
            { LanguageEntry::commentClose, "" "#}" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &jinja2Escape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int jqEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_jq (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_jq (const char* name);
    #endif

    extern "C" const void* ling_get_jq (const char* name)
    {
        static const Keywords keywords { "" "def if then elif else end as reduce foreach try catch label import include and or not true false null" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &jqEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int jsonEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_json (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_json (const char* name);
    #endif

    extern "C" const void* ling_get_json (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, data.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &jsonEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int jsonnetEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_jsonnet (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_jsonnet (const char* name);
    #endif

    extern "C" const void* ling_get_jsonnet (const char* name)
    {
        static const Keywords keywords { "" "assert else error false for function if import importstr in local null self super tailstrict then true" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &jsonnetEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int juliaEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_julia (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_julia (const char* name);
    #endif

    extern "C" const void* ling_get_julia (const char* name)
    {
        static const Keywords keywords { "" "abstract baremodule begin break catch const continue do else elseif end export false finally for function global if import in isa let local macro module mutable new nothing primitive quote return struct true try type using where while Any Bool Char Float32 Float64 Int Int8 Int16 Int32 Int64 Nothing String Symbol UInt8 UInt16 UInt32 UInt64 Vector Array" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "#=" },
            { LanguageEntry::commentClose, "" "=#" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &juliaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int knownHostsEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_knownHosts (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_knownHosts (const char* name);
    #endif

    extern "C" const void* ling_get_knownHosts (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &knownHostsEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int kotlinEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_kotlin (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_kotlin (const char* name);
    #endif

    extern "C" const void* ling_get_kotlin (const char* name)
    {
        static const Keywords keywords { "" "as break class continue do else false for fun if in interface is null object package return super this throw true try typealias typeof val var when while by catch constructor delegate dynamic field file finally get import init param property receiver set setparam where abstract actual annotation companion const crossinline data enum expect external final infix inline inner internal lateinit noinline open operator out override private protected public reified sealed suspend tailrec vararg Any Boolean Byte Char Double Float Int Long Nothing Short String Unit" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &kotlinEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int latexEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_latex (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_latex (const char* name);
    #endif

    extern "C" const void* ling_get_latex (const char* name)
    {
        static const Keywords keywords { "" "documentclass usepackage begin end section subsection chapter paragraph label ref cite title author date maketitle tableofcontents item includegraphics textbf emph newcommand renewcommand input include frac textit" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &latexEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int lean4Escape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_lean4 (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_lean4 (const char* name);
    #endif

    extern "C" const void* ling_get_lean4 (const char* name)
    {
        static const Keywords keywords { "" "abbrev axiom by calc class def deriving do else end example extends false fun if in inductive infix infixl infixr instance let macro match namespace notation open postfix prefix private protected section structure syntax theorem then true type universe variable where with show have from at Prop Type Sort" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/-" },
            { LanguageEntry::commentClose, "" "-/" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &lean4Escape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int lessEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_less (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_less (const char* name);
    #endif

    extern "C" const void* ling_get_less (const char* name)
    {
        static const Keywords keywords { "" "import extend media mixin when and not only if else true false default plugin supports keyframes charset page namespace important inline reference" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &lessEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int lispEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_lisp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_lisp (const char* name);
    #endif

    extern "C" const void* ling_get_lisp (const char* name)
    {
        static const Keywords keywords { "" "and or not nil t defun defmacro defvar defparameter defconstant defclass defmethod defgeneric lambda let flet labels if cond when unless case ecase typecase loop do dolist dotimes return progn prog1 setq setf quote function block return_from catch throw unwind_protect handler_case signal error" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &lispEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int literateHaskellEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_literateHaskell (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_literateHaskell (const char* name);
    #endif

    extern "C" const void* ling_get_literateHaskell (const char* name)
    {
        static const Keywords keywords { "" "case class data default deriving do else foreign if import in infix infixl infixr instance let module newtype of then type where forall family mdo rec proc qualified as hiding True False Maybe Just Nothing Int Integer Char String Bool Double" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &literateHaskellEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int liveScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_liveScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_liveScript (const char* name);
    #endif

    extern "C" const void* ling_get_liveScript (const char* name)
    {
        static const Keywords keywords { "" "and break case catch class const continue debugger default delete do else extends false finally for function if import in instanceof is isnt let loop new no not null of off on or otherwise return super switch then this throw to true try typeof until var void when while with yes" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &liveScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int llvmEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_llvm (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_llvm (const char* name);
    #endif

    extern "C" const void* ling_get_llvm (const char* name)
    {
        static const Keywords keywords { "" "define declare target triple datalayout global constant internal external private linkonce weak common appending extern_weak unnamed_addr align call ret br switch indirectbr invoke unwind unreachable add fadd sub fsub mul fmul udiv sdiv fdiv urem srem frem shl lshr ashr and or xor icmp fcmp phi select load store alloca getelementptr trunc zext sext bitcast to void i1 i8 i16 i32 i64 float double label metadata type eq ne ugt uge ult ule sgt sge slt sle oeq true false null undef zeroinitializer" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &llvmEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int logEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_log (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_log (const char* name);
    #endif

    extern "C" const void* ling_get_log (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &logEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int luaEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_lua (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_lua (const char* name);
    #endif

    extern "C" const void* ling_get_lua (const char* name)
    {
        static const Keywords keywords { "" "and break do else elseif end false for function goto if in local nil not or repeat return then true until while" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "--[[" },
            { LanguageEntry::commentClose, "" "]]" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &luaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int makefileEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_makefile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_makefile (const char* name);
    #endif

    extern "C" const void* ling_get_makefile (const char* name)
    {
        static const Keywords keywords { "" "define endef undefine ifdef ifndef ifeq ifneq else endif include sinclude override export unexport private vpath load call eval origin flavor foreach if or and file shell subst patsubst strip findstring filter sort word words wordlist firstword lastword dir notdir suffix basename addprefix addsuffix join wildcard realpath abspath error warning info" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &makefileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int manpageEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_manpage (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_manpage (const char* name);
    #endif

    extern "C" const void* ling_get_manpage (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &manpageEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int markdownEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_markdown (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_markdown (const char* name);
    #endif

    extern "C" const void* ling_get_markdown (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &markdownEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int matlabEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_matlab (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_matlab (const char* name);
    #endif

    extern "C" const void* ling_get_matlab (const char* name)
    {
        static const Keywords keywords { "" "break case catch classdef continue else elseif end for function global if otherwise parfor persistent return spmd switch try while methods properties events enumeration true false" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "%{" },
            { LanguageEntry::commentClose, "" "%}" },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &matlabEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int mediaWikiEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_mediaWiki (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_mediaWiki (const char* name);
    #endif

    extern "C" const void* ling_get_mediaWiki (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &mediaWikiEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int memInfoEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_memInfo (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_memInfo (const char* name);
    #endif

    extern "C" const void* ling_get_memInfo (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &memInfoEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int nAntBuildFileEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_nAntBuildFile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_nAntBuildFile (const char* name);
    #endif

    extern "C" const void* ling_get_nAntBuildFile (const char* name)
    {
        static const Keywords keywords { "" "project target property echo exec copy mkdir delete include loadtasks tstamp call fail touch zip unzip csc fileset description default" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &nAntBuildFileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int nginxEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_nginx (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_nginx (const char* name);
    #endif

    extern "C" const void* ling_get_nginx (const char* name)
    {
        static const Keywords keywords { "" "server location listen server_name root index try_files proxy_pass proxy_set_header proxy_redirect include upstream http events worker_processes worker_connections error_log access_log rewrite return if set alias fastcgi_pass uwsgi_pass ssl_certificate ssl_certificate_key gzip types default_type sendfile keepalive_timeout client_max_body_size limit_req deny allow auth_basic" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &nginxEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int nimEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_nim (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_nim (const char* name);
    #endif

    extern "C" const void* ling_get_nim (const char* name)
    {
        static const Keywords keywords { "" "addr and as asm bind block break case cast concept const continue converter defer discard distinct div do elif else end enum except export finally for from func if import in include interface is isnot iterator let macro method mixin mod nil not notin object of or out proc ptr raise ref return shl shr static template try tuple type using var when while xor yield true false" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "#[" },
            { LanguageEntry::commentClose, "" "]#" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &nimEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int ninjaEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ninja (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ninja (const char* name);
    #endif

    extern "C" const void* ling_get_ninja (const char* name)
    {
        static const Keywords keywords { "" "build rule pool default include subninja description command deps depfile generator restat rspfile rspfile_content phony" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &ninjaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int nixEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_nix (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_nix (const char* name);
    #endif

    extern "C" const void* ling_get_nix (const char* name)
    {
        static const Keywords keywords { "" "assert else if in inherit let or then with rec import true false null throw abort seq builtins toString map filter length head tail elem derivation" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &nixEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int nsisEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_nsis (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_nsis (const char* name);
    #endif

    extern "C" const void* ling_get_nsis (const char* name)
    {
        static const Keywords keywords { "" "Section SectionEnd Function FunctionEnd Page Var Name OutFile InstallDir RequestExecutionLevel Unicode SetOutPath File Delete RMDir CreateDirectory WriteRegStr WriteRegDWORD DeleteRegKey ExecWait Exec MessageBox Return Goto StrCpy StrCmp IfErrors Call Abort Quit SetOverwrite CreateShortCut LangString Include Pop Push Exch" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &nsisEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int objectiveCEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_objectiveC (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_objectiveC (const char* name);
    #endif

    extern "C" const void* ling_get_objectiveC (const char* name)
    {
        static const Keywords keywords { "" "auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while interface implementation end protocol property synthesize dynamic class selector encode try catch finally throw autoreleasepool synchronized self super nil YES NO id Class SEL BOOL" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &objectiveCEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int objectiveCPlusPlusEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_objectiveCPlusPlus (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_objectiveCPlusPlus (const char* name);
    #endif

    extern "C" const void* ling_get_objectiveCPlusPlus (const char* name)
    {
        static const Keywords keywords { "" "alignas alignof and and_eq asm auto bitand bitor bool break case catch char class compl const constexpr const_cast continue decltype default delete do double dynamic_cast else enum explicit export extern false float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq private protected public register reinterpret_cast return short signed sizeof static static_cast struct switch template this throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq interface implementation end protocol property synthesize dynamic selector encode autoreleasepool synchronized self super nil YES NO id Class SEL BOOL" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &objectiveCPlusPlusEscape },
            { LanguageEntry::rawStringOpen, "" "R\"" },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int ocamlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ocaml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ocaml (const char* name);
    #endif

    extern "C" const void* ling_get_ocaml (const char* name)
    {
        static const Keywords keywords { "" "and as assert asr begin class constraint do done downto else end exception external false for fun function functor if in include inherit initializer land lazy let lor lsl lsr lxor match method mod module mutable new nonrec object of open or private rec sig struct then to true try type val virtual when while with" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "(*" },
            { LanguageEntry::commentClose, "" "*)" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &ocamlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int ocamllexEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ocamllex (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ocamllex (const char* name);
    #endif

    extern "C" const void* ling_get_ocamllex (const char* name)
    {
        static const Keywords keywords { "" "rule parse shortest eof and as let private begin do done downto else end exception external false for fun function if in match mod module mutable new of open or rec then to true try type val when while with" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "(*" },
            { LanguageEntry::commentClose, "" "*)" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &ocamllexEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int ocamlyaccEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ocamlyacc (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ocamlyacc (const char* name);
    #endif

    extern "C" const void* ling_get_ocamlyacc (const char* name)
    {
        static const Keywords keywords { "" "token type start left right nonassoc prec error and as begin do done downto else end exception external false for fun function if in let match mod module mutable new of open or rec then to true try val when while with" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &ocamlyaccEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int odinEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_odin (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_odin (const char* name);
    #endif

    extern "C" const void* ling_get_odin (const char* name)
    {
        static const Keywords keywords { "" "asm auto_cast bit_set break case cast context continue defer distinct do dynamic else enum fallthrough false for foreign if import in map matrix nil not_in or_else or_return package proc return struct switch transmute true typeid union using when where" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &odinEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int orgmodeEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_orgmode (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_orgmode (const char* name);
    #endif

    extern "C" const void* ling_get_orgmode (const char* name)
    {
        static const Keywords keywords { "" "TITLE AUTHOR DATE SETUPFILE OPTIONS PROPERTY BEGIN_SRC END_SRC BEGIN_QUOTE END_QUOTE BEGIN_EXAMPLE END_EXAMPLE TODO DONE NEXT STARTED WAITING CANCELLED" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &orgmodeEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int pascalEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_pascal (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_pascal (const char* name);
    #endif

    extern "C" const void* ling_get_pascal (const char* name)
    {
        static const Keywords keywords { "" "and array as asm begin case class const constructor destructor dispinterface div do downto else end except exports file finalization finally for function goto if implementation in inherited initialization inline interface is label library mod nil not object of on operator or out packed procedure program property raise record reintroduce repeat resourcestring set shl shr string then threadvar to try type unit until uses var while with xor true false" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{" },
            { LanguageEntry::commentClose, "" "}" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &pascalEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int passwdEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_passwd (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_passwd (const char* name);
    #endif

    extern "C" const void* ling_get_passwd (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &passwdEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int perlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_perl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_perl (const char* name);
    #endif

    extern "C" const void* ling_get_perl (const char* name)
    {
        static const Keywords keywords { "" "if elsif else unless while until for foreach do last next redo return sub my our local use no package require BEGIN END die eval print printf say defined undef ref scalar exists delete each keys values shift unshift push pop splice split join grep map sort reverse wantarray and or not xor eq ne lt gt le ge cmp x" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &perlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int phpEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_php (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_php (const char* name);
    #endif

    extern "C" const void* ling_get_php (const char* name)
    {
        static const Keywords keywords { "" "abstract and array as break callable case catch class clone const continue declare default die do echo else elseif empty enddeclare endfor endforeach endif endswitch endwhile eval exit extends final finally fn for foreach function global goto if implements include include_once instanceof insteadof interface isset list namespace new or print private protected public readonly require require_once return static switch throw trait try unset use var while xor yield true false null self parent" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &phpEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int plainTextEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_plainText (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_plainText (const char* name);
    #endif

    extern "C" const void* ling_get_plainText (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &plainTextEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int powerShellEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_powerShell (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_powerShell (const char* name);
    #endif

    extern "C" const void* ling_get_powerShell (const char* name)
    {
        static const Keywords keywords { "" "begin break catch class continue data define do dynamicparam else elseif end enum exit filter finally for foreach from function hidden if in inlinescript parallel param process return sequence static switch throw trap try until using var while workflow configuration true false null and or not xor eq ne lt le gt ge like match contains" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<#" },
            { LanguageEntry::commentClose, "" "#>" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &powerShellEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int protocolBufferEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_protocolBuffer (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_protocolBuffer (const char* name);
    #endif

    extern "C" const void* ling_get_protocolBuffer (const char* name)
    {
        static const Keywords keywords { "" "syntax import weak public package option message enum service rpc returns stream repeated optional required extensions extend group reserved to max oneof map default true false double float int32 int64 uint32 uint64 sint32 sint64 fixed32 fixed64 sfixed32 sfixed64 bool string bytes" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &protocolBufferEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int protocolBufferTextEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_protocolBufferText (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_protocolBufferText (const char* name);
    #endif

    extern "C" const void* ling_get_protocolBufferText (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &protocolBufferTextEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int puppetEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_puppet (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_puppet (const char* name);
    #endif

    extern "C" const void* ling_get_puppet (const char* name)
    {
        static const Keywords keywords { "" "and application case class consumes default define else elsif false function if in inherits node or private produces site true type undef unless include require contain notify subscribe realize tag" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &puppetEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int pureScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_pureScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_pureScript (const char* name);
    #endif

    extern "C" const void* ling_get_pureScript (const char* name)
    {
        static const Keywords keywords { "" "ado case class data derive do else false foreign forall if import in infix infixl infixr instance let module newtype of then true type where as hiding qualified" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "{-" },
            { LanguageEntry::commentClose, "" "-}" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &pureScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int pythonEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_python (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_python (const char* name);
    #endif

    extern "C" const void* ling_get_python (const char* name)
    {
        static const Keywords keywords { "" "False None True and as assert async await break class continue def del elif else except finally for from global if import in is lambda nonlocal not or pass raise return try while with yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &pythonEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int qmlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_qml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_qml (const char* name);
    #endif

    extern "C" const void* ling_get_qml (const char* name)
    {
        static const Keywords keywords { "" "import property signal function var let const if else for while do switch case default break continue return try catch finally throw new delete typeof instanceof in of as readonly required enum alias component pragma true false null undefined this" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &qmlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rLanguageEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rLanguage (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rLanguage (const char* name);
    #endif

    extern "C" const void* ling_get_rLanguage (const char* name)
    {
        static const Keywords keywords { "" "if else repeat while function for in next break TRUE FALSE NULL Inf NaN NA NA_integer_ NA_real_ NA_character_ NA_complex_ numeric character logical integer double complex list" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &rLanguageEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int racketEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_racket (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_racket (const char* name);
    #endif

    extern "C" const void* ling_get_racket (const char* name)
    {
        static const Keywords keywords { "" "define define_syntax lambda case_lambda let letrec let_values letrec_values if cond case when unless else and or not begin begin0 do delay quote quasiquote unquote require provide module struct class interface true false null void" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &racketEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rdRDocumentationEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rdRDocumentation (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rdRDocumentation (const char* name);
    #endif

    extern "C" const void* ling_get_rdRDocumentation (const char* name)
    {
        static const Keywords keywords { "" "name alias title description usage arguments value details examples seealso author keyword section item itemize enumerate code emph strong link href preformatted dontrun donttest format docType encoding concept" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &rdRDocumentationEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int regoEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rego (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rego (const char* name);
    #endif

    extern "C" const void* ling_get_rego (const char* name)
    {
        static const Keywords keywords { "" "package import default else not some with as true false null every in if contains count sum max min product sort concat sprintf lower upper trim print split" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &regoEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int regularExpressionEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_regularExpression (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_regularExpression (const char* name);
    #endif

    extern "C" const void* ling_get_regularExpression (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &regularExpressionEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int requirementsTxtEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_requirementsTxt (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_requirementsTxt (const char* name);
    #endif

    extern "C" const void* ling_get_requirementsTxt (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &requirementsTxtEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int resolvEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_resolv (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_resolv (const char* name);
    #endif

    extern "C" const void* ling_get_resolv (const char* name)
    {
        static const Keywords keywords { "" "nameserver domain search sortlist options" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &resolvEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int reStructuredTextEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_reStructuredText (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_reStructuredText (const char* name);
    #endif

    extern "C" const void* ling_get_reStructuredText (const char* name)
    {
        static const Keywords keywords { "" "image figure code note warning tip important caution danger error hint attention admonition topic sidebar rubric epigraph highlights pull_quote compound container table csv_table list_table toctree include raw replace unicode date class role default_role title contents sectnum header footer target meta math index only" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &reStructuredTextEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int robotFrameworkEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_robotFramework (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_robotFramework (const char* name);
    #endif

    extern "C" const void* ling_get_robotFramework (const char* name)
    {
        static const Keywords keywords { "" "Settings Variables TestCases Keywords Documentation Library Resource Suite Setup Teardown Tags Timeout Template Test Default Force IF ELSE END FOR IN RETURN CONTINUE BREAK WHILE TRY EXCEPT FINALLY" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &robotFrameworkEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rubyEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_ruby (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_ruby (const char* name);
    #endif

    extern "C" const void* ling_get_ruby (const char* name)
    {
        static const Keywords keywords { "" "BEGIN END alias and begin break case class def defined do else elsif end ensure false for if in module next nil not or redo rescue retry return self super then true undef unless until when while yield __FILE__ __LINE__ __ENCODING__" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "=begin" },
            { LanguageEntry::commentClose, "" "=end" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &rubyEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rubyHamlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rubyHaml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rubyHaml (const char* name);
    #endif

    extern "C" const void* ling_get_rubyHaml (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "-#" },
            { LanguageEntry::escape, &rubyHamlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rubyOnRailsEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rubyOnRails (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rubyOnRails (const char* name);
    #endif

    extern "C" const void* ling_get_rubyOnRails (const char* name)
    {
        static const Keywords keywords { "" "BEGIN END alias and begin break case class def defined do else elsif end ensure false for if in module next nil not or redo rescue retry return self super then true undef unless until when while yield __FILE__ __LINE__ __ENCODING__" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "=begin" },
            { LanguageEntry::commentClose, "" "=end" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &rubyOnRailsEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rubySlimEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rubySlim (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rubySlim (const char* name);
    #endif

    extern "C" const void* ling_get_rubySlim (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "/" },
            { LanguageEntry::escape, &rubySlimEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int rustEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_rust (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_rust (const char* name);
    #endif

    extern "C" const void* ling_get_rust (const char* name)
    {
        static const Keywords keywords { "" "as async await break const continue crate dyn else enum extern false fn for if impl in let loop match mod move mut pub ref return self Self static struct super trait true type unsafe use where while abstract become box do final macro override priv typeof unsized virtual yield try union default bool char str i8 i16 i32 i64 i128 isize u8 u16 u32 u64 u128 usize f32 f64" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &rustEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int saltStateSLSEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_saltStateSLS (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_saltStateSLS (const char* name);
    #endif

    extern "C" const void* ling_get_saltStateSLS (const char* name)
    {
        static const Keywords keywords { "" "include exclude extend require watch onchanges onfail prereq use names" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &saltStateSLSEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int sassEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sass (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sass (const char* name);
    #endif

    extern "C" const void* ling_get_sass (const char* name)
    {
        static const Keywords keywords { "" "import mixin include extend function return if else for each while debug warn error content at_root use forward media true false null and or not in from through to" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &sassEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int scalaEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_scala (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_scala (const char* name);
    #endif

    extern "C" const void* ling_get_scala (const char* name)
    {
        static const Keywords keywords { "" "abstract case catch class def do else extends false final finally for forSome if implicit import lazy macro match new null object override package private protected return sealed super this throw trait try true type val var while with yield given enum export opaque open inline transparent using derives Any AnyRef AnyVal Boolean Byte Char Double Float Int Long Nothing Null Short String Unit" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &scalaEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int scssEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_scss (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_scss (const char* name);
    #endif

    extern "C" const void* ling_get_scss (const char* name)
    {
        static const Keywords keywords { "" "import mixin include extend function return if else for each while debug warn error content at_root use forward media true false null and or not in from through to" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &scssEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int separatedValuesEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_separatedValues (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_separatedValues (const char* name);
    #endif

    extern "C" const void* ling_get_separatedValues (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &separatedValuesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int smlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sml (const char* name);
    #endif

    extern "C" const void* ling_get_sml (const char* name)
    {
        static const Keywords keywords { "" "abstype and andalso as case datatype do else end exception fn fun functor handle if in include infix infixr let local nonfix of op open orelse raise rec sharing sig signature struct structure then type val where while with withtype eqtype false true nil" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "(*" },
            { LanguageEntry::commentClose, "" "*)" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &smlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int solidityEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_solidity (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_solidity (const char* name);
    #endif

    extern "C" const void* ling_get_solidity (const char* name)
    {
        static const Keywords keywords { "" "abstract address anonymous as assembly bool break byte bytes calldata case catch constant constructor continue contract delete do else emit enum event external false fallback for function hex if immutable import indexed interface internal is library mapping memory modifier new null override payable pragma private public pure receive return returns revert view storage string struct super switch this throw true try type uint var virtual while" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &solidityEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int sqlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sql (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sql (const char* name);
    #endif

    extern "C" const void* ling_get_sql (const char* name)
    {
        static const Keywords keywords { "" "add all alter and any as asc begin between by case check column commit constraint create cross database default delete desc distinct drop else end except exists foreign from full grant group having in index inner insert intersect into is join key left like limit not null offset on or order outer primary references revoke right rollback select set table then to transaction trigger union unique update use values view when where with int integer varchar char text boolean date true false" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &sqlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int sqlRailsEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sqlRails (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sqlRails (const char* name);
    #endif

    extern "C" const void* ling_get_sqlRails (const char* name)
    {
        static const Keywords keywords { "" "add all alter and any as asc begin between by case check column commit constraint create cross database default delete desc distinct drop else end except exists foreign from full grant group having in index inner insert intersect into is join key left like limit not null offset on or order outer primary references revoke right rollback select set table then to transaction trigger union unique update use values view when where with int integer varchar char text boolean date true false" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &sqlRailsEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int sshConfigEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sshConfig (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sshConfig (const char* name);
    #endif

    extern "C" const void* ling_get_sshConfig (const char* name)
    {
        static const Keywords keywords { "" "Host Match HostName User Port IdentityFile IdentitiesOnly ProxyCommand ProxyJump ForwardAgent ForwardX11 LocalForward RemoteForward DynamicForward Compression ServerAliveInterval ServerAliveCountMax StrictHostKeyChecking UserKnownHostsFile AddKeysToAgent Include Ciphers MACs KexAlgorithms HostKeyAlgorithms PreferredAuthentications PasswordAuthentication PubkeyAuthentication ControlMaster ControlPath ControlPersist LogLevel Tag CanonicalizeHostname" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &sshConfigEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int sshdConfigEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_sshdConfig (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_sshdConfig (const char* name);
    #endif

    extern "C" const void* ling_get_sshdConfig (const char* name)
    {
        static const Keywords keywords { "" "Port ListenAddress AddressFamily HostKey PermitRootLogin PasswordAuthentication PubkeyAuthentication AuthorizedKeysFile ChallengeResponseAuthentication UsePAM X11Forwarding PrintMotd AcceptEnv Subsystem ClientAliveInterval ClientAliveCountMax MaxAuthTries MaxSessions AllowUsers AllowGroups DenyUsers DenyGroups Match Ciphers MACs KexAlgorithms LogLevel SyslogFacility Banner UseDNS PermitEmptyPasswords PermitTunnel Include" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &sshdConfigEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int straceEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_strace (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_strace (const char* name);
    #endif

    extern "C" const void* ling_get_strace (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &straceEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int stylusEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_stylus (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_stylus (const char* name);
    #endif

    extern "C" const void* ling_get_stylus (const char* name)
    {
        static const Keywords keywords { "" "if else unless for in return true false null not and or is isnt function mixin import extend media block charset font_face keyframes supports" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &stylusEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int svelteEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_svelte (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_svelte (const char* name);
    #endif

    extern "C" const void* ling_get_svelte (const char* name)
    {
        static const Keywords keywords { "" "if else each as await then catch key html debug const render" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &svelteEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int swiftEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_swift (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_swift (const char* name);
    #endif

    extern "C" const void* ling_get_swift (const char* name)
    {
        static const Keywords keywords { "" "associatedtype class deinit enum extension fileprivate func import init inout internal let open operator private precedencegroup protocol public rethrows static struct subscript typealias var break case continue default defer do else fallthrough for guard if in repeat return throw switch where while Any as await catch false is nil self Self super throws true try associativity convenience dynamic didSet final get infix indirect lazy left mutating none nonmutating optional override postfix precedence prefix Protocol required right set some Type unowned weak willSet" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &swiftEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int syslogEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_syslog (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_syslog (const char* name);
    #endif

    extern "C" const void* ling_get_syslog (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &syslogEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int systemVerilogEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_systemVerilog (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_systemVerilog (const char* name);
    #endif

    extern "C" const void* ling_get_systemVerilog (const char* name)
    {
        static const Keywords keywords { "" "alias always always_comb always_ff always_latch and assert assign assume automatic before begin bind bit break byte case casex casez chandle class clocking const constraint continue cover covergroup coverpoint cross default defparam disable dist do edge else end endcase endclass endclocking endfunction endgenerate endgroup endinterface endmodule endpackage endprogram endproperty endsequence endtask enum event expect export extends extern final first_match for force foreach forever fork function generate genvar if iff import initial inout input int integer interface join localparam logic longint module nand negedge new nor not null or output package packed parameter posedge primitive priority program property protected pure rand randc real realtime ref reg release repeat return sequence shortint shortreal signed static string struct super table tagged task this throughout time timeunit type typedef union unique unsigned use var virtual void wait while wire with xnor xor" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &systemVerilogEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int tabSeparatedValuesEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_tabSeparatedValues (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_tabSeparatedValues (const char* name);
    #endif

    extern "C" const void* ling_get_tabSeparatedValues (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &tabSeparatedValuesEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int tclEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_tcl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_tcl (const char* name);
    #endif

    extern "C" const void* ling_get_tcl (const char* name)
    {
        static const Keywords keywords { "" "after append apply array break catch cd close continue error eval exec exit expr fblocked fconfigure file flush for foreach format gets global if incr info interp join lappend lindex linsert list llength lrange lreplace lsearch lset lsort namespace open package proc puts pwd read regexp regsub rename return set source split string subst switch trace unset uplevel upvar variable vwait while" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &tclEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int terraformEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_terraform (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_terraform (const char* name);
    #endif

    extern "C" const void* ling_get_terraform (const char* name)
    {
        static const Keywords keywords { "" "resource data variable output module provider locals terraform terraform_remote_state moved import check for in if else endfor endif true false null count each depends_on lifecycle create_before_destroy prevent_destroy ignore_changes provisioner connection dynamic content for_each validation condition error_message type default sensitive nullable string number bool list map set object tuple any" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &terraformEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int texEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_tex (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_tex (const char* name);
    #endif

    extern "C" const void* ling_get_tex (const char* name)
    {
        static const Keywords keywords { "" "begin end documentclass usepackage input include def let newcommand renewcommand section subsection chapter paragraph label ref cite emph textbf item if else fi relax par hbox vbox kern hskip vskip newpage" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "%" },
            { LanguageEntry::escape, &texEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int textileEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_textile (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_textile (const char* name);
    #endif

    extern "C" const void* ling_get_textile (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &textileEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int todoTxtEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_todoTxt (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_todoTxt (const char* name);
    #endif

    extern "C" const void* ling_get_todoTxt (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, plain.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &todoTxtEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int tomlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_toml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_toml (const char* name);
    #endif

    extern "C" const void* ling_get_toml (const char* name)
    {
        static const Keywords keywords { "" "true false inf nan" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &tomlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int typeScriptEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_typeScript (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_typeScript (const char* name);
    #endif

    extern "C" const void* ling_get_typeScript (const char* name)
    {
        static const Keywords keywords { "" "abstract any as asserts async await bigint boolean break case catch class const constructor continue debugger declare default delete do else enum export extends false finally for from function get if implements import in infer instanceof interface is keyof let module namespace never new null number object of package private protected public readonly require return set static string super switch symbol this throw true try type typeof undefined unique unknown var void while with yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &typeScriptEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int typeScriptReactEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_typeScriptReact (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_typeScriptReact (const char* name);
    #endif

    extern "C" const void* ling_get_typeScriptReact (const char* name)
    {
        static const Keywords keywords { "" "abstract any as asserts async await bigint boolean break case catch class const constructor continue debugger declare default delete do else enum export extends false finally for from function get if implements import in infer instanceof interface is keyof let module namespace never new null number object of package private protected public readonly require return set static string super switch symbol this throw true try type typeof undefined unique unknown var void while with yield" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &typeScriptReactEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int typstEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_typst (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_typst (const char* name);
    #endif

    extern "C" const void* ling_get_typst (const char* name)
    {
        static const Keywords keywords { "" "as auto break continue else false for if import in include let none not and or return set show true while context" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &typstEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int varlinkEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_varlink (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_varlink (const char* name);
    #endif

    extern "C" const void* ling_get_varlink (const char* name)
    {
        static const Keywords keywords { "" "interface method type enum struct error returns bool int float string object array maybe" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &varlinkEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int verilogEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_verilog (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_verilog (const char* name);
    #endif

    extern "C" const void* ling_get_verilog (const char* name)
    {
        static const Keywords keywords { "" "always and assign automatic begin buf bufif0 bufif1 case casex casez cell cmos config deassign default defparam design disable edge else end endcase endconfig endfunction endgenerate endmodule endprimitive endspecify endtable endtask event for force forever fork function generate genvar if ifnone incdir include initial inout input instance integer join large liblist library localparam macromodule medium module nand negedge nmos nor not notif0 notif1 or output parameter pmos posedge primitive pull0 pull1 pulldown pullup pulsestyle_onevent rcmos real realtime reg release repeat rnmos rpmos rtran rtranif0 rtranif1 scalared showcancelled signed small specify specparam strong0 strong1 supply0 supply1 table task time tran tranif0 tranif1 tri tri0 tri1 triand trior trireg unsigned use vectored wait wand weak0 weak1 while wire wor xnor xor" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &verilogEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int vhdlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_vhdl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_vhdl (const char* name);
    #endif

    extern "C" const void* ling_get_vhdl (const char* name)
    {
        static const Keywords keywords { "" "abs access after alias all and architecture array assert attribute begin block body buffer bus case component configuration constant disconnect downto else elsif end entity exit file for function generate generic group guarded if impure in inertial inout is label library linkage literal loop map mod nand new next nor not null of on open or others out package port postponed procedure process pure range record register reject rem report return rol ror select severity signal shared sla sll sra srl subtype then to transport type unaffected units until use variable wait when while with xnor xor bit boolean integer natural positive string character real time" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "--" },
            { LanguageEntry::escape, &vhdlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int vimHelpEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_vimHelp (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_vimHelp (const char* name);
    #endif

    extern "C" const void* ling_get_vimHelp (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &vimHelpEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int vimLEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_vimL (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_vimL (const char* name);
    #endif

    extern "C" const void* ling_get_vimL (const char* name)
    {
        static const Keywords keywords { "" "if else elseif endif while endwhile for endfor function endfunction return let unlet const call execute echo echom echon exec try catch finally endtry throw finish break continue augroup autocmd command map nmap imap vmap xmap cmap noremap nnoremap inoremap vnoremap set setlocal syntax highlight source runtime silent normal" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &vimLEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int vueComponentEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_vueComponent (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_vueComponent (const char* name);
    #endif

    extern "C" const void* ling_get_vueComponent (const char* name)
    {
        static const Keywords keywords { "" "template script style setup lang scoped module" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &vueComponentEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int vyperEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_vyper (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_vyper (const char* name);
    #endif

    extern "C" const void* ling_get_vyper (const char* name)
    {
        static const Keywords keywords { "" "assert break class constant continue def elif else event for from if implements import in indexed interface log pass public raise return struct transient view pure nonpayable payable external internal private immutable self msg block tx convert address bool bytes decimal int string uint uint256 int128 bytes32 True False None and or not is" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &vyperEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int wgslEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_wgsl (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_wgsl (const char* name);
    #endif

    extern "C" const void* ling_get_wgsl (const char* name)
    {
        static const Keywords keywords { "" "alias break case const continue continuing default diagnostic discard else enable false fn for if let loop override return struct switch true var while bool f16 f32 i32 u32 vec2 vec3 vec4 mat2x2 mat3x3 mat4x4 array sampler ptr function private storage uniform workgroup read write read_write vertex fragment compute builtin location binding group" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, "" "/*" },
            { LanguageEntry::commentClose, "" "*/" },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &wgslEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int x8664AssemblyEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_x8664Assembly (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_x8664Assembly (const char* name);
    #endif

    extern "C" const void* ling_get_x8664Assembly (const char* name)
    {
        static const Keywords keywords { "" "mov movzx movsx lea push pop call ret jmp je jne jz jnz jg jl ja jb add sub mul imul div idiv inc dec and or xor not shl shr sar rol ror cmp test nop int syscall section segment global extern db dw dd dq resb resw resd resq times equ bits default rel abs byte word dword qword ptr offset eax ebx ecx edx esi edi esp ebp rax rbx rcx rdx rsi rdi rsp rbp" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" ";" },
            { LanguageEntry::escape, &x8664AssemblyEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int xmlEscape { 0 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_xml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_xml (const char* name);
    #endif

    extern "C" const void* ling_get_xml (const char* name)
    {
        static const Keywords keywords { ""  };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, markup.data() },
            { LanguageEntry::commentOpen, "" "<!--" },
            { LanguageEntry::commentClose, "" "-->" },
            { LanguageEntry::lineCommentOpen, ""  },
            { LanguageEntry::escape, &xmlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int yamlEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_yaml (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_yaml (const char* name);
    #endif

    extern "C" const void* ling_get_yaml (const char* name)
    {
        static const Keywords keywords { "" "true false null yes no on off" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "#" },
            { LanguageEntry::escape, &yamlEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

    static constexpr int zigEscape { 92 };

    #if defined (_WIN32)
    extern "C" __declspec (dllexport) const void* ling_get_zig (const char* name);
    #else
    extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_zig (const char* name);
    #endif

    extern "C" const void* ling_get_zig (const char* name)
    {
        static const Keywords keywords { "" "addrspace align allowzero and anyframe anytype asm async await break callconv catch comptime const continue defer else enum errdefer error export extern fn for if inline noalias nosuspend opaque or orelse packed pub resume return struct suspend switch test threadlocal try union unreachable usingnamespace var volatile while true false null undefined bool f16 f32 f64 f80 f128 i8 u8 isize usize void noreturn type anyerror" };
        static const std::unordered_map<std::string_view, const void*> entries {
            { LanguageEntry::build, reinterpret_cast<const void*> (&build) },
            { LanguageEntry::index, reinterpret_cast<const void*> (&index) },
            { LanguageEntry::addUnits, reinterpret_cast<const void*> (&addUnits) },
            { LanguageEntry::code, code.data() },
            { LanguageEntry::commentOpen, ""  },
            { LanguageEntry::commentClose, ""  },
            { LanguageEntry::lineCommentOpen, "" "//" },
            { LanguageEntry::escape, &zigEscape },
            { LanguageEntry::rawStringOpen, ""  },
            { LanguageEntry::keywords, keywords.getWords() },
            { LanguageEntry::roles, zeroTypeTable.data() },
            { LanguageEntry::symbolTypes, zeroTypeTable.data() },
            { LanguageEntry::completionTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticTokenTypes, nullStrings },
            { LanguageEntry::semanticTokenModifiers, nullStrings },
            { LanguageEntry::semanticTypes, zeroTypeTable.data() },
            { LanguageEntry::semanticModifiers, zeroTypeTable.data() },
            { LanguageEntry::extensionPairs, nullStrings }
        };

        return entries.count (name) != 0 ? entries.at (name) : nullptr;
    }

#if defined (_WIN32)
extern "C" __declspec (dllexport) const char* const* ling_get_languages();
#else
extern "C" __attribute__ ((visibility ("default"))) const char* const* ling_get_languages();
#endif

extern "C" const char* const* ling_get_languages()
{
    static constexpr const char* const languageRows[] {
        "actionScript",           "ActionScript",              "*.as",
        "ada",                    "Ada",                       "*.adb *.ads *.gpr",
        "apacheConf",             "Apache Conf",               "*.envvars *.htaccess *.HTACCESS *.htgroups *.HTGROUPS *.htpasswd *.HTPASSWD .htaccess .HTACCESS .htgroups .HTGROUPS .htpasswd .HTPASSWD httpd.conf /etc/apache2/**/*.conf /etc/apache2/sites-*/**/* /etc/httpd/conf/**/*.conf",
        "appleScript",            "AppleScript",               "*.applescript",
        "armAssembly",            "ARM Assembly",              "*.s *.S",
        "asciiDoc",               "AsciiDoc (Asciidoctor)",    "*.adoc *.ad *.asciidoc",
        "asp",                    "ASP",                       "*.asa",
        "authorizedKeys",         "Authorized Keys",           "authorized_keys *.pub authorized_keys2",
        "awk",                    "AWK",                       "*.awk",
        "batchFile",              "Batch File",                "*.bat *.cmd",
        "bibTeX",                 "BibTeX",                    "*.bib",
        "bourneAgainShell",       "Bourne Again Shell (bash)", "*.sh *.bash *.zsh *.ash .bash_aliases .bash_completions .bash_functions .bash_login .bash_logout .bash_profile .bash_variables .bashrc .profile .textmate_init .zlogin .zlogout .zprofile .zshenv .zshrc *.PKGBUILD *.ebuild *.eclass **/bat/config *.ksh *.kshrc /etc/os-release /var/run/os-release /etc/profile *.bashrc bash_profile *.bash_profile bash_login *.bash_login bash_logout *.bash_logout *.zshrc *.zprofile *.zlogin *.zlogout *.zshenv",
        "c",                      "C",                         "*.c",
        "cSharp",                 "C#",                        "*.cs *.csx",
        "cPlusPlus",              "C++",                       "*.cpp *.cc *.cp *.cxx c++ *.h *.hh *.hpp *.hxx h++ *.inl *.ipp",
        "cabal",                  "Cabal",                     "*.cabal",
        "cfml",                   "CFML",                      "*.cfml *.cfm *.cfc",
        "clojure",                "Clojure",                   "*.clj *.cljc *.cljs *.edn",
        "cmake",                  "CMake",                     "CMakeLists.txt *.cmake",
        "cmakeCHeader",           "CMake C Header",            "h.in",
        "cmakeCPlusPlusHeader",   "CMake C++ Header",          "hh.in hpp.in hxx.in h++.in",
        "cmakeCache",             "CMakeCache",                "CMakeCache.txt",
        "coffeeScript",           "CoffeeScript",              "*.coffee Cakefile coffee.erb *.cson",
        "commandHelp",            "Command Help",              "cmd-help *.help",
        "cpuInfo",                "CpuInfo",                   "*.cpuinfo",
        "crontab",                "Crontab",                   "*.tab *.crontab cron.d",
        "crystal",                "Crystal",                   "*.cr",
        "css",                    "CSS",                       "*.css css.erb css.liquid",
        "dLanguage",              "D",                         "*.d *.di",
        "dart",                   "Dart",                      "*.dart",
        "debsources",             "debsources",                "sources.list",
        "diff",                   "Diff",                      "*.diff *.patch *.debdiff",
        "dockerfile",             "Dockerfile",                "Dockerfile *.dockerfile .Dockerfile Containerfile",
        "dotEnv",                 "DotENV",                    ".env .env.dist .env.local .env.sample .env.example .env.template .env.test .env.test.local .env.testing .env.dev .env.development .env.development.local .env.prod .env.production .env.production.local .env.dusk.local .env.staging .env.default .env.defaults .envrc .flaskenv *.env env.example env.sample env.template",
        "elixir",                 "Elixir",                    "*.ex *.exs",
        "elm",                    "Elm",                       "*.elm",
        "email",                  "Email",                     "*.eml *.msg *.mbx *.mboxz /var/spool/mail/* /var/mail/*",
        "erlang",                 "Erlang",                    "*.erl *.hrl Emakefile *.emakefile *.escript",
        "fSharp",                 "F#",                        "*.fs *.fsi *.fsx",
        "fish",                   "Fish",                      "*.fish",
        "fortranFixedForm",       "Fortran (Fixed Form)",      "*.f *.F *.f77 *.F77 *.for *.FOR *.fpp *.FPP",
        "fortranModern",          "Fortran (Modern)",          "*.f90 *.F90 *.f95 *.F95 *.f03 *.F03 *.f08 *.F08",
        "fortranNamelist",        "Fortran Namelist",          "*.namelist",
        "fstab",                  "fstab",                     "*.fstab *.crypttab *.mtab",
        "gdScript",               "GDScript (Godot Engine)",   "*.gd",
        "gitAttributes",          "Git Attributes",            "*.attributes *.gitattributes .gitattributes **/git/attributes",
        "gitCommit",              "Git Commit",                "COMMIT_EDITMSG MERGE_MSG TAG_EDITMSG",
        "gitConfig",              "Git Config",                "*.gitconfig .gitconfig .gitmodules **/git/config",
        "gitIgnore",              "Git Ignore",                "*.exclude *.gitignore .gitignore **/git/ignore",
        "gitLink",                "Git Link",                  ".git",
        "gitLog",                 "Git Log",                   "*.gitlog",
        "gitMailmap",             "Git Mailmap",               ".mailmap *.mailmap",
        "gitRebaseTodo",          "Git Rebase Todo",           "git-rebase-todo",
        "glsl",                   "GLSL",                      "*.vs *.gs *.vsh *.fsh *.gsh *.vshader *.fshader *.gshader *.vert *.frag *.geom *.tesc *.tese *.comp *.glsl *.mesh *.task *.rgen *.rint *.rahit *.rchit *.rmiss *.rcall",
        "gnuplot",                "gnuplot",                   "*.gp *.gpl *.gnuplot *.gnu *.plot *.plt",
        "go",                     "Go",                        "*.go",
        "gomod",                  "Gomod",                     "go.mod go.work",
        "gosum",                  "Gosum",                     "go.sum",
        "graphQL",                "GraphQL",                   "*.graphql *.graphqls *.gql",
        "graphviz",               "Graphviz (DOT)",            "*.dot *.DOT *.gv",
        "groff",                  "Groff/troff",               "*.groff *.troff *.1 *.2 *.3 *.4 *.5 *.6 *.7 *.8 *.9",
        "groovy",                 "Groovy",                    "*.groovy *.gvy *.gradle Jenkinsfile",
        "group",                  "group",                     "*.group",
        "haskell",                "Haskell",                   "*.hs",
        "highlightNonPrintables", "Highlight non-printables",  "show-nonprintable",
        "hostsFile",              "Hosts File",                "*.hosts",
        "html",                   "HTML",                      "*.html *.htm *.shtml *.xhtml",
        "htmlAsp",                "HTML (ASP)",                "*.asp",
        "htmlEEx",                "HTML (EEx)",                "html.eex html.leex",
        "htmlErlang",             "HTML (Erlang)",             "*.yaws",
        "htmlJinja2",             "HTML (Jinja2)",             "htm.j2 html.j2 xhtml.j2 xml.j2",
        "htmlRails",              "HTML (Rails)",              "*.rails *.rhtml *.erb html.erb",
        "htmlTcl",                "HTML (Tcl)",                "*.adp",
        "htmlTwig",               "HTML (Twig)",               "*.twig html.twig",
        "httpRequestAndResponse", "HTTP Request and Response", "*.http",
        "idris",                  "Idris",                     "*.idr",
        "ini",                    "INI",                       "*.ini *.INI *.inf *.INF *.reg *.REG *.lng *.cfg *.CFG *.desktop *.url *.URL .editorconfig .coveragerc .pylintrc .gitlint .hgrc *.hgrc **/.aws/credentials **/.aws/config /etc/letsencrypt/renewal/*.conf /etc/wireguard/*.conf",
        "java",                   "Java",                      "*.java *.bsh",
        "javaProperties",         "Java Properties",           "*.properties",
        "javaServerPage",         "Java Server Page (JSP)",    "*.jsp",
        "javaScript",             "JavaScript",                "*.htc",
        "javaScriptBabel",        "JavaScript (Babel)",        "*.js *.mjs *.jsx *.babel *.es6 *.cjs *.pac",
        "javaScriptRails",        "JavaScript (Rails)",        "js.erb",
        "jinja2",                 "Jinja2",                    "*.j2 *.jinja2 *.jinja",
        "jq",                     "JQ",                        "*.jq",
        "json",                   "JSON",                      "*.json sublime-settings sublime-menu sublime-keymap sublime-mousemap sublime-theme sublime-build sublime-project sublime-completions sublime-commands sublime-macro sublime-color-scheme *.ipynb Pipfile.lock *.jsonl *.jsonc *.jsonld *.geojson *.ndjson flake.lock *.sarif",
        "jsonnet",                "jsonnet",                   "*.jsonnet *.libsonnet *.libjsonnet",
        "julia",                  "Julia",                     "*.jl",
        "knownHosts",             "Known Hosts",               "known_hosts known_hosts.old",
        "kotlin",                 "Kotlin",                    "*.kt *.kts",
        "latex",                  "LaTeX",                     "*.tex *.ltx",
        "lean4",                  "Lean 4",                    "*.lean",
        "less",                   "Less",                      "*.less css.less",
        "lisp",                   "Lisp",                      "*.lisp *.cl *.clisp *.l *.mud *.el *.scm *.ss *.lsp *.fasl *.sld",
        "literateHaskell",        "Literate Haskell",          "*.lhs",
        "liveScript",             "LiveScript",                "*.ls Slakefile ls.erb",
        "llvm",                   "LLVM",                      "*.ll",
        "log",                    "log",                       "*.log",
        "lua",                    "Lua",                       "*.lua *.nse",
        "makefile",               "Makefile",                  "*.make GNUmakefile *.makefile Makefile makefile.am Makefile.am makefile.in Makefile.in OCamlMakefile *.mak *.mk",
        "manpage",                "Manpage",                   "*.man",
        "markdown",               "Markdown",                  "*.md *.mdown *.markdown *.markdn *.mkd",
        "matlab",                 "MATLAB",                    "*.matlab",
        "mediaWiki",              "MediaWiki",                 "*.mediawiki *.wikipedia *.wiki",
        "memInfo",                "MemInfo",                   "*.meminfo",
        "nAntBuildFile",          "NAnt Build File",           "*.build",
        "nginx",                  "nginx",                     "conf.erb nginx.conf mime.types fastcgi_params scgi_params uwsgi_params /etc/nginx/**/*.conf /etc/nginx/sites-*/**/*",
        "nim",                    "Nim",                       "*.nim *.nims *.nimble",
        "ninja",                  "Ninja",                     "*.ninja",
        "nix",                    "Nix",                       "*.nix",
        "nsis",                   "NSIS",                      "*.nsi *.nsh *.bnsi *.bnsh *.nsdinc",
        "objectiveC",             "Objective-C",               "*.m",
        "objectiveCPlusPlus",     "Objective-C++",             "*.mm",
        "ocaml",                  "OCaml",                     "*.ml *.mli",
        "ocamllex",               "OCamllex",                  "*.mll",
        "ocamlyacc",              "OCamlyacc",                 "*.mly",
        "odin",                   "Odin",                      "*.odin",
        "orgmode",                "orgmode",                   "*.org",
        "pascal",                 "Pascal",                    "*.pas *.p *.dpr",
        "passwd",                 "passwd",                    "*.passwd",
        "perl",                   "Perl",                      "*.pl *.pc *.pm *.pmc *.pod *.t",
        "php",                    "PHP",                       "*.php *.php3 *.php4 *.php5 *.php7 *.phps *.phpt *.phtml",
        "plainText",              "Plain Text",                "*.txt",
        "powerShell",             "PowerShell",                "*.ps1 *.psm1 *.psd1",
        "protocolBuffer",         "Protocol Buffer",           "*.proto *.protobuf *.protodevel",
        "protocolBufferText",     "Protocol Buffer (TEXT)",    "pb.txt proto.text *.textpb *.pbtxt *.prototxt *.textproto",
        "puppet",                 "Puppet",                    "*.pp *.epp",
        "pureScript",             "PureScript",                "*.purs",
        "python",                 "Python",                    "*.py *.py3 *.pyw *.pyi *.pyx pyx.in *.pxd pxd.in *.pxi pxi.in *.rpy *.cpy SConstruct Sconstruct *.sconstruct SConscript *.gyp *.gypi Snakefile *.vpy *.wscript *.bazel *.bzl *.xsh *.xonshrc",
        "qml",                    "QML",                       "*.qml *.qmlproject",
        "rLanguage",              "R",                         "*.R *.r Rprofile",
        "racket",                 "Racket",                    "*.rkt",
        "rdRDocumentation",       "Rd (R Documentation)",      "*.rd",
        "rego",                   "Rego",                      "*.rego",
        "regularExpression",      "Regular Expression",        "*.re",
        "requirementsTxt",        "Requirements.txt",          "requirements.txt requirements.in *.pip",
        "resolv",                 "resolv",                    "resolv.conf",
        "reStructuredText",       "reStructuredText",          "*.rst *.rest",
        "robotFramework",         "Robot Framework",           "*.robot *.resource",
        "ruby",                   "Ruby",                      "*.rb Appfile Appraisals Berksfile Brewfile *.capfile *.cgi Cheffile config.ru Deliverfile Fastfile *.fcgi Gemfile *.gemspec Guardfile *.irbrc *.jbuilder Podfile *.podspec *.prawn *.rabl *.rake Rakefile Rantfile *.rbx *.rjs ruby.rail Scanfile *.simplecov Snapfile *.thor Thorfile Vagrantfile",
        "rubyHaml",               "Ruby Haml",                 "*.haml",
        "rubyOnRails",            "Ruby on Rails",             "*.rxml *.builder",
        "rubySlim",               "Ruby Slim",                 "*.slim *.skim",
        "rust",                   "Rust",                      "*.rs *.ron",
        "saltStateSLS",           "Salt State (SLS)",          "*.sls",
        "sass",                   "Sass",                      "*.sass",
        "scala",                  "Scala",                     "*.scala *.sbt *.sc *.mill",
        "scss",                   "SCSS",                      "*.scss",
        "separatedValues",        "Separated Values",          "*.csv",
        "sml",                    "SML",                       "*.sml *.cm *.sig",
        "solidity",               "Solidity",                  "*.sol",
        "sql",                    "SQL",                       "*.sql *.ddl *.dml",
        "sqlRails",               "SQL (Rails)",               "*.erbsql sql.erb",
        "sshConfig",              "SSH Config",                "ssh_config **/.ssh/config",
        "sshdConfig",             "SSHD Config",               "sshd_config",
        "strace",                 "Strace",                    "*.strace",
        "stylus",                 "Stylus",                    "*.styl *.stylus",
        "svelte",                 "Svelte",                    "*.svlt *.svelte",
        "swift",                  "Swift",                     "*.swift",
        "syslog",                 "syslog",                    "*.syslog",
        "systemVerilog",          "SystemVerilog",             "*.sv *.svh *.vh",
        "tabSeparatedValues",     "Tab Separated Values",      "*.tsv",
        "tcl",                    "Tcl",                       "*.tcl",
        "terraform",              "Terraform",                 "*.tf *.tfvars *.hcl",
        "tex",                    "TeX",                       "*.sty *.cls",
        "textile",                "Textile",                   "*.textile",
        "todoTxt",                "Todo.txt",                  "todo.txt done.txt",
        "toml",                   "TOML",                      "*.toml *.tml Cargo.lock Gopkg.lock Pipfile pdm.lock poetry.lock uv.lock",
        "typeScript",             "TypeScript",                "*.ts *.mts *.cts",
        "typeScriptReact",        "TypeScriptReact",           "*.tsx",
        "typst",                  "Typst",                     "*.typ",
        "varlink",                "varlink",                   "*.varlink",
        "verilog",                "Verilog",                   "*.v *.V",
        "vhdl",                   "VHDL",                      "*.vhd *.vhdl *.vho *.vht",
        "vimHelp",                "VimHelp",                   "*.vimhelp",
        "vimL",                   "VimL",                      "*.vim *.vimrc *.gvimrc .vimrc .gvimrc .exrc .nvimrc _vimrc _gvimrc _exrc",
        "vueComponent",           "Vue Component",             "*.vue",
        "vyper",                  "Vyper",                     "*.vy",
        "wgsl",                   "WGSL",                      "*.wgsl",
        "x8664Assembly",          "x86_64 Assembly",           "*.yasm *.nasm *.asm *.inc *.mac",
        "xml",                    "XML",                       "*.xml *.xsd *.xslt *.tld *.dtml *.rng *.rss *.opml *.svg *.xaml *.csproj *.vbproj *.props *.targets",
        "yaml",                   "YAML",                      "*.yaml *.yml sublime-syntax CITATION.cff .clang-format fish_history",
        "zig",                    "Zig",                       "*.zig *.zon",
        nullptr
    };

    return languageRows;
}

}
