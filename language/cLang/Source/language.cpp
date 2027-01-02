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
#include <atomic>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <future>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include "jam_LanguageInterface.h"
#include "ling_LanguageCore.h"

namespace jam
{

using Token = LanguageToken;

enum class HoverScope { none, record, function };

enum class HoverType { none, value, alias };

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

namespace map::CppKeyword
{
    static constexpr int tokenAlignas          { 0 };
    static constexpr int tokenAlignof          { 1 };
    static constexpr int tokenAnd              { 2 };
    static constexpr int tokenAnd_eq           { 3 };
    static constexpr int tokenAsm              { 4 };
    static constexpr int tokenAuto             { 5 };
    static constexpr int tokenBitand           { 6 };
    static constexpr int tokenBitor            { 7 };
    static constexpr int tokenBool             { 8 };
    static constexpr int tokenBreak            { 9 };
    static constexpr int tokenCase             { 10 };
    static constexpr int tokenCatch            { 11 };
    static constexpr int tokenChar             { 12 };
    static constexpr int tokenClass            { 13 };
    static constexpr int tokenCompl            { 14 };
    static constexpr int tokenConst            { 15 };
    static constexpr int tokenConst_cast       { 16 };
    static constexpr int tokenConstexpr        { 17 };
    static constexpr int tokenConsteval        { 18 };
    static constexpr int tokenConstinit        { 19 };
    static constexpr int tokenContinue         { 20 };
    static constexpr int tokenCo_await         { 21 };
    static constexpr int tokenCo_return        { 22 };
    static constexpr int tokenCo_yield         { 23 };
    static constexpr int tokenDecltype         { 24 };
    static constexpr int tokenDefault          { 25 };
    static constexpr int tokenDelete           { 26 };
    static constexpr int tokenDo               { 27 };
    static constexpr int tokenDouble           { 28 };
    static constexpr int tokenDynamic_cast     { 29 };
    static constexpr int tokenElse             { 30 };
    static constexpr int tokenEnum             { 31 };
    static constexpr int tokenExplicit         { 32 };
    static constexpr int tokenExport           { 33 };
    static constexpr int tokenExtern           { 34 };
    static constexpr int tokenFalse            { 35 };
    static constexpr int tokenFloat            { 36 };
    static constexpr int tokenFor              { 37 };
    static constexpr int tokenFriend           { 38 };
    static constexpr int tokenGoto             { 39 };
    static constexpr int tokenIf               { 40 };
    static constexpr int tokenInline           { 41 };
    static constexpr int tokenInt              { 42 };
    static constexpr int tokenLong             { 43 };
    static constexpr int tokenMutable          { 44 };
    static constexpr int tokenNamespace        { 45 };
    static constexpr int tokenNew              { 46 };
    static constexpr int tokenNoexcept         { 47 };
    static constexpr int tokenNot              { 48 };
    static constexpr int tokenNot_eq           { 49 };
    static constexpr int tokenNullptr          { 50 };
    static constexpr int tokenOperator         { 51 };
    static constexpr int tokenOr               { 52 };
    static constexpr int tokenOr_eq            { 53 };
    static constexpr int tokenPrivate          { 54 };
    static constexpr int tokenProtected        { 55 };
    static constexpr int tokenPublic           { 56 };
    static constexpr int tokenRegister         { 57 };
    static constexpr int tokenReinterpret_cast { 58 };
    static constexpr int tokenRequires         { 59 };
    static constexpr int tokenReturn           { 60 };
    static constexpr int tokenShort            { 61 };
    static constexpr int tokenSigned           { 62 };
    static constexpr int tokenSizeof           { 63 };
    static constexpr int tokenStatic           { 64 };
    static constexpr int tokenStatic_assert    { 65 };
    static constexpr int tokenStatic_cast      { 66 };
    static constexpr int tokenStruct           { 67 };
    static constexpr int tokenSwitch           { 68 };
    static constexpr int tokenTemplate         { 69 };
    static constexpr int tokenThis             { 70 };
    static constexpr int tokenThread_local     { 71 };
    static constexpr int tokenThrow            { 72 };
    static constexpr int tokenTrue             { 73 };
    static constexpr int tokenTry              { 74 };
    static constexpr int tokenTypedef          { 75 };
    static constexpr int tokenTypeid           { 76 };
    static constexpr int tokenTypename         { 77 };
    static constexpr int tokenUnion            { 78 };
    static constexpr int tokenUnsigned         { 79 };
    static constexpr int tokenUsing            { 80 };
    static constexpr int tokenVirtual          { 81 };
    static constexpr int tokenVoid             { 82 };
    static constexpr int tokenVolatile         { 83 };
    static constexpr int tokenWchar_t          { 84 };
    static constexpr int tokenWhile            { 85 };
    static constexpr int tokenXor              { 86 };
    static constexpr int tokenXor_eq           { 87 };
    static constexpr int tokenOverride         { 88 };
    static constexpr int tokenFinal            { 89 };
    static constexpr int tokenImport           { 90 };
    static constexpr int tokenModule           { 91 };
    static constexpr int tokenConcept          { 92 };
    static constexpr int tokenChar8_t          { 93 };
    static constexpr int tokenChar16_t         { 94 };
    static constexpr int tokenChar32_t         { 95 };
    static constexpr int tokenDefine           { 96 };
}

namespace map::Byte
{
    static constexpr int text        { 0 };
    static constexpr int operators   { 1 };
    static constexpr int regionOpen  { 2 };
    static constexpr int regionClose { 3 };
    static constexpr int quote       { 4 };
}

namespace Chars
{
    static constexpr int ampersand                 { 0x26 };
    static constexpr int applicationProgramCommand { 0x9f };
    static constexpr int asterisk                  { 0x2a };
    static constexpr int at                        { 0x40 };
    static constexpr int backslash                 { 0x5c };
    static constexpr int backspace                 { 0x8 };
    static constexpr int backtick                  { 0x60 };
    static constexpr int bell                      { 0x7 };
    static constexpr int bullet                    { 0x2022 };
    static constexpr int caret                     { 0x5e };
    static constexpr int carriageReturn            { 0xd };
    static constexpr int closeBrace                { 0x7d };
    static constexpr int closeBracket              { 0x5d };
    static constexpr int closeParen                { 0x29 };
    static constexpr int colon                     { 0x3a };
    static constexpr int comma                     { 0x2c };
    static constexpr int dash                      { 0x2d };
    static constexpr int deleteCharacter           { 0x7f };
    static constexpr int dollarSign                { 0x24 };
    static constexpr int dot                       { 0x2e };
    static constexpr int dottedCircle              { 0x25cc };
    static constexpr int doubleQuote               { 0x22 };
    static constexpr int eight                     { 0x38 };
    static constexpr int endOfText                 { 0x3 };
    static constexpr int equals                    { 0x3d };
    static constexpr int escapeCharacter           { 0x1b };
    static constexpr int exclamation               { 0x21 };
    static constexpr int five                      { 0x35 };
    static constexpr int formFeed                  { 0xc };
    static constexpr int four                      { 0x34 };
    static constexpr int greaterThan               { 0x3e };
    static constexpr int hash                      { 0x23 };
    static constexpr int lessThan                  { 0x3c };
    static constexpr int lowerA                    { 0x61 };
    static constexpr int lowerB                    { 0x62 };
    static constexpr int lowerC                    { 0x63 };
    static constexpr int lowerD                    { 0x64 };
    static constexpr int lowerE                    { 0x65 };
    static constexpr int lowerF                    { 0x66 };
    static constexpr int lowerG                    { 0x67 };
    static constexpr int lowerH                    { 0x68 };
    static constexpr int lowerI                    { 0x69 };
    static constexpr int lowerJ                    { 0x6a };
    static constexpr int lowerK                    { 0x6b };
    static constexpr int lowerL                    { 0x6c };
    static constexpr int lowerM                    { 0x6d };
    static constexpr int lowerN                    { 0x6e };
    static constexpr int lowerO                    { 0x6f };
    static constexpr int lowerP                    { 0x70 };
    static constexpr int lowerQ                    { 0x71 };
    static constexpr int lowerR                    { 0x72 };
    static constexpr int lowerS                    { 0x73 };
    static constexpr int lowerT                    { 0x74 };
    static constexpr int lowerU                    { 0x75 };
    static constexpr int lowerV                    { 0x76 };
    static constexpr int lowerW                    { 0x77 };
    static constexpr int lowerX                    { 0x78 };
    static constexpr int lowerY                    { 0x79 };
    static constexpr int lowerZ                    { 0x7a };
    static constexpr int maximumCodePoint          { 0x10ffff };
    static constexpr int negativeAcknowledge       { 0x15 };
    static constexpr int newline                   { 0xa };
    static constexpr int nine                      { 0x39 };
    static constexpr int nonAsciiStart             { 0x80 };
    static constexpr int nullCharacter             { 0x0 };
    static constexpr int one                       { 0x31 };
    static constexpr int openBrace                 { 0x7b };
    static constexpr int openBracket               { 0x5b };
    static constexpr int openParen                 { 0x28 };
    static constexpr int percent                   { 0x25 };
    static constexpr int pipe                      { 0x7c };
    static constexpr int plus                      { 0x2b };
    static constexpr int question                  { 0x3f };
    static constexpr int recordSeparator           { 0x1e };
    static constexpr int replacementCharacter      { 0xfffd };
    static constexpr int semicolon                 { 0x3b };
    static constexpr int seven                     { 0x37 };
    static constexpr int shiftOut                  { 0xe };
    static constexpr int singleQuote               { 0x27 };
    static constexpr int six                       { 0x36 };
    static constexpr int slash                     { 0x2f };
    static constexpr int space                     { 0x20 };
    static constexpr int surrogateRangeEnd         { 0xdfff };
    static constexpr int surrogateRangeStart       { 0xd800 };
    static constexpr int tab                       { 0x9 };
    static constexpr int three                     { 0x33 };
    static constexpr int tilde                     { 0x7e };
    static constexpr int two                       { 0x32 };
    static constexpr int underscore                { 0x5f };
    static constexpr int unitSeparator             { 0x1f };
    static constexpr int upperA                    { 0x41 };
    static constexpr int upperB                    { 0x42 };
    static constexpr int upperC                    { 0x43 };
    static constexpr int upperD                    { 0x44 };
    static constexpr int upperE                    { 0x45 };
    static constexpr int upperF                    { 0x46 };
    static constexpr int upperG                    { 0x47 };
    static constexpr int upperH                    { 0x48 };
    static constexpr int upperI                    { 0x49 };
    static constexpr int upperJ                    { 0x4a };
    static constexpr int upperK                    { 0x4b };
    static constexpr int upperL                    { 0x4c };
    static constexpr int upperM                    { 0x4d };
    static constexpr int upperN                    { 0x4e };
    static constexpr int upperO                    { 0x4f };
    static constexpr int upperP                    { 0x50 };
    static constexpr int upperQ                    { 0x51 };
    static constexpr int upperR                    { 0x52 };
    static constexpr int upperS                    { 0x53 };
    static constexpr int upperT                    { 0x54 };
    static constexpr int upperU                    { 0x55 };
    static constexpr int upperV                    { 0x56 };
    static constexpr int upperW                    { 0x57 };
    static constexpr int upperX                    { 0x58 };
    static constexpr int upperY                    { 0x59 };
    static constexpr int upperZ                    { 0x5a };
    static constexpr int verticalTab               { 0xb };
    static constexpr int zero                      { 0x30 };
    static constexpr const char* const annotationClose        { ">>" };
    static constexpr const char* const annotationOpen         { "<<" };
    static constexpr const char* const annotationsOpen        { "/Annots [" };
    static constexpr const char* const attributeBlock         { "@{" };
    static constexpr const char* const block                  { "block" };
    static constexpr const char* const boxBottomLeft          { "\xe2\x94\x94" };
    static constexpr const char* const boxBottomRight         { "\xe2\x94\x98" };
    static constexpr const char* const boxHorizontal          { "\xe2\x94\x80" };
    static constexpr const char* const boxRoundBottomLeft     { "\xe2\x95\xb0" };
    static constexpr const char* const boxRoundBottomRight    { "\xe2\x95\xaf" };
    static constexpr const char* const boxRoundTopLeft        { "\xe2\x95\xad" };
    static constexpr const char* const boxRoundTopRight       { "\xe2\x95\xae" };
    static constexpr const char* const boxTeeRight            { "\xe2\x94\x9c" };
    static constexpr const char* const boxTopLeft             { "\xe2\x94\x8c" };
    static constexpr const char* const boxTopRight            { "\xe2\x94\x90" };
    static constexpr const char* const boxVertical            { "\xe2\x94\x82" };
    static constexpr const char* const byteOrderMark          { "\xef\xbb\xbf" };
    static constexpr const char* const checkMark              { "\xe2\x9c\x93" };
    static constexpr const char* const crossMark              { "\xe2\x9c\x97" };
    static constexpr const char* const carriageReturnNewline  { "\r\n" };
    static constexpr const char* const cdataClose             { "]]>" };
    static constexpr const char* const cdataOpen              { "<![CDATA[" };
    static constexpr const char* const classDef               { ":::" };
    static constexpr const char* const classToken             { "class" };
    static constexpr const char* const csiIntroducer          { "\x1b[" };
    static constexpr const char* const cssCommentClose        { "*/" };
    static constexpr const char* const cssCommentOpen         { "/*" };
    static constexpr const char* const declarationClose       { ">" };
    static constexpr const char* const declarationOpen        { "<!" };
    static constexpr const char* const doubleDash             { "--" };
    static constexpr const char* const doubleDashChevronRight { "-->" };
    static constexpr const char* const doubleDot              { ".." };
    static constexpr const char* const doubleSlash            { "//" };
    static constexpr const char* const elseToken              { "else" };
    static constexpr const char* const encoding               { "encoding" };
    static constexpr const char* const endTagOpen             { "</" };
    static constexpr const char* const escapedBackslash       { "\\\\" };
    static constexpr const char* const escapedCarriageReturn  { "\\r" };
    static constexpr const char* const escapedDoubleQuote     { "\"\"" };
    static constexpr const char* const escapedNewline         { "\\n" };
    static constexpr const char* const escapedPipe            { "\\|" };
    static constexpr const char* const escapedSingleQuote     { "'\\''" };
    static constexpr const char* const escapedTab             { "\\t" };
    static constexpr const char* const explicitDestination    { " /Dest [%d 0 R /Fit]" };
    static constexpr const char* const ftpAutolinkPrefix      { "ftp://" };
    static constexpr const char* const groupModifier          { "{group}" };
    static constexpr const char* const httpAutolinkPrefix     { "http://" };
    static constexpr const char* const httpsAutolinkPrefix    { "https://" };
    static constexpr const char* const important              { "important" };
    static constexpr const char* const labelKeyPrefix         { "*label-" };
    static constexpr const char* const linkAnnotationOpen     { "<< /Type /Annot /Subtype /Link /Border [0 0 0] /Rect [" };
    static constexpr const char* const markupCommentOpen      { "<!--" };
    static constexpr const char* const pageDictionaryOpen     { "<< /Type /Page /Parent %d 0 R /MediaBox [0 0 " };
    static constexpr const char* const pageResources          { "] /Resources %d 0 R /Contents %d 0 R " };
    static constexpr const char* const preCloseTag            { "</pre>" };
    static constexpr const char* const processingClose        { "\?>" };
    static constexpr const char* const processingOpen         { "<\?" };
    static constexpr const char* const quotes                 { "\"'" };
    static constexpr const char* const rawStringOpen          { "R\"" };
    static constexpr const char* const regexModifiers         { "gilmnpsx" };
    static constexpr const char* const scriptCloseTag         { "</script>" };
    static constexpr const char* const selfCloseTag           { "/>" };
    static constexpr const char* const sgrForeground          { "\x1b[38;2" };
    static constexpr const char* const sgrReset               { "\x1b[0m" };
    static constexpr const char* const special                { "., `~!@#$%^&*()-=+[]{}\\|;:'\",<>/\?" };
    static constexpr const char* const state                  { "state" };
    static constexpr const char* const stringTerminator       { "\x1b\\" };
    static constexpr const char* const styleCloseTag          { "</style>" };
    static constexpr const char* const textareaCloseTag       { "</textarea>" };
    static constexpr const char* const tripleDash             { "---" };
    static constexpr const char* const tripleDot              { "..." };
    static constexpr const char* const upperHexDigits         { "0123456789ABCDEF" };
    static constexpr const char* const uriActionClose         { ")" };
    static constexpr const char* const uriActionOpen          { " /A << /S /URI /URI (" };
    static constexpr const char* const uriUnreservedMarks     { "-_.~" };
    static constexpr const char* const urlFunction            { "url" };
    static constexpr const char* const urlOpen                { "url(" };
    static constexpr const char* const utf8                   { "UTF-8" };
    static constexpr const char* const varFunction            { "var" };
    static constexpr const char* const whitespace             { " \t\r\n" };
    static constexpr const char* const wwwAutolinkPrefix      { "www." };
    static constexpr const char* const xml                    { "xml" };
}

namespace lsp::SymbolType
{
    static constexpr int File          { 1 };
    static constexpr int Module        { 2 };
    static constexpr int Namespace     { 3 };
    static constexpr int Package       { 4 };
    static constexpr int Class         { 5 };
    static constexpr int Method        { 6 };
    static constexpr int Property      { 7 };
    static constexpr int Field         { 8 };
    static constexpr int Constructor   { 9 };
    static constexpr int Enum          { 10 };
    static constexpr int Interface     { 11 };
    static constexpr int Function      { 12 };
    static constexpr int Variable      { 13 };
    static constexpr int Constant      { 14 };
    static constexpr int String        { 15 };
    static constexpr int Number        { 16 };
    static constexpr int Boolean       { 17 };
    static constexpr int Array         { 18 };
    static constexpr int Object        { 19 };
    static constexpr int Key           { 20 };
    static constexpr int Null          { 21 };
    static constexpr int EnumMember    { 22 };
    static constexpr int Struct        { 23 };
    static constexpr int Event         { 24 };
    static constexpr int Operator      { 25 };
    static constexpr int TypeParameter { 26 };
}

namespace ToolchainWord
{
    static constexpr const char* const installDirectoryPrefix         { "InstalledDir:" };
    static constexpr const char* const versionFlag                    { "--version" };
    static constexpr const char* const workingDirectoryFlag           { "-working-directory" };
    static constexpr const char* const precompiledSuffix              { ".pch" };
    static constexpr const char* const sdkIncludeDirectory            { "usr/include" };
    static constexpr const char* const sdkFrameworkDirectory          { "System/Library/Frameworks" };
    static constexpr const char* const frameworkSuffix                { ".framework" };
    static constexpr const char* const templateParameterSpelling      { "type-parameter-" };
    static constexpr const char* const frameworkHeaders               { "Headers" };
    static constexpr const char* const conditionalDirective           { "if" };
    static constexpr const char* const errorDirective                 { "error" };
    static constexpr const char* const includeWord                    { "includ" };
    static constexpr const char* const outputFlag                     { "-o" };
    static constexpr const char* const precompiledEmitFlag            { "-emit-pch" };
    static constexpr const char* const instantiateTemplatesFlag       { "-fpch-instantiate-templates" };
    static constexpr const char* const compilerManifestCommand        { "cmake" };
    static constexpr const char* const flagBuildDirectory             { "-B" };
    static constexpr const char* const compilerManifest               { "compile_commands.json" };
    static constexpr const char* const dependencyCommand              { "ninja" };
    static constexpr const char* const flagDependencyDirectory        { "-C" };
    static constexpr const char* const dependencyFlag                 { "-t deps" };
    static constexpr const char* const dependencyHead                 { ": #deps" };
    static constexpr const char* const dependencyRecord               { ".ninja_deps" };
    static constexpr const char* const architectureFlag               { "-arch" };
    static constexpr const char* const architecturePrefix             { "-Xarch_" };
    static constexpr const char* const architectureArm64              { "arm64" };
    static constexpr const char* const architectureX64                { "x86_64" };
    static constexpr const char* const frontendFlag                   { "-Xclang" };
    static constexpr const char* const includeFlag                    { "-include" };
    static constexpr const char* const precompiledIncludeFlag         { "-include-pch" };
    static constexpr const char* const outputPrefix                   { "/Fo" };
    static constexpr const char* const clangDriverPrefix              { "/clang:" };
    static constexpr const char* const clangClDriver                  { "clang-cl" };
    static constexpr const char* const commandKey                     { "\"command\"" };
    static constexpr const char* const argumentsKey                   { "\"arguments\"" };
    static constexpr const char* const messageSeparator               { ": " };
    static constexpr const char* const unitNotFound                   { "unit file not found" };
    static constexpr const char* const compilerManifestNotFound       { "no build found - build the project so ling can index it" };
    static constexpr const char* const compilerManifestInvalid        { "compile_commands.json is not valid - rebuild the project" };
    static constexpr const char* const dependenciesNotFound           { "dependencies not found - rebuild the project" };
    static constexpr const char* const moduleIdField                  { "ID:" };
    static constexpr const char* const moduleDependenciesField        { "dependencies:" };
    static constexpr const char* const moduleStandardField            { "minimumCppStandard:" };
    static constexpr const char* const moduleSearchPathsField         { "searchpaths:" };
    static constexpr const char* const moduleAvailableValue           { "=1" };
    static constexpr const char* const defineFlag                     { "-D" };
    static constexpr const char* const undefineFlag                   { "-U" };
    static constexpr const char* const definedOperator                { "defined" };
    static constexpr const char* const hasIncludeOperator             { "__has_include" };
    static constexpr const char* const endDirective                   { "endif" };
    static constexpr const char* const standardFlag                   { "-std=c++" };
    static constexpr const char* const includeDirectoryFlag           { "-I" };
    static constexpr const char* const headerExtension                { ".h" };
    static constexpr const char* const cExtension                     { ".c" };
    static constexpr const char* const cLanguageFlag                  { "-xc" };
    static constexpr const char* const defineDirective                { "define" };
    static constexpr const char* const undefineDirective              { "undef" };
    static constexpr const char* const cppExtension                   { ".cpp" };
    static constexpr const char* const objectiveCppExtension          { ".mm" };
    static constexpr const char* const cppHeaderFlag                  { "-xc++-header" };
    static constexpr const char* const objectiveCppHeaderFlag         { "-xobjective-c++-header" };
    static constexpr const char* const cStandardFlag                  { "-std=gnu11" };
    static constexpr const char* const dependencySeparators           { ", " };
    static constexpr const char* const ignoredMacrosCommand           { "ignored_macros" };
    static constexpr const char* const ignoredUnitsCommand            { "ignored_units" };
    static constexpr const char* const moduleDeclarationsCommand      { "module_declarations" };
    static constexpr const char* const modulePathsCommand             { "module_paths" };
    static constexpr const char* const platformMacrosCommand          { "platform_macros" };
    static constexpr const char* const toolchainArgumentNotDeclared   { "toolchain argument not declared" };
    static constexpr const char* const toolchainBuildDirectoryMissing { "toolchain build directory flag missing" };
    static constexpr const char* const patternColumnNotDeclared       { "pattern column not declared" };
    static constexpr const char* const patternValueEmpty              { "pattern value is empty" };
    static constexpr const char* const unknownIndexAlias              { "unknown index alias" };
    static constexpr const char* const unknownPlatform                { "unknown platform" };
    static constexpr const char* const buildLog                       { ".ninja_log" };
    static constexpr const char* const debugLane                      { "debug" };
    static constexpr const char* const cLangConfig                    { "cLang.md" };
    static constexpr const char* const modulesManifest                { "modules.md" };
    static constexpr const char* const moduleAvailableSuffix          { "MODULE_AVAILABLE_" };
    static constexpr const char* const moduleDeclarationBeginPrefix   { "BEGIN_" };
    static constexpr const char* const moduleDeclarationEndPrefix     { "END_" };
    static constexpr const char* const moduleDeclarationSuffix        { "MODULE_DECLARATION" };
    static constexpr const char* const headerMarker                   { "header" };
    static constexpr const char* const rowMarker                      { "row" };
    static constexpr const char* const beginColumn                    { "begin" };
    static constexpr const char* const endColumn                      { "end" };
    static constexpr const char* const availableColumn                { "available" };
    static constexpr const char* const defineColumn                   { "define" };
    static constexpr const char* const prefixColumn                   { "prefix" };
    static constexpr const char* const pathColumn                     { "path" };
    static constexpr const char* const nameColumn                     { "name" };
    static constexpr const char* const platformColumn                 { "platform" };
    static constexpr const char* const valueColumn                    { "value" };
    static constexpr const char* const identitySection                { "identity" };
    static constexpr const char* const macroPrefixColumn              { "macroPrefix" };
    static constexpr const char* const regionSection                  { "region" };
    static constexpr const char* const indexSection                   { "index" };
    static constexpr const char* const symbolColumn                   { "symbol" };
    static constexpr const char* const keyColumn                      { "key" };
    static constexpr const char* const aliasColumn                    { "alias" };
    static constexpr const char* const platformMacName                { "mac" };
    static constexpr const char* const platformWindowsName            { "windows" };
    static constexpr const char* const platformLinuxName              { "linux" };
    static constexpr const char* const moduleDeclarationsHeading      { "module declarations" };
    static constexpr const char* const modulePathsHeading             { "module paths" };
    static constexpr const char* const platformMacrosHeading          { "platform macros" };
    static constexpr const char* const ignoredMacrosHeading           { "ignored macros" };
    static constexpr const char* const ignoredUnitsHeading            { "ignored units" };
    static constexpr const char* const homeVariable                   { "HOME" };
    static constexpr const char* const userProfileVariable            { "USERPROFILE" };
    static constexpr const char* const pathVariable                   { "PATH" };
    static constexpr const char* const executableExtension            { ".exe" };
}

namespace ToolchainValue
{
    static constexpr int sniffLineCount                   { 100 };
    static constexpr int sniffByteCount                   { 10000 };
    static constexpr int hexThreshold                     { 10 };
    static constexpr int initializerTokenLimit            { 200 };
    static constexpr int parameterHintType                { 2 };
    static constexpr int typeHintType                     { 1 };
    static constexpr int typeNameLimit                    { 32 };
    static constexpr int reportedSeverity                 { 2 };
    static constexpr int precompiledIncludeWidth          { 4 };
    static constexpr int frontendValueOffset              { 2 };
    static constexpr int minimumSharedText                { 2000000 };
    static constexpr int moduleDeclarationStride          { 4 };
    static constexpr int moduleDeclarationEndOffset       { 1 };
    static constexpr int moduleDeclarationAvailableOffset { 2 };
    static constexpr int moduleDeclarationDefineOffset    { 3 };
    static constexpr int moduleDeclarationRowSize         { 5 };
    static constexpr int modulePathStride                 { 2 };
    static constexpr int modulePathTargetOffset           { 1 };
    static constexpr int modulePathRowSize                { 3 };
    static constexpr int platformMacroRowSize             { 3 };
    static constexpr int singleValueRowSize               { 2 };
    static constexpr int ignoredMacroFlag                 { 1 };
}

namespace HoverLabel
{
    static constexpr const char* const arrow              { "\xe2\x86\x92" };
    static constexpr const char* const parameters         { "Parameters:" };
    static constexpr const char* const type               { "Type:" };
    static constexpr const char* const value              { "Value =" };
    static constexpr const char* const defaultValue       { "=" };
    static constexpr const char* const bullet             { "-" };
    static constexpr const char* const scope              { "// In" };
    static constexpr const char* const namespaceScope     { "// In namespace" };
    static constexpr const char* const scopeSeparator     { "::" };
    static constexpr const char* const anonymous          { "(anonymous" };
    static constexpr const char* const anonymousClose     { ")" };
    static constexpr const char* const passed             { "Passed" };
    static constexpr const char* const passedBy           { "by" };
    static constexpr const char* const passedConst        { "const" };
    static constexpr const char* const passedReference    { "reference" };
    static constexpr const char* const passedAs           { "as" };
    static constexpr const char* const passedByValue      { "by value" };
    static constexpr const char* const convertedTo        { "(converted to" };
    static constexpr const char* const convertedClose     { ")" };
    static constexpr const char* const akaOpen            { "(aka" };
    static constexpr const char* const akaClose           { ")" };
    static constexpr const char* const operatorName       { "operator" };
    static constexpr const char* const callOperator       { "operator()" };
    static constexpr const char* const arrowOperator      { "operator->" };
    static constexpr const char* const volatileQualifier  { "volatile" };
    static constexpr const char* const akaPointer         { "*" };
    static constexpr const char* const akaReference       { "&" };
    static constexpr const char* const akaRvalueReference { "&&" };
    static constexpr const char* const providedBy         { "provided by" };
    static constexpr const char* const hexPrefix          { "0x" };
    static constexpr const char* const valueOpen          { "(" };
    static constexpr const char* const valueClose         { ")" };
    static constexpr const char* const define             { "#define" };
}

namespace InlayHintLabel
{
    static constexpr const char* const reference         { "&" };
    static constexpr const char* const parameterSuffix   { ":" };
    static constexpr const char* const setterPrefix      { "set" };
    static constexpr const char* const standardNamespace { "std" };
    static constexpr const char* const typePrefix        { ": " };
    static constexpr const char* const returnPrefix      { "-> " };
}

static constexpr int platformNone { 0 };
static constexpr int platformMac { 1 };
static constexpr int platformWindows { 2 };
static constexpr int platformLinux { 3 };

#if defined (_WIN32)
static constexpr int currentPlatform { platformWindows };
#elif defined (__APPLE__)
static constexpr int currentPlatform { platformMac };
#elif defined (__linux__)
static constexpr int currentPlatform { platformLinux };
#else
static constexpr int currentPlatform { platformNone };
#endif

using SourceFile = void*;
using Index = void*;
using IndexAction = void*;
using ClientData = void*;
using IndexClientFile = void*;
using IndexClientContainer = void*;
using IndexClientAstFile = void*;
using DiagnosticSet = void*;
using Diagnostic = void*;
using TranslationUnit = void*;
using PrintingPolicy = void*;
using EvaluationResult = void*;

enum class CursorType
{
    unexposedDeclaration = 1,
    structDeclaration = 2,
    unionDeclaration = 3,
    classDeclaration = 4,
    enumerationDeclaration = 5,
    fieldDeclaration = 6,
    enumerationConstantDeclaration = 7,
    functionDeclaration = 8,
    variableDeclaration = 9,
    parameterDeclaration = 10,
    objCInterfaceDeclaration = 11,
    typeDefinitionDeclaration = 20,
    cxxMethod = 21,
    cursorNamespace = 22,
    linkageSpecification = 23,
    constructor = 24,
    destructor = 25,
    conversionFunction = 26,
    templateTypeParameter = 27,
    nonTypeTemplateParameter = 28,
    templateTemplateParameter = 29,
    functionTemplate = 30,
    classTemplate = 31,
    classTemplatePartialSpecialization = 32,
    namespaceAlias = 33,
    usingDeclaration = 35,
    typeAliasDeclaration = 36,
    typeReference = 43,
    baseSpecifier = 44,
    templateReference = 45,
    overloadedDeclarationReference = 49,
    unexposedExpression = 100,
    declarationReferenceExpression = 101,
    memberReferenceExpression = 102,
    callExpression = 103,
    packExpansionExpression = 142,
    lambdaExpression = 144,
    firstStatement = 200,
    compoundStatement = 202,
    translationUnit = 350,
    macroDefinition = 501,
    macroExpansion = 502
};

enum class ValueCategory
{
    invalid = 0,
    nullPointer = 24,
    pointer = 101,
    lValueReference = 103,
    rValueReference = 104,
    record = 105,
    enumeration = 106,
    typeDefinition = 107,
    objCObjectPointer = 109,
    functionNoPrototype = 110,
    functionPrototype = 111,
    constantArray = 112,
    vector = 113,
    incompleteArray = 114,
    typeAuto = 118,
    elaborated = 119,
    attributed = 163,
    extendedVector = 176
};

struct OwnedString
{
    const void* data;
    unsigned privateFlags;
};

struct Cursor
{
    CursorType type;
    int xdata;
    const void* data[3];
};

struct ValueType
{
    ValueCategory type;
    const void* data[2];
};

enum class SourceTokenType
{
    punctuation = 0,
    keyword = 1,
    identifier = 2,
    literal = 3,
    comment = 4
};

struct SourceToken
{
    unsigned intData[4];
    void* ptrData;
};

struct SourceRange
{
    const void* ptrData[2];
    unsigned beginIntData;
    unsigned endIntData;
};

struct SourceRangeList
{
    unsigned count;
    SourceRange* ranges;
};

struct IndexLocation
{
    void* ptrData[2];
    unsigned intData;
};

struct IncludedFileInfo
{
    IndexLocation hashLoc;
    const char* filename;
    SourceFile file;
    int isImport;
    int isAngled;
    int isModuleImport;
};

struct UnsavedFile
{
    const char* filename;
    const char* contents;
    unsigned long length;
};

struct SourceLocation
{
    const void* ptrData[2];
    unsigned intData;
};

enum class AccessSpecifier
{
    cxxInvalidAccessSpecifier = 0,
    cxxPublic = 1,
    cxxProtected = 2,
    cxxPrivate = 3
};

enum class PrintingPolicyProperty
{
    suppressSpecifiers = 1,
    suppressScope = 4,
    suppressInitializers = 6,
    anonymousTagLocations = 8,
    terseOutput = 17
};

enum class EvaluationResultType
{
    integer = 1
};

enum class ChildVisitResult
{
    visitBreak = 0,
    visitContinue = 1,
    recurse = 2
};

using CursorVisitor = ChildVisitResult (*) (Cursor cursor, Cursor parent, ClientData clientData);
using InclusionVisitor = void (*) (SourceFile includedFile, SourceLocation* inclusionStack, unsigned includeLength, ClientData clientData);

enum class RangeVisitResult
{
    visitBreak = 0,
    visitContinue = 1
};

struct CursorAndRangeVisitor
{
    void* context;
    RangeVisitResult (*visit) (void* context, Cursor cursor, SourceRange range);
};

enum class DiagnosticSeverity
{
    ignored = 0,
    note = 1,
    warning = 2,
    error = 3,
    fatal = 4
};

enum class TranslationUnitFlags
{
    detailedPreprocessingRecord = 0x01,
    incomplete = 0x02,
    forSerialization = 0x10,
    keepGoing = 0x200
};

enum class ConditionAction
{
    define = 1,
    undefine = 2,
    invert = 3
};

enum class IndexEntityType
{
    unexposed = 0,
    typeDefinition = 1,
    function = 2,
    variable = 3,
    field = 4,
    enumerationConstant = 5,
    objectiveCClass = 6,
    objectiveCProtocol = 7,
    objectiveCCategory = 8,
    objectiveCInstanceMethod = 9,
    objectiveCClassMethod = 10,
    objectiveCProperty = 11,
    objectiveCInstanceVariable = 12,
    enumeration = 13,
    structure = 14,
    entityUnion = 15,
    cxxClass = 16,
    cxxNamespace = 17,
    cxxNamespaceAlias = 18,
    cxxStaticVariable = 19,
    cxxStaticMethod = 20,
    cxxInstanceMethod = 21,
    cxxConstructor = 22,
    cxxDestructor = 23,
    cxxConversionFunction = 24,
    cxxTypeAlias = 25,
    cxxInterface = 26,
    cxxConcept = 27
};

struct IndexEntityInfo
{
    IndexEntityType type;
    int templateKind;
    int lang;
    const char* name;
    const char* USR;
    Cursor cursor;
    const void* const* attributes;
    unsigned numAttributes;
};

struct IndexContainerInfo
{
    Cursor cursor;
};

struct IndexDeclarationInfo
{
    const IndexEntityInfo* entityInfo;
    Cursor cursor;
    IndexLocation loc;
    const IndexContainerInfo* semanticContainer;
    const IndexContainerInfo* lexicalContainer;
    int isRedeclaration;
    int isDefinition;
    int isContainer;
    const IndexContainerInfo* declAsContainer;
    int isImplicit;
    const void* const* attributes;
    unsigned numAttributes;
    unsigned flags;
};

struct IndexBaseClassInfo
{
    const IndexEntityInfo* base;
    Cursor cursor;
    IndexLocation loc;
};

struct IndexClassDeclarationInfo
{
    const IndexDeclarationInfo* declInfo;
    const IndexBaseClassInfo* const* bases;
    unsigned numBases;
};

enum class SymbolRole
{
    none = 0,
    declaration = 1 << 0,
    definition = 1 << 1,
    reference = 1 << 2,
    read = 1 << 3,
    write = 1 << 4,
    call = 1 << 5,
    dynamic = 1 << 6,
    addressOf = 1 << 7,
    implicit = 1 << 8
};

struct IndexEntityReferenceInfo
{
    int type;
    Cursor cursor;
    IndexLocation loc;
    const IndexEntityInfo* referencedEntity;
    const IndexEntityInfo* parentEntity;
    const void* container;
    SymbolRole role;
};

enum class IndexOptionFlags
{
    none = 0x0,
    suppressRedundantReferences = 0x1,
    indexFunctionLocalSymbols = 0x2,
    indexImplicitTemplateInstantiations = 0x4,
    suppressWarnings = 0x8,
    skipParsedBodiesInSession = 0x10
};

struct IndexerCallbacks
{
    int (*abortQuery) (ClientData clientData, void* reserved);
    void (*diagnostic) (ClientData clientData, DiagnosticSet diagnostics, void* reserved);
    IndexClientFile (*enteredMainFile) (ClientData clientData, SourceFile mainFile, void* reserved);
    IndexClientFile (*ppIncludedFile) (ClientData clientData, const IncludedFileInfo* includedFile);
    IndexClientAstFile (*importedASTFile) (ClientData clientData, const void* importedFile);
    IndexClientContainer (*startedTranslationUnit) (ClientData clientData, void* reserved);
    void (*indexDeclaration) (ClientData clientData, const IndexDeclarationInfo* declaration);
    void (*indexEntityReference) (ClientData clientData, const IndexEntityReferenceInfo* reference);
};

static constexpr unsigned indexOptions { static_cast<unsigned> (IndexOptionFlags::indexFunctionLocalSymbols) | static_cast<unsigned> (IndexOptionFlags::skipParsedBodiesInSession) };

namespace HeaderHint
{
static constexpr int origin { 1 };
static constexpr int preferred { 2 };
static constexpr int complete { 4 };
static constexpr int publicHeader { 8 };
}

namespace HoverPart
{
static constexpr int title { 0 };
static constexpr int lines { 1 };
static constexpr int comment { 2 };
static constexpr int block { 3 };
}

namespace SearchGroup
{
static constexpr int quoted { 0 };
static constexpr int angled { 1 };
static constexpr int angledFramework { 2 };
static constexpr int system { 3 };
static constexpr int systemFramework { 4 };
static constexpr int after { 5 };
}

static const ling::LookupTable referenceRoles {
    {
        { static_cast<int> (SymbolRole::none), LanguageRole::reference },
        { static_cast<int> (SymbolRole::call), LanguageRole::reference | LanguageRole::call }
    }
};

struct LibClang
{
    explicit LibClang (const std::string& newPath)
        : path { newPath },
          library { newPath.c_str() }
              , createIndex                   { reinterpret_cast<decltype (createIndex)>                   (library.getFunction ("clang_createIndex")) }
              , createIndexAction             { reinterpret_cast<decltype (createIndexAction)>             (library.getFunction ("clang_IndexAction_create")) }
              , parseTranslationUnit2FullArgv { reinterpret_cast<decltype (parseTranslationUnit2FullArgv)> (library.getFunction ("clang_parseTranslationUnit2FullArgv")) }
              , indexTranslationUnit          { reinterpret_cast<decltype (indexTranslationUnit)>          (library.getFunction ("clang_indexTranslationUnit")) }
              , indexSourceFileFullArgv       { reinterpret_cast<decltype (indexSourceFileFullArgv)>       (library.getFunction ("clang_indexSourceFileFullArgv")) }
              , saveTranslationUnit           { reinterpret_cast<decltype (saveTranslationUnit)>           (library.getFunction ("clang_saveTranslationUnit")) }
              , defaultSaveOptions            { reinterpret_cast<decltype (defaultSaveOptions)>            (library.getFunction ("clang_defaultSaveOptions")) }
              , getNumDiagnostics             { reinterpret_cast<decltype (getNumDiagnostics)>             (library.getFunction ("clang_getNumDiagnostics")) }
              , getSkippedRanges              { reinterpret_cast<decltype (getSkippedRanges)>              (library.getFunction ("clang_getSkippedRanges")) }
              , disposeSourceRangeList        { reinterpret_cast<decltype (disposeSourceRangeList)>        (library.getFunction ("clang_disposeSourceRangeList")) }
              , getDiagnostic                 { reinterpret_cast<decltype (getDiagnostic)>                 (library.getFunction ("clang_getDiagnostic")) }
              , disposeDiagnostic             { reinterpret_cast<decltype (disposeDiagnostic)>             (library.getFunction ("clang_disposeDiagnostic")) }
              , getDiagnosticSeverity         { reinterpret_cast<decltype (getDiagnosticSeverity)>         (library.getFunction ("clang_getDiagnosticSeverity")) }
              , getDiagnosticLocation         { reinterpret_cast<decltype (getDiagnosticLocation)>         (library.getFunction ("clang_getDiagnosticLocation")) }
              , getDiagnosticSpelling         { reinterpret_cast<decltype (getDiagnosticSpelling)>         (library.getFunction ("clang_getDiagnosticSpelling")) }
              , getDiagnosticNumRanges        { reinterpret_cast<decltype (getDiagnosticNumRanges)>        (library.getFunction ("clang_getDiagnosticNumRanges")) }
              , getDiagnosticRange            { reinterpret_cast<decltype (getDiagnosticRange)>            (library.getFunction ("clang_getDiagnosticRange")) }
              , getDiagnosticNumFixIts        { reinterpret_cast<decltype (getDiagnosticNumFixIts)>        (library.getFunction ("clang_getDiagnosticNumFixIts")) }
              , getDiagnosticFixIt            { reinterpret_cast<decltype (getDiagnosticFixIt)>            (library.getFunction ("clang_getDiagnosticFixIt")) }
              , isInSystemHeader              { reinterpret_cast<decltype (isInSystemHeader)>              (library.getFunction ("clang_Location_isInSystemHeader")) }
              , isScopedEnum                  { reinterpret_cast<decltype (isScopedEnum)>                  (library.getFunction ("clang_EnumDecl_isScoped")) }
              , getNumTemplateArguments       { reinterpret_cast<decltype (getNumTemplateArguments)>       (library.getFunction ("clang_Type_getNumTemplateArguments")) }
              , getTemplateArgumentType       { reinterpret_cast<decltype (getTemplateArgumentType)>       (library.getFunction ("clang_Type_getTemplateArgumentAsType")) }
              , getCXXClassDeclInfo           { reinterpret_cast<decltype (getCXXClassDeclInfo)>           (library.getFunction ("clang_index_getCXXClassDeclInfo")) }
              , indexLocSourceLocation        { reinterpret_cast<decltype (indexLocSourceLocation)>        (library.getFunction ("clang_indexLoc_getCXSourceLocation")) }
              , getFileName                   { reinterpret_cast<decltype (getFileName)>                   (library.getFunction ("clang_getFileName")) }
              , getFile                       { reinterpret_cast<decltype (getFile)>                       (library.getFunction ("clang_getFile")) }
              , getLocationForOffset          { reinterpret_cast<decltype (getLocationForOffset)>          (library.getFunction ("clang_getLocationForOffset")) }
              , getCString                    { reinterpret_cast<decltype (getCString)>                    (library.getFunction ("clang_getCString")) }
              , disposeString                 { reinterpret_cast<decltype (disposeString)>                 (library.getFunction ("clang_disposeString")) }
              , disposeIndex                  { reinterpret_cast<decltype (disposeIndex)>                  (library.getFunction ("clang_disposeIndex")) }
              , disposeIndexAction            { reinterpret_cast<decltype (disposeIndexAction)>            (library.getFunction ("clang_IndexAction_dispose")) }
              , getTranslationUnitCursor      { reinterpret_cast<decltype (getTranslationUnitCursor)>      (library.getFunction ("clang_getTranslationUnitCursor")) }
              , visitChildren                 { reinterpret_cast<decltype (visitChildren)>                 (library.getFunction ("clang_visitChildren")) }
              , getCursorLocation             { reinterpret_cast<decltype (getCursorLocation)>             (library.getFunction ("clang_getCursorLocation")) }
              , getCursorReferenced           { reinterpret_cast<decltype (getCursorReferenced)>           (library.getFunction ("clang_getCursorReferenced")) }
              , getCursorDefinition           { reinterpret_cast<decltype (getCursorDefinition)>           (library.getFunction ("clang_getCursorDefinition")) }
              , getCursorUSR                  { reinterpret_cast<decltype (getCursorUSR)>                  (library.getFunction ("clang_getCursorUSR")) }
              , getSpellingLocation           { reinterpret_cast<decltype (getSpellingLocation)>           (library.getFunction ("clang_getSpellingLocation")) }
              , getCursorSpelling             { reinterpret_cast<decltype (getCursorSpelling)>             (library.getFunction ("clang_getCursorSpelling")) }
              , disposeTranslationUnit        { reinterpret_cast<decltype (disposeTranslationUnit)>        (library.getFunction ("clang_disposeTranslationUnit")) }
              , getCursorKind                 { reinterpret_cast<decltype (getCursorKind)>                 (library.getFunction ("clang_getCursorKind")) }
              , getCursorSemanticParent       { reinterpret_cast<decltype (getCursorSemanticParent)>       (library.getFunction ("clang_getCursorSemanticParent")) }
              , getCanonicalCursor            { reinterpret_cast<decltype (getCanonicalCursor)>            (library.getFunction ("clang_getCanonicalCursor")) }
              , equalCursors                  { reinterpret_cast<decltype (equalCursors)>                  (library.getFunction ("clang_equalCursors")) }
              , equalLocations                { reinterpret_cast<decltype (equalLocations)>                (library.getFunction ("clang_equalLocations")) }
              , isStaticMethod                { reinterpret_cast<decltype (isStaticMethod)>                (library.getFunction ("clang_CXXMethod_isStatic")) }
              , getTemplateCursorKind         { reinterpret_cast<decltype (getTemplateCursorKind)>         (library.getFunction ("clang_getTemplateCursorKind")) }
              , getCursorType                 { reinterpret_cast<decltype (getCursorType)>                 (library.getFunction ("clang_getCursorType")) }
              , getTypeSpelling               { reinterpret_cast<decltype (getTypeSpelling)>               (library.getFunction ("clang_getTypeSpelling")) }
              , getCanonicalType              { reinterpret_cast<decltype (getCanonicalType)>              (library.getFunction ("clang_getCanonicalType")) }
              , getTypedefDeclUnderlyingType  { reinterpret_cast<decltype (getTypedefDeclUnderlyingType)>  (library.getFunction ("clang_getTypedefDeclUnderlyingType")) }
              , getCursorResultType           { reinterpret_cast<decltype (getCursorResultType)>           (library.getFunction ("clang_getCursorResultType")) }
              , getNumArguments               { reinterpret_cast<decltype (getNumArguments)>               (library.getFunction ("clang_Cursor_getNumArguments")) }
              , getArgument                   { reinterpret_cast<decltype (getArgument)>                   (library.getFunction ("clang_Cursor_getArgument")) }
              , getEnumConstantDeclValue      { reinterpret_cast<decltype (getEnumConstantDeclValue)>      (library.getFunction ("clang_getEnumConstantDeclValue")) }
              , getCXXAccessSpecifier         { reinterpret_cast<decltype (getCXXAccessSpecifier)>         (library.getFunction ("clang_getCXXAccessSpecifier")) }
              , getRawCommentText             { reinterpret_cast<decltype (getRawCommentText)>             (library.getFunction ("clang_Cursor_getRawCommentText")) }
              , getCursorPrintingPolicy       { reinterpret_cast<decltype (getCursorPrintingPolicy)>       (library.getFunction ("clang_getCursorPrintingPolicy")) }
              , setPrintingPolicyProperty     { reinterpret_cast<decltype (setPrintingPolicyProperty)>     (library.getFunction ("clang_PrintingPolicy_setProperty")) }
              , disposePrintingPolicy         { reinterpret_cast<decltype (disposePrintingPolicy)>         (library.getFunction ("clang_PrintingPolicy_dispose")) }
              , getCursorPrettyPrinted        { reinterpret_cast<decltype (getCursorPrettyPrinted)>        (library.getFunction ("clang_getCursorPrettyPrinted")) }
              , isAnonymous                   { reinterpret_cast<decltype (isAnonymous)>                   (library.getFunction ("clang_Cursor_isAnonymous")) }
              , getTypeDeclaration            { reinterpret_cast<decltype (getTypeDeclaration)>            (library.getFunction ("clang_getTypeDeclaration")) }
              , isConstQualifiedType          { reinterpret_cast<decltype (isConstQualifiedType)>          (library.getFunction ("clang_isConstQualifiedType")) }
              , isVolatileQualifiedType       { reinterpret_cast<decltype (isVolatileQualifiedType)>       (library.getFunction ("clang_isVolatileQualifiedType")) }
              , isRestrictQualifiedType       { reinterpret_cast<decltype (isRestrictQualifiedType)>       (library.getFunction ("clang_isRestrictQualifiedType")) }
              , getFileLocation               { reinterpret_cast<decltype (getFileLocation)>               (library.getFunction ("clang_getFileLocation")) }
              , hashCursor                    { reinterpret_cast<decltype (hashCursor)>                    (library.getFunction ("clang_hashCursor")) }
              , isVariadic                    { reinterpret_cast<decltype (isVariadic)>                    (library.getFunction ("clang_Cursor_isVariadic")) }
              , getCursorExtent               { reinterpret_cast<decltype (getCursorExtent)>               (library.getFunction ("clang_getCursorExtent")) }
              , equalRanges                   { reinterpret_cast<decltype (equalRanges)>                   (library.getFunction ("clang_equalRanges")) }
              , getPointeeType                { reinterpret_cast<decltype (getPointeeType)>                (library.getFunction ("clang_getPointeeType")) }
              , getUnqualifiedType            { reinterpret_cast<decltype (getUnqualifiedType)>            (library.getFunction ("clang_getUnqualifiedType")) }
              , getNamedType                  { reinterpret_cast<decltype (getNamedType)>                  (library.getFunction ("clang_Type_getNamedType")) }
              , getModifiedType               { reinterpret_cast<decltype (getModifiedType)>               (library.getFunction ("clang_Type_getModifiedType")) }
              , equalTypes                    { reinterpret_cast<decltype (equalTypes)>                    (library.getFunction ("clang_equalTypes")) }
              , getInclusions                 { reinterpret_cast<decltype (getInclusions)>                 (library.getFunction ("clang_getInclusions")) }
              , getIncludedFile               { reinterpret_cast<decltype (getIncludedFile)>               (library.getFunction ("clang_getIncludedFile")) }
              , findIncludesInFile            { reinterpret_cast<decltype (findIncludesInFile)>            (library.getFunction ("clang_findIncludesInFile")) }
              , isFileMultipleIncludeGuarded  { reinterpret_cast<decltype (isFileMultipleIncludeGuarded)>  (library.getFunction ("clang_isFileMultipleIncludeGuarded")) }
              , isInlineNamespace             { reinterpret_cast<decltype (isInlineNamespace)>             (library.getFunction ("clang_Cursor_isInlineNamespace")) }
              , isInvalid                     { reinterpret_cast<decltype (isInvalid)>                     (library.getFunction ("clang_isInvalid")) }
              , evaluate                      { reinterpret_cast<decltype (evaluate)>                      (library.getFunction ("clang_Cursor_Evaluate")) }
              , getEvalResultKind             { reinterpret_cast<decltype (getEvalResultKind)>             (library.getFunction ("clang_EvalResult_getKind")) }
              , getEvalResultAsLongLong       { reinterpret_cast<decltype (getEvalResultAsLongLong)>       (library.getFunction ("clang_EvalResult_getAsLongLong")) }
              , isEvalResultUnsigned          { reinterpret_cast<decltype (isEvalResultUnsigned)>          (library.getFunction ("clang_EvalResult_isUnsignedInt")) }
              , getEvalResultAsUnsigned       { reinterpret_cast<decltype (getEvalResultAsUnsigned)>       (library.getFunction ("clang_EvalResult_getAsUnsigned")) }
              , disposeEvalResult             { reinterpret_cast<decltype (disposeEvalResult)>             (library.getFunction ("clang_EvalResult_dispose")) }
              , getCursorDisplayName          { reinterpret_cast<decltype (getCursorDisplayName)>          (library.getFunction ("clang_getCursorDisplayName")) }
              , getSpecializedCursorTemplate  { reinterpret_cast<decltype (getSpecializedCursorTemplate)>  (library.getFunction ("clang_getSpecializedCursorTemplate")) }
              , getCursorLexicalParent        { reinterpret_cast<decltype (getCursorLexicalParent)>        (library.getFunction ("clang_getCursorLexicalParent")) }
              , getCursorTranslationUnit      { reinterpret_cast<decltype (getCursorTranslationUnit)>      (library.getFunction ("clang_Cursor_getTranslationUnit")) }
              , tokenize                      { reinterpret_cast<decltype (tokenize)>                      (library.getFunction ("clang_tokenize")) }
              , disposeTokens                 { reinterpret_cast<decltype (disposeTokens)>                 (library.getFunction ("clang_disposeTokens")) }
              , getTokenSpelling              { reinterpret_cast<decltype (getTokenSpelling)>              (library.getFunction ("clang_getTokenSpelling")) }
              , getTokenKind                  { reinterpret_cast<decltype (getTokenKind)>                  (library.getFunction ("clang_getTokenKind")) }
              , getRangeStart                 { reinterpret_cast<decltype (getRangeStart)>                 (library.getFunction ("clang_getRangeStart")) }
              , getRangeEnd                   { reinterpret_cast<decltype (getRangeEnd)>                   (library.getFunction ("clang_getRangeEnd")) }
              , getExpansionLocation          { reinterpret_cast<decltype (getExpansionLocation)>          (library.getFunction ("clang_getExpansionLocation")) }
              , getFileContents               { reinterpret_cast<decltype (getFileContents)>               (library.getFunction ("clang_getFileContents")) }
              , isCopyConstructor             { reinterpret_cast<decltype (isCopyConstructor)>             (library.getFunction ("clang_CXXConstructor_isCopyConstructor")) }
              , isMoveConstructor             { reinterpret_cast<decltype (isMoveConstructor)>             (library.getFunction ("clang_CXXConstructor_isMoveConstructor")) }
              , getTokenExtent                { reinterpret_cast<decltype (getTokenExtent)>                (library.getFunction ("clang_getTokenExtent")) }
              , getRange                      { reinterpret_cast<decltype (getRange)>                      (library.getFunction ("clang_getRange")) }
              , getSpellingNameRange          { reinterpret_cast<decltype (getSpellingNameRange)>          (library.getFunction ("clang_Cursor_getSpellingNameRange")) }
              , createCompilationDatabase     { reinterpret_cast<decltype (createCompilationDatabase)>     (library.getFunction ("clang_CompilationDatabase_fromDirectory")) }
              , disposeCompilationDatabase    { reinterpret_cast<decltype (disposeCompilationDatabase)>    (library.getFunction ("clang_CompilationDatabase_dispose")) }
              , getAllCompileCommands         { reinterpret_cast<decltype (getAllCompileCommands)>         (library.getFunction ("clang_CompilationDatabase_getAllCompileCommands")) }
              , disposeCompileCommands        { reinterpret_cast<decltype (disposeCompileCommands)>        (library.getFunction ("clang_CompileCommands_dispose")) }
              , getCompileCommandsSize        { reinterpret_cast<decltype (getCompileCommandsSize)>        (library.getFunction ("clang_CompileCommands_getSize")) }
              , getCompileCommand             { reinterpret_cast<decltype (getCompileCommand)>             (library.getFunction ("clang_CompileCommands_getCommand")) }
              , getCompileCommandDirectory    { reinterpret_cast<decltype (getCompileCommandDirectory)>    (library.getFunction ("clang_CompileCommand_getDirectory")) }
              , getCompileCommandFilename     { reinterpret_cast<decltype (getCompileCommandFilename)>     (library.getFunction ("clang_CompileCommand_getFilename")) }
              , getCompileCommandNumArgs      { reinterpret_cast<decltype (getCompileCommandNumArgs)>      (library.getFunction ("clang_CompileCommand_getNumArgs")) }
              , getCompileCommandArg          { reinterpret_cast<decltype (getCompileCommandArg)>          (library.getFunction ("clang_CompileCommand_getArg")) }
    {
    }

    LibClang (const LibClang&) = delete;
    LibClang& operator= (const LibClang&) = delete;

    bool isLoaded() const
    {
        const std::initializer_list<const void*> symbols {
                reinterpret_cast<const void*> (createIndex),
                reinterpret_cast<const void*> (createIndexAction),
                reinterpret_cast<const void*> (parseTranslationUnit2FullArgv),
                reinterpret_cast<const void*> (indexTranslationUnit),
                reinterpret_cast<const void*> (indexSourceFileFullArgv),
                reinterpret_cast<const void*> (saveTranslationUnit),
                reinterpret_cast<const void*> (defaultSaveOptions),
                reinterpret_cast<const void*> (getNumDiagnostics),
                reinterpret_cast<const void*> (getSkippedRanges),
                reinterpret_cast<const void*> (disposeSourceRangeList),
                reinterpret_cast<const void*> (getDiagnostic),
                reinterpret_cast<const void*> (disposeDiagnostic),
                reinterpret_cast<const void*> (getDiagnosticSeverity),
                reinterpret_cast<const void*> (getDiagnosticLocation),
                reinterpret_cast<const void*> (getDiagnosticSpelling),
                reinterpret_cast<const void*> (getDiagnosticNumRanges),
                reinterpret_cast<const void*> (getDiagnosticRange),
                reinterpret_cast<const void*> (getDiagnosticNumFixIts),
                reinterpret_cast<const void*> (getDiagnosticFixIt),
                reinterpret_cast<const void*> (isInSystemHeader),
                reinterpret_cast<const void*> (isScopedEnum),
                reinterpret_cast<const void*> (getNumTemplateArguments),
                reinterpret_cast<const void*> (getTemplateArgumentType),
                reinterpret_cast<const void*> (getCXXClassDeclInfo),
                reinterpret_cast<const void*> (indexLocSourceLocation),
                reinterpret_cast<const void*> (getFileName),
                reinterpret_cast<const void*> (getFile),
                reinterpret_cast<const void*> (getLocationForOffset),
                reinterpret_cast<const void*> (getCString),
                reinterpret_cast<const void*> (disposeString),
                reinterpret_cast<const void*> (disposeIndex),
                reinterpret_cast<const void*> (disposeIndexAction),
                reinterpret_cast<const void*> (getTranslationUnitCursor),
                reinterpret_cast<const void*> (visitChildren),
                reinterpret_cast<const void*> (getCursorLocation),
                reinterpret_cast<const void*> (getCursorReferenced),
                reinterpret_cast<const void*> (getCursorDefinition),
                reinterpret_cast<const void*> (getCursorUSR),
                reinterpret_cast<const void*> (getSpellingLocation),
                reinterpret_cast<const void*> (getCursorSpelling),
                reinterpret_cast<const void*> (disposeTranslationUnit),
                reinterpret_cast<const void*> (getCursorKind),
                reinterpret_cast<const void*> (getCursorSemanticParent),
                reinterpret_cast<const void*> (getCanonicalCursor),
                reinterpret_cast<const void*> (equalCursors),
                reinterpret_cast<const void*> (equalLocations),
                reinterpret_cast<const void*> (isStaticMethod),
                reinterpret_cast<const void*> (getTemplateCursorKind),
                reinterpret_cast<const void*> (getCursorType),
                reinterpret_cast<const void*> (getTypeSpelling),
                reinterpret_cast<const void*> (getCanonicalType),
                reinterpret_cast<const void*> (getTypedefDeclUnderlyingType),
                reinterpret_cast<const void*> (getCursorResultType),
                reinterpret_cast<const void*> (getNumArguments),
                reinterpret_cast<const void*> (getArgument),
                reinterpret_cast<const void*> (getEnumConstantDeclValue),
                reinterpret_cast<const void*> (getCXXAccessSpecifier),
                reinterpret_cast<const void*> (getRawCommentText),
                reinterpret_cast<const void*> (getCursorPrintingPolicy),
                reinterpret_cast<const void*> (setPrintingPolicyProperty),
                reinterpret_cast<const void*> (disposePrintingPolicy),
                reinterpret_cast<const void*> (getCursorPrettyPrinted),
                reinterpret_cast<const void*> (isAnonymous),
                reinterpret_cast<const void*> (getTypeDeclaration),
                reinterpret_cast<const void*> (isConstQualifiedType),
                reinterpret_cast<const void*> (isVolatileQualifiedType),
                reinterpret_cast<const void*> (isRestrictQualifiedType),
                reinterpret_cast<const void*> (getFileLocation),
                reinterpret_cast<const void*> (hashCursor),
                reinterpret_cast<const void*> (isVariadic),
                reinterpret_cast<const void*> (getCursorExtent),
                reinterpret_cast<const void*> (equalRanges),
                reinterpret_cast<const void*> (getPointeeType),
                reinterpret_cast<const void*> (getUnqualifiedType),
                reinterpret_cast<const void*> (getNamedType),
                reinterpret_cast<const void*> (getModifiedType),
                reinterpret_cast<const void*> (equalTypes),
                reinterpret_cast<const void*> (getInclusions),
                reinterpret_cast<const void*> (getIncludedFile),
                reinterpret_cast<const void*> (findIncludesInFile),
                reinterpret_cast<const void*> (isFileMultipleIncludeGuarded),
                reinterpret_cast<const void*> (isInlineNamespace),
                reinterpret_cast<const void*> (isInvalid),
                reinterpret_cast<const void*> (evaluate),
                reinterpret_cast<const void*> (getEvalResultKind),
                reinterpret_cast<const void*> (getEvalResultAsLongLong),
                reinterpret_cast<const void*> (isEvalResultUnsigned),
                reinterpret_cast<const void*> (getEvalResultAsUnsigned),
                reinterpret_cast<const void*> (disposeEvalResult),
                reinterpret_cast<const void*> (getCursorDisplayName),
                reinterpret_cast<const void*> (getSpecializedCursorTemplate),
                reinterpret_cast<const void*> (getCursorLexicalParent),
                reinterpret_cast<const void*> (getCursorTranslationUnit),
                reinterpret_cast<const void*> (tokenize),
                reinterpret_cast<const void*> (disposeTokens),
                reinterpret_cast<const void*> (getTokenSpelling),
                reinterpret_cast<const void*> (getTokenKind),
                reinterpret_cast<const void*> (getRangeStart),
                reinterpret_cast<const void*> (getRangeEnd),
                reinterpret_cast<const void*> (getExpansionLocation),
                reinterpret_cast<const void*> (getFileContents),
                reinterpret_cast<const void*> (isCopyConstructor),
                reinterpret_cast<const void*> (isMoveConstructor),
                reinterpret_cast<const void*> (getTokenExtent),
                reinterpret_cast<const void*> (getRange),
                reinterpret_cast<const void*> (getSpellingNameRange),
                reinterpret_cast<const void*> (createCompilationDatabase),
                reinterpret_cast<const void*> (disposeCompilationDatabase),
                reinterpret_cast<const void*> (getAllCompileCommands),
                reinterpret_cast<const void*> (disposeCompileCommands),
                reinterpret_cast<const void*> (getCompileCommandsSize),
                reinterpret_cast<const void*> (getCompileCommand),
                reinterpret_cast<const void*> (getCompileCommandDirectory),
                reinterpret_cast<const void*> (getCompileCommandFilename),
                reinterpret_cast<const void*> (getCompileCommandNumArgs),
                reinterpret_cast<const void*> (getCompileCommandArg),
        };

        return std::all_of (symbols.begin(), symbols.end(), [] (const void* symbol) { return symbol != nullptr; });
    }

    const std::string path;
    ling::DynamicLibrary library;
        std::add_pointer_t<Index (int excludeDeclarationsFromPCH, int displayDiagnostics)>                                                                                                                                                                                                                                                                              createIndex;
        std::add_pointer_t<IndexAction (Index index)>                                                                                                                                                                                                                                                                                                                   createIndexAction;
        std::add_pointer_t<int (Index index, const char* sourceFileName, const char* const* commandLineArguments, int commandLineArgumentCount, void* unsavedFiles, unsigned unsavedFileCount, unsigned options, TranslationUnit* translationUnit)>                                                                                                                     parseTranslationUnit2FullArgv;
        std::add_pointer_t<int (IndexAction action, ClientData clientData, IndexerCallbacks* callbacks, unsigned callbacksSize, unsigned options, TranslationUnit translationUnit)>                                                                                                                                                                                     indexTranslationUnit;
        std::add_pointer_t<int (IndexAction action, ClientData clientData, IndexerCallbacks* callbacks, unsigned callbacksSize, unsigned options, const char* sourceFileName, const char* const* commandLineArguments, int commandLineArgumentCount, void* unsavedFiles, unsigned unsavedFileCount, TranslationUnit* translationUnit, unsigned translationUnitOptions)> indexSourceFileFullArgv;
        std::add_pointer_t<int (TranslationUnit translationUnit, const char* fileName, unsigned options)>                                                                                                                                                                                                                                                               saveTranslationUnit;
        std::add_pointer_t<unsigned (TranslationUnit translationUnit)>                                                                                                                                                                                                                                                                                                  defaultSaveOptions;
        std::add_pointer_t<unsigned (TranslationUnit translationUnit)>                                                                                                                                                                                                                                                                                                  getNumDiagnostics;
        std::add_pointer_t<SourceRangeList* (TranslationUnit translationUnit, SourceFile file)>                                                                                                                                                                                                                                                                         getSkippedRanges;
        std::add_pointer_t<void (SourceRangeList* ranges)>                                                                                                                                                                                                                                                                                                              disposeSourceRangeList;
        std::add_pointer_t<Diagnostic (TranslationUnit translationUnit, unsigned index)>                                                                                                                                                                                                                                                                                getDiagnostic;
        std::add_pointer_t<void (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                                disposeDiagnostic;
        std::add_pointer_t<int (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                                 getDiagnosticSeverity;
        std::add_pointer_t<SourceLocation (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                      getDiagnosticLocation;
        std::add_pointer_t<OwnedString (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                         getDiagnosticSpelling;
        std::add_pointer_t<unsigned (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                            getDiagnosticNumRanges;
        std::add_pointer_t<SourceRange (Diagnostic diagnostic, unsigned index)>                                                                                                                                                                                                                                                                                         getDiagnosticRange;
        std::add_pointer_t<unsigned (Diagnostic diagnostic)>                                                                                                                                                                                                                                                                                                            getDiagnosticNumFixIts;
        std::add_pointer_t<OwnedString (Diagnostic diagnostic, unsigned index, SourceRange* replacementRange)>                                                                                                                                                                                                                                                          getDiagnosticFixIt;
        std::add_pointer_t<int (SourceLocation location)>                                                                                                                                                                                                                                                                                                               isInSystemHeader;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isScopedEnum;
        std::add_pointer_t<int (ValueType type)>                                                                                                                                                                                                                                                                                                                        getNumTemplateArguments;
        std::add_pointer_t<ValueType (ValueType type, unsigned index)>                                                                                                                                                                                                                                                                                                  getTemplateArgumentType;
        std::add_pointer_t<const IndexClassDeclarationInfo* (const IndexDeclarationInfo* declaration)>                                                                                                                                                                                                                                                                  getCXXClassDeclInfo;
        std::add_pointer_t<SourceLocation (IndexLocation location)>                                                                                                                                                                                                                                                                                                     indexLocSourceLocation;
        std::add_pointer_t<OwnedString (SourceFile file)>                                                                                                                                                                                                                                                                                                               getFileName;
        std::add_pointer_t<SourceFile (TranslationUnit translationUnit, const char* fileName)>                                                                                                                                                                                                                                                                          getFile;
        std::add_pointer_t<SourceLocation (TranslationUnit translationUnit, SourceFile file, unsigned offset)>                                                                                                                                                                                                                                                          getLocationForOffset;
        std::add_pointer_t<const char* (OwnedString string)>                                                                                                                                                                                                                                                                                                            getCString;
        std::add_pointer_t<void (OwnedString string)>                                                                                                                                                                                                                                                                                                                   disposeString;
        std::add_pointer_t<void (Index index)>                                                                                                                                                                                                                                                                                                                          disposeIndex;
        std::add_pointer_t<void (IndexAction action)>                                                                                                                                                                                                                                                                                                                   disposeIndexAction;
        std::add_pointer_t<Cursor (TranslationUnit translationUnit)>                                                                                                                                                                                                                                                                                                    getTranslationUnitCursor;
        std::add_pointer_t<unsigned (Cursor parent, CursorVisitor visitor, ClientData clientData)>                                                                                                                                                                                                                                                                      visitChildren;
        std::add_pointer_t<SourceLocation (Cursor cursor)>                                                                                                                                                                                                                                                                                                              getCursorLocation;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getCursorReferenced;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getCursorDefinition;
        std::add_pointer_t<OwnedString (Cursor cursor)>                                                                                                                                                                                                                                                                                                                 getCursorUSR;
        std::add_pointer_t<void (SourceLocation location, SourceFile* file, unsigned* line, unsigned* column, unsigned* offset)>                                                                                                                                                                                                                                        getSpellingLocation;
        std::add_pointer_t<OwnedString (Cursor cursor)>                                                                                                                                                                                                                                                                                                                 getCursorSpelling;
        std::add_pointer_t<void (TranslationUnit translationUnit)>                                                                                                                                                                                                                                                                                                      disposeTranslationUnit;
        std::add_pointer_t<int (Cursor cursor)>                                                                                                                                                                                                                                                                                                                         getCursorKind;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getCursorSemanticParent;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getCanonicalCursor;
        std::add_pointer_t<unsigned (Cursor first, Cursor second)>                                                                                                                                                                                                                                                                                                      equalCursors;
        std::add_pointer_t<unsigned (SourceLocation first, SourceLocation second)>                                                                                                                                                                                                                                                                                      equalLocations;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isStaticMethod;
        std::add_pointer_t<int (Cursor cursor)>                                                                                                                                                                                                                                                                                                                         getTemplateCursorKind;
        std::add_pointer_t<ValueType (Cursor cursor)>                                                                                                                                                                                                                                                                                                                   getCursorType;
        std::add_pointer_t<OwnedString (ValueType type)>                                                                                                                                                                                                                                                                                                                getTypeSpelling;
        std::add_pointer_t<ValueType (ValueType type)>                                                                                                                                                                                                                                                                                                                  getCanonicalType;
        std::add_pointer_t<ValueType (Cursor cursor)>                                                                                                                                                                                                                                                                                                                   getTypedefDeclUnderlyingType;
        std::add_pointer_t<ValueType (Cursor cursor)>                                                                                                                                                                                                                                                                                                                   getCursorResultType;
        std::add_pointer_t<int (Cursor cursor)>                                                                                                                                                                                                                                                                                                                         getNumArguments;
        std::add_pointer_t<Cursor (Cursor cursor, unsigned index)>                                                                                                                                                                                                                                                                                                      getArgument;
        std::add_pointer_t<long long (Cursor cursor)>                                                                                                                                                                                                                                                                                                                   getEnumConstantDeclValue;
        std::add_pointer_t<int (Cursor cursor)>                                                                                                                                                                                                                                                                                                                         getCXXAccessSpecifier;
        std::add_pointer_t<OwnedString (Cursor cursor)>                                                                                                                                                                                                                                                                                                                 getRawCommentText;
        std::add_pointer_t<PrintingPolicy (Cursor cursor)>                                                                                                                                                                                                                                                                                                              getCursorPrintingPolicy;
        std::add_pointer_t<void (PrintingPolicy policy, int property, unsigned value)>                                                                                                                                                                                                                                                                                  setPrintingPolicyProperty;
        std::add_pointer_t<void (PrintingPolicy policy)>                                                                                                                                                                                                                                                                                                                disposePrintingPolicy;
        std::add_pointer_t<OwnedString (Cursor cursor, PrintingPolicy policy)>                                                                                                                                                                                                                                                                                          getCursorPrettyPrinted;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isAnonymous;
        std::add_pointer_t<Cursor (ValueType type)>                                                                                                                                                                                                                                                                                                                     getTypeDeclaration;
        std::add_pointer_t<unsigned (ValueType type)>                                                                                                                                                                                                                                                                                                                   isConstQualifiedType;
        std::add_pointer_t<unsigned (ValueType type)>                                                                                                                                                                                                                                                                                                                   isVolatileQualifiedType;
        std::add_pointer_t<unsigned (ValueType type)>                                                                                                                                                                                                                                                                                                                   isRestrictQualifiedType;
        std::add_pointer_t<void (SourceLocation location, SourceFile* file, unsigned* line, unsigned* column, unsigned* offset)>                                                                                                                                                                                                                                        getFileLocation;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    hashCursor;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isVariadic;
        std::add_pointer_t<SourceRange (Cursor cursor)>                                                                                                                                                                                                                                                                                                                 getCursorExtent;
        std::add_pointer_t<unsigned (SourceRange first, SourceRange second)>                                                                                                                                                                                                                                                                                            equalRanges;
        std::add_pointer_t<ValueType (ValueType type)>                                                                                                                                                                                                                                                                                                                  getPointeeType;
        std::add_pointer_t<ValueType (ValueType type)>                                                                                                                                                                                                                                                                                                                  getUnqualifiedType;
        std::add_pointer_t<ValueType (ValueType type)>                                                                                                                                                                                                                                                                                                                  getNamedType;
        std::add_pointer_t<ValueType (ValueType type)>                                                                                                                                                                                                                                                                                                                  getModifiedType;
        std::add_pointer_t<unsigned (ValueType first, ValueType second)>                                                                                                                                                                                                                                                                                                equalTypes;
        std::add_pointer_t<void (TranslationUnit translationUnit, InclusionVisitor visitor, ClientData clientData)>                                                                                                                                                                                                                                                     getInclusions;
        std::add_pointer_t<SourceFile (Cursor cursor)>                                                                                                                                                                                                                                                                                                                  getIncludedFile;
        std::add_pointer_t<int (TranslationUnit translationUnit, SourceFile file, CursorAndRangeVisitor visitor)>                                                                                                                                                                                                                                                       findIncludesInFile;
        std::add_pointer_t<unsigned (TranslationUnit translationUnit, SourceFile file)>                                                                                                                                                                                                                                                                                 isFileMultipleIncludeGuarded;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isInlineNamespace;
        std::add_pointer_t<unsigned (int type)>                                                                                                                                                                                                                                                                                                                         isInvalid;
        std::add_pointer_t<EvaluationResult (Cursor cursor)>                                                                                                                                                                                                                                                                                                            evaluate;
        std::add_pointer_t<int (EvaluationResult result)>                                                                                                                                                                                                                                                                                                               getEvalResultKind;
        std::add_pointer_t<long long (EvaluationResult result)>                                                                                                                                                                                                                                                                                                         getEvalResultAsLongLong;
        std::add_pointer_t<unsigned (EvaluationResult result)>                                                                                                                                                                                                                                                                                                          isEvalResultUnsigned;
        std::add_pointer_t<unsigned long long (EvaluationResult result)>                                                                                                                                                                                                                                                                                                getEvalResultAsUnsigned;
        std::add_pointer_t<void (EvaluationResult result)>                                                                                                                                                                                                                                                                                                              disposeEvalResult;
        std::add_pointer_t<OwnedString (Cursor cursor)>                                                                                                                                                                                                                                                                                                                 getCursorDisplayName;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getSpecializedCursorTemplate;
        std::add_pointer_t<Cursor (Cursor cursor)>                                                                                                                                                                                                                                                                                                                      getCursorLexicalParent;
        std::add_pointer_t<TranslationUnit (Cursor cursor)>                                                                                                                                                                                                                                                                                                             getCursorTranslationUnit;
        std::add_pointer_t<void (TranslationUnit translationUnit, SourceRange range, SourceToken** tokens, unsigned* tokenCount)>                                                                                                                                                                                                                                       tokenize;
        std::add_pointer_t<void (TranslationUnit translationUnit, SourceToken* tokens, unsigned tokenCount)>                                                                                                                                                                                                                                                            disposeTokens;
        std::add_pointer_t<OwnedString (TranslationUnit translationUnit, SourceToken token)>                                                                                                                                                                                                                                                                            getTokenSpelling;
        std::add_pointer_t<int (SourceToken token)>                                                                                                                                                                                                                                                                                                                     getTokenKind;
        std::add_pointer_t<SourceLocation (SourceRange range)>                                                                                                                                                                                                                                                                                                          getRangeStart;
        std::add_pointer_t<SourceLocation (SourceRange range)>                                                                                                                                                                                                                                                                                                          getRangeEnd;
        std::add_pointer_t<void (SourceLocation location, SourceFile* file, unsigned* line, unsigned* column, unsigned* offset)>                                                                                                                                                                                                                                        getExpansionLocation;
        std::add_pointer_t<const char* (TranslationUnit translationUnit, SourceFile file, size_t* size)>                                                                                                                                                                                                                                                                getFileContents;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isCopyConstructor;
        std::add_pointer_t<unsigned (Cursor cursor)>                                                                                                                                                                                                                                                                                                                    isMoveConstructor;
        std::add_pointer_t<SourceRange (TranslationUnit translationUnit, SourceToken token)>                                                                                                                                                                                                                                                                            getTokenExtent;
        std::add_pointer_t<SourceRange (SourceLocation begin, SourceLocation end)>                                                                                                                                                                                                                                                                                      getRange;
        std::add_pointer_t<SourceRange (Cursor cursor, unsigned pieceIndex, unsigned options)>                                                                                                                                                                                                                                                                          getSpellingNameRange;
        std::add_pointer_t<void* (const char* BuildDir, int* ErrorCode)>                                                                                                                                                                                                                                                                                                createCompilationDatabase;
        std::add_pointer_t<void (void* database)>                                                                                                                                                                                                                                                                                                                       disposeCompilationDatabase;
        std::add_pointer_t<void* (void* database)>                                                                                                                                                                                                                                                                                                                      getAllCompileCommands;
        std::add_pointer_t<void (void* compileCommands)>                                                                                                                                                                                                                                                                                                                disposeCompileCommands;
        std::add_pointer_t<unsigned (void* compileCommands)>                                                                                                                                                                                                                                                                                                            getCompileCommandsSize;
        std::add_pointer_t<void* (void* compileCommands, unsigned index)>                                                                                                                                                                                                                                                                                               getCompileCommand;
        std::add_pointer_t<OwnedString (void* compileCommand)>                                                                                                                                                                                                                                                                                                          getCompileCommandDirectory;
        std::add_pointer_t<OwnedString (void* compileCommand)>                                                                                                                                                                                                                                                                                                          getCompileCommandFilename;
        std::add_pointer_t<unsigned (void* compileCommand)>                                                                                                                                                                                                                                                                                                             getCompileCommandNumArgs;
        std::add_pointer_t<OwnedString (void* compileCommand, unsigned index)>                                                                                                                                                                                                                                                                                          getCompileCommandArg;
};

static std::shared_ptr<const LibClang> getOrCreateLibClang (const std::string& path)
{
    static std::mutex librariesMutex;
    static std::vector<std::shared_ptr<const LibClang>> libraries;

    const std::scoped_lock<std::mutex> lock { librariesMutex };
    const auto stored { std::find_if (libraries.begin(), libraries.end(), [&path] (const std::shared_ptr<const LibClang>& library) { return library->path.compare (path) == 0; }) };

    if (stored != libraries.end())
        return *stored;

    const auto candidate { std::make_shared<const LibClang> (path) };

    if (candidate->isLoaded())
        libraries.push_back (candidate);

    return candidate;
}

struct IndexSession
{
    static constexpr int excludeDeclarationsFromPCH { 1 };
    static constexpr int displayDiagnostics { 0 };

    void setLoaded (const std::string& path)
    {
        if (libclang == nullptr or libclang->path.compare (path) != 0)
        {
            static std::mutex initMutex;
            const std::scoped_lock<std::mutex> lock { initMutex };

            indexHandle.reset();
            libclang.reset();

            auto candidate { getOrCreateLibClang (path) };

            if (candidate->isLoaded())
            {
                static constexpr const char* noThreadsVariable { "LIBCLANG_NOTHREADS" };
                static constexpr const char* noThreadsValue { "1" };
                #ifdef _WIN32
                _putenv_s (noThreadsVariable, noThreadsValue);
                #else
                static constexpr int keepExisting { 0 };
                setenv (noThreadsVariable, noThreadsValue, keepExisting);
                #endif
                indexHandle = { candidate->createIndex (excludeDeclarationsFromPCH, displayDiagnostics), candidate->disposeIndex };
                libclang = std::move (candidate);
            }
        }
    }

    bool isLoaded() const noexcept
    {
        return libclang != nullptr and indexHandle != nullptr;
    }

    std::shared_ptr<const LibClang> libclang;
    std::unique_ptr<void, decltype (LibClang::disposeIndex)> indexHandle { nullptr, nullptr };
};

static IndexSession& getIndexSession (const std::string& path)
{
    thread_local IndexSession session;

    session.setLoaded (path);
    return session;
}

static constexpr const char* const keywords[] {
    "alignas",
    "alignof",
    "and",
    "and_eq",
    "asm",
    "auto",
    "bitand",
    "bitor",
    "bool",
    "break",
    "case",
    "catch",
    "char",
    "class",
    "compl",
    "const",
    "const_cast",
    "constexpr",
    "consteval",
    "constinit",
    "continue",
    "co_await",
    "co_return",
    "co_yield",
    "decltype",
    "default",
    "delete",
    "do",
    "double",
    "dynamic_cast",
    "else",
    "enum",
    "explicit",
    "export",
    "extern",
    "false",
    "float",
    "for",
    "friend",
    "goto",
    "if",
    "inline",
    "int",
    "long",
    "mutable",
    "namespace",
    "new",
    "noexcept",
    "not",
    "not_eq",
    "nullptr",
    "operator",
    "or",
    "or_eq",
    "private",
    "protected",
    "public",
    "register",
    "reinterpret_cast",
    "requires",
    "return",
    "short",
    "signed",
    "sizeof",
    "static",
    "static_assert",
    "static_cast",
    "struct",
    "switch",
    "template",
    "this",
    "thread_local",
    "throw",
    "true",
    "try",
    "typedef",
    "typeid",
    "typename",
    "union",
    "unsigned",
    "using",
    "virtual",
    "void",
    "volatile",
    "wchar_t",
    "while",
    "xor",
    "xor_eq",
    "override",
    "final",
    "import",
    "module",
    "concept",
    "char8_t",
    "char16_t",
    "char32_t",
    "define",
    nullptr
};

static const ling::LookupTable code {
    {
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
    }
};

static const ling::LookupTable roles {
    {
        { map::SyntaxTokenType::keyword,        0                         | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::namespaceToken, LanguageRole::declaration | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::classToken,     LanguageRole::declaration | 0                    | 0                      | LanguageRole::classToken | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::structToken,    LanguageRole::declaration | 0                    | 0                      | LanguageRole::classToken | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::enumToken,      LanguageRole::declaration | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::enumConstant,   LanguageRole::declaration | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::function,       LanguageRole::declaration | 0                    | LanguageRole::function | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::instanceMethod, LanguageRole::declaration | LanguageRole::member | LanguageRole::function | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::staticMethod,   LanguageRole::declaration | LanguageRole::member | LanguageRole::function | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::constructor,    LanguageRole::declaration | 0                    | LanguageRole::function | 0                        | LanguageRole::constructor | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::destructor,     LanguageRole::declaration | 0                    | LanguageRole::function | 0                        | LanguageRole::constructor | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::variable,       LanguageRole::declaration | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::staticVariable, LanguageRole::declaration | LanguageRole::member | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::field,          LanguageRole::declaration | LanguageRole::member | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::macro,          LanguageRole::declaration | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::reference,      0                         | 0                    | 0                      | 0                        | 0                         | LanguageRole::reference | 0                  | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::call,           0                         | 0                    | 0                      | 0                        | 0                         | LanguageRole::reference | LanguageRole::call | 0                  | 0                  | 0 },
        { map::SyntaxTokenType::base,           0                         | 0                    | 0                      | 0                        | 0                         | LanguageRole::reference | 0                  | LanguageRole::base | 0                  | 0 },
        { map::SyntaxTokenType::loop,           0                         | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | LanguageRole::loop | 0 },
        { map::SyntaxTokenType::conditional,    0                         | 0                    | 0                      | 0                        | 0                         | 0                       | 0                  | 0                  | 0                  | LanguageRole::conditional },
    }
};

static const ling::LookupTable symbolTypes {
    {
        { map::SyntaxTokenType::namespaceToken, lsp::SymbolType::Namespace },
        { map::SyntaxTokenType::classToken,     lsp::SymbolType::Class },
        { map::SyntaxTokenType::structToken,    lsp::SymbolType::Struct },
        { map::SyntaxTokenType::enumToken,      lsp::SymbolType::Enum },
        { map::SyntaxTokenType::enumConstant,   lsp::SymbolType::EnumMember },
        { map::SyntaxTokenType::function,       lsp::SymbolType::Function },
        { map::SyntaxTokenType::instanceMethod, lsp::SymbolType::Method },
        { map::SyntaxTokenType::staticMethod,   lsp::SymbolType::Method },
        { map::SyntaxTokenType::constructor,    lsp::SymbolType::Constructor },
        { map::SyntaxTokenType::destructor,     lsp::SymbolType::Constructor },
        { map::SyntaxTokenType::variable,       lsp::SymbolType::Variable },
        { map::SyntaxTokenType::staticVariable, lsp::SymbolType::Variable },
        { map::SyntaxTokenType::field,          lsp::SymbolType::Field },
        { map::SyntaxTokenType::macro,          lsp::SymbolType::String },
    }
};

static const ling::LookupTable completionTypes {
    {
        { map::SyntaxTokenType::namespaceToken, 9 },
        { map::SyntaxTokenType::classToken,     7 },
        { map::SyntaxTokenType::structToken,    22 },
        { map::SyntaxTokenType::enumToken,      13 },
        { map::SyntaxTokenType::enumConstant,   20 },
        { map::SyntaxTokenType::function,       3 },
        { map::SyntaxTokenType::instanceMethod, 2 },
        { map::SyntaxTokenType::staticMethod,   2 },
        { map::SyntaxTokenType::constructor,    4 },
        { map::SyntaxTokenType::destructor,     2 },
        { map::SyntaxTokenType::variable,       6 },
        { map::SyntaxTokenType::staticVariable, 6 },
        { map::SyntaxTokenType::field,          5 },
        { map::SyntaxTokenType::macro,          1 },
    }
};

static constexpr const char* const semanticTokenTypes[] {
    "namespace",
    "class",
    "struct",
    "enum",
    "interface",
    "function",
    "method",
    "variable",
    "parameter",
    "property",
    "macro",
    "enumMember",
    "typeParameter",
    "keyword",
    "modifier",
    "type",
    "comment",
    "string",
    "number",
    "operator",
    nullptr
};

static constexpr const char* const semanticTokenModifiers[] {
    "declaration",
    "definition",
    "readonly",
    "static",
    "deprecated",
    "abstract",
    "async",
    "modification",
    "documentation",
    "defaultLibrary",
    nullptr
};

static const ling::LookupTable semanticTypes {
    {
        { map::SyntaxTokenType::keyword,        13 },
        { map::SyntaxTokenType::string,         17 },
        { map::SyntaxTokenType::comment,        16 },
        { map::SyntaxTokenType::number,         18 },
        { map::SyntaxTokenType::punctuation,    19 },
        { map::SyntaxTokenType::identifier,     7 },
        { map::SyntaxTokenType::namespaceToken, 0 },
        { map::SyntaxTokenType::classToken,     1 },
        { map::SyntaxTokenType::structToken,    2 },
        { map::SyntaxTokenType::enumToken,      3 },
        { map::SyntaxTokenType::enumConstant,   11 },
        { map::SyntaxTokenType::function,       5 },
        { map::SyntaxTokenType::instanceMethod, 6 },
        { map::SyntaxTokenType::staticMethod,   6 },
        { map::SyntaxTokenType::constructor,    6 },
        { map::SyntaxTokenType::destructor,     6 },
        { map::SyntaxTokenType::variable,       7 },
        { map::SyntaxTokenType::staticVariable, 7 },
        { map::SyntaxTokenType::field,          9 },
        { map::SyntaxTokenType::macro,          10 },
        { map::SyntaxTokenType::reference,      7 },
        { map::SyntaxTokenType::call,           5 },
        { map::SyntaxTokenType::base,           1 },
        { map::SyntaxTokenType::loop,           13 },
        { map::SyntaxTokenType::conditional,    13 },
    }
};

static const ling::LookupTable semanticModifiers {
    {
        { map::SyntaxTokenType::keyword,        0 },
        { map::SyntaxTokenType::string,         0 },
        { map::SyntaxTokenType::comment,        0 },
        { map::SyntaxTokenType::number,         0 },
        { map::SyntaxTokenType::punctuation,    0 },
        { map::SyntaxTokenType::identifier,     0 },
        { map::SyntaxTokenType::namespaceToken, 1 },
        { map::SyntaxTokenType::classToken,     1 },
        { map::SyntaxTokenType::structToken,    1 },
        { map::SyntaxTokenType::enumToken,      1 },
        { map::SyntaxTokenType::enumConstant,   1 },
        { map::SyntaxTokenType::function,       1 },
        { map::SyntaxTokenType::instanceMethod, 1 },
        { map::SyntaxTokenType::staticMethod,   9 },
        { map::SyntaxTokenType::constructor,    1 },
        { map::SyntaxTokenType::destructor,     1 },
        { map::SyntaxTokenType::variable,       1 },
        { map::SyntaxTokenType::staticVariable, 9 },
        { map::SyntaxTokenType::field,          1 },
        { map::SyntaxTokenType::macro,          1 },
        { map::SyntaxTokenType::reference,      0 },
        { map::SyntaxTokenType::call,           0 },
        { map::SyntaxTokenType::base,           0 },
        { map::SyntaxTokenType::loop,           0 },
        { map::SyntaxTokenType::conditional,    0 },
    }
};

static const ling::LookupTable precedences {
    {
        { map::SyntaxTokenType::identifier,  1 },
        { map::SyntaxTokenType::constructor, 0 },
        { map::SyntaxTokenType::macro,       2 },
    }
};

static const ling::LookupTable diagnosticSeverities {
    {
        { static_cast<int> (DiagnosticSeverity::warning), 2 },
        { static_cast<int> (DiagnosticSeverity::error),   1 },
        { static_cast<int> (DiagnosticSeverity::fatal),   1 },
    }
};

static constexpr const char* const extensionPairs[] {
        "cpp", "h",
        "cc",  "h",
        "c",   "h",
        "cxx", "h",
        "mm",  "h",
    nullptr
};

struct CLanguageDocument
{
    using Construction = int (*) (const int&, CLanguageDocument&, int, const ling::Tokens&, int, int);

    std::string_view source;
    ling::Tokens tokens;
    LanguageCallbacks callbacks;
    ling::Words elements;
    ling::Tokens nameTokens;
    ling::WordLists children;

    static void addSourceElements (CLanguageDocument& document, const LanguageToken* tokens, int tokenCount)
    {
        ling::Tokens codeTokens;

        document.elements.add (ling::HalfWords::pack (invalidPosition, map::SyntaxTokenType::namespaceToken));
        document.elements.add (ling::HalfWords::pack (0, 0));
        document.elements.add (0);

        std::for_each (tokens, tokens + tokenCount,
                       [&document, &codeTokens] (const Token& token)
                       { (token.type == map::SyntaxTokenType::comment ? document.tokens : codeTokens).add (token); });

        addStatements (document, 0, codeTokens, 0, codeTokens.size());
        addLocalLinks (document, 0);
    }

    static int build (const char* source, int sourceSize, const LanguageToken* tokens, int tokenCount, const LanguageCallbacks& callbacks)
    {
        CLanguageDocument document { std::string_view (source, static_cast<std::size_t> (sourceSize)), {}, callbacks };

        addSourceElements (document, tokens, tokenCount);
        return document.elements.size() / elementStride;
    }

    static int index (const char* const* arguments, int argumentCount, const char* directory, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const char* const* configArguments, const int* configCounts, int configRowCount, const LanguageCallbacks& callbacks)
    {
        assert (argumentCount > 0);

        const auto installDirectory { std::filesystem::path (arguments[0]).parent_path().string() };
        auto& session { getIndexSession ((std::filesystem::path (installDirectory) / static_cast<const char*> (getLibraryPaths().getAddress (currentPlatform))).string()) };
        int result { sessionFailure };

        if (session.isLoaded())
        {
            if (callbacks.shouldExit != nullptr and callbacks.shouldExit (callbacks.context) != 0)
            {
                result = 0;
            }
            else
            {
                const auto argumentTexts (getArguments (arguments, argumentCount, directory));
                ling::Pointers commandLine;

                for (int position { 0 }; position < argumentTexts.size(); ++position)
                    commandLine.add (argumentTexts.getPointer (position));

                const auto precompiledPath { getOutputPath (arguments, argumentCount, directory) };

                ling::TextMap platformMacros;
                ling::TextMap ignoredConditionMacros;

                getPlatformMacros().applyToEntries ([&platformMacros] (std::string_view macroName, unsigned long long platformValue)
                {
                    if (not platformMacros.contains (macroName))
                        platformMacros.add (macroName, static_cast<int> (platformValue));
                });
                getIgnoredConditionMacros().applyToEntries ([&ignoredConditionMacros] (std::string_view macroName, unsigned long long flagValue)
                {
                    if (not ignoredConditionMacros.contains (macroName))
                        ignoredConditionMacros.add (macroName, static_cast<int> (flagValue));
                });
                applyToRows (configArguments, configCounts, configRowCount, [&platformMacros, &ignoredConditionMacros] (const char* const* row, int rowArgumentCount)
                {
                    if (rowArgumentCount >= ToolchainValue::platformMacroRowSize and std::string_view (row[0]).compare (ToolchainWord::platformMacrosCommand) == 0)
                    {
                        const std::string_view macroName { row[1] };
                        const std::string_view platformName { row[2] };

                        if (getPlatformNames().contains (platformName) and not platformMacros.contains (macroName))
                            platformMacros.add (macroName, static_cast<int> (getPlatformNames().at (platformName)));
                    }
                    else if (rowArgumentCount >= ToolchainValue::singleValueRowSize and std::string_view (row[0]).compare (ToolchainWord::ignoredMacrosCommand) == 0)
                    {
                        const std::string_view macroName { row[1] };

                        if (not ignoredConditionMacros.contains (macroName))
                            ignoredConditionMacros.add (macroName, ToolchainValue::ignoredMacroFlag);
                    }
                });

                result = indexSource (session, commandLine, callbacks, directory, precompiledPath, bufferPaths, bufferTexts, bufferCount, platformMacros, ignoredConditionMacros);
            }
        }

        if (result != 0)
            callbacks.addMessage (callbacks.context, static_cast<const char*> (getIndexFailures().getAddress (static_cast<unsigned long long> (result))));

        return result;
    }

    enum class ConfigTableKind { none, moduleDeclarations, modulePaths, platformMacros, ignoredMacros, ignoredUnits };

    struct ConfigTableSpec
    {
        ConfigTableKind kind { ConfigTableKind::none };
        const char* command { nullptr };
        std::initializer_list<const char*> requiredColumns {};
    };

    static const ConfigTableSpec& getConfigTableSpec (std::string_view tableKey)
    {
        static constexpr std::size_t configTableCount { 5 };
        static const ConfigTableSpec noneSpec {};
        static const std::array<ConfigTableSpec, configTableCount> specs {{
            { ConfigTableKind::moduleDeclarations, ToolchainWord::moduleDeclarationsCommand, { ToolchainWord::beginColumn, ToolchainWord::endColumn, ToolchainWord::availableColumn, ToolchainWord::defineColumn } },
            { ConfigTableKind::modulePaths, ToolchainWord::modulePathsCommand, { ToolchainWord::prefixColumn, ToolchainWord::pathColumn } },
            { ConfigTableKind::platformMacros, ToolchainWord::platformMacrosCommand, { ToolchainWord::nameColumn, ToolchainWord::platformColumn } },
            { ConfigTableKind::ignoredMacros, ToolchainWord::ignoredMacrosCommand, { ToolchainWord::valueColumn } },
            { ConfigTableKind::ignoredUnits, ToolchainWord::ignoredUnitsCommand, { ToolchainWord::valueColumn } }
        }};
        static const ling::TextMap tableLookup {
            {
                { ToolchainWord::moduleDeclarationsCommand, 0 },
                { ToolchainWord::moduleDeclarationsHeading, 0 },
                { ToolchainWord::modulePathsCommand, 1 },
                { ToolchainWord::modulePathsHeading, 1 },
                { ToolchainWord::platformMacrosCommand, 2 },
                { ToolchainWord::platformMacrosHeading, 2 },
                { ToolchainWord::ignoredMacrosCommand, 3 },
                { ToolchainWord::ignoredMacrosHeading, 3 },
                { ToolchainWord::ignoredUnitsCommand, 4 },
                { ToolchainWord::ignoredUnitsHeading, 4 }
            }
        };

        if (tableLookup.contains (tableKey))
            return specs.at (static_cast<std::size_t> (tableLookup.at (tableKey)));

        return noneSpec;
    }

    static bool isValidConfigPlatform (std::string_view platform)
    {
        static const ling::TextMap validPlatforms {
            {
                { ToolchainWord::platformMacName, 1 },
                { ToolchainWord::platformWindowsName, 1 },
                { ToolchainWord::platformLinuxName, 1 }
            }
        };
        return validPlatforms.contains (platform);
    }

    static std::string getUserHomeDirectory()
    {
    #if defined (_WIN32)
        const char* value { std::getenv (ToolchainWord::userProfileVariable) };
    #else
        const char* value { std::getenv (ToolchainWord::homeVariable) };
    #endif
        return value != nullptr ? std::string { value } : std::string {};
    }

    static std::string getConfigPath (std::string_view rawPath, const std::string& baseDirectory)
    {
        if (rawPath.empty())
            return {};

        std::filesystem::path candidate { rawPath };

        if (candidate.is_relative() and not baseDirectory.empty())
            candidate = std::filesystem::path { baseDirectory } / candidate;

        return getNormalPath (candidate.string());
    }

    struct ConfigField
    {
        std::string location;
        std::string value;
    };

    struct UnitsConfigState
    {
        ling::Texts moduleDeclarations;
        ling::Texts modulePaths;
        ling::Texts ignoredUnits;
        std::vector<std::vector<std::string>> emittedRows;
        std::set<std::string> seenRows;
        bool hasError { false };

        void addError (const LanguageCallbacks& callbacks, const std::string& location, std::string_view message)
        {
            hasError = true;
            std::string text;

            if (not location.empty())
            {
                text = location;
                text += ToolchainWord::messageSeparator;
            }

            text += message;
            callbacks.addMessage (callbacks.context, text.c_str());
        }

        void addRow (std::vector<std::string> row)
        {
            std::string key;

            for (std::size_t index { 0 }; index < row.size(); ++index)
            {
                if (index > 0)
                    key.push_back ('\0');

                key += row.at (index);
            }

            const auto [insertedEntry, isNewRow] { seenRows.insert (std::move (key)) };
            [[maybe_unused]] const auto& unusedEntry { insertedEntry };

            if (isNewRow)
            {
                if (row.size() >= ToolchainValue::moduleDeclarationRowSize and row.at (0).compare (ToolchainWord::moduleDeclarationsCommand) == 0)
                {
                    for (int offset { 1 }; offset < ToolchainValue::moduleDeclarationRowSize; ++offset)
                        moduleDeclarations.add (row.at (static_cast<std::size_t> (offset)));
                }
                else if (row.size() >= ToolchainValue::modulePathRowSize and row.at (0).compare (ToolchainWord::modulePathsCommand) == 0)
                {
                    modulePaths.add (row.at (1));
                    modulePaths.add (row.at (2));
                }
                else if (row.size() >= ToolchainValue::singleValueRowSize and row.at (0).compare (ToolchainWord::ignoredUnitsCommand) == 0)
                {
                    ignoredUnits.add (row.at (1));
                }

                emittedRows.push_back (std::move (row));
            }
        }

        void emit (const LanguageCallbacks& callbacks) const
        {
            if (callbacks.addConfigRow != nullptr)
            {
                for (const auto& row : emittedRows)
                {
                    std::vector<const char*> pointers;
                    pointers.reserve (row.size());

                    for (const auto& value : row)
                        pointers.push_back (value.c_str());

                    callbacks.addConfigRow (callbacks.context, pointers.data(), static_cast<int> (pointers.size()));
                }
            }
        }
    };

    static bool hasColumn (const std::vector<std::string>& headers, std::string_view name)
    {
        for (const auto& header : headers)
            if (header.compare (name) == 0)
                return true;

        return false;
    }

    static bool hasRequiredColumns (const ConfigTableSpec& spec, const std::vector<std::string>& headers, const std::string& location, UnitsConfigState& state, const LanguageCallbacks& callbacks)
    {
        bool isValid { true };

        for (const char* name : spec.requiredColumns)
        {
            if (not hasColumn (headers, name))
            {
                state.addError (callbacks, location, std::string { name } + ToolchainWord::messageSeparator + ToolchainWord::patternColumnNotDeclared);
                isValid = false;
            }
        }

        return isValid;
    }

    static void addValidatedConfigRow (const ConfigTableSpec& spec, const std::map<std::string, ConfigField>& fields, const std::string& baseDirectory, UnitsConfigState& state, const LanguageCallbacks& callbacks)
    {
        const auto getField = [&fields] (std::string_view name) -> ConfigField
        {
            if (const auto found { fields.find (std::string { name }) }; found != fields.end())
            {
                const auto& [fieldKey, fieldValue] { *found };
                [[maybe_unused]] const auto& unusedKey { fieldKey };
                return fieldValue;
            }

            return {};
        };

        if (spec.kind == ConfigTableKind::moduleDeclarations)
        {
            const auto begin { getField (ToolchainWord::beginColumn) };
            const auto end { getField (ToolchainWord::endColumn) };
            const auto available { getField (ToolchainWord::availableColumn) };
            const auto define { getField (ToolchainWord::defineColumn) };

            if (begin.value.empty())
                state.addError (callbacks, begin.location, ToolchainWord::patternValueEmpty);
            else if (end.value.empty())
                state.addError (callbacks, end.location, ToolchainWord::patternValueEmpty);
            else
                state.addRow ({ spec.command, begin.value, end.value, available.value, define.value });
        }
        else if (spec.kind == ConfigTableKind::modulePaths)
        {
            const auto prefix { getField (ToolchainWord::prefixColumn) };
            const auto path { getField (ToolchainWord::pathColumn) };

            if (prefix.value.empty())
                state.addError (callbacks, prefix.location, ToolchainWord::patternValueEmpty);
            else if (path.value.empty())
                state.addError (callbacks, path.location, ToolchainWord::patternValueEmpty);
            else
                state.addRow ({ spec.command, prefix.value, getConfigPath (path.value, baseDirectory) });
        }
        else if (spec.kind == ConfigTableKind::platformMacros)
        {
            const auto name { getField (ToolchainWord::nameColumn) };
            const auto platform { getField (ToolchainWord::platformColumn) };

            if (name.value.empty())
                state.addError (callbacks, name.location, ToolchainWord::patternValueEmpty);
            else if (platform.value.empty())
                state.addError (callbacks, platform.location, ToolchainWord::patternValueEmpty);
            else if (not isValidConfigPlatform (platform.value))
                state.addError (callbacks, platform.location, std::string { ToolchainWord::unknownPlatform } + ToolchainWord::messageSeparator + platform.value);
            else
                state.addRow ({ spec.command, name.value, platform.value });
        }
        else
        {
            const auto entry { getField (ToolchainWord::valueColumn) };

            if (entry.value.empty())
                state.addError (callbacks, entry.location, ToolchainWord::patternValueEmpty);
            else
                state.addRow ({ spec.command, entry.value });
        }
    }

    static std::string expandConfigAlias (std::string_view value, const std::map<std::string, std::string>& aliases, const std::string& location, UnitsConfigState& state, const LanguageCallbacks& callbacks)
    {
        if (not value.empty() and value.front() == '@')
        {
            if (const auto found { aliases.find (std::string { value.substr (1) }) }; found != aliases.end())
            {
                const auto& [aliasName, aliasValue] { *found };
                [[maybe_unused]] const auto& unusedName { aliasName };
                return aliasValue;
            }

            state.addError (callbacks, location, ToolchainWord::unknownIndexAlias);
            return {};
        }

        return std::string { value };
    }

    static std::map<std::string, std::string> getIndexAliases (const ling::MarkdownDocument& document)
    {
        std::map<std::string, std::string> aliases;

        for (int tableIndex { 0 }; tableIndex < document.getNumTables(); ++tableIndex)
        {
            if (document.getTableId (tableIndex).compare (ToolchainWord::indexSection) == 0)
            {
                for (int rowIndex { 0 }; rowIndex < document.getNumRows (tableIndex); ++rowIndex)
                {
                    const auto aliasCell { document.getCellValue (tableIndex, rowIndex, ToolchainWord::aliasColumn) };
                    const auto symbolCell { document.getCellValue (tableIndex, rowIndex, ToolchainWord::symbolColumn) };
                    const auto name { not aliasCell.empty() ? aliasCell : document.getCellValue (tableIndex, rowIndex, ToolchainWord::nameColumn) };
                    const auto value { not aliasCell.empty() ? symbolCell : document.getCellValue (tableIndex, rowIndex, ToolchainWord::valueColumn) };

                    if (not name.empty())
                        aliases.insert_or_assign (name, value);
                }
            }
        }

        return aliases;
    }

    static void loadCLangConfigFile (const std::filesystem::path& filePath, UnitsConfigState& state, const LanguageCallbacks& callbacks)
    {
        if (std::filesystem::is_regular_file (filePath))
        {
            const std::string text { ling::File (filePath.string().c_str()).loadFileAsString() };
            const auto document { ling::MarkdownDocument::parse (text, filePath.string()) };

            if (document.isValid())
            {
                const auto aliases { getIndexAliases (document) };
                const std::string homeDirectory { getUserHomeDirectory() };

                for (int tableIndex { 0 }; tableIndex < document.getNumTables(); ++tableIndex)
                {
                    const auto& spec { getConfigTableSpec (document.getTableId (tableIndex)) };

                    if (spec.kind != ConfigTableKind::none)
                    {
                        std::vector<std::string> headers;

                        for (int columnIndex { 0 }; columnIndex < document.getNumHeaders (tableIndex); ++columnIndex)
                            headers.push_back (document.getHeader (tableIndex, columnIndex));

                        if (hasRequiredColumns (spec, headers, document.getHeaderLocation (tableIndex), state, callbacks))
                        {
                            for (int rowIndex { 0 }; rowIndex < document.getNumRows (tableIndex); ++rowIndex)
                            {
                                std::map<std::string, ConfigField> fields;

                                for (const char* columnName : spec.requiredColumns)
                                {
                                    const auto location { document.getCellLocation (tableIndex, rowIndex, columnName) };
                                    const auto rawValue { document.getCellValue (tableIndex, rowIndex, columnName) };
                                    fields.insert_or_assign (std::string { columnName }, ConfigField { location, expandConfigAlias (rawValue, aliases, location, state, callbacks) });
                                }

                                addValidatedConfigRow (spec, fields, homeDirectory, state, callbacks);
                            }
                        }
                    }
                }
            }
        }
    }

    static void loadModulesManifestFile (const std::filesystem::path& filePath, UnitsConfigState& state)
    {
        if (std::filesystem::is_regular_file (filePath))
        {
            const std::string text { ling::File (filePath.string().c_str()).loadFileAsString() };
            const auto document { ling::MarkdownDocument::parse (text, filePath.string()) };

            if (document.isValid())
            {
                std::string macroPrefix;
                std::string regionBegin;
                std::string regionEnd;

                for (int tableIndex { 0 }; tableIndex < document.getNumTables(); ++tableIndex)
                {
                    const auto tableId { document.getTableId (tableIndex) };

                    if (tableId.compare (ToolchainWord::identitySection) == 0)
                    {
                        for (int rowIndex { 0 }; rowIndex < document.getNumRows (tableIndex); ++rowIndex)
                        {
                            const auto keyCell { document.getCellValue (tableIndex, rowIndex, ToolchainWord::keyColumn) };
                            const auto valueCell { document.getCellValue (tableIndex, rowIndex, ToolchainWord::valueColumn) };
                            const auto directCell { document.getCellValue (tableIndex, rowIndex, ToolchainWord::macroPrefixColumn) };

                            if (keyCell.compare (ToolchainWord::macroPrefixColumn) == 0 and not valueCell.empty())
                                macroPrefix = valueCell;
                            else if (not directCell.empty())
                                macroPrefix = directCell;
                        }
                    }
                    else if (tableId.compare (ToolchainWord::regionSection) == 0)
                    {
                        for (int rowIndex { 0 }; rowIndex < document.getNumRows (tableIndex); ++rowIndex)
                        {
                            const auto beginCandidate { document.getCellValue (tableIndex, rowIndex, ToolchainWord::beginColumn) };
                            const auto endCandidate { document.getCellValue (tableIndex, rowIndex, ToolchainWord::endColumn) };

                            if ((regionBegin.empty() or beginCandidate.find (ToolchainWord::moduleDeclarationSuffix) != std::string::npos)
                                and not beginCandidate.empty() and not endCandidate.empty())
                            {
                                regionBegin = beginCandidate;
                                regionEnd = endCandidate;
                            }
                        }
                    }
                }

                if (not macroPrefix.empty())
                {
                    const std::string begin { regionBegin.empty() ? std::string { ToolchainWord::moduleDeclarationBeginPrefix } + macroPrefix + ToolchainWord::moduleDeclarationSuffix : regionBegin };
                    const std::string end { regionEnd.empty() ? std::string { ToolchainWord::moduleDeclarationEndPrefix } + macroPrefix + ToolchainWord::moduleDeclarationSuffix : regionEnd };
                    const std::string available { macroPrefix + ToolchainWord::moduleAvailableSuffix };
                    state.addRow ({ ToolchainWord::moduleDeclarationsCommand, begin, end, available, std::string {} });
                }
            }
        }
    }

    static void loadManifestConfigRows (const char* const* configArguments, const int* configCounts, int configRowCount, const char* directory, UnitsConfigState& state, const LanguageCallbacks& callbacks)
    {
        static constexpr int descriptorHeaderStartIndex { 3 };
        static constexpr int descriptorMinCount { 3 };
        static constexpr int descriptorFieldStartIndex { 2 };
        static constexpr int descriptorFieldStride { 3 };

        const std::string projectDirectory { directory != nullptr ? std::string { directory } : std::string {} };
        std::set<std::string> invalidTables;

        applyToRows (configArguments, configCounts, configRowCount, [&projectDirectory, &invalidTables, &state, &callbacks] (const char* const* row, int argumentCount)
        {
            if (argumentCount >= descriptorMinCount)
            {
                const std::vector<const char*> args { row, row + static_cast<std::size_t> (argumentCount) };
                const std::string_view tableName { args.at (0) };
                const std::string_view marker { args.at (1) };
                const auto& spec { getConfigTableSpec (tableName) };

                if (spec.kind != ConfigTableKind::none)
                {
                    if (marker.compare (ToolchainWord::headerMarker) == 0)
                    {
                        std::vector<std::string> headers;

                        for (int index { descriptorHeaderStartIndex }; index < argumentCount; ++index)
                            headers.emplace_back (args.at (static_cast<std::size_t> (index)));

                        if (not hasRequiredColumns (spec, headers, args.at (2), state, callbacks))
                            invalidTables.insert (std::string { tableName });
                    }
                    else if (marker.compare (ToolchainWord::rowMarker) == 0 and invalidTables.find (std::string { tableName }) == invalidTables.end())
                    {
                        std::map<std::string, ConfigField> fields;

                        for (int index { descriptorFieldStartIndex }; index + 2 < argumentCount; index += descriptorFieldStride)
                            fields.insert_or_assign (std::string { args.at (static_cast<std::size_t> (index)) }, ConfigField { args.at (static_cast<std::size_t> (index + 1)), args.at (static_cast<std::size_t> (index + 2)) });

                        addValidatedConfigRow (spec, fields, projectDirectory, state, callbacks);
                    }
                }
            }
        });
    }

    static bool isToolchainLaneCommand (std::string_view command)
    {
        return command.compare (ToolchainWord::compilerManifestCommand) == 0
               or command.compare (ToolchainWord::dependencyCommand) == 0;
    }

    struct LaneSelection
    {
        std::set<std::string> laneSet;
        std::string firstLane;
        std::string selectedLane;
        bool hasToolchainRows { false };
        bool hasNewestLog { false };
        std::filesystem::file_time_type newestLogTime {};
    };

    static LaneSelection collectLaneSelection (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, UnitsConfigState& configState, const LanguageCallbacks& callbacks)
    {
        static constexpr int laneMinArgumentCount { 2 };
        LaneSelection selection;

        applyToRows (arguments, argumentCounts, rowCount, [&directory, &configState, &selection, &callbacks] (const char* const* row, int argumentCount)
        {
            if (argumentCount >= laneMinArgumentCount)
            {
                const std::vector<const char*> args { row, row + static_cast<std::size_t> (argumentCount) };
                const std::string_view lane { args.at (0) };
                const std::string_view command { args.at (1) };

                if (isToolchainLaneCommand (command))
                {
                    if (not selection.hasToolchainRows)
                        selection.firstLane = std::string { lane };

                    selection.hasToolchainRows = true;
                    selection.laneSet.insert (std::string { lane });

                    if (command.compare (ToolchainWord::compilerManifestCommand) == 0)
                    {
                        static constexpr std::string_view flagScriptMode { "-P" };
                        const auto buildFlag { getFlagValue (row + laneMinArgumentCount, row + argumentCount, ToolchainWord::flagBuildDirectory) };

                        if (buildFlag.empty())
                        {
                            if (getFlagValue (row + laneMinArgumentCount, row + argumentCount, flagScriptMode).empty())
                                configState.addError (callbacks, std::string {}, ToolchainWord::toolchainBuildDirectoryMissing);
                        }
                        else
                        {
                            const auto buildDirectory { getNormalPath ((std::filesystem::path { directory } / std::string { buildFlag }).string()) };
                            const auto compilerManifest { getNormalPath ((std::filesystem::path { buildDirectory } / ToolchainWord::compilerManifest).string()) };
                            const auto dependencyRecord { getNormalPath ((std::filesystem::path { buildDirectory } / ToolchainWord::dependencyRecord).string()) };
                            const auto buildLog { getNormalPath ((std::filesystem::path { buildDirectory } / ToolchainWord::buildLog).string()) };

                            callbacks.addBuildFile (callbacks.context, compilerManifest.c_str());
                            callbacks.addBuildFile (callbacks.context, dependencyRecord.c_str());
                            callbacks.addBuildFile (callbacks.context, buildLog.c_str());

                            if (std::filesystem::exists (compilerManifest) and std::filesystem::exists (buildLog))
                            {
                                std::error_code timeError;
                                const auto logTime { std::filesystem::last_write_time (buildLog, timeError) };

                                if (not timeError and (not selection.hasNewestLog or logTime > selection.newestLogTime))
                                {
                                    selection.hasNewestLog = true;
                                    selection.newestLogTime = logTime;
                                    selection.selectedLane = std::string { lane };
                                }
                            }
                        }
                    }
                    else if (getFlagValue (row + laneMinArgumentCount, row + argumentCount, ToolchainWord::flagDependencyDirectory).empty())
                    {
                        configState.addError (callbacks, std::string {}, ToolchainWord::toolchainBuildDirectoryMissing);
                    }
                }
            }
        });

        return selection;
    }

    static bool selectLane (LaneSelection& selection, const char* toolchainArgument, const LanguageCallbacks& callbacks)
    {
        if (selection.hasToolchainRows)
        {
            const std::string_view requestedLane { toolchainArgument != nullptr ? toolchainArgument : "" };

            if (not requestedLane.empty())
            {
                if (selection.laneSet.find (std::string { requestedLane }) == selection.laneSet.end())
                {
                    callbacks.addMessage (callbacks.context, (std::string { requestedLane } + ToolchainWord::messageSeparator + ToolchainWord::toolchainArgumentNotDeclared).c_str());
                    return false;
                }

                selection.selectedLane = std::string { requestedLane };
            }
            else if (not selection.hasNewestLog)
            {
                if (selection.laneSet.find (ToolchainWord::debugLane) != selection.laneSet.end())
                    selection.selectedLane = std::string { ToolchainWord::debugLane };
                else if (selection.laneSet.find (std::string {}) != selection.laneSet.end())
                    selection.selectedLane.clear();
                else
                    selection.selectedLane = selection.firstLane;
            }
        }

        return true;
    }

    static bool collectSelectedLaneRows (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const std::string& selectedLane, std::vector<const char*>& selectedPointers, std::vector<int>& selectedCounts, const LanguageCallbacks& callbacks)
    {
        static constexpr int laneMinArgumentCount { 2 };
        bool hasBuildError { false };

        applyToRows (arguments, argumentCounts, rowCount, [&directory, &selectedLane, &selectedPointers, &selectedCounts, &hasBuildError, &callbacks] (const char* const* row, int argumentCount)
        {
            if (argumentCount >= laneMinArgumentCount)
            {
                const std::vector<const char*> args { row, row + static_cast<std::size_t> (argumentCount) };
                const std::string_view lane { args.at (0) };
                const std::string_view command { args.at (1) };

                if (isToolchainLaneCommand (command) and lane.compare (selectedLane) == 0)
                {
                    for (int index { 1 }; index < argumentCount; ++index)
                        selectedPointers.push_back (args.at (static_cast<std::size_t> (index)));

                    selectedCounts.push_back (argumentCount - 1);

                    if (command.compare (ToolchainWord::compilerManifestCommand) == 0)
                    {
                        const auto buildFlag { getFlagValue (row + laneMinArgumentCount, row + argumentCount, ToolchainWord::flagBuildDirectory) };

                        if (not buildFlag.empty())
                        {
                            const auto compilerManifest { getNormalPath ((std::filesystem::path { directory } / std::string { buildFlag } / ToolchainWord::compilerManifest).string()) };

                            if (not std::filesystem::exists (compilerManifest))
                            {
                                hasBuildError = true;
                                callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestNotFound);
                            }
                            else if (not ling::JsonDocument::isValidArray (ling::File (compilerManifest.c_str()).loadFileAsString()))
                            {
                                hasBuildError = true;
                                callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestInvalid);
                            }
                        }
                    }
                    else
                    {
                        const auto dependencyFlag { getFlagValue (row + laneMinArgumentCount, row + argumentCount, ToolchainWord::flagDependencyDirectory) };

                        if (not dependencyFlag.empty())
                        {
                            const auto dependencyRecord { getNormalPath ((std::filesystem::path { directory } / std::string { dependencyFlag } / ToolchainWord::dependencyRecord).string()) };

                            if (not std::filesystem::exists (dependencyRecord))
                            {
                                hasBuildError = true;
                                callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestNotFound);
                            }
                        }
                    }
                }
            }
        });

        return not hasBuildError;
    }

    static int addUnits (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory, const char* cacheDirectory, const char* toolchainArgument, const char* configDirectory, const char* const* roots, int rootCount, const char* const* configArguments, const int* configCounts, int configRowCount, const LanguageCallbacks& callbacks)
    {
        UnitsConfigState configState;
        auto selection { collectLaneSelection (arguments, argumentCounts, rowCount, directory, configState, callbacks) };

        if (configDirectory != nullptr and *configDirectory != '\0')
        {
            const auto cLangConfigPath { std::filesystem::path { configDirectory } / ToolchainWord::cLangConfig };
            callbacks.addBuildFile (callbacks.context, getNormalPath (cLangConfigPath.string()).c_str());
            loadCLangConfigFile (cLangConfigPath, configState, callbacks);
        }

        for (int rootIndex { 0 }; rootIndex < rootCount; ++rootIndex)
        {
            const char* rootPath { roots[rootIndex] };

            if (rootPath != nullptr and *rootPath != '\0')
            {
                const auto modulesManifestPath { std::filesystem::path { rootPath } / ToolchainWord::modulesManifest };
                callbacks.addBuildFile (callbacks.context, getNormalPath (modulesManifestPath.string()).c_str());
                loadModulesManifestFile (modulesManifestPath, configState);
            }
        }

        loadManifestConfigRows (configArguments, configCounts, configRowCount, directory, configState, callbacks);

        if (configState.hasError)
            return indexFailure;

        configState.emit (callbacks);

        if (not selectLane (selection, toolchainArgument, callbacks))
            return indexFailure;

        std::vector<const char*> selectedPointers;
        std::vector<int> selectedCounts;

        if (not collectSelectedLaneRows (arguments, argumentCounts, rowCount, directory, selection.selectedLane, selectedPointers, selectedCounts, callbacks))
            return indexFailure;

        const auto selectedRowCount { static_cast<int> (selectedCounts.size()) };
        auto sdkOutput { std::async (std::launch::async, [directory] () -> std::optional<std::string>
        {
            if (getSdkCommands().contains (currentPlatform))
                return getCommandOutput (static_cast<const char*> (getSdkCommands().getAddress (currentPlatform)), directory);

            return std::nullopt;
        }) };
        const auto installDirectory { getInstallDirectory (selectedPointers.data(), selectedCounts.data(), selectedRowCount, directory) };
        const auto library { installDirectory.empty() or not getLibraryPaths().contains (currentPlatform) ? std::shared_ptr<const LibClang> {} : getOrCreateLibClang ((std::filesystem::path { installDirectory } / static_cast<const char*> (getLibraryPaths().getAddress (currentPlatform))).string()) };

        if (library != nullptr and library->isLoaded())
        {
            const auto& libclang { *library };
            const std::string sdkPath { sdkOutput.get().value_or (std::string {}) };
            ling::Texts texts;
            ling::Words unitRows;
            ling::WordLists unitArguments;
            ling::TextMap paths;
            ling::TextMap outputs;
            ling::WordLists dependencies;
            ling::WordLists prerequisites;

            applyToRows (selectedPointers.data(), selectedCounts.data(), selectedRowCount, [&texts, &unitRows, &unitArguments, &paths, &libclang, &installDirectory, &sdkPath, &configState, directory, &callbacks] (const char* const* row, int argumentCount) { addUnitCommands (texts, unitRows, unitArguments, paths, libclang, installDirectory, sdkPath, configState.ignoredUnits, row, argumentCount, directory, callbacks); });
            addOutputs (texts, unitRows, outputs);
            applyToRows (selectedPointers.data(), selectedCounts.data(), selectedRowCount, [directory, &texts, &unitRows, &outputs, &dependencies, &callbacks] (const char* const* row, int argumentCount)
            {
                if (std::string_view (row[0]).compare (ToolchainWord::dependencyCommand) == 0)
                    addDependencies (row, argumentCount, directory, texts, unitRows, outputs, dependencies, callbacks);
            });
            addPrerequisites (texts, unitRows, unitArguments, outputs, cacheDirectory, prerequisites);
            addUnitRows (texts, unitRows, unitArguments, dependencies, prerequisites, callbacks);

            if (selectedRowCount == 0)
                addModuleUnits (installDirectory, sdkPath, cacheDirectory, directory, configState.moduleDeclarations, configState.modulePaths, configState.ignoredUnits, callbacks);
            return 0;
        }

        callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestNotFound);
        return indexFailure;
    }

private:

    static constexpr int invalidPosition { -1 };
    static constexpr int indexFailure { 1 };
    static constexpr int crashFailure { 2 };
    static constexpr int argumentsFailure { 3 };
    static constexpr int readFailure { 4 };
    static constexpr int unitFailure { 5 };
    static constexpr int sessionFailure { 6 };
    static constexpr int saveFailure { 8 };
    static constexpr int quoteLength { 1 };
    static constexpr int qualifierLength { 3 };
    static constexpr int accessSpecifierLength { 2 };
    static constexpr int elementStride { 3 };
    static constexpr int unitStride { 2 };
    static constexpr int includeDirectiveStride { 2 };
    static constexpr int cursorStride { 4 };
    static constexpr int macroStride { 2 };
    static constexpr int headerStride { 3 };
    static constexpr int recordStride { 6 };
    static constexpr int hoverPositionStride { 5 };
    static constexpr int definitionStride { 3 };
    static constexpr int completionStride { 5 };
    static constexpr int completionPrivateFlag { 2 };
    static constexpr int declarationFileStride { 2 };
    static constexpr unsigned translationUnitOptions { static_cast<unsigned> (TranslationUnitFlags::detailedPreprocessingRecord) };
    static constexpr unsigned precompiledOptions { static_cast<unsigned> (TranslationUnitFlags::incomplete) | static_cast<unsigned> (TranslationUnitFlags::forSerialization) };
    static constexpr unsigned contextOptions { translationUnitOptions | static_cast<unsigned> (TranslationUnitFlags::incomplete) | static_cast<unsigned> (TranslationUnitFlags::keepGoing) };

    static bool isPunctuation (std::string_view source, const Token& token, int byte)
    {
        return token.type == map::SyntaxTokenType::punctuation
               and static_cast<int> (source.at (token.start)) == byte;
    }

    static bool isKeyword (const Token& token, int key)
    {
        return token.type == map::SyntaxTokenType::keyword and token.key == key;
    }

    static bool isSameName (std::string_view source, const Token& name, const Token& otherName)
    {
        return source.substr (name.start, name.end - name.start)
                   .compare (source.substr (otherName.start, otherName.end - otherName.start))
               == 0;
    }

    static bool isMemberAccess (std::string_view source, const ling::Tokens& tokens, int namePosition)
    {
        return (namePosition >= 1 and isPunctuation (source, tokens.at (namePosition - 1), Chars::dot))
               or (namePosition >= 2 and isPunctuation (source, tokens.at (namePosition - 1), Chars::greaterThan)
                   and isPunctuation (source, tokens.at (namePosition - 2), Chars::dash));
    }

    static bool isLocalReference (const CLanguageDocument& document, int reference)
    {
        const auto type { getElementType (document, reference) };

        return (type == map::SyntaxTokenType::reference or type == map::SyntaxTokenType::call or type == map::SyntaxTokenType::base)
               and ling::HalfWords::unpackSecond (document.elements.at (reference * elementStride + 1)) == 1
               and document.elements.at (reference * elementStride + 2) == 0;
    }

    static int getElementType (const CLanguageDocument& document, int element)
    {
        return ling::HalfWords::unpackSecond (document.elements.at (element * elementStride));
    }

    static const Token& getLastNameToken (const CLanguageDocument& document, int element)
    {
        const auto name { document.elements.at (element * elementStride + 1) };
        return document.nameTokens.at (ling::HalfWords::unpackFirst (name) + ling::HalfWords::unpackSecond (name) - 1);
    }

    static bool isSingleColon (std::string_view source, const ling::Tokens& tokens, int index, int start, int end)
    {
        return isPunctuation (source, tokens.at (index), Chars::colon)
               and not (index > start and isPunctuation (source, tokens.at (index - 1), Chars::colon))
               and not (index + 1 < end and isPunctuation (source, tokens.at (index + 1), Chars::colon));
    }

    static bool isFunctionScope (const CLanguageDocument& document, int scope)
    {
        return getScopeType (document, scope) == map::SyntaxTokenType::function;
    }

    static int getTypeScope (int type)
    {
        static const ling::LookupTable scopeTypes {
            {
                { map::SyntaxTokenType::namespaceToken, map::SyntaxTokenType::namespaceToken },
                { map::SyntaxTokenType::classToken,     map::SyntaxTokenType::classToken },
                { map::SyntaxTokenType::structToken,    map::SyntaxTokenType::classToken },
                { map::SyntaxTokenType::function,       map::SyntaxTokenType::function },
                { map::SyntaxTokenType::instanceMethod, map::SyntaxTokenType::function },
                { map::SyntaxTokenType::staticMethod,   map::SyntaxTokenType::function },
                { map::SyntaxTokenType::constructor,    map::SyntaxTokenType::function },
                { map::SyntaxTokenType::destructor,     map::SyntaxTokenType::function },
            }
        };

        return scopeTypes[type];
    }

    static int getScopeType (const CLanguageDocument& document, int scope)
    {
        return getTypeScope (getElementType (document, scope));
    }

    static int getEntityType (int type)
    {
        static const ling::LookupTable entityTypes {
            {
                { static_cast<int> (IndexEntityType::unexposed),             map::SyntaxTokenType::identifier },
                { static_cast<int> (IndexEntityType::typeDefinition),        map::SyntaxTokenType::classToken },
                { static_cast<int> (IndexEntityType::function),              map::SyntaxTokenType::function },
                { static_cast<int> (IndexEntityType::variable),              map::SyntaxTokenType::variable },
                { static_cast<int> (IndexEntityType::field),                 map::SyntaxTokenType::field },
                { static_cast<int> (IndexEntityType::enumerationConstant),   map::SyntaxTokenType::enumConstant },
                { static_cast<int> (IndexEntityType::enumeration),           map::SyntaxTokenType::enumToken },
                { static_cast<int> (IndexEntityType::structure),             map::SyntaxTokenType::structToken },
                { static_cast<int> (IndexEntityType::entityUnion),           map::SyntaxTokenType::structToken },
                { static_cast<int> (IndexEntityType::cxxClass),              map::SyntaxTokenType::classToken },
                { static_cast<int> (IndexEntityType::cxxNamespace),          map::SyntaxTokenType::namespaceToken },
                { static_cast<int> (IndexEntityType::cxxNamespaceAlias),     map::SyntaxTokenType::namespaceToken },
                { static_cast<int> (IndexEntityType::cxxStaticVariable),     map::SyntaxTokenType::staticVariable },
                { static_cast<int> (IndexEntityType::cxxStaticMethod),       map::SyntaxTokenType::staticMethod },
                { static_cast<int> (IndexEntityType::cxxInstanceMethod),     map::SyntaxTokenType::instanceMethod },
                { static_cast<int> (IndexEntityType::cxxConstructor),        map::SyntaxTokenType::constructor },
                { static_cast<int> (IndexEntityType::cxxDestructor),         map::SyntaxTokenType::destructor },
                { static_cast<int> (IndexEntityType::cxxConversionFunction), map::SyntaxTokenType::instanceMethod },
                { static_cast<int> (IndexEntityType::cxxTypeAlias),          map::SyntaxTokenType::classToken },
                { static_cast<int> (IndexEntityType::cxxConcept),            map::SyntaxTokenType::classToken },
            }
        };

        return entityTypes[type];
    }

    static int getDepthChange (std::string_view source, const Token& token)
    {
        static const ling::LookupTable depthChanges {
            {
                { Chars::nullCharacter, 0 },
                { Chars::openParen,     1 },
                { Chars::openBracket,   1 },
                { Chars::openBrace,     1 },
                { Chars::closeParen,    -1 },
                { Chars::closeBracket,  -1 },
                { Chars::closeBrace,    -1 },
            }
        };

        return token.type == map::SyntaxTokenType::punctuation ? depthChanges[source.at (token.start)] : 0;
    }

    static int getPreludeEnd (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        int depth { 0 };

        for (int index { position }; index < end; ++index)
        {
            const auto& token { tokens.at (index) };

            if (depth == 0 and (isPunctuation (source, token, Chars::semicolon) or isPunctuation (source, token, Chars::openBrace)))
                return index;

            depth = std::max (0, depth + getDepthChange (source, token));
        }

        return end;
    }

    static int getBlockEnd (std::string_view source, const ling::Tokens& tokens, int blockStart, int end)
    {
        int depth { 0 };

        for (int index { blockStart }; index < end; ++index)
        {
            depth += getDepthChange (source, tokens.at (index));

            if (depth == 0)
                return index;
        }

        return end;
    }

    static int getBlockClose (std::string_view source, const ling::Tokens& tokens, int open, int end)
    {
        const auto blockEnd { getBlockEnd (source, tokens, open, end) };

        return (open < end and isPunctuation (source, tokens.at (open), Chars::openBrace) and blockEnd < end) ? blockEnd : invalidPosition;
    }

    static int getBaseStart (std::string_view source, const ling::Tokens& tokens, int start, int end)
    {
        for (int index { start }; index < end; ++index)
            if (isSingleColon (source, tokens, index, start, end))
                return index;

        return end;
    }

    static int getCandidateEnd (std::string_view source, const ling::Tokens& tokens, int start, int end)
    {
        int depth { 0 };

        for (int index { start }; index < end; ++index)
        {
            if (depth == 0 and (isPunctuation (source, tokens.at (index), Chars::semicolon) or isSingleColon (source, tokens, index, start, end)))
                return index;

            depth += getDepthChange (source, tokens.at (index));
        }

        return end;
    }

    static int getListItemEnd (std::string_view source, const ling::Tokens& tokens, int start, int end)
    {
        int depth { 0 };

        for (int index { start }; index < end; ++index)
        {
            if (depth == 0 and isPunctuation (source, tokens.at (index), Chars::comma))
                return index;

            depth += getDepthChange (source, tokens.at (index));
        }

        return end;
    }

    static int getNextPosition (int position, int end)
    {
        return std::min (position + 1, end);
    }

    static int getStatementEnd (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        int statementEnd { getPreludeEnd (source, tokens, position, end) };

        while (statementEnd < end and isPunctuation (source, tokens.at (statementEnd), Chars::openBrace))
            statementEnd = getPreludeEnd (source, tokens, getBlockEnd (source, tokens, statementEnd, end) + 1, end);

        return getNextPosition (statementEnd, end);
    }

    static int getBodyEnd (std::string_view source, const ling::Tokens& tokens, int bodyStart, int end)
    {
        return bodyStart < end and isPunctuation (source, tokens.at (bodyStart), Chars::openBrace)
               ? getNextPosition (getBlockEnd (source, tokens, bodyStart, end), end)
               : getUnbracedBodyEnd (source, tokens, bodyStart, end);
    }

    static int getUnbracedBodyEnd (std::string_view source, const ling::Tokens& tokens, int bodyStart, int end)
    {
        using BodyEnd = int (*) (std::string_view, const ling::Tokens&, int, int);

        static const ling::AddressTable bodyEnds {
            {
                { 0, reinterpret_cast<const void*> (static_cast<BodyEnd> (getStatementEnd)) },
                { map::CppKeyword::tokenIf, reinterpret_cast<const void*> (static_cast<BodyEnd> (getConditionalEnd)) },
                { map::CppKeyword::tokenDo, reinterpret_cast<const void*> (static_cast<BodyEnd> (getDoLoopEnd)) },
                { map::CppKeyword::tokenFor, reinterpret_cast<const void*> (static_cast<BodyEnd> (getControlEnd)) },
                { map::CppKeyword::tokenWhile, reinterpret_cast<const void*> (static_cast<BodyEnd> (getControlEnd)) },
                { map::CppKeyword::tokenSwitch, reinterpret_cast<const void*> (static_cast<BodyEnd> (getControlEnd)) },
            }
        };

        return bodyStart < end and tokens.at (bodyStart).type == map::SyntaxTokenType::keyword
               ? reinterpret_cast<BodyEnd> (reinterpret_cast<std::uintptr_t> (bodyEnds[tokens.at (bodyStart).key])) (source, tokens, bodyStart, end)
               : getStatementEnd (source, tokens, bodyStart, end);
    }

    static int getDoLoopEnd (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        return getStatementEnd (source, tokens, getBodyEnd (source, tokens, position + 1, end), end);
    }

    static int getControlEnd (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        return getBodyEnd (source, tokens, getControlBodyStart (source, tokens, position, end), end);
    }

    static int getTemplateOpen (std::string_view source, const ling::Tokens& tokens, int start, int close)
    {
        assert (isPunctuation (source, tokens.at (close), Chars::greaterThan));

        int depth { 0 };

        for (int index { close }; index >= start; --index)
        {
            if (isPunctuation (source, tokens.at (index), Chars::greaterThan)) ++depth;
            if (isPunctuation (source, tokens.at (index), Chars::lessThan)) --depth;
            if (depth == 0) return index;
        }

        return invalidPosition;
    }

    static int getStatementStart (std::string_view source, const ling::Tokens& tokens, int candidateStart)
    {
        if (candidateStart > 0 and isPunctuation (source, tokens.at (candidateStart - 1), Chars::greaterThan))
        {
            const auto open { getTemplateOpen (source, tokens, 0, candidateStart - 1) };

            if (open > 0 and isKeyword (tokens.at (open - 1), map::CppKeyword::tokenTemplate))
                return getStatementStart (source, tokens, open - 1);
        }

        return candidateStart;
    }

    static int getLastIdentifierPosition (std::string_view source, const ling::Tokens& tokens, int start, int end)
    {
        for (int index { end - 1 }; index >= start; --index)
        {
            if (tokens.at (index).type == map::SyntaxTokenType::identifier) return index;

            if (isPunctuation (source, tokens.at (index), Chars::greaterThan))
                if (const auto open { getTemplateOpen (source, tokens, start, index) }; open != invalidPosition)
                    index = open;
        }

        return invalidPosition;
    }

    static void addStatements (CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int end)
    {
        const auto source { document.source };
        const auto& statementConstruction { getStatementConstruction() };
        const auto& punctuationConstruction { getPunctuationConstruction() };
        int position { start };

        while (position < end)
        {
            const auto& token { tokens.at (position) };
            const bool isKeywordToken { token.type == map::SyntaxTokenType::keyword };
            const bool isPunctuationToken { token.type == map::SyntaxTokenType::punctuation };
            const int key { isKeywordToken ? token.key
                            : isPunctuationToken ? static_cast<int> (source.at (token.start))
                            : token.type };

            position = isKeywordToken ? reinterpret_cast<Construction> (reinterpret_cast<std::uintptr_t> (statementConstruction[key])) (key, document, scope, tokens, position, end)
                       : isPunctuationToken ? reinterpret_cast<Construction> (reinterpret_cast<std::uintptr_t> (punctuationConstruction[key])) (key, document, scope, tokens, position, end)
                       : addDeclaration (key, document, scope, tokens, position, end);
        }
    }

    static int skipStatement (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto statementEnd { getStatementEnd (document.source, tokens, position, end) };

        addReferences (document, scope, tokens, position, statementEnd, map::SyntaxTokenType::reference);
        return statementEnd;
    }

    static int skipTemplateParameters (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };

        if (position + 1 < end and isPunctuation (source, tokens.at (position + 1), Chars::lessThan))
        {
            int depth { 0 };

            for (int index { position + 1 }; index < end; ++index)
            {
                if (isPunctuation (source, tokens.at (index), Chars::lessThan)) ++depth;
                if (isPunctuation (source, tokens.at (index), Chars::greaterThan)) --depth;

                if (depth == 0)
                {
                    addReferences (document, scope, tokens, position + 1, index, map::SyntaxTokenType::reference);
                    return index + 1;
                }
            }

            addReferences (document, scope, tokens, position + 1, end, map::SyntaxTokenType::reference);
            return end;
        }

        return position + 1;
    }

    static int addBlock (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto blockEnd { getBlockEnd (document.source, tokens, position, end) };

        if (isFunctionScope (document, scope))
            addStatements (document, scope, tokens, position + 1, blockEnd);
        else
            addReferences (document, scope, tokens, position + 1, blockEnd, map::SyntaxTokenType::reference);

        return getNextPosition (blockEnd, end);
    }

    static int addExtern (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };

        const auto linkage { position + 1 };
        const auto blockStart { linkage + 1 };

        if (blockStart < end and tokens.at (linkage).type == map::SyntaxTokenType::string
            and isPunctuation (source, tokens.at (blockStart), Chars::openBrace))
        {
            const auto blockEnd { getBlockEnd (source, tokens, blockStart, end) };

            addStatements (document, scope, tokens, blockStart + 1, blockEnd);
            return getNextPosition (blockEnd, end);
        }

        return addDeclaration (key, document, scope, tokens, position, end);
    }

    static int addNamespace (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto preludeEnd { getPreludeEnd (source, tokens, position + 1, end) };

        if (preludeEnd < end and isPunctuation (source, tokens.at (preludeEnd), Chars::openBrace))
        {
            const auto blockEnd { getBlockEnd (source, tokens, preludeEnd, end) };
            const auto blockClose { getBlockClose (source, tokens, preludeEnd, end) };
            const auto constructEnd { getNextPosition (blockEnd, end) };
            auto namespaceScope { scope };

            for (int index { position + 1 }; index < preludeEnd; ++index)
            {
                if (tokens.at (index).type == map::SyntaxTokenType::identifier)
                {
                    namespaceScope = addElement (document, tokens, namespaceScope, addNameTokens (document, tokens, index, index), map::SyntaxTokenType::namespaceToken, position, constructEnd, preludeEnd, blockClose);
                    addComment (document, namespaceScope, tokens, position);
                }
            }

            addStatements (document, namespaceScope, tokens, preludeEnd + 1, blockEnd);
            return constructEnd;
        }

        return skipStatement (key, document, scope, tokens, position, end);
    }

    static int addClass (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto preludeEnd { getPreludeEnd (source, tokens, position + 1, end) };

        if (preludeEnd < end and isPunctuation (source, tokens.at (preludeEnd), Chars::openBrace))
        {
            const auto baseStart { getBaseStart (source, tokens, position + 1, preludeEnd) };
            const auto namePosition { getLastIdentifierPosition (source, tokens, position + 1, baseStart) };
            const auto blockEnd { getBlockEnd (source, tokens, preludeEnd, end) };
            const int classType { key == map::CppKeyword::tokenClass ? map::SyntaxTokenType::classToken : map::SyntaxTokenType::structToken };

            if (namePosition != invalidPosition)
            {
                const auto qualifierStart { getQualifierStart (source, tokens, position + 1, namePosition) };
                const auto classElement { addElement (document, tokens, scope, addNameTokens (document, tokens, qualifierStart, namePosition), classType, position, getNextPosition (blockEnd, end), preludeEnd, getBlockClose (source, tokens, preludeEnd, end)) };

                addComment (document, classElement, tokens, position);
                addReferences (document, classElement, tokens, position + 1, qualifierStart, map::SyntaxTokenType::reference);
                addQualifierReferences (document, classElement, tokens, qualifierStart, namePosition);
                addReferences (document, classElement, tokens, namePosition + 1, baseStart, map::SyntaxTokenType::reference);
                addReferences (document, classElement, tokens, baseStart, preludeEnd, map::SyntaxTokenType::base);
                addStatements (document, classElement, tokens, preludeEnd + 1, blockEnd);
            }
            else
            {
                addReferences (document, scope, tokens, baseStart, preludeEnd, map::SyntaxTokenType::base);
                addReferences (document, scope, tokens, preludeEnd + 1, blockEnd, map::SyntaxTokenType::reference);
            }

            return skipStatement (key, document, scope, tokens, blockEnd + 1, end);
        }

        return skipStatement (key, document, scope, tokens, position, end);
    }

    static int addEnum (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto preludeEnd { getPreludeEnd (source, tokens, position + 1, end) };

        if (preludeEnd < end and isPunctuation (source, tokens.at (preludeEnd), Chars::openBrace))
        {
            const auto& first { tokens.at (position + 1) };
            int nameIndex { position + 1 };

            if (isKeyword (first, map::CppKeyword::tokenClass) or isKeyword (first, map::CppKeyword::tokenStruct))
                ++nameIndex;

            const auto blockEnd { getBlockEnd (source, tokens, preludeEnd, end) };
            auto constantScope { scope };

            if (nameIndex < preludeEnd and tokens.at (nameIndex).type == map::SyntaxTokenType::identifier)
            {
                constantScope = addElement (document, tokens, scope, addNameTokens (document, tokens, nameIndex, nameIndex), map::SyntaxTokenType::enumToken, position, getNextPosition (blockEnd, end), preludeEnd, getBlockClose (source, tokens, preludeEnd, end));
                addComment (document, constantScope, tokens, position);
            }

            addReferences (document, constantScope, tokens, nameIndex + 1, preludeEnd, map::SyntaxTokenType::reference);
            addEnumConstants (document, constantScope, tokens, preludeEnd + 1, blockEnd);
            return skipStatement (key, document, scope, tokens, blockEnd + 1, end);
        }

        return skipStatement (key, document, scope, tokens, position, end);
    }

    static void addEnumConstants (CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int end)
    {
        const auto source { document.source };
        int depth { 0 };
        int referenceStart { start };

        for (int index { start }; index < end; ++index)
        {
            const auto& token { tokens.at (index) };

            if (depth == 0 and token.type == map::SyntaxTokenType::identifier
                and (index == start or isPunctuation (source, tokens.at (index - 1), Chars::comma)))
            {
                addReferences (document, scope, tokens, referenceStart, index, map::SyntaxTokenType::reference);
                addComment (document, addElement (document, tokens, scope, addNameTokens (document, tokens, index, index), map::SyntaxTokenType::enumConstant, index, getListItemEnd (source, tokens, index, end), invalidPosition, invalidPosition), tokens, index);
                referenceStart = index + 1;
            }

            depth += getDepthChange (source, token);
        }

        addReferences (document, scope, tokens, referenceStart, end, map::SyntaxTokenType::reference);
    }

    static int getParenOpen (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        int open { position + 1 };

        while (open < end and not isPunctuation (source, tokens.at (open), Chars::openParen)
               and not isPunctuation (source, tokens.at (open), Chars::semicolon)
               and not isPunctuation (source, tokens.at (open), Chars::openBrace))
            ++open;

        return open;
    }

    static int getControlBodyStart (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        const auto open { getParenOpen (source, tokens, position, end) };

        return (open < end and isPunctuation (source, tokens.at (open), Chars::openParen))
               ? getNextPosition (getBlockEnd (source, tokens, open, end), end)
               : position + 1;
    }

    static int addControl (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto open { getParenOpen (source, tokens, position, end) };

        if (open < end and isPunctuation (source, tokens.at (open), Chars::openParen))
        {
            const auto close { getBlockEnd (source, tokens, open, end) };
            const auto candidateEnd { getCandidateEnd (source, tokens, open + 1, close) };
            const auto boundary { getBoundary (source, tokens, open + 1, candidateEnd) };
            const bool isInitialized { boundary < candidateEnd
                                       and (isPunctuation (source, tokens.at (boundary), Chars::equals) or isPunctuation (source, tokens.at (boundary), Chars::openBrace)
                                            or (isPunctuation (source, tokens.at (boundary), Chars::openBracket) and tokens.at (boundary - 1).type != map::SyntaxTokenType::identifier)) };
            const bool isCaught { key == map::CppKeyword::tokenCatch and isNamedParameter (source, tokens, open + 1, boundary) };

            addReferences (document, scope, tokens, position + 1, open, map::SyntaxTokenType::reference);

            if (key == map::CppKeyword::tokenFor or isInitialized or isCaught)
                addDeclarationCandidate (document, scope, tokens, open + 1, candidateEnd, candidateEnd, invalidPosition, invalidPosition);
            else
                addReferences (document, scope, tokens, open + 1, candidateEnd, map::SyntaxTokenType::reference);

            addReferences (document, scope, tokens, candidateEnd, close, map::SyntaxTokenType::reference);
            return getNextPosition (close, end);
        }

        return position + 1;
    }

    static int addLoop (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto bodyStart { getControlBodyStart (source, tokens, position, end) };
        const auto bodyClose { getBlockClose (source, tokens, bodyStart, end) };

        addElement (document, tokens, scope, addNameTokens (document, tokens, position, position), map::SyntaxTokenType::loop, position, getBodyEnd (source, tokens, bodyStart, end), bodyClose != invalidPosition ? bodyStart : invalidPosition, bodyClose);
        return addControl (key, document, scope, tokens, position, end);
    }

    static int getConditionalEnd (std::string_view source, const ling::Tokens& tokens, int position, int end)
    {
        const auto bodyEnd { getControlEnd (source, tokens, position, end) };

        if (bodyEnd < end and isKeyword (tokens.at (bodyEnd), map::CppKeyword::tokenElse))
        {
            if (bodyEnd + 1 < end and isKeyword (tokens.at (bodyEnd + 1), map::CppKeyword::tokenIf))
                return getConditionalEnd (source, tokens, bodyEnd + 1, end);

            return getBodyEnd (source, tokens, bodyEnd + 1, end);
        }

        return bodyEnd;
    }

    static int addConditional (const int& key, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };

        if (position >= 1 and isKeyword (tokens.at (position - 1), map::CppKeyword::tokenElse))
            return addControl (key, document, scope, tokens, position, end);

        const auto bodyStart { getControlBodyStart (source, tokens, position, end) };
        const auto bodyClose { getBlockClose (source, tokens, bodyStart, end) };

        addElement (document, tokens, scope, addNameTokens (document, tokens, position, position), map::SyntaxTokenType::conditional, position, getConditionalEnd (source, tokens, position, end), bodyClose != invalidPosition ? bodyStart : invalidPosition, bodyClose);
        return addControl (key, document, scope, tokens, position, end);
    }

    static int addDoLoop (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };
        const auto bodyStart { position + 1 };
        const auto bodyEnd { getBodyEnd (source, tokens, bodyStart, end) };
        const auto statementEnd { getDoLoopEnd (source, tokens, position, end) };
        const auto bodyClose { getBlockClose (source, tokens, bodyStart, end) };

        addElement (document, tokens, scope, addNameTokens (document, tokens, position, position), map::SyntaxTokenType::loop, position, statementEnd, bodyClose != invalidPosition ? bodyStart : invalidPosition, bodyClose);
        addStatements (document, scope, tokens, bodyStart, bodyEnd);
        addReferences (document, scope, tokens, bodyEnd, statementEnd, map::SyntaxTokenType::reference);
        return statementEnd;
    }

    static int addDirective (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto row { tokens.at (position).line };
        int directiveEnd { position + 1 };

        while (directiveEnd < end and tokens.at (directiveEnd).line == row)
            ++directiveEnd;

        const auto keywordPosition { position + 1 };
        const auto macroPosition { keywordPosition + 1 };
        const bool isDefinition { macroPosition < directiveEnd and isKeyword (tokens.at (keywordPosition), map::CppKeyword::tokenDefine)
                                  and tokens.at (macroPosition).type == map::SyntaxTokenType::identifier };

        if (isDefinition)
            addComment (document, addElement (document, tokens, scope, addNameTokens (document, tokens, macroPosition, macroPosition), map::SyntaxTokenType::macro, position, directiveEnd, invalidPosition, invalidPosition), tokens, position);

        if (isMacroDirective (getDirectiveLine (document.source, static_cast<unsigned> (tokens.at (position).start))))
            addReferences (document, scope, tokens, isDefinition ? macroPosition + 1 : macroPosition, directiveEnd, map::SyntaxTokenType::reference);

        return directiveEnd;
    }

    static int getInvocationEnd (const CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };

        if (getScopeType (document, scope) == map::SyntaxTokenType::namespaceToken
            and position + 1 < end
            and tokens.at (position).type == map::SyntaxTokenType::identifier
            and isPunctuation (source, tokens.at (position + 1), Chars::openParen))
        {
            const auto invocationEnd { getBlockEnd (source, tokens, position + 1, end) + 1 };

            if (invocationEnd < end
                and (tokens.at (invocationEnd).type == map::SyntaxTokenType::identifier
                     or tokens.at (invocationEnd).type == map::SyntaxTokenType::keyword
                     or isPunctuation (source, tokens.at (invocationEnd), Chars::hash)))
                return invocationEnd;
        }

        return invalidPosition;
    }

    static int addDeclaration (const int&, CLanguageDocument& document, int scope, const ling::Tokens& tokens, int position, int end)
    {
        const auto source { document.source };

        if (const auto invocationEnd { getInvocationEnd (document, scope, tokens, position, end) }; invocationEnd != invalidPosition)
        {
            addReferences (document, scope, tokens, position, invocationEnd, map::SyntaxTokenType::reference);
            return invocationEnd;
        }

        const auto preludeEnd { getPreludeEnd (source, tokens, position, end) };
        const auto statementEnd { getStatementEnd (source, tokens, position, end) };
        const auto bodyOpen { getBodyOpen (source, tokens, position, preludeEnd, end) };
        const auto bodyClose { bodyOpen != invalidPosition ? getBlockClose (source, tokens, bodyOpen, end) : invalidPosition };
        const auto element { addDeclarationCandidate (document, scope, tokens, position, preludeEnd, statementEnd, bodyOpen, bodyClose) };

        if (element != invalidPosition and isFunctionScope (document, element) and bodyOpen != invalidPosition)
        {
            const auto blockEnd { getBlockEnd (source, tokens, bodyOpen, end) };

            addReferences (document, element, tokens, preludeEnd, bodyOpen, map::SyntaxTokenType::reference);
            addStatements (document, element, tokens, bodyOpen + 1, blockEnd);
            return getNextPosition (blockEnd, end);
        }

        if (element != invalidPosition and not isFunctionScope (document, element))
            addDeclarators (document, scope, element, tokens, preludeEnd, statementEnd, getElementType (document, element), position);
        else
            addReferences (document, getReferenceOwner (document, scope, element), tokens, preludeEnd, statementEnd, map::SyntaxTokenType::reference);

        return statementEnd;
    }

    static int getBodyStart (std::string_view source, const ling::Tokens& tokens, int position, int preludeEnd, int end)
    {
        int depth { 0 };

        for (int index { position }; index < preludeEnd; ++index)
        {
            if (depth == 0 and isSingleColon (source, tokens, index, position, preludeEnd))
            {
                int bodyStart { preludeEnd };

                while (bodyStart < end and isPunctuation (source, tokens.at (bodyStart), Chars::openBrace)
                       and (tokens.at (bodyStart - 1).type == map::SyntaxTokenType::identifier
                            or isPunctuation (source, tokens.at (bodyStart - 1), Chars::greaterThan)))
                    bodyStart = getPreludeEnd (source, tokens, getBlockEnd (source, tokens, bodyStart, end) + 1, end);

                return bodyStart;
            }

            depth += getDepthChange (source, tokens.at (index));
        }

        return preludeEnd;
    }

    static int getBodyOpen (std::string_view source, const ling::Tokens& tokens, int position, int preludeEnd, int end)
    {
        const auto bodyStart { getBodyStart (source, tokens, position, preludeEnd, end) };

        return (preludeEnd < end and isPunctuation (source, tokens.at (preludeEnd), Chars::openBrace)
                and bodyStart < end and isPunctuation (source, tokens.at (bodyStart), Chars::openBrace))
               ? bodyStart
               : invalidPosition;
    }

    static int getPointerPosition (std::string_view source, const ling::Tokens& tokens, int open, int end)
    {
        if (open < end and isPunctuation (source, tokens.at (open), Chars::openParen))
        {
            int position { open + 1 };

            while (position + qualifierLength < end
                   and tokens.at (position).type == map::SyntaxTokenType::identifier
                   and isPunctuation (source, tokens.at (position + 1), Chars::colon)
                   and isPunctuation (source, tokens.at (position + 2), Chars::colon))
                position += qualifierLength;

            const auto operatorStart { position };

            while (position < end and isPointerOperator (source, tokens.at (position)))
                ++position;

            if (position > operatorStart and position < end and tokens.at (position).type == map::SyntaxTokenType::identifier)
            {
                const auto next { getBlockEnd (source, tokens, open, end) + 1 };

                if (next < end and (isPunctuation (source, tokens.at (next), Chars::openParen) or isPunctuation (source, tokens.at (next), Chars::openBracket))) return position;
            }
        }

        return invalidPosition;
    }

    static int addDeclarationCandidate (CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int end, int constructEnd, int bodyOpen, int bodyClose)
    {
        const auto source { document.source };
        const auto boundary { getBoundary (source, tokens, start, end) };
        const auto pointerPosition { getPointerPosition (source, tokens, boundary, end) };

        if (pointerPosition != invalidPosition and isDeclaration (source, tokens, start, boundary)) return addPointerDeclaration (document, scope, tokens, start, boundary, pointerPosition, end, constructEnd);

        const auto namePosition { getNamePosition (source, tokens, start, boundary) };

        if (namePosition == invalidPosition and boundary > start and boundary < end and isPunctuation (source, tokens.at (boundary), Chars::openBracket)) return addStructuredBindings (document, scope, tokens, start, boundary, end, constructEnd);

        if (namePosition != invalidPosition)
        {
            const auto qualifierStart { getQualifierStart (source, tokens, start, namePosition) };
            const bool isFunctionShape { boundary < end and isPunctuation (source, tokens.at (boundary), Chars::openParen) };
            const auto type { getDeclarationType (document, scope, tokens, start, boundary, qualifierStart, namePosition, isFunctionShape) };

            if (isDeclaration (source, tokens, start, qualifierStart)
                or type == map::SyntaxTokenType::constructor or type == map::SyntaxTokenType::destructor)
            {
                const bool isFunctionBody { bodyClose != invalidPosition and getTypeScope (type) == map::SyntaxTokenType::function };
                const auto element { addElement (document, tokens, scope, addNameTokens (document, tokens, qualifierStart, namePosition), type, start,
                                                isFunctionBody ? bodyClose + 1 : constructEnd,
                                                isFunctionBody ? bodyOpen : invalidPosition,
                                                isFunctionBody ? bodyClose : invalidPosition) };

                addComment (document, element, tokens, start);
                addReferences (document, getReferenceOwner (document, scope, element), tokens, start, qualifierStart, map::SyntaxTokenType::reference);
                addQualifierReferences (document, getReferenceOwner (document, scope, element), tokens, qualifierStart, namePosition);

                addDeclarationContents (document, scope, element, tokens, namePosition, boundary, end, isFunctionShape, start);
                return element;
            }
        }

        addReferences (document, scope, tokens, start, end, map::SyntaxTokenType::reference);
        return invalidPosition;
    }

    static int addStructuredBindings (CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int boundary, int end, int constructEnd)
    {
        const auto source { document.source };
        const auto close { getBlockEnd (source, tokens, boundary, end) };
        int lastElement { invalidPosition };

        addReferences (document, scope, tokens, start, boundary, map::SyntaxTokenType::reference);

        for (int index { boundary + 1 }; index < close; ++index)
        {
            if (tokens.at (index).type == map::SyntaxTokenType::identifier)
            {
                const auto type { getDeclarationType (document, scope, tokens, start, boundary, index, index, false) };

                lastElement = addElement (document, tokens, scope, addNameTokens (document, tokens, index, index), type, start, constructEnd, invalidPosition, invalidPosition);
                addComment (document, lastElement, tokens, start);
            }
        }

        addReferences (document, scope, tokens, close + 1, end, map::SyntaxTokenType::reference);
        return lastElement;
    }

    static int addPointerDeclaration (CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int boundary, int pointerPosition, int end, int constructEnd)
    {
        const auto type { getDeclarationType (document, scope, tokens, start, boundary, pointerPosition, pointerPosition, false) };
        const auto element { addElement (document, tokens, scope, addNameTokens (document, tokens, pointerPosition, pointerPosition), type, start, constructEnd, invalidPosition, invalidPosition) };
        const auto owner { getReferenceOwner (document, scope, element) };

        addComment (document, element, tokens, start);
        addReferences (document, owner, tokens, start, boundary, map::SyntaxTokenType::reference);
        addReferences (document, owner, tokens, boundary + 1, pointerPosition, map::SyntaxTokenType::reference);
        addReferences (document, owner, tokens, pointerPosition + 1, end, map::SyntaxTokenType::reference);
        return element;
    }

    static void addDeclarationContents (CLanguageDocument& document, int scope, int element, const ling::Tokens& tokens, int namePosition, int boundary, int end, bool isFunctionShape, int candidateStart)
    {
        const auto owner { getReferenceOwner (document, scope, element) };

        if (isFunctionShape)
        {
            const bool hasParameters { not isFunctionScope (document, scope) };
            const auto close { hasParameters ? getBlockEnd (document.source, tokens, boundary, end) : boundary - 1 };

            addReferences (document, owner, tokens, namePosition + 1, boundary, map::SyntaxTokenType::reference);

            if (hasParameters)
                addParameters (document, element, tokens, boundary, close);

            addReferences (document, owner, tokens, close + 1, end, map::SyntaxTokenType::reference);
        }
        else
        {
            addDeclarators (document, scope, element, tokens, namePosition + 1, end, getElementType (document, element), candidateStart);
        }
    }

    static int getReferenceOwner (const CLanguageDocument& document, int scope, int element)
    {
        return element != invalidPosition and not isFunctionScope (document, scope) ? element : scope;
    }

    static int getBoundary (std::string_view source, const ling::Tokens& tokens, int start, int end)
    {
        static const ling::LookupTable comparisonPrefixes {
            {
                { Chars::nullCharacter, false },
                { Chars::equals,        true },
                { Chars::exclamation,   true },
                { Chars::lessThan,      true },
                { Chars::greaterThan,   true },
            }
        };

        if (start + 1 < end and isPunctuation (source, tokens.at (start), Chars::openBracket) and isPunctuation (source, tokens.at (start + 1), Chars::openBracket))
            return getBoundary (source, tokens, std::min (getBlockEnd (source, tokens, start, end) + 1, end), end);

        int angleDepth { 0 };

        for (int index { start }; index < end; ++index)
        {
            const auto& token { tokens.at (index) };

            if (isKeyword (token, map::CppKeyword::tokenOperator)) return std::min (getParenOpen (source, tokens, index + 1, end), end);

            const bool hasPreviousOperator { index > start
                                             and tokens.at (index - 1).type == map::SyntaxTokenType::punctuation
                                             and comparisonPrefixes[source.at (tokens.at (index - 1).start)] != 0 };
            const bool hasNextEquals { index + 1 < end and isPunctuation (source, tokens.at (index + 1), Chars::equals) };

            if (index > start and isPunctuation (source, token, Chars::lessThan) and tokens.at (index - 1).type == map::SyntaxTokenType::identifier)
                ++angleDepth;
            else if (angleDepth > 0 and isPunctuation (source, token, Chars::greaterThan))
                --angleDepth;
            else if (angleDepth == 0
                     and (isPunctuation (source, token, Chars::openParen) or isPunctuation (source, token, Chars::openBracket) or isPunctuation (source, token, Chars::openBrace)
                          or (isPunctuation (source, token, Chars::equals) and not hasPreviousOperator and not hasNextEquals)))
                return index;
        }

        return end;
    }

    static int getNamePosition (std::string_view source, const ling::Tokens& tokens, int start, int boundary)
    {
        for (int index { start }; index < boundary; ++index)
            if (isKeyword (tokens.at (index), map::CppKeyword::tokenOperator))
                return index;

        return getLastIdentifierPosition (source, tokens, start, boundary);
    }

    static int getQualifierPosition (std::string_view source, const ling::Tokens& tokens, int start, int position)
    {
        if (position - qualifierLength >= start
            and isPunctuation (source, tokens.at (position - 1), Chars::colon)
            and isPunctuation (source, tokens.at (position - 2), Chars::colon))
        {
            const auto last { position - qualifierLength };
            const auto open { isPunctuation (source, tokens.at (last), Chars::greaterThan) ? getTemplateOpen (source, tokens, start, last) : invalidPosition };
            const auto name { open != invalidPosition ? open - 1 : last };

            if (name >= start and tokens.at (name).type == map::SyntaxTokenType::identifier) return name;
        }

        return invalidPosition;
    }

    static int getQualifierStart (std::string_view source, const ling::Tokens& tokens, int start, int namePosition)
    {
        int qualifierStart { namePosition };

        if (qualifierStart - 1 >= start and isPunctuation (source, tokens.at (qualifierStart - 1), Chars::tilde))
            --qualifierStart;

        for (auto qualifier { getQualifierPosition (source, tokens, start, qualifierStart) }; qualifier != invalidPosition; qualifier = getQualifierPosition (source, tokens, start, qualifierStart))
            qualifierStart = qualifier;

        return qualifierStart;
    }

    static int addNameTokens (CLanguageDocument& document, const ling::Tokens& tokens, int qualifierStart, int namePosition)
    {
        const auto nameStart { document.nameTokens.size() };
        int depth { 0 };

        for (int index { qualifierStart }; index <= namePosition; ++index)
        {
            const auto& token { tokens.at (index) };

            if (index == namePosition or (depth == 0 and token.type == map::SyntaxTokenType::identifier))
                document.nameTokens.add (Token { token.start, token.end, token.type, -1, 0 });

            if (isPunctuation (document.source, token, Chars::lessThan)) ++depth;
            if (isPunctuation (document.source, token, Chars::greaterThan)) --depth;
        }

        return nameStart;
    }

    static void addQualifierReferences (CLanguageDocument& document, int owner, const ling::Tokens& tokens, int qualifierStart, int namePosition)
    {
        int depth { 0 };
        int argumentStart { qualifierStart };

        for (int index { qualifierStart }; index < namePosition; ++index)
        {
            if (isPunctuation (document.source, tokens.at (index), Chars::lessThan))
            {
                if (depth == 0) argumentStart = index + 1;

                ++depth;
            }
            else if (isPunctuation (document.source, tokens.at (index), Chars::greaterThan))
            {
                --depth;

                if (depth == 0) addReferences (document, owner, tokens, argumentStart, index, map::SyntaxTokenType::reference);
            }
        }
    }

    static bool isPointerOperator (std::string_view source, const Token& token)
    {
        static const ling::LookupTable declaratorBytes {
            {
                { Chars::nullCharacter, false },
                { Chars::asterisk,      true },
                { Chars::ampersand,     true },
            }
        };

        return token.type == map::SyntaxTokenType::punctuation and declaratorBytes[source.at (token.start)] != 0;
    }

    static bool isDeclaration (std::string_view source, const ling::Tokens& tokens, int start, int qualifierStart)
    {
        static const ling::LookupTable expressionKeywords {
            {
                { map::CppKeyword::tokenAlignas,   false },
                { map::CppKeyword::tokenAlignof,   true },
                { map::CppKeyword::tokenAnd,       true },
                { map::CppKeyword::tokenAnd_eq,    true },
                { map::CppKeyword::tokenBitand,    true },
                { map::CppKeyword::tokenBitor,     true },
                { map::CppKeyword::tokenCompl,     true },
                { map::CppKeyword::tokenCo_await,  true },
                { map::CppKeyword::tokenCo_return, true },
                { map::CppKeyword::tokenCo_yield,  true },
                { map::CppKeyword::tokenNew,       true },
                { map::CppKeyword::tokenNot,       true },
                { map::CppKeyword::tokenNot_eq,    true },
                { map::CppKeyword::tokenOr,        true },
                { map::CppKeyword::tokenOr_eq,     true },
                { map::CppKeyword::tokenSizeof,    true },
                { map::CppKeyword::tokenTemplate,  true },
                { map::CppKeyword::tokenXor,       true },
                { map::CppKeyword::tokenXor_eq,    true },
            }
        };

        int position { qualifierStart - 1 };

        while (position >= start and isPointerOperator (source, tokens.at (position)))
            --position;

        if (position < start) return false;

        const auto& previous { tokens.at (position) };

        if (previous.type == map::SyntaxTokenType::keyword) return expressionKeywords[previous.key] == 0;

        return previous.type == map::SyntaxTokenType::identifier
               or (isPunctuation (source, previous, Chars::greaterThan) and not isMemberAccess (source, tokens, position + 1));
    }

    static bool isNamedParameter (std::string_view source, const ling::Tokens& tokens, int start, int boundary)
    {
        return boundary - 1 >= start
               and tokens.at (boundary - 1).type == map::SyntaxTokenType::identifier
               and std::any_of (tokens.begin() + start, tokens.begin() + getQualifierStart (source, tokens, start, boundary - 1),
                                [] (const Token& token)
                                { return not isKeyword (token, map::CppKeyword::tokenConst) and not isKeyword (token, map::CppKeyword::tokenVolatile); });
    }

    static bool isConstructor (const CLanguageDocument& document, int scope, const ling::Tokens& tokens, int qualifierStart, int namePosition, bool hasTilde)
    {
        const auto scopeType { getScopeType (document, scope) };
        const auto& name { tokens.at (namePosition) };

        if (scopeType == map::SyntaxTokenType::classToken)
            return not hasTilde and isSameName (document.source, getLastNameToken (document, scope), name);

        if (not hasTilde and scopeType == map::SyntaxTokenType::namespaceToken)
        {
            const auto qualifier { getQualifierPosition (document.source, tokens, qualifierStart, namePosition) };

            return qualifier != invalidPosition and isSameName (document.source, tokens.at (qualifier), name);
        }

        return false;
    }

    static bool isDestructor (const CLanguageDocument& document, int scope, const ling::Tokens& tokens, int qualifierStart, int namePosition, bool hasTilde)
    {
        const auto scopeType { getScopeType (document, scope) };

        if (hasTilde and scopeType == map::SyntaxTokenType::classToken)
            return true;

        if (hasTilde and scopeType == map::SyntaxTokenType::namespaceToken)
        {
            const auto qualifier { getQualifierPosition (document.source, tokens, qualifierStart, namePosition - 1) };

            return qualifier != invalidPosition and isSameName (document.source, tokens.at (qualifier), tokens.at (namePosition));
        }

        return false;
    }

    static int getDeclarationType (const CLanguageDocument& document, int scope, const ling::Tokens& tokens, int start, int boundary, int qualifierStart, int namePosition, bool isFunctionShape)
    {
        const auto scopeType { getElementType (document, scope) };
        const bool hasTilde { namePosition - 1 >= qualifierStart and isPunctuation (document.source, tokens.at (namePosition - 1), Chars::tilde) };

        if (isFunctionShape and isConstructor (document, scope, tokens, qualifierStart, namePosition, hasTilde)) return map::SyntaxTokenType::constructor;
        if (isFunctionShape and isDestructor (document, scope, tokens, qualifierStart, namePosition, hasTilde)) return map::SyntaxTokenType::destructor;
        if (isFunctionShape and qualifierStart < namePosition and scopeType == map::SyntaxTokenType::namespaceToken) return map::SyntaxTokenType::instanceMethod;

        static const ling::LookupTable functionTypes {
            {
                { map::SyntaxTokenType::namespaceToken, map::SyntaxTokenType::function },
                { map::SyntaxTokenType::classToken,     map::SyntaxTokenType::instanceMethod },
                { map::SyntaxTokenType::structToken,    map::SyntaxTokenType::instanceMethod },
                { map::SyntaxTokenType::function,       map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::instanceMethod, map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::staticMethod,   map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::constructor,    map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::destructor,     map::SyntaxTokenType::variable },
            }
        };
        static const ling::LookupTable staticFunctionTypes {
            {
                { map::SyntaxTokenType::namespaceToken, map::SyntaxTokenType::function },
                { map::SyntaxTokenType::classToken,     map::SyntaxTokenType::staticMethod },
                { map::SyntaxTokenType::structToken,    map::SyntaxTokenType::staticMethod },
                { map::SyntaxTokenType::function,       map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::instanceMethod, map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::staticMethod,   map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::constructor,    map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::destructor,     map::SyntaxTokenType::staticVariable },
            }
        };
        static const ling::LookupTable variableTypes {
            {
                { map::SyntaxTokenType::namespaceToken, map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::classToken,     map::SyntaxTokenType::field },
                { map::SyntaxTokenType::structToken,    map::SyntaxTokenType::field },
                { map::SyntaxTokenType::function,       map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::instanceMethod, map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::staticMethod,   map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::constructor,    map::SyntaxTokenType::variable },
                { map::SyntaxTokenType::destructor,     map::SyntaxTokenType::variable },
            }
        };
        static const ling::LookupTable staticVariableTypes {
            {
                { map::SyntaxTokenType::namespaceToken, map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::classToken,     map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::structToken,    map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::function,       map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::instanceMethod, map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::staticMethod,   map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::constructor,    map::SyntaxTokenType::staticVariable },
                { map::SyntaxTokenType::destructor,     map::SyntaxTokenType::staticVariable },
            }
        };

        const bool hasStaticKeyword { std::any_of (tokens.begin() + start, tokens.begin() + boundary, [] (const Token& token) { return isKeyword (token, map::CppKeyword::tokenStatic); }) };

        return isFunctionShape ? (hasStaticKeyword ? staticFunctionTypes[scopeType] : functionTypes[scopeType])
                               : (hasStaticKeyword ? staticVariableTypes[scopeType] : variableTypes[scopeType]);
    }

    static void addDeclarators (CLanguageDocument& document, int scope, int element, const ling::Tokens& tokens, int start, int end, int type, int candidateStart)
    {
        const auto source { document.source };
        auto declarator { element };
        int depth { 0 };
        int referenceStart { start };

        for (int index { start }; index < end; ++index)
        {
            if (depth == 0 and isPunctuation (source, tokens.at (index), Chars::comma))
            {
                int nameIndex { index + 1 };

                while (nameIndex < end and isPointerOperator (source, tokens.at (nameIndex)))
                    ++nameIndex;

                if (nameIndex < end and tokens.at (nameIndex).type == map::SyntaxTokenType::identifier)
                {
                    addReferences (document, getReferenceOwner (document, scope, declarator), tokens, referenceStart, nameIndex, map::SyntaxTokenType::reference);
                    declarator = addElement (document, tokens, scope, addNameTokens (document, tokens, nameIndex, nameIndex), type, nameIndex, getListItemEnd (source, tokens, nameIndex, end), invalidPosition, invalidPosition);
                    addComment (document, declarator, tokens, candidateStart);
                    referenceStart = nameIndex + 1;
                }
            }

            depth += getDepthChange (source, tokens.at (index));
        }

        addReferences (document, getReferenceOwner (document, scope, declarator), tokens, referenceStart, end, map::SyntaxTokenType::reference);
    }

    static Token addParameter (CLanguageDocument& document, int function, const ling::Tokens& tokens, int start, int end)
    {
        const auto boundary { getBoundary (document.source, tokens, start, end) };
        const auto pointerPosition { getPointerPosition (document.source, tokens, boundary, end) };

        if (pointerPosition != invalidPosition or isNamedParameter (document.source, tokens, start, boundary))
        {
            const auto& name { tokens.at (pointerPosition != invalidPosition ? pointerPosition : boundary - 1) };

            addDeclarationCandidate (document, function, tokens, start, end, end, invalidPosition, invalidPosition);
            return Token { name.start, name.end, map::SyntaxTokenType::variable, -1, 0 };
        }

        const auto lastPosition { boundary > start ? boundary - 1 : end - 1 };

        addReferences (document, function, tokens, start, end, map::SyntaxTokenType::reference);
        return Token { tokens.at (start).start, tokens.at (lastPosition).end, map::SyntaxTokenType::variable, -1, 0 };
    }

    static void addParameters (CLanguageDocument& document, int function, const ling::Tokens& tokens, int open, int close)
    {
        const auto source { document.source };
        int depth { 0 };
        int partStart { open + 1 };
        ling::Tokens parameters;

        for (int index { open + 1 }; index < close; ++index)
        {
            if (depth == 0 and isPunctuation (source, tokens.at (index), Chars::comma))
            {
                if (partStart < index)
                    parameters.add (addParameter (document, function, tokens, partStart, index));

                partStart = index + 1;
            }

            depth += getDepthChange (source, tokens.at (index));
        }

        if (partStart < close)
            parameters.add (addParameter (document, function, tokens, partStart, close));

        document.callbacks.addParameters (document.callbacks.context, function, parameters.begin(), parameters.size());
    }

    static int addElement (CLanguageDocument& document, const ling::Tokens& tokens, int scope, int nameStart, int type, int constructStart, int constructEnd, int bodyOpen, int bodyClose)
    {
        const auto element { document.callbacks.addElement (document.callbacks.context, scope, type, document.nameTokens.begin() + nameStart, document.nameTokens.size() - nameStart,
                                                           tokens.at (constructStart).start, tokens.at (constructEnd - 1).end,
                                                           bodyClose != invalidPosition ? tokens.at (bodyOpen).end : invalidPosition,
                                                           bodyClose != invalidPosition ? tokens.at (bodyClose).start : invalidPosition) };

        document.elements.add (ling::HalfWords::pack (scope, type));
        document.elements.add (ling::HalfWords::pack (nameStart, document.nameTokens.size() - nameStart));
        document.elements.add (0);
        document.children.add (static_cast<unsigned long long> (scope), static_cast<unsigned long long> (element));
        return element;
    }

    static void addComment (CLanguageDocument& document, int element, const ling::Tokens& tokens, int candidateStart)
    {
        const auto statementStart { getStatementStart (document.source, tokens, candidateStart) };

        const auto previousEnd { statementStart > 0 ? tokens.at (statementStart - 1).end : 0 };
        const auto isBefore { [] (const Token& token, int position) { return token.start < position; } };
        const auto first { std::lower_bound (document.tokens.begin(), document.tokens.end(), previousEnd, isBefore) };
        const auto last { std::lower_bound (first, document.tokens.end(), tokens.at (statementStart).start, isBefore) };

        if (first != last)
            document.callbacks.addComment (document.callbacks.context, element, &*first, static_cast<int> (last - first));
    }

    static void addReferences (CLanguageDocument& document, int owner, const ling::Tokens& tokens, int start, int end, int type)
    {
        const auto source { document.source };

        for (int index { start }; index < end; ++index)
        {
            if (tokens.at (index).type == map::SyntaxTokenType::identifier)
            {
                const auto qualifierStart { index };

                while (index + qualifierLength < end
                       and isPunctuation (source, tokens.at (index + 1), Chars::colon)
                       and isPunctuation (source, tokens.at (index + 2), Chars::colon)
                       and tokens.at (index + qualifierLength).type == map::SyntaxTokenType::identifier)
                    index += qualifierLength;

                const bool isCall { type == map::SyntaxTokenType::reference and index + 1 < end
                                    and isPunctuation (source, tokens.at (index + 1), Chars::openParen) };
                const auto reference { addElement (document, tokens, owner, addNameTokens (document, tokens, qualifierStart, index), isCall ? map::SyntaxTokenType::call : type, qualifierStart, index + 1, invalidPosition, invalidPosition) };

                if (isMemberAccess (source, tokens, qualifierStart))
                {
                    document.elements.set (reference * elementStride + 2, 1);
                    document.callbacks.addMember (document.callbacks.context, reference);
                }
            }
        }
    }

    static void addLocalLinks (CLanguageDocument& document, int scope)
    {
        for (int childIndex { 0 }; childIndex < document.children.getSize (static_cast<unsigned long long> (scope)); ++childIndex)
        {
            const auto element { static_cast<int> (document.children.at (static_cast<unsigned long long> (scope), childIndex)) };

            if (isFunctionScope (document, element))
            {
                const auto declarations (getLocalDeclarations (document, element));

                for (int referenceIndex { 0 }; referenceIndex < document.children.getSize (static_cast<unsigned long long> (element)); ++referenceIndex)
                {
                    const auto reference { static_cast<int> (document.children.at (static_cast<unsigned long long> (element), referenceIndex)) };

                    if (isLocalReference (document, reference))
                        addLinkEndpoints (document, reference, declarations);
                }
            }

            addLocalLinks (document, element);
        }
    }

    static ling::WordLists getLocalDeclarations (const CLanguageDocument& document, int function)
    {
        ling::WordLists declarations;

        for (int childIndex { 0 }; childIndex < document.children.getSize (static_cast<unsigned long long> (function)); ++childIndex)
        {
            const auto declaration { static_cast<int> (document.children.at (static_cast<unsigned long long> (function), childIndex)) };
            const auto type { getElementType (document, declaration) };

            if (type == map::SyntaxTokenType::variable or type == map::SyntaxTokenType::staticVariable)
            {
                const auto& name { getLastNameToken (document, declaration) };

                declarations.add (getNameWord (document.source.substr (name.start, name.end - name.start)), static_cast<unsigned long long> (declaration));
            }
        }

        return declarations;
    }

    static void addLinkEndpoints (CLanguageDocument& document, int reference, const ling::WordLists& declarations)
    {
        const auto& name { getLastNameToken (document, reference) };
        const auto nameWord { getNameWord (document.source.substr (name.start, name.end - name.start)) };

        for (int position { 0 }; position < declarations.getSize (nameWord); ++position)
        {
            const auto declaration { static_cast<int> (declarations.at (nameWord, position)) };

            if (isSameName (document.source, getLastNameToken (document, declaration), name))
                document.callbacks.addLinkEndpoints (document.callbacks.context, reference, declaration);
        }
    }

    static const ling::AddressTable& getStatementConstruction()
    {
        static const ling::AddressTable statementConstruction {
            {
                { map::CppKeyword::tokenAlignas,       reinterpret_cast<const void*> (static_cast<Construction> (addDeclaration)) },
                { map::CppKeyword::tokenTemplate,      reinterpret_cast<const void*> (static_cast<Construction> (skipTemplateParameters)) },
                { map::CppKeyword::tokenNamespace,     reinterpret_cast<const void*> (static_cast<Construction> (addNamespace)) },
                { map::CppKeyword::tokenClass,         reinterpret_cast<const void*> (static_cast<Construction> (addClass)) },
                { map::CppKeyword::tokenStruct,        reinterpret_cast<const void*> (static_cast<Construction> (addClass)) },
                { map::CppKeyword::tokenEnum,          reinterpret_cast<const void*> (static_cast<Construction> (addEnum)) },
                { map::CppKeyword::tokenExtern,        reinterpret_cast<const void*> (static_cast<Construction> (addExtern)) },
                { map::CppKeyword::tokenPublic,        reinterpret_cast<const void*> (static_cast<Construction> ([] (const int&, CLanguageDocument&, int, const ling::Tokens&, int position, int end) { return std::min (position + accessSpecifierLength, end); })) },
                { map::CppKeyword::tokenPrivate,       reinterpret_cast<const void*> (static_cast<Construction> ([] (const int&, CLanguageDocument&, int, const ling::Tokens&, int position, int end) { return std::min (position + accessSpecifierLength, end); })) },
                { map::CppKeyword::tokenProtected,     reinterpret_cast<const void*> (static_cast<Construction> ([] (const int&, CLanguageDocument&, int, const ling::Tokens&, int position, int end) { return std::min (position + accessSpecifierLength, end); })) },
                { map::CppKeyword::tokenIf,            reinterpret_cast<const void*> (static_cast<Construction> (addConditional)) },
                { map::CppKeyword::tokenFor,           reinterpret_cast<const void*> (static_cast<Construction> (addLoop)) },
                { map::CppKeyword::tokenWhile,         reinterpret_cast<const void*> (static_cast<Construction> (addLoop)) },
                { map::CppKeyword::tokenSwitch,        reinterpret_cast<const void*> (static_cast<Construction> (addControl)) },
                { map::CppKeyword::tokenCatch,         reinterpret_cast<const void*> (static_cast<Construction> (addControl)) },
                { map::CppKeyword::tokenElse,          reinterpret_cast<const void*> (static_cast<Construction> ([] (const int&, CLanguageDocument&, int, const ling::Tokens&, int position, int) { return position + 1; })) },
                { map::CppKeyword::tokenDo,            reinterpret_cast<const void*> (static_cast<Construction> (addDoLoop)) },
                { map::CppKeyword::tokenTry,           reinterpret_cast<const void*> (static_cast<Construction> ([] (const int&, CLanguageDocument&, int, const ling::Tokens&, int position, int) { return position + 1; })) },
                { map::CppKeyword::tokenReturn,        reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenThrow,         reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenBreak,         reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenContinue,      reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenGoto,          reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenDelete,        reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenCase,          reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenDefault,       reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenUsing,         reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenTypedef,       reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenFriend,        reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenStatic_assert, reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { map::CppKeyword::tokenUnion,         reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
            }
        };

        return statementConstruction;
    }

    static const ling::AddressTable& getPunctuationConstruction()
    {
        static const ling::AddressTable punctuationConstruction {
            {
                { Chars::nullCharacter, reinterpret_cast<const void*> (static_cast<Construction> (addDeclaration)) },
                { Chars::semicolon,     reinterpret_cast<const void*> (static_cast<Construction> (skipStatement)) },
                { Chars::openBrace,     reinterpret_cast<const void*> (static_cast<Construction> (addBlock)) },
                { Chars::hash,          reinterpret_cast<const void*> (static_cast<Construction> (addDirective)) },
            }
        };

        return punctuationConstruction;
    }

    static const ling::WordMap& getLibraryPaths()
    {
        static const ling::WordMap libraryPaths {
                { platformMac,     "../lib/libclang.dylib" },
                { platformWindows, "libclang.dll" },
                { platformLinux,   "../lib/libclang.so" },
        };

        return libraryPaths;
    }

    static const ling::WordMap& getIndexFailures()
    {
        static const ling::WordMap indexFailures {
                { indexFailure,     "libclang failed" },
                { crashFailure,     "libclang crashed" },
                { argumentsFailure, "libclang rejected the arguments" },
                { readFailure,      "libclang did not read the AST" },
                { unitFailure,      "libclang gave no translation unit" },
                { sessionFailure,   "libclang did not load" },
                { saveFailure,      "precompiled header was not saved" },
        };

        return indexFailures;
    }

    static const ling::WordMap& getDatabaseDrivers()
    {
        static const ling::WordMap databaseDrivers {
                { platformMac,     "c++" },
                { platformWindows, "clang-cl" },
        };

        return databaseDrivers;
    }

    static const ling::WordMap& getSdkCommands()
    {
        static const ling::WordMap sdkCommands {
                { platformMac, "xcrun --show-sdk-path" },
        };

        return sdkCommands;
    }

    static const ling::WordMap& getSdkFlags()
    {
        static const ling::WordMap sdkFlags {
                { platformMac, "-isysroot" },
        };

        return sdkFlags;
    }

    static const ling::WordMap& getCppStandards()
    {
        static const ling::WordMap cppStandards {
                { platformMac,     "17" },
                { platformWindows, "17" },
        };

        return cppStandards;
    }

    static const ling::WordMap& getModuleExtensions()
    {
        static const ling::WordMap moduleExtensions {
                { platformMac,     "mm" },
                { platformWindows, "cpp" },
        };

        return moduleExtensions;
    }

    static const ling::TextMap& getModuleSources()
    {
        static const ling::TextMap moduleSources { std::initializer_list<std::pair<std::string_view, int>> {
                { "c",   1 },
                { "cc",  1 },
                { "cpp", 1 },
        } };

        return moduleSources;
    }

    static const ling::WordMap& getPlatformTargets()
    {
        static const ling::WordMap platformTargets {
                { platformMac,     "--target=arm64-apple-macosx" },
                { platformWindows, "--target=x86_64-pc-windows-msvc" },
                { platformLinux,   "--target=x86_64-unknown-linux-gnu" },
        };

        return platformTargets;
    }

    static const ling::TextMap& getDrivers()
    {
        static const ling::TextMap drivers {
                { "cc",      "clang" },
                { "c++",     "clang++" },
                { "clang",   "clang" },
                { "clang++", "clang++" },
        };

        return drivers;
    }

    static const ling::TextMap& getArgumentRemovals()
    {
        static const ling::TextMap argumentRemovals { std::initializer_list<std::pair<std::string_view, int>> {
                { "-o",   1 },
                { "-MF",  1 },
                { "-MT",  1 },
                { "-MQ",  1 },
                { "-c",   0 },
                { "-MD",  0 },
                { "-MMD", 0 },
                { "--",   0 },
        } };

        return argumentRemovals;
    }

    static const ling::TextMap& getArgumentPrefixRemovals()
    {
        static const ling::TextMap argumentPrefixRemovals { std::initializer_list<std::pair<std::string_view, int>> {
                { "/Fo", 0 },
                { "/Fd", 0 },
                { "/Yc", 0 },
                { "/Yu", 0 },
                { "/Fp", 0 },
        } };

        return argumentPrefixRemovals;
    }

    static const ling::TextMap& getArgumentAdditions()
    {
        static const ling::TextMap argumentAdditions { std::initializer_list<std::pair<std::string_view, int>> {
                { "-fparse-all-comments",                  0 },
                { "-fretain-comments-from-system-headers", 0 },
                { "-ferror-limit=0",                       0 },
        } };

        return argumentAdditions;
    }

    static const ling::TextMap& getPlatformMacros()
    {
        static const ling::TextMap platformMacros { std::initializer_list<std::pair<std::string_view, int>> {
                { "__APPLE__", platformMac },
                { "__MACH__",  platformMac },
                { "_WIN32",    platformWindows },
                { "_WIN64",    platformWindows },
                { "__linux__", platformLinux },
        } };

        return platformMacros;
    }

    static const ling::TextMap& getIgnoredConditionMacros()
    {
        static const ling::TextMap ignoredConditionMacros { std::initializer_list<std::pair<std::string_view, int>> {
                { "TARGET_OS_IPHONE",        1 },
                { "TARGET_IPHONE_SIMULATOR", 1 },
                { "DOXYGEN",                 1 },
        } };

        return ignoredConditionMacros;
    }

    static const ling::TextMap& getPlatformNames()
    {
        static const ling::TextMap platformNames { std::initializer_list<std::pair<std::string_view, int>> {
                { "mac",     platformMac },
                { "windows", platformWindows },
                { "linux",   platformLinux },
        } };

        return platformNames;
    }
    static const ling::TextMap& getConditionActions()
    {
        static const ling::TextMap conditionActions { std::initializer_list<std::pair<std::string_view, int>> {
                { "if",     1 },
                { "ifdef",  1 },
                { "elif",   1 },
                { "ifndef", 2 },
                { "else",   3 },
        } };

        return conditionActions;
    }

    static const ling::TextMap& getSkippedDirectives()
    {
        static const ling::TextMap skippedDirectives { std::initializer_list<std::pair<std::string_view, int>> {
                { "include_next", 1 },
                { "include",      1 },
                { "import",       1 },
                { "pragma",       1 },
                { "error",        1 },
                { "warning",      1 },
                { "endif",        1 },
                { "else",         1 },
                { "elif",         1 },
        } };

        return skippedDirectives;
    }

    static const ling::TextMap& getMacroDirectives()
    {
        static const ling::TextMap macroDirectives { std::initializer_list<std::pair<std::string_view, int>> {
                { "define",  1 },
                { "undef",   1 },
                { "if",      1 },
                { "ifdef",   1 },
                { "ifndef",  1 },
                { "elif",    1 },
                { "else",    1 },
                { "endif",   1 },
                { "pragma",  1 },
                { "error",   1 },
                { "warning", 1 },
        } };

        return macroDirectives;
    }

    static const ling::TextMap& getSearchFlags()
    {
        static const ling::TextMap searchFlags { std::initializer_list<std::pair<std::string_view, int>> {
                { "-iquote",     SearchGroup::quoted },
                { "-I",          SearchGroup::angled },
                { "-F",          SearchGroup::angledFramework },
                { "-isystem",    SearchGroup::system },
                { "-iframework", SearchGroup::systemFramework },
                { "-idirafter",  SearchGroup::after },
        } };

        return searchFlags;
    }

    static const ling::TextMap& getStandardHeaders()
    {
        static const ling::TextMap standardHeaders {
                { "std::consume_header",                                         "<codecvt>" },
                { "std::generate_header",                                        "<codecvt>" },
                { "std::little_endian",                                          "<codecvt>" },
                { "std::mbstate_t",                                              "<cwchar>" },
                { "std::size_t",                                                 "<cstddef>" },
                { "size_t",                                                      "<cstddef>" },
                { "std::unwrap_ref_decay",                                       "<type_traits>" },
                { "std::unwrap_reference",                                       "<type_traits>" },
                { "std::unwrap_ref_decay_t",                                     "<type_traits>" },
                { "std::wint_t",                                                 "<cwctype>" },
                { "std::swap",                                                   "<utility>" },
                { "std::tuple_size",                                             "<tuple>" },
                { "std::tuple_element",                                          "<tuple>" },
                { "std::begin",                                                  "<iterator>" },
                { "std::cbegin",                                                 "<iterator>" },
                { "std::cend",                                                   "<iterator>" },
                { "std::crbegin",                                                "<iterator>" },
                { "std::crend",                                                  "<iterator>" },
                { "std::data",                                                   "<iterator>" },
                { "std::empty",                                                  "<iterator>" },
                { "std::end",                                                    "<iterator>" },
                { "std::rbegin",                                                 "<iterator>" },
                { "std::rend",                                                   "<iterator>" },
                { "std::size",                                                   "<iterator>" },
                { "std::ssize",                                                  "<iterator>" },
                { "std::ranges::begin",                                          "<ranges>" },
                { "std::ranges::end",                                            "<ranges>" },
                { "std::ranges::cbegin",                                         "<ranges>" },
                { "std::ranges::cend",                                           "<ranges>" },
                { "std::ranges::rbegin",                                         "<ranges>" },
                { "std::ranges::rend",                                           "<ranges>" },
                { "std::ranges::crbegin",                                        "<ranges>" },
                { "std::ranges::crend",                                          "<ranges>" },
                { "std::ranges::size",                                           "<ranges>" },
                { "std::ranges::ssize",                                          "<ranges>" },
                { "std::ranges::empty",                                          "<ranges>" },
                { "std::ranges::data",                                           "<ranges>" },
                { "std::ranges::cdata",                                          "<ranges>" },
                { "std::ignore",                                                 "<tuple>" },
                { "std::hash",                                                   "<functional>" },
                { "std::abs",                                                    "<cstdlib>" },
                { "abs",                                                         "<cstdlib>" },
                { "std::atomic",                                                 "<atomic>" },
                { "std::atomic_bool",                                            "<atomic>" },
                { "atomic_bool",                                                 "<atomic>" },
                { "std::atomic_char",                                            "<atomic>" },
                { "atomic_char",                                                 "<atomic>" },
                { "std::atomic_char16_t",                                        "<atomic>" },
                { "atomic_char16_t",                                             "<atomic>" },
                { "std::atomic_char32_t",                                        "<atomic>" },
                { "atomic_char32_t",                                             "<atomic>" },
                { "std::atomic_char8_t",                                         "<atomic>" },
                { "atomic_char8_t",                                              "<atomic>" },
                { "std::atomic_int",                                             "<atomic>" },
                { "atomic_int",                                                  "<atomic>" },
                { "std::atomic_int16_t",                                         "<atomic>" },
                { "atomic_int16_t",                                              "<atomic>" },
                { "std::atomic_int32_t",                                         "<atomic>" },
                { "atomic_int32_t",                                              "<atomic>" },
                { "std::atomic_int64_t",                                         "<atomic>" },
                { "atomic_int64_t",                                              "<atomic>" },
                { "std::atomic_int8_t",                                          "<atomic>" },
                { "atomic_int8_t",                                               "<atomic>" },
                { "std::atomic_int_fast16_t",                                    "<atomic>" },
                { "atomic_int_fast16_t",                                         "<atomic>" },
                { "std::atomic_int_fast32_t",                                    "<atomic>" },
                { "atomic_int_fast32_t",                                         "<atomic>" },
                { "std::atomic_int_fast64_t",                                    "<atomic>" },
                { "atomic_int_fast64_t",                                         "<atomic>" },
                { "std::atomic_int_fast8_t",                                     "<atomic>" },
                { "atomic_int_fast8_t",                                          "<atomic>" },
                { "std::atomic_int_least16_t",                                   "<atomic>" },
                { "atomic_int_least16_t",                                        "<atomic>" },
                { "std::atomic_int_least32_t",                                   "<atomic>" },
                { "atomic_int_least32_t",                                        "<atomic>" },
                { "std::atomic_int_least64_t",                                   "<atomic>" },
                { "atomic_int_least64_t",                                        "<atomic>" },
                { "std::atomic_int_least8_t",                                    "<atomic>" },
                { "atomic_int_least8_t",                                         "<atomic>" },
                { "std::atomic_intmax_t",                                        "<atomic>" },
                { "atomic_intmax_t",                                             "<atomic>" },
                { "std::atomic_intptr_t",                                        "<atomic>" },
                { "atomic_intptr_t",                                             "<atomic>" },
                { "std::atomic_llong",                                           "<atomic>" },
                { "atomic_llong",                                                "<atomic>" },
                { "std::atomic_long",                                            "<atomic>" },
                { "atomic_long",                                                 "<atomic>" },
                { "std::atomic_ptrdiff_t",                                       "<atomic>" },
                { "atomic_ptrdiff_t",                                            "<atomic>" },
                { "std::atomic_schar",                                           "<atomic>" },
                { "atomic_schar",                                                "<atomic>" },
                { "std::atomic_short",                                           "<atomic>" },
                { "atomic_short",                                                "<atomic>" },
                { "std::atomic_signed_lock_free",                                "<atomic>" },
                { "atomic_signed_lock_free",                                     "<atomic>" },
                { "std::atomic_size_t",                                          "<atomic>" },
                { "atomic_size_t",                                               "<atomic>" },
                { "std::atomic_uchar",                                           "<atomic>" },
                { "atomic_uchar",                                                "<atomic>" },
                { "std::atomic_uint",                                            "<atomic>" },
                { "atomic_uint",                                                 "<atomic>" },
                { "std::atomic_uint16_t",                                        "<atomic>" },
                { "atomic_uint16_t",                                             "<atomic>" },
                { "std::atomic_uint32_t",                                        "<atomic>" },
                { "atomic_uint32_t",                                             "<atomic>" },
                { "std::atomic_uint64_t",                                        "<atomic>" },
                { "atomic_uint64_t",                                             "<atomic>" },
                { "std::atomic_uint8_t",                                         "<atomic>" },
                { "atomic_uint8_t",                                              "<atomic>" },
                { "std::atomic_uint_fast16_t",                                   "<atomic>" },
                { "atomic_uint_fast16_t",                                        "<atomic>" },
                { "std::atomic_uint_fast32_t",                                   "<atomic>" },
                { "atomic_uint_fast32_t",                                        "<atomic>" },
                { "std::atomic_uint_fast64_t",                                   "<atomic>" },
                { "atomic_uint_fast64_t",                                        "<atomic>" },
                { "std::atomic_uint_fast8_t",                                    "<atomic>" },
                { "atomic_uint_fast8_t",                                         "<atomic>" },
                { "std::atomic_uint_least16_t",                                  "<atomic>" },
                { "atomic_uint_least16_t",                                       "<atomic>" },
                { "std::atomic_uint_least32_t",                                  "<atomic>" },
                { "atomic_uint_least32_t",                                       "<atomic>" },
                { "std::atomic_uint_least64_t",                                  "<atomic>" },
                { "atomic_uint_least64_t",                                       "<atomic>" },
                { "std::atomic_uint_least8_t",                                   "<atomic>" },
                { "atomic_uint_least8_t",                                        "<atomic>" },
                { "std::atomic_uintmax_t",                                       "<atomic>" },
                { "atomic_uintmax_t",                                            "<atomic>" },
                { "std::atomic_uintptr_t",                                       "<atomic>" },
                { "atomic_uintptr_t",                                            "<atomic>" },
                { "std::atomic_ullong",                                          "<atomic>" },
                { "atomic_ullong",                                               "<atomic>" },
                { "std::atomic_ulong",                                           "<atomic>" },
                { "atomic_ulong",                                                "<atomic>" },
                { "std::atomic_unsigned_lock_free",                              "<atomic>" },
                { "atomic_unsigned_lock_free",                                   "<atomic>" },
                { "std::atomic_ushort",                                          "<atomic>" },
                { "atomic_ushort",                                               "<atomic>" },
                { "std::atomic_wchar_t",                                         "<atomic>" },
                { "atomic_wchar_t",                                              "<atomic>" },
                { "std::div",                                                    "<cstdlib>" },
                { "std::abort",                                                  "<cstdlib>" },
                { "std::ranges::binary_search",                                  "<algorithm>" },
                { "std::ranges::equal_range",                                    "<algorithm>" },
                { "std::ranges::lower_bound",                                    "<algorithm>" },
                { "std::ranges::upper_bound",                                    "<algorithm>" },
                { "std::unwrap_reference_t",                                     "<type_traits>" },
                { "localtime_r",                                                 "<ctime>" },
                { "localtime_s",                                                 "<ctime>" },
                { "gmtime_r",                                                    "<ctime>" },
                { "gmtime_s",                                                    "<ctime>" },
                { "std::placeholders::_1",                                       "<functional>" },
                { "std::placeholders::_2",                                       "<functional>" },
                { "std::placeholders::_3",                                       "<functional>" },
                { "std::placeholders::_4",                                       "<functional>" },
                { "std::placeholders::_5",                                       "<functional>" },
                { "std::placeholders::_6",                                       "<functional>" },
                { "std::placeholders::_7",                                       "<functional>" },
                { "std::placeholders::_8",                                       "<functional>" },
                { "std::placeholders::_9",                                       "<functional>" },
                { "std::placeholders::_10",                                      "<functional>" },
                { "std::placeholders::_11",                                      "<functional>" },
                { "std::placeholders::_12",                                      "<functional>" },
                { "std::placeholders::_13",                                      "<functional>" },
                { "std::placeholders::_14",                                      "<functional>" },
                { "std::placeholders::_15",                                      "<functional>" },
                { "std::placeholders::_16",                                      "<functional>" },
                { "std::placeholders::_17",                                      "<functional>" },
                { "std::placeholders::_18",                                      "<functional>" },
                { "std::placeholders::_19",                                      "<functional>" },
                { "std::placeholders::_20",                                      "<functional>" },
                { "std::placeholders::_21",                                      "<functional>" },
                { "std::placeholders::_22",                                      "<functional>" },
                { "std::placeholders::_23",                                      "<functional>" },
                { "std::placeholders::_24",                                      "<functional>" },
                { "std::placeholders::_25",                                      "<functional>" },
                { "std::placeholders::_26",                                      "<functional>" },
                { "std::placeholders::_27",                                      "<functional>" },
                { "std::placeholders::_28",                                      "<functional>" },
                { "std::placeholders::_29",                                      "<functional>" },
                { "NULL",                                                        "<cstddef>" },
                { "PRId8",                                                       "<cinttypes>" },
                { "PRId16",                                                      "<cinttypes>" },
                { "PRId32",                                                      "<cinttypes>" },
                { "PRId64",                                                      "<cinttypes>" },
                { "PRIdLEAST8",                                                  "<cinttypes>" },
                { "PRIdLEAST16",                                                 "<cinttypes>" },
                { "PRIdLEAST32",                                                 "<cinttypes>" },
                { "PRIdLEAST64",                                                 "<cinttypes>" },
                { "PRIdFAST8",                                                   "<cinttypes>" },
                { "PRIdFAST16",                                                  "<cinttypes>" },
                { "PRIdFAST32",                                                  "<cinttypes>" },
                { "PRIdFAST64",                                                  "<cinttypes>" },
                { "PRIdMAX",                                                     "<cinttypes>" },
                { "PRIdPTR",                                                     "<cinttypes>" },
                { "PRIi8",                                                       "<cinttypes>" },
                { "PRIi16",                                                      "<cinttypes>" },
                { "PRIi32",                                                      "<cinttypes>" },
                { "PRIi64",                                                      "<cinttypes>" },
                { "PRIiLEAST8",                                                  "<cinttypes>" },
                { "PRIiLEAST16",                                                 "<cinttypes>" },
                { "PRIiLEAST32",                                                 "<cinttypes>" },
                { "PRIiLEAST64",                                                 "<cinttypes>" },
                { "PRIiFAST8",                                                   "<cinttypes>" },
                { "PRIiFAST16",                                                  "<cinttypes>" },
                { "PRIiFAST32",                                                  "<cinttypes>" },
                { "PRIiFAST64",                                                  "<cinttypes>" },
                { "PRIiMAX",                                                     "<cinttypes>" },
                { "PRIiPTR",                                                     "<cinttypes>" },
                { "PRIu8",                                                       "<cinttypes>" },
                { "PRIu16",                                                      "<cinttypes>" },
                { "PRIu32",                                                      "<cinttypes>" },
                { "PRIu64",                                                      "<cinttypes>" },
                { "PRIuLEAST8",                                                  "<cinttypes>" },
                { "PRIuLEAST16",                                                 "<cinttypes>" },
                { "PRIuLEAST32",                                                 "<cinttypes>" },
                { "PRIuLEAST64",                                                 "<cinttypes>" },
                { "PRIuFAST8",                                                   "<cinttypes>" },
                { "PRIuFAST16",                                                  "<cinttypes>" },
                { "PRIuFAST32",                                                  "<cinttypes>" },
                { "PRIuFAST64",                                                  "<cinttypes>" },
                { "PRIuMAX",                                                     "<cinttypes>" },
                { "PRIuPTR",                                                     "<cinttypes>" },
                { "PRIo8",                                                       "<cinttypes>" },
                { "PRIo16",                                                      "<cinttypes>" },
                { "PRIo32",                                                      "<cinttypes>" },
                { "PRIo64",                                                      "<cinttypes>" },
                { "PRIoLEAST8",                                                  "<cinttypes>" },
                { "PRIoLEAST16",                                                 "<cinttypes>" },
                { "PRIoLEAST32",                                                 "<cinttypes>" },
                { "PRIoLEAST64",                                                 "<cinttypes>" },
                { "PRIoFAST8",                                                   "<cinttypes>" },
                { "PRIoFAST16",                                                  "<cinttypes>" },
                { "PRIoFAST32",                                                  "<cinttypes>" },
                { "PRIoFAST64",                                                  "<cinttypes>" },
                { "PRIoMAX",                                                     "<cinttypes>" },
                { "PRIoPTR",                                                     "<cinttypes>" },
                { "PRIx8",                                                       "<cinttypes>" },
                { "PRIx16",                                                      "<cinttypes>" },
                { "PRIx32",                                                      "<cinttypes>" },
                { "PRIx64",                                                      "<cinttypes>" },
                { "PRIxLEAST8",                                                  "<cinttypes>" },
                { "PRIxLEAST16",                                                 "<cinttypes>" },
                { "PRIxLEAST32",                                                 "<cinttypes>" },
                { "PRIxLEAST64",                                                 "<cinttypes>" },
                { "PRIxFAST8",                                                   "<cinttypes>" },
                { "PRIxFAST16",                                                  "<cinttypes>" },
                { "PRIxFAST32",                                                  "<cinttypes>" },
                { "PRIxFAST64",                                                  "<cinttypes>" },
                { "PRIxMAX",                                                     "<cinttypes>" },
                { "PRIxPTR",                                                     "<cinttypes>" },
                { "PRIX8",                                                       "<cinttypes>" },
                { "PRIX16",                                                      "<cinttypes>" },
                { "PRIX32",                                                      "<cinttypes>" },
                { "PRIX64",                                                      "<cinttypes>" },
                { "PRIXLEAST8",                                                  "<cinttypes>" },
                { "PRIXLEAST16",                                                 "<cinttypes>" },
                { "PRIXLEAST32",                                                 "<cinttypes>" },
                { "PRIXLEAST64",                                                 "<cinttypes>" },
                { "PRIXFAST8",                                                   "<cinttypes>" },
                { "PRIXFAST16",                                                  "<cinttypes>" },
                { "PRIXFAST32",                                                  "<cinttypes>" },
                { "PRIXFAST64",                                                  "<cinttypes>" },
                { "PRIXMAX",                                                     "<cinttypes>" },
                { "PRIXPTR",                                                     "<cinttypes>" },
                { "SCNd8",                                                       "<cinttypes>" },
                { "SCNd16",                                                      "<cinttypes>" },
                { "SCNd32",                                                      "<cinttypes>" },
                { "SCNd64",                                                      "<cinttypes>" },
                { "SCNdLEAST8",                                                  "<cinttypes>" },
                { "SCNdLEAST16",                                                 "<cinttypes>" },
                { "SCNdLEAST32",                                                 "<cinttypes>" },
                { "SCNdLEAST64",                                                 "<cinttypes>" },
                { "SCNdFAST8",                                                   "<cinttypes>" },
                { "SCNdFAST16",                                                  "<cinttypes>" },
                { "SCNdFAST32",                                                  "<cinttypes>" },
                { "SCNdFAST64",                                                  "<cinttypes>" },
                { "SCNdMAX",                                                     "<cinttypes>" },
                { "SCNdPTR",                                                     "<cinttypes>" },
                { "SCNi8",                                                       "<cinttypes>" },
                { "SCNi16",                                                      "<cinttypes>" },
                { "SCNi32",                                                      "<cinttypes>" },
                { "SCNi64",                                                      "<cinttypes>" },
                { "SCNiLEAST8",                                                  "<cinttypes>" },
                { "SCNiLEAST16",                                                 "<cinttypes>" },
                { "SCNiLEAST32",                                                 "<cinttypes>" },
                { "SCNiLEAST64",                                                 "<cinttypes>" },
                { "SCNiFAST8",                                                   "<cinttypes>" },
                { "SCNiFAST16",                                                  "<cinttypes>" },
                { "SCNiFAST32",                                                  "<cinttypes>" },
                { "SCNiFAST64",                                                  "<cinttypes>" },
                { "SCNiMAX",                                                     "<cinttypes>" },
                { "SCNiPTR",                                                     "<cinttypes>" },
                { "SCNu8",                                                       "<cinttypes>" },
                { "SCNu16",                                                      "<cinttypes>" },
                { "SCNu32",                                                      "<cinttypes>" },
                { "SCNu64",                                                      "<cinttypes>" },
                { "SCNuLEAST8",                                                  "<cinttypes>" },
                { "SCNuLEAST16",                                                 "<cinttypes>" },
                { "SCNuLEAST32",                                                 "<cinttypes>" },
                { "SCNuLEAST64",                                                 "<cinttypes>" },
                { "SCNuFAST8",                                                   "<cinttypes>" },
                { "SCNuFAST16",                                                  "<cinttypes>" },
                { "SCNuFAST32",                                                  "<cinttypes>" },
                { "SCNuFAST64",                                                  "<cinttypes>" },
                { "SCNuMAX",                                                     "<cinttypes>" },
                { "SCNuPTR",                                                     "<cinttypes>" },
                { "SCNo8",                                                       "<cinttypes>" },
                { "SCNo16",                                                      "<cinttypes>" },
                { "SCNo32",                                                      "<cinttypes>" },
                { "SCNo64",                                                      "<cinttypes>" },
                { "SCNoLEAST8",                                                  "<cinttypes>" },
                { "SCNoLEAST16",                                                 "<cinttypes>" },
                { "SCNoLEAST32",                                                 "<cinttypes>" },
                { "SCNoLEAST64",                                                 "<cinttypes>" },
                { "SCNoFAST8",                                                   "<cinttypes>" },
                { "SCNoFAST16",                                                  "<cinttypes>" },
                { "SCNoFAST32",                                                  "<cinttypes>" },
                { "SCNoFAST64",                                                  "<cinttypes>" },
                { "SCNoMAX",                                                     "<cinttypes>" },
                { "SCNoPTR",                                                     "<cinttypes>" },
                { "SCNx8",                                                       "<cinttypes>" },
                { "SCNx16",                                                      "<cinttypes>" },
                { "SCNx32",                                                      "<cinttypes>" },
                { "SCNx64",                                                      "<cinttypes>" },
                { "SCNxLEAST8",                                                  "<cinttypes>" },
                { "SCNxLEAST16",                                                 "<cinttypes>" },
                { "SCNxLEAST32",                                                 "<cinttypes>" },
                { "SCNxLEAST64",                                                 "<cinttypes>" },
                { "SCNxFAST8",                                                   "<cinttypes>" },
                { "SCNxFAST16",                                                  "<cinttypes>" },
                { "SCNxFAST32",                                                  "<cinttypes>" },
                { "SCNxFAST64",                                                  "<cinttypes>" },
                { "SCNxMAX",                                                     "<cinttypes>" },
                { "SCNxPTR",                                                     "<cinttypes>" },
                { "INT8_C",                                                      "<cstdint>" },
                { "INT16_C",                                                     "<cstdint>" },
                { "INT32_C",                                                     "<cstdint>" },
                { "INT64_C",                                                     "<cstdint>" },
                { "INTMAX_C",                                                    "<cstdint>" },
                { "UINT8_C",                                                     "<cstdint>" },
                { "UINT16_C",                                                    "<cstdint>" },
                { "UINT32_C",                                                    "<cstdint>" },
                { "UINT64_C",                                                    "<cstdint>" },
                { "UINTMAX_C",                                                   "<cstdint>" },
                { "ATOMIC_BOOL_LOCK_FREE",                                       "<atomic>" },
                { "ATOMIC_CHAR16_T_LOCK_FREE",                                   "<atomic>" },
                { "ATOMIC_CHAR32_T_LOCK_FREE",                                   "<atomic>" },
                { "ATOMIC_CHAR8_T_LOCK_FREE",                                    "<atomic>" },
                { "ATOMIC_CHAR_LOCK_FREE",                                       "<atomic>" },
                { "ATOMIC_FLAG_INIT",                                            "<atomic>" },
                { "ATOMIC_INT_LOCK_FREE",                                        "<atomic>" },
                { "ATOMIC_LLONG_LOCK_FREE",                                      "<atomic>" },
                { "ATOMIC_LONG_LOCK_FREE",                                       "<atomic>" },
                { "ATOMIC_POINTER_LOCK_FREE",                                    "<atomic>" },
                { "ATOMIC_SHORT_LOCK_FREE",                                      "<atomic>" },
                { "ATOMIC_VAR_INIT",                                             "<atomic>" },
                { "ATOMIC_WCHAR_T_LOCK_FREE",                                    "<atomic>" },
                { "BUFSIZ",                                                      "<cstdio>" },
                { "CHAR_BIT",                                                    "<climits>" },
                { "CHAR_MAX",                                                    "<climits>" },
                { "CHAR_MIN",                                                    "<climits>" },
                { "CLOCKS_PER_SEC",                                              "<ctime>" },
                { "DBL_DECIMAL_DIG",                                             "<cfloat>" },
                { "DBL_DIG",                                                     "<cfloat>" },
                { "DBL_EPSILON",                                                 "<cfloat>" },
                { "DBL_HAS_SUBNORM",                                             "<cfloat>" },
                { "DBL_MANT_DIG",                                                "<cfloat>" },
                { "DBL_MAX",                                                     "<cfloat>" },
                { "DBL_MAX_10_EXP",                                              "<cfloat>" },
                { "DBL_MAX_EXP",                                                 "<cfloat>" },
                { "DBL_MIN",                                                     "<cfloat>" },
                { "DBL_MIN_10_EXP",                                              "<cfloat>" },
                { "DBL_MIN_EXP",                                                 "<cfloat>" },
                { "DBL_TRUE_MIN",                                                "<cfloat>" },
                { "DECIMAL_DIG",                                                 "<cfloat>" },
                { "E2BIG",                                                       "<cerrno>" },
                { "EACCES",                                                      "<cerrno>" },
                { "EADDRINUSE",                                                  "<cerrno>" },
                { "EADDRNOTAVAIL",                                               "<cerrno>" },
                { "EAFNOSUPPORT",                                                "<cerrno>" },
                { "EAGAIN",                                                      "<cerrno>" },
                { "EALREADY",                                                    "<cerrno>" },
                { "EBADF",                                                       "<cerrno>" },
                { "EBADMSG",                                                     "<cerrno>" },
                { "EBUSY",                                                       "<cerrno>" },
                { "ECANCELED",                                                   "<cerrno>" },
                { "ECHILD",                                                      "<cerrno>" },
                { "ECONNABORTED",                                                "<cerrno>" },
                { "ECONNREFUSED",                                                "<cerrno>" },
                { "ECONNRESET",                                                  "<cerrno>" },
                { "EDEADLK",                                                     "<cerrno>" },
                { "EDESTADDRREQ",                                                "<cerrno>" },
                { "EDOM",                                                        "<cerrno>" },
                { "EEXIST",                                                      "<cerrno>" },
                { "EFAULT",                                                      "<cerrno>" },
                { "EFBIG",                                                       "<cerrno>" },
                { "EHOSTUNREACH",                                                "<cerrno>" },
                { "EIDRM",                                                       "<cerrno>" },
                { "EILSEQ",                                                      "<cerrno>" },
                { "EINPROGRESS",                                                 "<cerrno>" },
                { "EINTR",                                                       "<cerrno>" },
                { "EINVAL",                                                      "<cerrno>" },
                { "EIO",                                                         "<cerrno>" },
                { "EISCONN",                                                     "<cerrno>" },
                { "EISDIR",                                                      "<cerrno>" },
                { "ELOOP",                                                       "<cerrno>" },
                { "EMFILE",                                                      "<cerrno>" },
                { "EMLINK",                                                      "<cerrno>" },
                { "EMSGSIZE",                                                    "<cerrno>" },
                { "ENAMETOOLONG",                                                "<cerrno>" },
                { "ENETDOWN",                                                    "<cerrno>" },
                { "ENETRESET",                                                   "<cerrno>" },
                { "ENETUNREACH",                                                 "<cerrno>" },
                { "ENFILE",                                                      "<cerrno>" },
                { "ENOBUFS",                                                     "<cerrno>" },
                { "ENODATA",                                                     "<cerrno>" },
                { "ENODEV",                                                      "<cerrno>" },
                { "ENOENT",                                                      "<cerrno>" },
                { "ENOEXEC",                                                     "<cerrno>" },
                { "ENOLCK",                                                      "<cerrno>" },
                { "ENOLINK",                                                     "<cerrno>" },
                { "ENOMEM",                                                      "<cerrno>" },
                { "ENOMSG",                                                      "<cerrno>" },
                { "ENOPROTOOPT",                                                 "<cerrno>" },
                { "ENOSPC",                                                      "<cerrno>" },
                { "ENOSR",                                                       "<cerrno>" },
                { "ENOSTR",                                                      "<cerrno>" },
                { "ENOSYS",                                                      "<cerrno>" },
                { "ENOTCONN",                                                    "<cerrno>" },
                { "ENOTDIR",                                                     "<cerrno>" },
                { "ENOTEMPTY",                                                   "<cerrno>" },
                { "ENOTRECOVERABLE",                                             "<cerrno>" },
                { "ENOTSOCK",                                                    "<cerrno>" },
                { "ENOTSUP",                                                     "<cerrno>" },
                { "ENOTTY",                                                      "<cerrno>" },
                { "ENXIO",                                                       "<cerrno>" },
                { "EOF",                                                         "<cstdio>" },
                { "EOPNOTSUPP",                                                  "<cerrno>" },
                { "EOVERFLOW",                                                   "<cerrno>" },
                { "EOWNERDEAD",                                                  "<cerrno>" },
                { "EPERM",                                                       "<cerrno>" },
                { "EPIPE",                                                       "<cerrno>" },
                { "EPROTO",                                                      "<cerrno>" },
                { "EPROTONOSUPPORT",                                             "<cerrno>" },
                { "EPROTOTYPE",                                                  "<cerrno>" },
                { "ERANGE",                                                      "<cerrno>" },
                { "EROFS",                                                       "<cerrno>" },
                { "ESPIPE",                                                      "<cerrno>" },
                { "ESRCH",                                                       "<cerrno>" },
                { "ETIME",                                                       "<cerrno>" },
                { "ETIMEDOUT",                                                   "<cerrno>" },
                { "ETXTBSY",                                                     "<cerrno>" },
                { "EWOULDBLOCK",                                                 "<cerrno>" },
                { "EXDEV",                                                       "<cerrno>" },
                { "EXIT_FAILURE",                                                "<cstdlib>" },
                { "EXIT_SUCCESS",                                                "<cstdlib>" },
                { "FE_ALL_EXCEPT",                                               "<cfenv>" },
                { "FE_DFL_ENV",                                                  "<cfenv>" },
                { "FE_DIVBYZERO",                                                "<cfenv>" },
                { "FE_DOWNWARD",                                                 "<cfenv>" },
                { "FE_INEXACT",                                                  "<cfenv>" },
                { "FE_INVALID",                                                  "<cfenv>" },
                { "FE_OVERFLOW",                                                 "<cfenv>" },
                { "FE_TONEAREST",                                                "<cfenv>" },
                { "FE_TOWARDZERO",                                               "<cfenv>" },
                { "FE_UNDERFLOW",                                                "<cfenv>" },
                { "FE_UPWARD",                                                   "<cfenv>" },
                { "FILENAME_MAX",                                                "<cstdio>" },
                { "FLT_DECIMAL_DIG",                                             "<cfloat>" },
                { "FLT_DIG",                                                     "<cfloat>" },
                { "FLT_EPSILON",                                                 "<cfloat>" },
                { "FLT_EVAL_METHOD",                                             "<cfloat>" },
                { "FLT_HAS_SUBNORM",                                             "<cfloat>" },
                { "FLT_MANT_DIG",                                                "<cfloat>" },
                { "FLT_MAX",                                                     "<cfloat>" },
                { "FLT_MAX_10_EXP",                                              "<cfloat>" },
                { "FLT_MAX_EXP",                                                 "<cfloat>" },
                { "FLT_MIN",                                                     "<cfloat>" },
                { "FLT_MIN_10_EXP",                                              "<cfloat>" },
                { "FLT_MIN_EXP",                                                 "<cfloat>" },
                { "FLT_RADIX",                                                   "<cfloat>" },
                { "FLT_ROUNDS",                                                  "<cfloat>" },
                { "FLT_TRUE_MIN",                                                "<cfloat>" },
                { "FOPEN_MAX",                                                   "<cstdio>" },
                { "FP_FAST_FMA",                                                 "<cmath>" },
                { "FP_FAST_FMAF",                                                "<cmath>" },
                { "FP_FAST_FMAL",                                                "<cmath>" },
                { "FP_ILOGB0",                                                   "<cmath>" },
                { "FP_ILOGBNAN",                                                 "<cmath>" },
                { "FP_INFINITE",                                                 "<cmath>" },
                { "FP_NAN",                                                      "<cmath>" },
                { "FP_NORMAL",                                                   "<cmath>" },
                { "FP_SUBNORMAL",                                                "<cmath>" },
                { "FP_ZERO",                                                     "<cmath>" },
                { "HUGE_VAL",                                                    "<cmath>" },
                { "HUGE_VALF",                                                   "<cmath>" },
                { "HUGE_VALL",                                                   "<cmath>" },
                { "INFINITY",                                                    "<cmath>" },
                { "INT16_MAX",                                                   "<cstdint>" },
                { "INT16_MIN",                                                   "<cstdint>" },
                { "INT32_MAX",                                                   "<cstdint>" },
                { "INT32_MIN",                                                   "<cstdint>" },
                { "INT64_MAX",                                                   "<cstdint>" },
                { "INT64_MIN",                                                   "<cstdint>" },
                { "INT8_MAX",                                                    "<cstdint>" },
                { "INT8_MIN",                                                    "<cstdint>" },
                { "INTMAX_MAX",                                                  "<cstdint>" },
                { "INTMAX_MIN",                                                  "<cstdint>" },
                { "INTPTR_MAX",                                                  "<cstdint>" },
                { "INTPTR_MIN",                                                  "<cstdint>" },
                { "INT_FAST16_MAX",                                              "<cstdint>" },
                { "INT_FAST16_MIN",                                              "<cstdint>" },
                { "INT_FAST32_MAX",                                              "<cstdint>" },
                { "INT_FAST32_MIN",                                              "<cstdint>" },
                { "INT_FAST64_MAX",                                              "<cstdint>" },
                { "INT_FAST64_MIN",                                              "<cstdint>" },
                { "INT_FAST8_MAX",                                               "<cstdint>" },
                { "INT_FAST8_MIN",                                               "<cstdint>" },
                { "INT_LEAST16_MAX",                                             "<cstdint>" },
                { "INT_LEAST16_MIN",                                             "<cstdint>" },
                { "INT_LEAST32_MAX",                                             "<cstdint>" },
                { "INT_LEAST32_MIN",                                             "<cstdint>" },
                { "INT_LEAST64_MAX",                                             "<cstdint>" },
                { "INT_LEAST64_MIN",                                             "<cstdint>" },
                { "INT_LEAST8_MAX",                                              "<cstdint>" },
                { "INT_LEAST8_MIN",                                              "<cstdint>" },
                { "INT_MAX",                                                     "<climits>" },
                { "INT_MIN",                                                     "<climits>" },
                { "LC_ALL",                                                      "<clocale>" },
                { "LC_COLLATE",                                                  "<clocale>" },
                { "LC_CTYPE",                                                    "<clocale>" },
                { "LC_MONETARY",                                                 "<clocale>" },
                { "LC_NUMERIC",                                                  "<clocale>" },
                { "LC_TIME",                                                     "<clocale>" },
                { "LDBL_DECIMAL_DIG",                                            "<cfloat>" },
                { "LDBL_DIG",                                                    "<cfloat>" },
                { "LDBL_EPSILON",                                                "<cfloat>" },
                { "LDBL_HAS_SUBNORM",                                            "<cfloat>" },
                { "LDBL_MANT_DIG",                                               "<cfloat>" },
                { "LDBL_MAX",                                                    "<cfloat>" },
                { "LDBL_MAX_10_EXP",                                             "<cfloat>" },
                { "LDBL_MAX_EXP",                                                "<cfloat>" },
                { "LDBL_MIN",                                                    "<cfloat>" },
                { "LDBL_MIN_10_EXP",                                             "<cfloat>" },
                { "LDBL_MIN_EXP",                                                "<cfloat>" },
                { "LDBL_TRUE_MIN",                                               "<cfloat>" },
                { "LLONG_MAX",                                                   "<climits>" },
                { "LLONG_MIN",                                                   "<climits>" },
                { "LONG_MAX",                                                    "<climits>" },
                { "LONG_MIN",                                                    "<climits>" },
                { "L_tmpnam",                                                    "<cstdio>" },
                { "MATH_ERREXCEPT",                                              "<cmath>" },
                { "MATH_ERRNO",                                                  "<cmath>" },
                { "MB_CUR_MAX",                                                  "<cstdlib>" },
                { "MB_LEN_MAX",                                                  "<climits>" },
                { "NAN",                                                         "<cmath>" },
                { "ONCE_FLAG_INIT",                                              "<mutex>" },
                { "PTRDIFF_MAX",                                                 "<cstdint>" },
                { "PTRDIFF_MIN",                                                 "<cstdint>" },
                { "RAND_MAX",                                                    "<cstdlib>" },
                { "SCHAR_MAX",                                                   "<climits>" },
                { "SCHAR_MIN",                                                   "<climits>" },
                { "SEEK_CUR",                                                    "<cstdio>" },
                { "SEEK_END",                                                    "<cstdio>" },
                { "SEEK_SET",                                                    "<cstdio>" },
                { "SHRT_MAX",                                                    "<climits>" },
                { "SHRT_MIN",                                                    "<climits>" },
                { "SIGABRT",                                                     "<csignal>" },
                { "SIGFPE",                                                      "<csignal>" },
                { "SIGILL",                                                      "<csignal>" },
                { "SIGINT",                                                      "<csignal>" },
                { "SIGSEGV",                                                     "<csignal>" },
                { "SIGTERM",                                                     "<csignal>" },
                { "SIG_ATOMIC_MAX",                                              "<cstdint>" },
                { "SIG_ATOMIC_MIN",                                              "<cstdint>" },
                { "SIG_DFL",                                                     "<csignal>" },
                { "SIG_ERR",                                                     "<csignal>" },
                { "SIG_IGN",                                                     "<csignal>" },
                { "SIZE_MAX",                                                    "<cstdint>" },
                { "TIME_UTC",                                                    "<ctime>" },
                { "TMP_MAX",                                                     "<cstdio>" },
                { "UCHAR_MAX",                                                   "<climits>" },
                { "UINT16_MAX",                                                  "<cstdint>" },
                { "UINT32_MAX",                                                  "<cstdint>" },
                { "UINT64_MAX",                                                  "<cstdint>" },
                { "UINT8_MAX",                                                   "<cstdint>" },
                { "UINTMAX_MAX",                                                 "<cstdint>" },
                { "UINTPTR_MAX",                                                 "<cstdint>" },
                { "UINT_FAST16_MAX",                                             "<cstdint>" },
                { "UINT_FAST32_MAX",                                             "<cstdint>" },
                { "UINT_FAST64_MAX",                                             "<cstdint>" },
                { "UINT_FAST8_MAX",                                              "<cstdint>" },
                { "UINT_LEAST16_MAX",                                            "<cstdint>" },
                { "UINT_LEAST32_MAX",                                            "<cstdint>" },
                { "UINT_LEAST64_MAX",                                            "<cstdint>" },
                { "UINT_LEAST8_MAX",                                             "<cstdint>" },
                { "UINT_MAX",                                                    "<climits>" },
                { "ULLONG_MAX",                                                  "<climits>" },
                { "ULONG_MAX",                                                   "<climits>" },
                { "USHRT_MAX",                                                   "<climits>" },
                { "WEOF",                                                        "<cwchar>" },
                { "WINT_MAX",                                                    "<cstdint>" },
                { "WINT_MIN",                                                    "<cstdint>" },
                { "_IOFBF",                                                      "<cstdio>" },
                { "_IOLBF",                                                      "<cstdio>" },
                { "_IONBF",                                                      "<cstdio>" },
                { "assert",                                                      "<cassert>" },
                { "errno",                                                       "<cerrno>" },
                { "math_errhandling",                                            "<cmath>" },
                { "offsetof",                                                    "<cstddef>" },
                { "setjmp",                                                      "<csetjmp>" },
                { "stderr",                                                      "<cstdio>" },
                { "stdin",                                                       "<cstdio>" },
                { "stdout",                                                      "<cstdio>" },
                { "va_arg",                                                      "<cstdarg>" },
                { "va_copy",                                                     "<cstdarg>" },
                { "va_end",                                                      "<cstdarg>" },
                { "va_start",                                                    "<cstdarg>" },
                { "std::FILE",                                                   "<cstdio>" },
                { "FILE",                                                        "<cstdio>" },
                { "std::_Exit",                                                  "<cstdlib>" },
                { "_Exit",                                                       "<cstdlib>" },
                { "std::accumulate",                                             "<numeric>" },
                { "std::acos",                                                   "<cmath>" },
                { "acos",                                                        "<cmath>" },
                { "std::acosf",                                                  "<cmath>" },
                { "acosf",                                                       "<cmath>" },
                { "std::acosh",                                                  "<cmath>" },
                { "acosh",                                                       "<cmath>" },
                { "std::acoshf",                                                 "<cmath>" },
                { "acoshf",                                                      "<cmath>" },
                { "std::acoshl",                                                 "<cmath>" },
                { "acoshl",                                                      "<cmath>" },
                { "std::acosl",                                                  "<cmath>" },
                { "acosl",                                                       "<cmath>" },
                { "std::add_const",                                              "<type_traits>" },
                { "std::add_const_t",                                            "<type_traits>" },
                { "std::add_cv",                                                 "<type_traits>" },
                { "std::add_cv_t",                                               "<type_traits>" },
                { "std::add_lvalue_reference",                                   "<type_traits>" },
                { "std::add_lvalue_reference_t",                                 "<type_traits>" },
                { "std::add_pointer",                                            "<type_traits>" },
                { "std::add_pointer_t",                                          "<type_traits>" },
                { "std::add_rvalue_reference",                                   "<type_traits>" },
                { "std::add_rvalue_reference_t",                                 "<type_traits>" },
                { "std::add_sat",                                                "<numeric>" },
                { "std::add_volatile",                                           "<type_traits>" },
                { "std::add_volatile_t",                                         "<type_traits>" },
                { "std::addressof",                                              "<memory>" },
                { "std::adjacent_difference",                                    "<numeric>" },
                { "std::adjacent_find",                                          "<algorithm>" },
                { "std::adopt_lock",                                             "<mutex>" },
                { "std::adopt_lock_t",                                           "<mutex>" },
                { "std::advance",                                                "<iterator>" },
                { "std::align",                                                  "<memory>" },
                { "std::align_val_t",                                            "<new>" },
                { "std::aligned_alloc",                                          "<cstdlib>" },
                { "aligned_alloc",                                               "<cstdlib>" },
                { "std::aligned_storage",                                        "<type_traits>" },
                { "std::aligned_storage_t",                                      "<type_traits>" },
                { "std::aligned_union",                                          "<type_traits>" },
                { "std::aligned_union_t",                                        "<type_traits>" },
                { "std::alignment_of",                                           "<type_traits>" },
                { "std::alignment_of_v",                                         "<type_traits>" },
                { "std::all_of",                                                 "<algorithm>" },
                { "std::allocate_shared",                                        "<memory>" },
                { "std::allocate_shared_for_overwrite",                          "<memory>" },
                { "std::allocation_result",                                      "<memory>" },
                { "std::allocator",                                              "<memory>" },
                { "std::allocator_arg",                                          "<memory>" },
                { "std::allocator_arg_t",                                        "<memory>" },
                { "std::allocator_traits",                                       "<memory>" },
                { "std::any",                                                    "<any>" },
                { "std::any_cast",                                               "<any>" },
                { "std::any_of",                                                 "<algorithm>" },
                { "std::apply",                                                  "<tuple>" },
                { "std::arg",                                                    "<complex>" },
                { "std::array",                                                  "<array>" },
                { "std::as_bytes",                                               "<span>" },
                { "std::as_const",                                               "<utility>" },
                { "std::as_writable_bytes",                                      "<span>" },
                { "std::asctime",                                                "<ctime>" },
                { "asctime",                                                     "<ctime>" },
                { "std::asin",                                                   "<cmath>" },
                { "asin",                                                        "<cmath>" },
                { "std::asinf",                                                  "<cmath>" },
                { "asinf",                                                       "<cmath>" },
                { "std::asinh",                                                  "<cmath>" },
                { "asinh",                                                       "<cmath>" },
                { "std::asinhf",                                                 "<cmath>" },
                { "asinhf",                                                      "<cmath>" },
                { "std::asinhl",                                                 "<cmath>" },
                { "asinhl",                                                      "<cmath>" },
                { "std::asinl",                                                  "<cmath>" },
                { "asinl",                                                       "<cmath>" },
                { "std::assignable_from",                                        "<concepts>" },
                { "std::assoc_laguerre",                                         "<cmath>" },
                { "std::assoc_laguerref",                                        "<cmath>" },
                { "std::assoc_laguerrel",                                        "<cmath>" },
                { "std::assoc_legendre",                                         "<cmath>" },
                { "std::assoc_legendref",                                        "<cmath>" },
                { "std::assoc_legendrel",                                        "<cmath>" },
                { "std::assume_aligned",                                         "<memory>" },
                { "std::async",                                                  "<future>" },
                { "std::at_quick_exit",                                          "<cstdlib>" },
                { "at_quick_exit",                                               "<cstdlib>" },
                { "std::atan",                                                   "<cmath>" },
                { "atan",                                                        "<cmath>" },
                { "std::atan2",                                                  "<cmath>" },
                { "atan2",                                                       "<cmath>" },
                { "std::atan2f",                                                 "<cmath>" },
                { "atan2f",                                                      "<cmath>" },
                { "std::atan2l",                                                 "<cmath>" },
                { "atan2l",                                                      "<cmath>" },
                { "std::atanf",                                                  "<cmath>" },
                { "atanf",                                                       "<cmath>" },
                { "std::atanh",                                                  "<cmath>" },
                { "atanh",                                                       "<cmath>" },
                { "std::atanhf",                                                 "<cmath>" },
                { "atanhf",                                                      "<cmath>" },
                { "std::atanhl",                                                 "<cmath>" },
                { "atanhl",                                                      "<cmath>" },
                { "std::atanl",                                                  "<cmath>" },
                { "atanl",                                                       "<cmath>" },
                { "std::atexit",                                                 "<cstdlib>" },
                { "atexit",                                                      "<cstdlib>" },
                { "std::atof",                                                   "<cstdlib>" },
                { "atof",                                                        "<cstdlib>" },
                { "std::atoi",                                                   "<cstdlib>" },
                { "atoi",                                                        "<cstdlib>" },
                { "std::atol",                                                   "<cstdlib>" },
                { "atol",                                                        "<cstdlib>" },
                { "std::atoll",                                                  "<cstdlib>" },
                { "atoll",                                                       "<cstdlib>" },
                { "std::atomic_compare_exchange_strong",                         "<atomic>" },
                { "std::atomic_compare_exchange_strong_explicit",                "<atomic>" },
                { "std::atomic_compare_exchange_weak",                           "<atomic>" },
                { "std::atomic_compare_exchange_weak_explicit",                  "<atomic>" },
                { "std::atomic_exchange",                                        "<atomic>" },
                { "std::atomic_exchange_explicit",                               "<atomic>" },
                { "std::atomic_fetch_add",                                       "<atomic>" },
                { "std::atomic_fetch_add_explicit",                              "<atomic>" },
                { "std::atomic_fetch_and",                                       "<atomic>" },
                { "std::atomic_fetch_and_explicit",                              "<atomic>" },
                { "std::atomic_fetch_max",                                       "<atomic>" },
                { "std::atomic_fetch_max_explicit",                              "<atomic>" },
                { "std::atomic_fetch_min",                                       "<atomic>" },
                { "std::atomic_fetch_min_explicit",                              "<atomic>" },
                { "std::atomic_fetch_or",                                        "<atomic>" },
                { "std::atomic_fetch_or_explicit",                               "<atomic>" },
                { "std::atomic_fetch_sub",                                       "<atomic>" },
                { "std::atomic_fetch_sub_explicit",                              "<atomic>" },
                { "std::atomic_fetch_xor",                                       "<atomic>" },
                { "std::atomic_fetch_xor_explicit",                              "<atomic>" },
                { "std::atomic_flag",                                            "<atomic>" },
                { "std::atomic_flag_clear",                                      "<atomic>" },
                { "std::atomic_flag_clear_explicit",                             "<atomic>" },
                { "std::atomic_flag_notify_all",                                 "<atomic>" },
                { "std::atomic_flag_notify_one",                                 "<atomic>" },
                { "std::atomic_flag_test",                                       "<atomic>" },
                { "std::atomic_flag_test_and_set",                               "<atomic>" },
                { "std::atomic_flag_test_and_set_explicit",                      "<atomic>" },
                { "std::atomic_flag_test_explicit",                              "<atomic>" },
                { "std::atomic_flag_wait",                                       "<atomic>" },
                { "std::atomic_flag_wait_explicit",                              "<atomic>" },
                { "std::atomic_init",                                            "<atomic>" },
                { "std::atomic_is_lock_free",                                    "<atomic>" },
                { "std::atomic_load",                                            "<atomic>" },
                { "std::atomic_load_explicit",                                   "<atomic>" },
                { "std::atomic_notify_all",                                      "<atomic>" },
                { "std::atomic_notify_one",                                      "<atomic>" },
                { "std::atomic_ref",                                             "<atomic>" },
                { "std::atomic_signal_fence",                                    "<atomic>" },
                { "std::atomic_store",                                           "<atomic>" },
                { "std::atomic_store_explicit",                                  "<atomic>" },
                { "std::atomic_thread_fence",                                    "<atomic>" },
                { "std::atomic_wait",                                            "<atomic>" },
                { "std::atomic_wait_explicit",                                   "<atomic>" },
                { "std::atto",                                                   "<ratio>" },
                { "std::auto_ptr",                                               "<memory>" },
                { "std::back_insert_iterator",                                   "<iterator>" },
                { "std::back_inserter",                                          "<iterator>" },
                { "std::bad_alloc",                                              "<new>" },
                { "std::bad_any_cast",                                           "<any>" },
                { "std::bad_array_new_length",                                   "<new>" },
                { "std::bad_cast",                                               "<typeinfo>" },
                { "std::bad_exception",                                          "<exception>" },
                { "std::bad_expected_access",                                    "<expected>" },
                { "std::bad_function_call",                                      "<functional>" },
                { "std::bad_optional_access",                                    "<optional>" },
                { "std::bad_typeid",                                             "<typeinfo>" },
                { "std::bad_variant_access",                                     "<variant>" },
                { "std::bad_weak_ptr",                                           "<memory>" },
                { "std::barrier",                                                "<barrier>" },
                { "std::basic_common_reference",                                 "<type_traits>" },
                { "std::basic_const_iterator",                                   "<iterator>" },
                { "std::basic_filebuf",                                          "<fstream>" },
                { "std::basic_format_arg",                                       "<format>" },
                { "std::basic_format_args",                                      "<format>" },
                { "std::basic_format_context",                                   "<format>" },
                { "std::basic_format_parse_context",                             "<format>" },
                { "std::basic_format_string",                                    "<format>" },
                { "std::basic_fstream",                                          "<fstream>" },
                { "std::basic_ifstream",                                         "<fstream>" },
                { "std::basic_ios",                                              "<ios>" },
                { "std::basic_iostream",                                         "<istream>" },
                { "std::basic_ispanstream",                                      "<spanstream>" },
                { "std::basic_istream",                                          "<istream>" },
                { "std::basic_istringstream",                                    "<sstream>" },
                { "std::basic_ofstream",                                         "<fstream>" },
                { "std::basic_ospanstream",                                      "<spanstream>" },
                { "std::basic_ostream",                                          "<ostream>" },
                { "std::basic_ostringstream",                                    "<sstream>" },
                { "std::basic_osyncstream",                                      "<syncstream>" },
                { "std::basic_regex",                                            "<regex>" },
                { "std::basic_spanbuf",                                          "<spanstream>" },
                { "std::basic_spanstream",                                       "<spanstream>" },
                { "std::basic_stacktrace",                                       "<stacktrace>" },
                { "std::basic_streambuf",                                        "<streambuf>" },
                { "std::basic_string",                                           "<string>" },
                { "std::basic_string_view",                                      "<string_view>" },
                { "std::basic_stringbuf",                                        "<sstream>" },
                { "std::basic_stringstream",                                     "<sstream>" },
                { "std::basic_syncbuf",                                          "<syncstream>" },
                { "std::bernoulli_distribution",                                 "<random>" },
                { "std::beta",                                                   "<cmath>" },
                { "std::betaf",                                                  "<cmath>" },
                { "std::betal",                                                  "<cmath>" },
                { "std::bidirectional_iterator",                                 "<iterator>" },
                { "std::bidirectional_iterator_tag",                             "<iterator>" },
                { "std::binary_function",                                        "<functional>" },
                { "std::binary_negate",                                          "<functional>" },
                { "std::binary_search",                                          "<algorithm>" },
                { "std::binary_semaphore",                                       "<semaphore>" },
                { "std::bind",                                                   "<functional>" },
                { "std::bind1st",                                                "<functional>" },
                { "std::bind2nd",                                                "<functional>" },
                { "std::bind_back",                                              "<functional>" },
                { "std::bind_front",                                             "<functional>" },
                { "std::binder1st",                                              "<functional>" },
                { "std::binder2nd",                                              "<functional>" },
                { "std::binomial_distribution",                                  "<random>" },
                { "std::bit_and",                                                "<functional>" },
                { "std::bit_cast",                                               "<bit>" },
                { "std::bit_ceil",                                               "<bit>" },
                { "std::bit_floor",                                              "<bit>" },
                { "std::bit_not",                                                "<functional>" },
                { "std::bit_or",                                                 "<functional>" },
                { "std::bit_width",                                              "<bit>" },
                { "std::bit_xor",                                                "<functional>" },
                { "std::bitset",                                                 "<bitset>" },
                { "std::bool_constant",                                          "<type_traits>" },
                { "std::boolalpha",                                              "<ios>" },
                { "std::boyer_moore_horspool_searcher",                          "<functional>" },
                { "std::boyer_moore_searcher",                                   "<functional>" },
                { "std::breakpoint",                                             "<debugging>" },
                { "std::breakpoint_if_debugging",                                "<debugging>" },
                { "std::bsearch",                                                "<cstdlib>" },
                { "bsearch",                                                     "<cstdlib>" },
                { "std::btowc",                                                  "<cwchar>" },
                { "btowc",                                                       "<cwchar>" },
                { "std::byte",                                                   "<cstddef>" },
                { "std::byteswap",                                               "<bit>" },
                { "std::c16rtomb",                                               "<cuchar>" },
                { "c16rtomb",                                                    "<cuchar>" },
                { "std::c32rtomb",                                               "<cuchar>" },
                { "c32rtomb",                                                    "<cuchar>" },
                { "std::c8rtomb",                                                "<cuchar>" },
                { "c8rtomb",                                                     "<cuchar>" },
                { "std::call_once",                                              "<mutex>" },
                { "std::calloc",                                                 "<cstdlib>" },
                { "calloc",                                                      "<cstdlib>" },
                { "std::cauchy_distribution",                                    "<random>" },
                { "std::cbrt",                                                   "<cmath>" },
                { "cbrt",                                                        "<cmath>" },
                { "std::cbrtf",                                                  "<cmath>" },
                { "cbrtf",                                                       "<cmath>" },
                { "std::cbrtl",                                                  "<cmath>" },
                { "cbrtl",                                                       "<cmath>" },
                { "std::ceil",                                                   "<cmath>" },
                { "ceil",                                                        "<cmath>" },
                { "std::ceilf",                                                  "<cmath>" },
                { "ceilf",                                                       "<cmath>" },
                { "std::ceill",                                                  "<cmath>" },
                { "ceill",                                                       "<cmath>" },
                { "std::centi",                                                  "<ratio>" },
                { "std::cerr",                                                   "<iostream>" },
                { "std::char_traits",                                            "<string>" },
                { "std::chars_format",                                           "<charconv>" },
                { "std::chi_squared_distribution",                               "<random>" },
                { "std::cin",                                                    "<iostream>" },
                { "std::clamp",                                                  "<algorithm>" },
                { "std::clearerr",                                               "<cstdio>" },
                { "clearerr",                                                    "<cstdio>" },
                { "std::clock",                                                  "<ctime>" },
                { "clock",                                                       "<ctime>" },
                { "std::clock_t",                                                "<ctime>" },
                { "clock_t",                                                     "<ctime>" },
                { "std::clog",                                                   "<iostream>" },
                { "std::cmatch",                                                 "<regex>" },
                { "std::cmp_equal",                                              "<utility>" },
                { "std::cmp_greater",                                            "<utility>" },
                { "std::cmp_greater_equal",                                      "<utility>" },
                { "std::cmp_less",                                               "<utility>" },
                { "std::cmp_less_equal",                                         "<utility>" },
                { "std::cmp_not_equal",                                          "<utility>" },
                { "std::codecvt",                                                "<locale>" },
                { "std::codecvt_base",                                           "<locale>" },
                { "std::codecvt_byname",                                         "<locale>" },
                { "std::codecvt_mode",                                           "<codecvt>" },
                { "std::codecvt_utf16",                                          "<codecvt>" },
                { "std::codecvt_utf8",                                           "<codecvt>" },
                { "std::codecvt_utf8_utf16",                                     "<codecvt>" },
                { "std::collate",                                                "<locale>" },
                { "std::collate_byname",                                         "<locale>" },
                { "std::common_comparison_category",                             "<compare>" },
                { "std::common_comparison_category_t",                           "<compare>" },
                { "std::common_iterator",                                        "<iterator>" },
                { "std::common_reference",                                       "<type_traits>" },
                { "std::common_reference_t",                                     "<type_traits>" },
                { "std::common_reference_with",                                  "<concepts>" },
                { "std::common_type",                                            "<type_traits>" },
                { "std::common_type_t",                                          "<type_traits>" },
                { "std::common_with",                                            "<concepts>" },
                { "std::comp_ellint_1",                                          "<cmath>" },
                { "std::comp_ellint_1f",                                         "<cmath>" },
                { "std::comp_ellint_1l",                                         "<cmath>" },
                { "std::comp_ellint_2",                                          "<cmath>" },
                { "std::comp_ellint_2f",                                         "<cmath>" },
                { "std::comp_ellint_2l",                                         "<cmath>" },
                { "std::comp_ellint_3",                                          "<cmath>" },
                { "std::comp_ellint_3f",                                         "<cmath>" },
                { "std::comp_ellint_3l",                                         "<cmath>" },
                { "std::compare_partial_order_fallback",                         "<compare>" },
                { "std::compare_strong_order_fallback",                          "<compare>" },
                { "std::compare_three_way_result",                               "<compare>" },
                { "std::compare_three_way_result_t",                             "<compare>" },
                { "std::compare_weak_order_fallback",                            "<compare>" },
                { "std::complex",                                                "<complex>" },
                { "std::condition_variable",                                     "<condition_variable>" },
                { "std::condition_variable_any",                                 "<condition_variable>" },
                { "std::conditional",                                            "<type_traits>" },
                { "std::conditional_t",                                          "<type_traits>" },
                { "std::conj",                                                   "<complex>" },
                { "std::conjunction",                                            "<type_traits>" },
                { "std::conjunction_v",                                          "<type_traits>" },
                { "std::const_iterator",                                         "<iterator>" },
                { "std::const_mem_fun1_ref_t",                                   "<functional>" },
                { "std::const_mem_fun1_t",                                       "<functional>" },
                { "std::const_mem_fun_ref_t",                                    "<functional>" },
                { "std::const_mem_fun_t",                                        "<functional>" },
                { "std::const_pointer_cast",                                     "<memory>" },
                { "std::const_sentinel",                                         "<iterator>" },
                { "std::construct_at",                                           "<memory>" },
                { "std::constructible_from",                                     "<concepts>" },
                { "std::contiguous_iterator",                                    "<iterator>" },
                { "std::contiguous_iterator_tag",                                "<iterator>" },
                { "std::convertible_to",                                         "<concepts>" },
                { "std::copy",                                                   "<algorithm>" },
                { "std::copy_backward",                                          "<algorithm>" },
                { "std::copy_constructible",                                     "<concepts>" },
                { "std::copy_if",                                                "<algorithm>" },
                { "std::copy_n",                                                 "<algorithm>" },
                { "std::copyable",                                               "<concepts>" },
                { "std::copyable_function",                                      "<functional>" },
                { "std::copysign",                                               "<cmath>" },
                { "copysign",                                                    "<cmath>" },
                { "std::copysignf",                                              "<cmath>" },
                { "copysignf",                                                   "<cmath>" },
                { "std::copysignl",                                              "<cmath>" },
                { "copysignl",                                                   "<cmath>" },
                { "std::coroutine_handle",                                       "<coroutine>" },
                { "std::coroutine_traits",                                       "<coroutine>" },
                { "std::cos",                                                    "<cmath>" },
                { "cos",                                                         "<cmath>" },
                { "std::cosf",                                                   "<cmath>" },
                { "cosf",                                                        "<cmath>" },
                { "std::cosh",                                                   "<cmath>" },
                { "cosh",                                                        "<cmath>" },
                { "std::coshf",                                                  "<cmath>" },
                { "coshf",                                                       "<cmath>" },
                { "std::coshl",                                                  "<cmath>" },
                { "coshl",                                                       "<cmath>" },
                { "std::cosl",                                                   "<cmath>" },
                { "cosl",                                                        "<cmath>" },
                { "std::count",                                                  "<algorithm>" },
                { "std::count_if",                                               "<algorithm>" },
                { "std::counted_iterator",                                       "<iterator>" },
                { "std::counting_semaphore",                                     "<semaphore>" },
                { "std::countl_one",                                             "<bit>" },
                { "std::countl_zero",                                            "<bit>" },
                { "std::countr_one",                                             "<bit>" },
                { "std::countr_zero",                                            "<bit>" },
                { "std::cout",                                                   "<iostream>" },
                { "std::cref",                                                   "<functional>" },
                { "std::cregex_iterator",                                        "<regex>" },
                { "std::cregex_token_iterator",                                  "<regex>" },
                { "std::csub_match",                                             "<regex>" },
                { "std::ctime",                                                  "<ctime>" },
                { "ctime",                                                       "<ctime>" },
                { "std::ctype",                                                  "<locale>" },
                { "std::ctype_base",                                             "<locale>" },
                { "std::ctype_byname",                                           "<locale>" },
                { "std::current_exception",                                      "<exception>" },
                { "std::cv_status",                                              "<condition_variable>" },
                { "std::cyl_bessel_i",                                           "<cmath>" },
                { "std::cyl_bessel_if",                                          "<cmath>" },
                { "std::cyl_bessel_il",                                          "<cmath>" },
                { "std::cyl_bessel_j",                                           "<cmath>" },
                { "std::cyl_bessel_jf",                                          "<cmath>" },
                { "std::cyl_bessel_jl",                                          "<cmath>" },
                { "std::cyl_bessel_k",                                           "<cmath>" },
                { "std::cyl_bessel_kf",                                          "<cmath>" },
                { "std::cyl_bessel_kl",                                          "<cmath>" },
                { "std::cyl_neumann",                                            "<cmath>" },
                { "std::cyl_neumannf",                                           "<cmath>" },
                { "std::cyl_neumannl",                                           "<cmath>" },
                { "std::dec",                                                    "<ios>" },
                { "std::deca",                                                   "<ratio>" },
                { "std::decay",                                                  "<type_traits>" },
                { "std::decay_t",                                                "<type_traits>" },
                { "std::deci",                                                   "<ratio>" },
                { "std::declare_no_pointers",                                    "<memory>" },
                { "std::declare_reachable",                                      "<memory>" },
                { "std::declval",                                                "<utility>" },
                { "std::default_accessor",                                       "<mdspan>" },
                { "std::default_delete",                                         "<memory>" },
                { "std::default_initializable",                                  "<concepts>" },
                { "std::default_random_engine",                                  "<random>" },
                { "std::default_searcher",                                       "<functional>" },
                { "std::default_sentinel",                                       "<iterator>" },
                { "std::default_sentinel_t",                                     "<iterator>" },
                { "std::defaultfloat",                                           "<ios>" },
                { "std::defer_lock",                                             "<mutex>" },
                { "std::defer_lock_t",                                           "<mutex>" },
                { "std::denorm_absent",                                          "<limits>" },
                { "std::denorm_indeterminate",                                   "<limits>" },
                { "std::denorm_present",                                         "<limits>" },
                { "std::deque",                                                  "<deque>" },
                { "std::derived_from",                                           "<concepts>" },
                { "std::destroy",                                                "<memory>" },
                { "std::destroy_at",                                             "<memory>" },
                { "std::destroy_n",                                              "<memory>" },
                { "std::destroying_delete",                                      "<new>" },
                { "std::destroying_delete_t",                                    "<new>" },
                { "std::destructible",                                           "<concepts>" },
                { "std::dextents",                                               "<mdspan>" },
                { "std::difftime",                                               "<ctime>" },
                { "difftime",                                                    "<ctime>" },
                { "std::dims",                                                   "<mdspan>" },
                { "std::disable_sized_sentinel_for",                             "<iterator>" },
                { "std::discard_block_engine",                                   "<random>" },
                { "std::discrete_distribution",                                  "<random>" },
                { "std::disjunction",                                            "<type_traits>" },
                { "std::disjunction_v",                                          "<type_traits>" },
                { "std::distance",                                               "<iterator>" },
                { "std::div_sat",                                                "<numeric>" },
                { "std::div_t",                                                  "<cstdlib>" },
                { "div_t",                                                       "<cstdlib>" },
                { "std::divides",                                                "<functional>" },
                { "std::domain_error",                                           "<stdexcept>" },
                { "std::double_t",                                               "<cmath>" },
                { "double_t",                                                    "<cmath>" },
                { "std::dynamic_extent",                                         "<span>" },
                { "std::dynamic_pointer_cast",                                   "<memory>" },
                { "std::ellint_1",                                               "<cmath>" },
                { "std::ellint_1f",                                              "<cmath>" },
                { "std::ellint_1l",                                              "<cmath>" },
                { "std::ellint_2",                                               "<cmath>" },
                { "std::ellint_2f",                                              "<cmath>" },
                { "std::ellint_2l",                                              "<cmath>" },
                { "std::ellint_3",                                               "<cmath>" },
                { "std::ellint_3f",                                              "<cmath>" },
                { "std::ellint_3l",                                              "<cmath>" },
                { "std::emit_on_flush",                                          "<ostream>" },
                { "std::enable_if",                                              "<type_traits>" },
                { "std::enable_if_t",                                            "<type_traits>" },
                { "std::enable_nonlocking_formatter_optimization",               "<format>" },
                { "std::enable_shared_from_this",                                "<memory>" },
                { "std::endian",                                                 "<bit>" },
                { "std::endl",                                                   "<ostream>" },
                { "std::ends",                                                   "<ostream>" },
                { "std::equal",                                                  "<algorithm>" },
                { "std::equal_range",                                            "<algorithm>" },
                { "std::equal_to",                                               "<functional>" },
                { "std::equality_comparable",                                    "<concepts>" },
                { "std::equality_comparable_with",                               "<concepts>" },
                { "std::equivalence_relation",                                   "<concepts>" },
                { "std::erf",                                                    "<cmath>" },
                { "erf",                                                         "<cmath>" },
                { "std::erfc",                                                   "<cmath>" },
                { "erfc",                                                        "<cmath>" },
                { "std::erfcf",                                                  "<cmath>" },
                { "erfcf",                                                       "<cmath>" },
                { "std::erfcl",                                                  "<cmath>" },
                { "erfcl",                                                       "<cmath>" },
                { "std::erff",                                                   "<cmath>" },
                { "erff",                                                        "<cmath>" },
                { "std::erfl",                                                   "<cmath>" },
                { "erfl",                                                        "<cmath>" },
                { "std::errc",                                                   "<system_error>" },
                { "std::error_category",                                         "<system_error>" },
                { "std::error_code",                                             "<system_error>" },
                { "std::error_condition",                                        "<system_error>" },
                { "std::exa",                                                    "<ratio>" },
                { "std::exception",                                              "<exception>" },
                { "std::exception_ptr",                                          "<exception>" },
                { "std::exchange",                                               "<utility>" },
                { "std::exclusive_scan",                                         "<numeric>" },
                { "std::exit",                                                   "<cstdlib>" },
                { "exit",                                                        "<cstdlib>" },
                { "std::exp",                                                    "<cmath>" },
                { "exp",                                                         "<cmath>" },
                { "std::exp2",                                                   "<cmath>" },
                { "exp2",                                                        "<cmath>" },
                { "std::exp2f",                                                  "<cmath>" },
                { "exp2f",                                                       "<cmath>" },
                { "std::exp2l",                                                  "<cmath>" },
                { "exp2l",                                                       "<cmath>" },
                { "std::expected",                                               "<expected>" },
                { "std::expf",                                                   "<cmath>" },
                { "expf",                                                        "<cmath>" },
                { "std::expint",                                                 "<cmath>" },
                { "std::expintf",                                                "<cmath>" },
                { "std::expintl",                                                "<cmath>" },
                { "std::expl",                                                   "<cmath>" },
                { "expl",                                                        "<cmath>" },
                { "std::expm1",                                                  "<cmath>" },
                { "expm1",                                                       "<cmath>" },
                { "std::expm1f",                                                 "<cmath>" },
                { "expm1f",                                                      "<cmath>" },
                { "std::expm1l",                                                 "<cmath>" },
                { "expm1l",                                                      "<cmath>" },
                { "std::exponential_distribution",                               "<random>" },
                { "std::extent",                                                 "<type_traits>" },
                { "std::extent_v",                                               "<type_traits>" },
                { "std::extents",                                                "<mdspan>" },
                { "std::extreme_value_distribution",                             "<random>" },
                { "std::fabs",                                                   "<cmath>" },
                { "fabs",                                                        "<cmath>" },
                { "std::fabsf",                                                  "<cmath>" },
                { "fabsf",                                                       "<cmath>" },
                { "std::fabsl",                                                  "<cmath>" },
                { "fabsl",                                                       "<cmath>" },
                { "std::false_type",                                             "<type_traits>" },
                { "std::fclose",                                                 "<cstdio>" },
                { "fclose",                                                      "<cstdio>" },
                { "std::fdim",                                                   "<cmath>" },
                { "fdim",                                                        "<cmath>" },
                { "std::fdimf",                                                  "<cmath>" },
                { "fdimf",                                                       "<cmath>" },
                { "std::fdiml",                                                  "<cmath>" },
                { "fdiml",                                                       "<cmath>" },
                { "std::feclearexcept",                                          "<cfenv>" },
                { "feclearexcept",                                               "<cfenv>" },
                { "std::fegetenv",                                               "<cfenv>" },
                { "fegetenv",                                                    "<cfenv>" },
                { "std::fegetexceptflag",                                        "<cfenv>" },
                { "fegetexceptflag",                                             "<cfenv>" },
                { "std::fegetround",                                             "<cfenv>" },
                { "fegetround",                                                  "<cfenv>" },
                { "std::feholdexcept",                                           "<cfenv>" },
                { "feholdexcept",                                                "<cfenv>" },
                { "std::femto",                                                  "<ratio>" },
                { "std::fenv_t",                                                 "<cfenv>" },
                { "fenv_t",                                                      "<cfenv>" },
                { "std::feof",                                                   "<cstdio>" },
                { "feof",                                                        "<cstdio>" },
                { "std::feraiseexcept",                                          "<cfenv>" },
                { "feraiseexcept",                                               "<cfenv>" },
                { "std::ferror",                                                 "<cstdio>" },
                { "ferror",                                                      "<cstdio>" },
                { "std::fesetenv",                                               "<cfenv>" },
                { "fesetenv",                                                    "<cfenv>" },
                { "std::fesetexceptflag",                                        "<cfenv>" },
                { "fesetexceptflag",                                             "<cfenv>" },
                { "std::fesetround",                                             "<cfenv>" },
                { "fesetround",                                                  "<cfenv>" },
                { "std::fetestexcept",                                           "<cfenv>" },
                { "fetestexcept",                                                "<cfenv>" },
                { "std::feupdateenv",                                            "<cfenv>" },
                { "feupdateenv",                                                 "<cfenv>" },
                { "std::fexcept_t",                                              "<cfenv>" },
                { "fexcept_t",                                                   "<cfenv>" },
                { "std::fflush",                                                 "<cstdio>" },
                { "fflush",                                                      "<cstdio>" },
                { "std::fgetc",                                                  "<cstdio>" },
                { "fgetc",                                                       "<cstdio>" },
                { "std::fgetpos",                                                "<cstdio>" },
                { "fgetpos",                                                     "<cstdio>" },
                { "std::fgets",                                                  "<cstdio>" },
                { "fgets",                                                       "<cstdio>" },
                { "std::fgetwc",                                                 "<cwchar>" },
                { "fgetwc",                                                      "<cwchar>" },
                { "std::fgetws",                                                 "<cwchar>" },
                { "fgetws",                                                      "<cwchar>" },
                { "std::filebuf",                                                "<fstream>" },
                { "std::fill",                                                   "<algorithm>" },
                { "std::fill_n",                                                 "<algorithm>" },
                { "std::find",                                                   "<algorithm>" },
                { "std::find_end",                                               "<algorithm>" },
                { "std::find_first_of",                                          "<algorithm>" },
                { "std::find_if",                                                "<algorithm>" },
                { "std::find_if_not",                                            "<algorithm>" },
                { "std::fisher_f_distribution",                                  "<random>" },
                { "std::fixed",                                                  "<ios>" },
                { "std::flat_map",                                               "<flat_map>" },
                { "std::flat_multimap",                                          "<flat_map>" },
                { "std::flat_multiset",                                          "<flat_set>" },
                { "std::flat_set",                                               "<flat_set>" },
                { "std::float_denorm_style",                                     "<limits>" },
                { "std::float_round_style",                                      "<limits>" },
                { "std::float_t",                                                "<cmath>" },
                { "float_t",                                                     "<cmath>" },
                { "std::floating_point",                                         "<concepts>" },
                { "std::floor",                                                  "<cmath>" },
                { "floor",                                                       "<cmath>" },
                { "std::floorf",                                                 "<cmath>" },
                { "floorf",                                                      "<cmath>" },
                { "std::floorl",                                                 "<cmath>" },
                { "floorl",                                                      "<cmath>" },
                { "std::flush",                                                  "<ostream>" },
                { "std::flush_emit",                                             "<ostream>" },
                { "std::fma",                                                    "<cmath>" },
                { "fma",                                                         "<cmath>" },
                { "std::fmaf",                                                   "<cmath>" },
                { "fmaf",                                                        "<cmath>" },
                { "std::fmal",                                                   "<cmath>" },
                { "fmal",                                                        "<cmath>" },
                { "std::fmax",                                                   "<cmath>" },
                { "fmax",                                                        "<cmath>" },
                { "std::fmaxf",                                                  "<cmath>" },
                { "fmaxf",                                                       "<cmath>" },
                { "std::fmaxl",                                                  "<cmath>" },
                { "fmaxl",                                                       "<cmath>" },
                { "std::fmin",                                                   "<cmath>" },
                { "fmin",                                                        "<cmath>" },
                { "std::fminf",                                                  "<cmath>" },
                { "fminf",                                                       "<cmath>" },
                { "std::fminl",                                                  "<cmath>" },
                { "fminl",                                                       "<cmath>" },
                { "std::fmod",                                                   "<cmath>" },
                { "fmod",                                                        "<cmath>" },
                { "std::fmodf",                                                  "<cmath>" },
                { "fmodf",                                                       "<cmath>" },
                { "std::fmodl",                                                  "<cmath>" },
                { "fmodl",                                                       "<cmath>" },
                { "std::fopen",                                                  "<cstdio>" },
                { "fopen",                                                       "<cstdio>" },
                { "std::for_each",                                               "<algorithm>" },
                { "std::for_each_n",                                             "<algorithm>" },
                { "std::format",                                                 "<format>" },
                { "std::format_args",                                            "<format>" },
                { "std::format_context",                                         "<format>" },
                { "std::format_error",                                           "<format>" },
                { "std::format_kind",                                            "<format>" },
                { "std::format_parse_context",                                   "<format>" },
                { "std::format_string",                                          "<format>" },
                { "std::format_to",                                              "<format>" },
                { "std::format_to_n",                                            "<format>" },
                { "std::format_to_n_result",                                     "<format>" },
                { "std::formattable",                                            "<format>" },
                { "std::formatted_size",                                         "<format>" },
                { "std::formatter",                                              "<format>" },
                { "std::forward",                                                "<utility>" },
                { "std::forward_as_tuple",                                       "<tuple>" },
                { "std::forward_iterator",                                       "<iterator>" },
                { "std::forward_iterator_tag",                                   "<iterator>" },
                { "std::forward_like",                                           "<utility>" },
                { "std::forward_list",                                           "<forward_list>" },
                { "std::fpclassify",                                             "<cmath>" },
                { "fpclassify",                                                  "<cmath>" },
                { "std::fpos",                                                   "<ios>" },
                { "std::fpos_t",                                                 "<cstdio>" },
                { "fpos_t",                                                      "<cstdio>" },
                { "std::fprintf",                                                "<cstdio>" },
                { "fprintf",                                                     "<cstdio>" },
                { "std::fputc",                                                  "<cstdio>" },
                { "fputc",                                                       "<cstdio>" },
                { "std::fputs",                                                  "<cstdio>" },
                { "fputs",                                                       "<cstdio>" },
                { "std::fputwc",                                                 "<cwchar>" },
                { "fputwc",                                                      "<cwchar>" },
                { "std::fputws",                                                 "<cwchar>" },
                { "fputws",                                                      "<cwchar>" },
                { "std::fread",                                                  "<cstdio>" },
                { "fread",                                                       "<cstdio>" },
                { "std::free",                                                   "<cstdlib>" },
                { "free",                                                        "<cstdlib>" },
                { "std::freopen",                                                "<cstdio>" },
                { "freopen",                                                     "<cstdio>" },
                { "std::frexp",                                                  "<cmath>" },
                { "frexp",                                                       "<cmath>" },
                { "std::frexpf",                                                 "<cmath>" },
                { "frexpf",                                                      "<cmath>" },
                { "std::frexpl",                                                 "<cmath>" },
                { "frexpl",                                                      "<cmath>" },
                { "std::from_chars",                                             "<charconv>" },
                { "std::from_chars_result",                                      "<charconv>" },
                { "std::from_range",                                             "<ranges>" },
                { "std::from_range_t",                                           "<ranges>" },
                { "std::front_insert_iterator",                                  "<iterator>" },
                { "std::front_inserter",                                         "<iterator>" },
                { "std::fscanf",                                                 "<cstdio>" },
                { "fscanf",                                                      "<cstdio>" },
                { "std::fseek",                                                  "<cstdio>" },
                { "fseek",                                                       "<cstdio>" },
                { "std::fsetpos",                                                "<cstdio>" },
                { "fsetpos",                                                     "<cstdio>" },
                { "std::fstream",                                                "<fstream>" },
                { "std::ftell",                                                  "<cstdio>" },
                { "ftell",                                                       "<cstdio>" },
                { "std::function",                                               "<functional>" },
                { "std::function_ref",                                           "<functional>" },
                { "std::future",                                                 "<future>" },
                { "std::future_category",                                        "<future>" },
                { "std::future_errc",                                            "<future>" },
                { "std::future_error",                                           "<future>" },
                { "std::future_status",                                          "<future>" },
                { "std::fwide",                                                  "<cwchar>" },
                { "fwide",                                                       "<cwchar>" },
                { "std::fwprintf",                                               "<cwchar>" },
                { "fwprintf",                                                    "<cwchar>" },
                { "std::fwrite",                                                 "<cstdio>" },
                { "fwrite",                                                      "<cstdio>" },
                { "std::fwscanf",                                                "<cwchar>" },
                { "fwscanf",                                                     "<cwchar>" },
                { "std::gamma_distribution",                                     "<random>" },
                { "std::gcd",                                                    "<numeric>" },
                { "std::generate",                                               "<algorithm>" },
                { "std::generate_canonical",                                     "<random>" },
                { "std::generate_n",                                             "<algorithm>" },
                { "std::generator",                                              "<generator>" },
                { "std::generic_category",                                       "<system_error>" },
                { "std::geometric_distribution",                                 "<random>" },
                { "std::get_deleter",                                            "<memory>" },
                { "std::get_if",                                                 "<variant>" },
                { "std::get_money",                                              "<iomanip>" },
                { "std::get_new_handler",                                        "<new>" },
                { "std::get_pointer_safety",                                     "<memory>" },
                { "std::get_temporary_buffer",                                   "<memory>" },
                { "std::get_terminate",                                          "<exception>" },
                { "std::get_time",                                               "<iomanip>" },
                { "std::get_unexpected",                                         "<exception>" },
                { "std::getc",                                                   "<cstdio>" },
                { "getc",                                                        "<cstdio>" },
                { "std::getchar",                                                "<cstdio>" },
                { "getchar",                                                     "<cstdio>" },
                { "std::getenv",                                                 "<cstdlib>" },
                { "getenv",                                                      "<cstdlib>" },
                { "std::getline",                                                "<string>" },
                { "std::gets",                                                   "<cstdio>" },
                { "gets",                                                        "<cstdio>" },
                { "std::getwc",                                                  "<cwchar>" },
                { "getwc",                                                       "<cwchar>" },
                { "std::getwchar",                                               "<cwchar>" },
                { "getwchar",                                                    "<cwchar>" },
                { "std::giga",                                                   "<ratio>" },
                { "std::gmtime",                                                 "<ctime>" },
                { "gmtime",                                                      "<ctime>" },
                { "std::greater",                                                "<functional>" },
                { "std::greater_equal",                                          "<functional>" },
                { "std::gslice",                                                 "<valarray>" },
                { "std::gslice_array",                                           "<valarray>" },
                { "std::hardware_constructive_interference_size",                "<new>" },
                { "std::hardware_destructive_interference_size",                 "<new>" },
                { "std::has_facet",                                              "<locale>" },
                { "std::has_single_bit",                                         "<bit>" },
                { "std::has_unique_object_representations",                      "<type_traits>" },
                { "std::has_unique_object_representations_v",                    "<type_traits>" },
                { "std::has_virtual_destructor",                                 "<type_traits>" },
                { "std::has_virtual_destructor_v",                               "<type_traits>" },
                { "std::hecto",                                                  "<ratio>" },
                { "std::hermite",                                                "<cmath>" },
                { "std::hermitef",                                               "<cmath>" },
                { "std::hermitel",                                               "<cmath>" },
                { "std::hex",                                                    "<ios>" },
                { "std::hexfloat",                                               "<ios>" },
                { "std::holds_alternative",                                      "<variant>" },
                { "std::hypot",                                                  "<cmath>" },
                { "hypot",                                                       "<cmath>" },
                { "std::hypotf",                                                 "<cmath>" },
                { "hypotf",                                                      "<cmath>" },
                { "std::hypotl",                                                 "<cmath>" },
                { "hypotl",                                                      "<cmath>" },
                { "std::identity",                                               "<functional>" },
                { "std::ifstream",                                               "<fstream>" },
                { "std::ilogb",                                                  "<cmath>" },
                { "ilogb",                                                       "<cmath>" },
                { "std::ilogbf",                                                 "<cmath>" },
                { "ilogbf",                                                      "<cmath>" },
                { "std::ilogbl",                                                 "<cmath>" },
                { "ilogbl",                                                      "<cmath>" },
                { "std::imag",                                                   "<complex>" },
                { "std::imaxabs",                                                "<cinttypes>" },
                { "imaxabs",                                                     "<cinttypes>" },
                { "std::imaxdiv",                                                "<cinttypes>" },
                { "imaxdiv",                                                     "<cinttypes>" },
                { "std::imaxdiv_t",                                              "<cinttypes>" },
                { "imaxdiv_t",                                                   "<cinttypes>" },
                { "std::in_place",                                               "<utility>" },
                { "std::in_place_index",                                         "<utility>" },
                { "std::in_place_index_t",                                       "<utility>" },
                { "std::in_place_t",                                             "<utility>" },
                { "std::in_place_type",                                          "<utility>" },
                { "std::in_place_type_t",                                        "<utility>" },
                { "std::in_range",                                               "<utility>" },
                { "std::includes",                                               "<algorithm>" },
                { "std::inclusive_scan",                                         "<numeric>" },
                { "std::incrementable",                                          "<iterator>" },
                { "std::incrementable_traits",                                   "<iterator>" },
                { "std::independent_bits_engine",                                "<random>" },
                { "std::index_sequence",                                         "<utility>" },
                { "std::index_sequence_for",                                     "<utility>" },
                { "std::indirect_array",                                         "<valarray>" },
                { "std::indirect_binary_predicate",                              "<iterator>" },
                { "std::indirect_equivalence_relation",                          "<iterator>" },
                { "std::indirect_result_t",                                      "<iterator>" },
                { "std::indirect_strict_weak_order",                             "<iterator>" },
                { "std::indirect_unary_predicate",                               "<iterator>" },
                { "std::indirectly_comparable",                                  "<iterator>" },
                { "std::indirectly_copyable",                                    "<iterator>" },
                { "std::indirectly_copyable_storable",                           "<iterator>" },
                { "std::indirectly_movable",                                     "<iterator>" },
                { "std::indirectly_movable_storable",                            "<iterator>" },
                { "std::indirectly_readable",                                    "<iterator>" },
                { "std::indirectly_readable_traits",                             "<iterator>" },
                { "std::indirectly_regular_unary_invocable",                     "<iterator>" },
                { "std::indirectly_swappable",                                   "<iterator>" },
                { "std::indirectly_unary_invocable",                             "<iterator>" },
                { "std::indirectly_writable",                                    "<iterator>" },
                { "std::initializer_list",                                       "<initializer_list>" },
                { "std::inner_product",                                          "<numeric>" },
                { "std::inout_ptr",                                              "<memory>" },
                { "std::inout_ptr_t",                                            "<memory>" },
                { "std::inplace_merge",                                          "<algorithm>" },
                { "std::inplace_vector",                                         "<inplace_vector>" },
                { "std::input_iterator",                                         "<iterator>" },
                { "std::input_iterator_tag",                                     "<iterator>" },
                { "std::input_or_output_iterator",                               "<iterator>" },
                { "std::insert_iterator",                                        "<iterator>" },
                { "std::inserter",                                               "<iterator>" },
                { "std::int16_t",                                                "<cstdint>" },
                { "int16_t",                                                     "<cstdint>" },
                { "std::int32_t",                                                "<cstdint>" },
                { "int32_t",                                                     "<cstdint>" },
                { "std::int64_t",                                                "<cstdint>" },
                { "int64_t",                                                     "<cstdint>" },
                { "std::int8_t",                                                 "<cstdint>" },
                { "int8_t",                                                      "<cstdint>" },
                { "std::int_fast16_t",                                           "<cstdint>" },
                { "int_fast16_t",                                                "<cstdint>" },
                { "std::int_fast32_t",                                           "<cstdint>" },
                { "int_fast32_t",                                                "<cstdint>" },
                { "std::int_fast64_t",                                           "<cstdint>" },
                { "int_fast64_t",                                                "<cstdint>" },
                { "std::int_fast8_t",                                            "<cstdint>" },
                { "int_fast8_t",                                                 "<cstdint>" },
                { "std::int_least16_t",                                          "<cstdint>" },
                { "int_least16_t",                                               "<cstdint>" },
                { "std::int_least32_t",                                          "<cstdint>" },
                { "int_least32_t",                                               "<cstdint>" },
                { "std::int_least64_t",                                          "<cstdint>" },
                { "int_least64_t",                                               "<cstdint>" },
                { "std::int_least8_t",                                           "<cstdint>" },
                { "int_least8_t",                                                "<cstdint>" },
                { "std::integer_sequence",                                       "<utility>" },
                { "std::integral",                                               "<concepts>" },
                { "std::integral_constant",                                      "<type_traits>" },
                { "std::internal",                                               "<ios>" },
                { "std::intmax_t",                                               "<cstdint>" },
                { "intmax_t",                                                    "<cstdint>" },
                { "std::intptr_t",                                               "<cstdint>" },
                { "intptr_t",                                                    "<cstdint>" },
                { "std::invalid_argument",                                       "<stdexcept>" },
                { "std::invocable",                                              "<concepts>" },
                { "std::invoke",                                                 "<functional>" },
                { "std::invoke_r",                                               "<functional>" },
                { "std::invoke_result",                                          "<type_traits>" },
                { "std::invoke_result_t",                                        "<type_traits>" },
                { "std::io_errc",                                                "<ios>" },
                { "std::io_state",                                               "<ios>" },
                { "std::ios",                                                    "<ios>" },
                { "std::ios_base",                                               "<ios>" },
                { "std::iostream",                                               "<istream>" },
                { "std::iostream_category",                                      "<ios>" },
                { "std::iota",                                                   "<numeric>" },
                { "std::is_abstract",                                            "<type_traits>" },
                { "std::is_abstract_v",                                          "<type_traits>" },
                { "std::is_aggregate",                                           "<type_traits>" },
                { "std::is_aggregate_v",                                         "<type_traits>" },
                { "std::is_arithmetic",                                          "<type_traits>" },
                { "std::is_arithmetic_v",                                        "<type_traits>" },
                { "std::is_array",                                               "<type_traits>" },
                { "std::is_array_v",                                             "<type_traits>" },
                { "std::is_assignable",                                          "<type_traits>" },
                { "std::is_assignable_v",                                        "<type_traits>" },
                { "std::is_base_of",                                             "<type_traits>" },
                { "std::is_base_of_v",                                           "<type_traits>" },
                { "std::is_bind_expression",                                     "<functional>" },
                { "std::is_bind_expression_v",                                   "<functional>" },
                { "std::is_bounded_array",                                       "<type_traits>" },
                { "std::is_bounded_array_v",                                     "<type_traits>" },
                { "std::is_class",                                               "<type_traits>" },
                { "std::is_class_v",                                             "<type_traits>" },
                { "std::is_compound",                                            "<type_traits>" },
                { "std::is_compound_v",                                          "<type_traits>" },
                { "std::is_const",                                               "<type_traits>" },
                { "std::is_const_v",                                             "<type_traits>" },
                { "std::is_constant_evaluated",                                  "<type_traits>" },
                { "std::is_constructible",                                       "<type_traits>" },
                { "std::is_constructible_v",                                     "<type_traits>" },
                { "std::is_convertible",                                         "<type_traits>" },
                { "std::is_convertible_v",                                       "<type_traits>" },
                { "std::is_copy_assignable",                                     "<type_traits>" },
                { "std::is_copy_assignable_v",                                   "<type_traits>" },
                { "std::is_copy_constructible",                                  "<type_traits>" },
                { "std::is_copy_constructible_v",                                "<type_traits>" },
                { "std::is_corresponding_member",                                "<type_traits>" },
                { "std::is_debugger_present",                                    "<debugging>" },
                { "std::is_default_constructible",                               "<type_traits>" },
                { "std::is_default_constructible_v",                             "<type_traits>" },
                { "std::is_destructible",                                        "<type_traits>" },
                { "std::is_destructible_v",                                      "<type_traits>" },
                { "std::is_empty",                                               "<type_traits>" },
                { "std::is_empty_v",                                             "<type_traits>" },
                { "std::is_enum",                                                "<type_traits>" },
                { "std::is_enum_v",                                              "<type_traits>" },
                { "std::is_eq",                                                  "<compare>" },
                { "std::is_error_code_enum",                                     "<system_error>" },
                { "std::is_error_condition_enum",                                "<system_error>" },
                { "std::is_error_condition_enum_v",                              "<system_error>" },
                { "std::is_execution_policy",                                    "<execution>" },
                { "std::is_execution_policy_v",                                  "<execution>" },
                { "std::is_final",                                               "<type_traits>" },
                { "std::is_final_v",                                             "<type_traits>" },
                { "std::is_floating_point",                                      "<type_traits>" },
                { "std::is_floating_point_v",                                    "<type_traits>" },
                { "std::is_function",                                            "<type_traits>" },
                { "std::is_function_v",                                          "<type_traits>" },
                { "std::is_fundamental",                                         "<type_traits>" },
                { "std::is_fundamental_v",                                       "<type_traits>" },
                { "std::is_gt",                                                  "<compare>" },
                { "std::is_gteq",                                                "<compare>" },
                { "std::is_heap",                                                "<algorithm>" },
                { "std::is_heap_until",                                          "<algorithm>" },
                { "std::is_implicit_lifetime",                                   "<type_traits>" },
                { "std::is_integral",                                            "<type_traits>" },
                { "std::is_integral_v",                                          "<type_traits>" },
                { "std::is_invocable",                                           "<type_traits>" },
                { "std::is_invocable_r",                                         "<type_traits>" },
                { "std::is_invocable_r_v",                                       "<type_traits>" },
                { "std::is_invocable_v",                                         "<type_traits>" },
                { "std::is_layout_compatible",                                   "<type_traits>" },
                { "std::is_layout_compatible_v",                                 "<type_traits>" },
                { "std::is_literal_type",                                        "<type_traits>" },
                { "std::is_literal_type_v",                                      "<type_traits>" },
                { "std::is_lt",                                                  "<compare>" },
                { "std::is_lteq",                                                "<compare>" },
                { "std::is_lvalue_reference",                                    "<type_traits>" },
                { "std::is_lvalue_reference_v",                                  "<type_traits>" },
                { "std::is_member_function_pointer",                             "<type_traits>" },
                { "std::is_member_function_pointer_v",                           "<type_traits>" },
                { "std::is_member_object_pointer",                               "<type_traits>" },
                { "std::is_member_object_pointer_v",                             "<type_traits>" },
                { "std::is_member_pointer",                                      "<type_traits>" },
                { "std::is_member_pointer_v",                                    "<type_traits>" },
                { "std::is_move_assignable",                                     "<type_traits>" },
                { "std::is_move_assignable_v",                                   "<type_traits>" },
                { "std::is_move_constructible",                                  "<type_traits>" },
                { "std::is_move_constructible_v",                                "<type_traits>" },
                { "std::is_neq",                                                 "<compare>" },
                { "std::is_nothrow_assignable",                                  "<type_traits>" },
                { "std::is_nothrow_assignable_v",                                "<type_traits>" },
                { "std::is_nothrow_constructible",                               "<type_traits>" },
                { "std::is_nothrow_constructible_v",                             "<type_traits>" },
                { "std::is_nothrow_convertible",                                 "<type_traits>" },
                { "std::is_nothrow_convertible_v",                               "<type_traits>" },
                { "std::is_nothrow_copy_assignable",                             "<type_traits>" },
                { "std::is_nothrow_copy_assignable_v",                           "<type_traits>" },
                { "std::is_nothrow_copy_constructible",                          "<type_traits>" },
                { "std::is_nothrow_copy_constructible_v",                        "<type_traits>" },
                { "std::is_nothrow_default_constructible",                       "<type_traits>" },
                { "std::is_nothrow_default_constructible_v",                     "<type_traits>" },
                { "std::is_nothrow_destructible",                                "<type_traits>" },
                { "std::is_nothrow_destructible_v",                              "<type_traits>" },
                { "std::is_nothrow_invocable",                                   "<type_traits>" },
                { "std::is_nothrow_invocable_r",                                 "<type_traits>" },
                { "std::is_nothrow_invocable_r_v",                               "<type_traits>" },
                { "std::is_nothrow_invocable_v",                                 "<type_traits>" },
                { "std::is_nothrow_move_assignable",                             "<type_traits>" },
                { "std::is_nothrow_move_assignable_v",                           "<type_traits>" },
                { "std::is_nothrow_move_constructible",                          "<type_traits>" },
                { "std::is_nothrow_move_constructible_v",                        "<type_traits>" },
                { "std::is_nothrow_swappable",                                   "<type_traits>" },
                { "std::is_nothrow_swappable_v",                                 "<type_traits>" },
                { "std::is_nothrow_swappable_with",                              "<type_traits>" },
                { "std::is_nothrow_swappable_with_v",                            "<type_traits>" },
                { "std::is_null_pointer",                                        "<type_traits>" },
                { "std::is_null_pointer_v",                                      "<type_traits>" },
                { "std::is_object",                                              "<type_traits>" },
                { "std::is_object_v",                                            "<type_traits>" },
                { "std::is_partitioned",                                         "<algorithm>" },
                { "std::is_permutation",                                         "<algorithm>" },
                { "std::is_placeholder",                                         "<functional>" },
                { "std::is_placeholder_v",                                       "<functional>" },
                { "std::is_pod",                                                 "<type_traits>" },
                { "std::is_pod_v",                                               "<type_traits>" },
                { "std::is_pointer",                                             "<type_traits>" },
                { "std::is_pointer_interconvertible_base_of",                    "<type_traits>" },
                { "std::is_pointer_interconvertible_base_of_v",                  "<type_traits>" },
                { "std::is_pointer_interconvertible_with_class",                 "<type_traits>" },
                { "std::is_pointer_v",                                           "<type_traits>" },
                { "std::is_polymorphic",                                         "<type_traits>" },
                { "std::is_polymorphic_v",                                       "<type_traits>" },
                { "std::is_reference",                                           "<type_traits>" },
                { "std::is_reference_v",                                         "<type_traits>" },
                { "std::is_rvalue_reference",                                    "<type_traits>" },
                { "std::is_rvalue_reference_v",                                  "<type_traits>" },
                { "std::is_same",                                                "<type_traits>" },
                { "std::is_same_v",                                              "<type_traits>" },
                { "std::is_scalar",                                              "<type_traits>" },
                { "std::is_scalar_v",                                            "<type_traits>" },
                { "std::is_scoped_enum",                                         "<type_traits>" },
                { "std::is_scoped_enum_v",                                       "<type_traits>" },
                { "std::is_signed",                                              "<type_traits>" },
                { "std::is_signed_v",                                            "<type_traits>" },
                { "std::is_sorted",                                              "<algorithm>" },
                { "std::is_sorted_until",                                        "<algorithm>" },
                { "std::is_standard_layout",                                     "<type_traits>" },
                { "std::is_standard_layout_v",                                   "<type_traits>" },
                { "std::is_swappable",                                           "<type_traits>" },
                { "std::is_swappable_v",                                         "<type_traits>" },
                { "std::is_swappable_with",                                      "<type_traits>" },
                { "std::is_swappable_with_v",                                    "<type_traits>" },
                { "std::is_trivial",                                             "<type_traits>" },
                { "std::is_trivial_v",                                           "<type_traits>" },
                { "std::is_trivially_assignable",                                "<type_traits>" },
                { "std::is_trivially_assignable_v",                              "<type_traits>" },
                { "std::is_trivially_constructible",                             "<type_traits>" },
                { "std::is_trivially_constructible_v",                           "<type_traits>" },
                { "std::is_trivially_copy_assignable",                           "<type_traits>" },
                { "std::is_trivially_copy_assignable_v",                         "<type_traits>" },
                { "std::is_trivially_copy_constructible",                        "<type_traits>" },
                { "std::is_trivially_copy_constructible_v",                      "<type_traits>" },
                { "std::is_trivially_copyable",                                  "<type_traits>" },
                { "std::is_trivially_copyable_v",                                "<type_traits>" },
                { "std::is_trivially_default_constructible",                     "<type_traits>" },
                { "std::is_trivially_default_constructible_v",                   "<type_traits>" },
                { "std::is_trivially_destructible",                              "<type_traits>" },
                { "std::is_trivially_destructible_v",                            "<type_traits>" },
                { "std::is_trivially_move_assignable",                           "<type_traits>" },
                { "std::is_trivially_move_assignable_v",                         "<type_traits>" },
                { "std::is_trivially_move_constructible",                        "<type_traits>" },
                { "std::is_trivially_move_constructible_v",                      "<type_traits>" },
                { "std::is_unbounded_array",                                     "<type_traits>" },
                { "std::is_unbounded_array_v",                                   "<type_traits>" },
                { "std::is_union",                                               "<type_traits>" },
                { "std::is_union_v",                                             "<type_traits>" },
                { "std::is_unsigned",                                            "<type_traits>" },
                { "std::is_unsigned_v",                                          "<type_traits>" },
                { "std::is_virtual_base_of",                                     "<type_traits>" },
                { "std::is_virtual_base_of_v",                                   "<type_traits>" },
                { "std::is_void",                                                "<type_traits>" },
                { "std::is_void_v",                                              "<type_traits>" },
                { "std::is_volatile",                                            "<type_traits>" },
                { "std::is_volatile_v",                                          "<type_traits>" },
                { "std::is_within_lifetime",                                     "<type_traits>" },
                { "std::isalnum",                                                "<cctype>" },
                { "isalnum",                                                     "<cctype>" },
                { "std::isalpha",                                                "<cctype>" },
                { "isalpha",                                                     "<cctype>" },
                { "std::isblank",                                                "<cctype>" },
                { "isblank",                                                     "<cctype>" },
                { "std::iscntrl",                                                "<cctype>" },
                { "iscntrl",                                                     "<cctype>" },
                { "std::isdigit",                                                "<cctype>" },
                { "isdigit",                                                     "<cctype>" },
                { "std::isfinite",                                               "<cmath>" },
                { "isfinite",                                                    "<cmath>" },
                { "std::isgraph",                                                "<cctype>" },
                { "isgraph",                                                     "<cctype>" },
                { "std::isgreater",                                              "<cmath>" },
                { "isgreater",                                                   "<cmath>" },
                { "std::isgreaterequal",                                         "<cmath>" },
                { "isgreaterequal",                                              "<cmath>" },
                { "std::isinf",                                                  "<cmath>" },
                { "isinf",                                                       "<cmath>" },
                { "std::isless",                                                 "<cmath>" },
                { "isless",                                                      "<cmath>" },
                { "std::islessequal",                                            "<cmath>" },
                { "islessequal",                                                 "<cmath>" },
                { "std::islessgreater",                                          "<cmath>" },
                { "islessgreater",                                               "<cmath>" },
                { "std::islower",                                                "<cctype>" },
                { "islower",                                                     "<cctype>" },
                { "std::isnan",                                                  "<cmath>" },
                { "isnan",                                                       "<cmath>" },
                { "std::isnormal",                                               "<cmath>" },
                { "isnormal",                                                    "<cmath>" },
                { "std::ispanstream",                                            "<spanstream>" },
                { "std::isprint",                                                "<cctype>" },
                { "isprint",                                                     "<cctype>" },
                { "std::ispunct",                                                "<cctype>" },
                { "ispunct",                                                     "<cctype>" },
                { "std::isspace",                                                "<cctype>" },
                { "isspace",                                                     "<cctype>" },
                { "std::istream",                                                "<istream>" },
                { "std::istream_iterator",                                       "<iterator>" },
                { "std::istreambuf_iterator",                                    "<iterator>" },
                { "std::istringstream",                                          "<sstream>" },
                { "std::istrstream",                                             "<strstream>" },
                { "std::isunordered",                                            "<cmath>" },
                { "isunordered",                                                 "<cmath>" },
                { "std::isupper",                                                "<cctype>" },
                { "isupper",                                                     "<cctype>" },
                { "std::iswalnum",                                               "<cwctype>" },
                { "iswalnum",                                                    "<cwctype>" },
                { "std::iswalpha",                                               "<cwctype>" },
                { "iswalpha",                                                    "<cwctype>" },
                { "std::iswblank",                                               "<cwctype>" },
                { "iswblank",                                                    "<cwctype>" },
                { "std::iswcntrl",                                               "<cwctype>" },
                { "iswcntrl",                                                    "<cwctype>" },
                { "std::iswctype",                                               "<cwctype>" },
                { "iswctype",                                                    "<cwctype>" },
                { "std::iswdigit",                                               "<cwctype>" },
                { "iswdigit",                                                    "<cwctype>" },
                { "std::iswgraph",                                               "<cwctype>" },
                { "iswgraph",                                                    "<cwctype>" },
                { "std::iswlower",                                               "<cwctype>" },
                { "iswlower",                                                    "<cwctype>" },
                { "std::iswprint",                                               "<cwctype>" },
                { "iswprint",                                                    "<cwctype>" },
                { "std::iswpunct",                                               "<cwctype>" },
                { "iswpunct",                                                    "<cwctype>" },
                { "std::iswspace",                                               "<cwctype>" },
                { "iswspace",                                                    "<cwctype>" },
                { "std::iswupper",                                               "<cwctype>" },
                { "iswupper",                                                    "<cwctype>" },
                { "std::iswxdigit",                                              "<cwctype>" },
                { "iswxdigit",                                                   "<cwctype>" },
                { "std::isxdigit",                                               "<cctype>" },
                { "isxdigit",                                                    "<cctype>" },
                { "std::iter_common_reference_t",                                "<iterator>" },
                { "std::iter_const_reference_t",                                 "<iterator>" },
                { "std::iter_difference_t",                                      "<iterator>" },
                { "std::iter_reference_t",                                       "<iterator>" },
                { "std::iter_rvalue_reference_t",                                "<iterator>" },
                { "std::iter_swap",                                              "<algorithm>" },
                { "std::iter_value_t",                                           "<iterator>" },
                { "std::iterator",                                               "<iterator>" },
                { "std::iterator_traits",                                        "<iterator>" },
                { "std::jmp_buf",                                                "<csetjmp>" },
                { "jmp_buf",                                                     "<csetjmp>" },
                { "std::jthread",                                                "<thread>" },
                { "std::kill_dependency",                                        "<atomic>" },
                { "std::kilo",                                                   "<ratio>" },
                { "std::knuth_b",                                                "<random>" },
                { "std::labs",                                                   "<cstdlib>" },
                { "labs",                                                        "<cstdlib>" },
                { "std::laguerre",                                               "<cmath>" },
                { "std::laguerref",                                              "<cmath>" },
                { "std::laguerrel",                                              "<cmath>" },
                { "std::latch",                                                  "<latch>" },
                { "std::launch",                                                 "<future>" },
                { "std::launder",                                                "<new>" },
                { "std::layout_left",                                            "<mdspan>" },
                { "std::layout_left_padded",                                     "<mdspan>" },
                { "std::layout_right",                                           "<mdspan>" },
                { "std::layout_right_padded",                                    "<mdspan>" },
                { "std::layout_stride",                                          "<mdspan>" },
                { "std::lcm",                                                    "<numeric>" },
                { "std::lconv",                                                  "<clocale>" },
                { "lconv",                                                       "<clocale>" },
                { "std::ldexp",                                                  "<cmath>" },
                { "ldexp",                                                       "<cmath>" },
                { "std::ldexpf",                                                 "<cmath>" },
                { "ldexpf",                                                      "<cmath>" },
                { "std::ldexpl",                                                 "<cmath>" },
                { "ldexpl",                                                      "<cmath>" },
                { "std::ldiv",                                                   "<cstdlib>" },
                { "ldiv",                                                        "<cstdlib>" },
                { "std::ldiv_t",                                                 "<cstdlib>" },
                { "ldiv_t",                                                      "<cstdlib>" },
                { "std::left",                                                   "<ios>" },
                { "std::legendre",                                               "<cmath>" },
                { "std::legendref",                                              "<cmath>" },
                { "std::legendrel",                                              "<cmath>" },
                { "std::length_error",                                           "<stdexcept>" },
                { "std::lerp",                                                   "<cmath>" },
                { "std::less",                                                   "<functional>" },
                { "std::less_equal",                                             "<functional>" },
                { "std::lexicographical_compare",                                "<algorithm>" },
                { "std::lexicographical_compare_three_way",                      "<algorithm>" },
                { "std::lgamma",                                                 "<cmath>" },
                { "lgamma",                                                      "<cmath>" },
                { "std::lgammaf",                                                "<cmath>" },
                { "lgammaf",                                                     "<cmath>" },
                { "std::lgammal",                                                "<cmath>" },
                { "lgammal",                                                     "<cmath>" },
                { "std::linear_congruential_engine",                             "<random>" },
                { "std::list",                                                   "<list>" },
                { "std::llabs",                                                  "<cstdlib>" },
                { "llabs",                                                       "<cstdlib>" },
                { "std::lldiv",                                                  "<cstdlib>" },
                { "lldiv",                                                       "<cstdlib>" },
                { "std::lldiv_t",                                                "<cstdlib>" },
                { "lldiv_t",                                                     "<cstdlib>" },
                { "std::llrint",                                                 "<cmath>" },
                { "llrint",                                                      "<cmath>" },
                { "std::llrintf",                                                "<cmath>" },
                { "llrintf",                                                     "<cmath>" },
                { "std::llrintl",                                                "<cmath>" },
                { "llrintl",                                                     "<cmath>" },
                { "std::llround",                                                "<cmath>" },
                { "llround",                                                     "<cmath>" },
                { "std::llroundf",                                               "<cmath>" },
                { "llroundf",                                                    "<cmath>" },
                { "std::llroundl",                                               "<cmath>" },
                { "llroundl",                                                    "<cmath>" },
                { "std::locale",                                                 "<locale>" },
                { "std::localeconv",                                             "<clocale>" },
                { "localeconv",                                                  "<clocale>" },
                { "std::localtime",                                              "<ctime>" },
                { "localtime",                                                   "<ctime>" },
                { "std::lock",                                                   "<mutex>" },
                { "std::lock_guard",                                             "<mutex>" },
                { "std::log",                                                    "<cmath>" },
                { "log",                                                         "<cmath>" },
                { "std::log10",                                                  "<cmath>" },
                { "log10",                                                       "<cmath>" },
                { "std::log10f",                                                 "<cmath>" },
                { "log10f",                                                      "<cmath>" },
                { "std::log10l",                                                 "<cmath>" },
                { "log10l",                                                      "<cmath>" },
                { "std::log1p",                                                  "<cmath>" },
                { "log1p",                                                       "<cmath>" },
                { "std::log1pf",                                                 "<cmath>" },
                { "log1pf",                                                      "<cmath>" },
                { "std::log1pl",                                                 "<cmath>" },
                { "log1pl",                                                      "<cmath>" },
                { "std::log2",                                                   "<cmath>" },
                { "log2",                                                        "<cmath>" },
                { "std::log2f",                                                  "<cmath>" },
                { "log2f",                                                       "<cmath>" },
                { "std::log2l",                                                  "<cmath>" },
                { "log2l",                                                       "<cmath>" },
                { "std::logb",                                                   "<cmath>" },
                { "logb",                                                        "<cmath>" },
                { "std::logbf",                                                  "<cmath>" },
                { "logbf",                                                       "<cmath>" },
                { "std::logbl",                                                  "<cmath>" },
                { "logbl",                                                       "<cmath>" },
                { "std::logf",                                                   "<cmath>" },
                { "logf",                                                        "<cmath>" },
                { "std::logic_error",                                            "<stdexcept>" },
                { "std::logical_and",                                            "<functional>" },
                { "std::logical_not",                                            "<functional>" },
                { "std::logical_or",                                             "<functional>" },
                { "std::logl",                                                   "<cmath>" },
                { "logl",                                                        "<cmath>" },
                { "std::lognormal_distribution",                                 "<random>" },
                { "std::longjmp",                                                "<csetjmp>" },
                { "longjmp",                                                     "<csetjmp>" },
                { "std::lower_bound",                                            "<algorithm>" },
                { "std::lrint",                                                  "<cmath>" },
                { "lrint",                                                       "<cmath>" },
                { "std::lrintf",                                                 "<cmath>" },
                { "lrintf",                                                      "<cmath>" },
                { "std::lrintl",                                                 "<cmath>" },
                { "lrintl",                                                      "<cmath>" },
                { "std::lround",                                                 "<cmath>" },
                { "lround",                                                      "<cmath>" },
                { "std::lroundf",                                                "<cmath>" },
                { "lroundf",                                                     "<cmath>" },
                { "std::lroundl",                                                "<cmath>" },
                { "lroundl",                                                     "<cmath>" },
                { "std::make_any",                                               "<any>" },
                { "std::make_const_iterator",                                    "<iterator>" },
                { "std::make_const_sentinel",                                    "<iterator>" },
                { "std::make_exception_ptr",                                     "<exception>" },
                { "std::make_format_args",                                       "<format>" },
                { "std::make_from_tuple",                                        "<tuple>" },
                { "std::make_heap",                                              "<algorithm>" },
                { "std::make_index_sequence",                                    "<utility>" },
                { "std::make_integer_sequence",                                  "<utility>" },
                { "std::make_move_iterator",                                     "<iterator>" },
                { "std::make_obj_using_allocator",                               "<memory>" },
                { "std::make_optional",                                          "<optional>" },
                { "std::make_pair",                                              "<utility>" },
                { "std::make_reverse_iterator",                                  "<iterator>" },
                { "std::make_shared",                                            "<memory>" },
                { "std::make_shared_for_overwrite",                              "<memory>" },
                { "std::make_signed",                                            "<type_traits>" },
                { "std::make_signed_t",                                          "<type_traits>" },
                { "std::make_tuple",                                             "<tuple>" },
                { "std::make_unique",                                            "<memory>" },
                { "std::make_unique_for_overwrite",                              "<memory>" },
                { "std::make_unsigned",                                          "<type_traits>" },
                { "std::make_unsigned_t",                                        "<type_traits>" },
                { "std::make_wformat_args",                                      "<format>" },
                { "std::malloc",                                                 "<cstdlib>" },
                { "malloc",                                                      "<cstdlib>" },
                { "std::map",                                                    "<map>" },
                { "std::mask_array",                                             "<valarray>" },
                { "std::match_results",                                          "<regex>" },
                { "std::max",                                                    "<algorithm>" },
                { "std::max_align_t",                                            "<cstddef>" },
                { "max_align_t",                                                 "<cstddef>" },
                { "std::max_element",                                            "<algorithm>" },
                { "std::mblen",                                                  "<cstdlib>" },
                { "mblen",                                                       "<cstdlib>" },
                { "std::mbrlen",                                                 "<cwchar>" },
                { "mbrlen",                                                      "<cwchar>" },
                { "std::mbrtoc16",                                               "<cuchar>" },
                { "mbrtoc16",                                                    "<cuchar>" },
                { "std::mbrtoc32",                                               "<cuchar>" },
                { "mbrtoc32",                                                    "<cuchar>" },
                { "std::mbrtoc8",                                                "<cuchar>" },
                { "mbrtoc8",                                                     "<cuchar>" },
                { "std::mbrtowc",                                                "<cwchar>" },
                { "mbrtowc",                                                     "<cwchar>" },
                { "std::mbsinit",                                                "<cwchar>" },
                { "mbsinit",                                                     "<cwchar>" },
                { "std::mbsrtowcs",                                              "<cwchar>" },
                { "mbsrtowcs",                                                   "<cwchar>" },
                { "std::mbstowcs",                                               "<cstdlib>" },
                { "mbstowcs",                                                    "<cstdlib>" },
                { "std::mbtowc",                                                 "<cstdlib>" },
                { "mbtowc",                                                      "<cstdlib>" },
                { "std::mdspan",                                                 "<mdspan>" },
                { "std::mega",                                                   "<ratio>" },
                { "std::mem_fn",                                                 "<functional>" },
                { "std::mem_fun",                                                "<functional>" },
                { "std::mem_fun1_ref_t",                                         "<functional>" },
                { "std::mem_fun1_t",                                             "<functional>" },
                { "std::mem_fun_ref",                                            "<functional>" },
                { "std::mem_fun_ref_t",                                          "<functional>" },
                { "std::mem_fun_t",                                              "<functional>" },
                { "std::memchr",                                                 "<cstring>" },
                { "memchr",                                                      "<cstring>" },
                { "std::memcmp",                                                 "<cstring>" },
                { "memcmp",                                                      "<cstring>" },
                { "std::memcpy",                                                 "<cstring>" },
                { "memcpy",                                                      "<cstring>" },
                { "std::memmove",                                                "<cstring>" },
                { "memmove",                                                     "<cstring>" },
                { "std::memory_order",                                           "<atomic>" },
                { "std::memory_order_acq_rel",                                   "<atomic>" },
                { "std::memory_order_acquire",                                   "<atomic>" },
                { "std::memory_order_consume",                                   "<atomic>" },
                { "std::memory_order_relaxed",                                   "<atomic>" },
                { "std::memory_order_release",                                   "<atomic>" },
                { "std::memory_order_seq_cst",                                   "<atomic>" },
                { "std::memset",                                                 "<cstring>" },
                { "memset",                                                      "<cstring>" },
                { "std::merge",                                                  "<algorithm>" },
                { "std::mergeable",                                              "<iterator>" },
                { "std::mersenne_twister_engine",                                "<random>" },
                { "std::messages",                                               "<locale>" },
                { "std::messages_base",                                          "<locale>" },
                { "std::messages_byname",                                        "<locale>" },
                { "std::micro",                                                  "<ratio>" },
                { "std::midpoint",                                               "<numeric>" },
                { "std::milli",                                                  "<ratio>" },
                { "std::min",                                                    "<algorithm>" },
                { "std::min_element",                                            "<algorithm>" },
                { "std::minmax",                                                 "<algorithm>" },
                { "std::minmax_element",                                         "<algorithm>" },
                { "std::minstd_rand",                                            "<random>" },
                { "std::minstd_rand0",                                           "<random>" },
                { "std::minus",                                                  "<functional>" },
                { "std::mismatch",                                               "<algorithm>" },
                { "std::mktime",                                                 "<ctime>" },
                { "mktime",                                                      "<ctime>" },
                { "std::modf",                                                   "<cmath>" },
                { "modf",                                                        "<cmath>" },
                { "std::modff",                                                  "<cmath>" },
                { "modff",                                                       "<cmath>" },
                { "std::modfl",                                                  "<cmath>" },
                { "modfl",                                                       "<cmath>" },
                { "std::modulus",                                                "<functional>" },
                { "std::money_base",                                             "<locale>" },
                { "std::money_get",                                              "<locale>" },
                { "std::money_put",                                              "<locale>" },
                { "std::moneypunct",                                             "<locale>" },
                { "std::moneypunct_byname",                                      "<locale>" },
                { "std::monostate",                                              "<variant>" },
                { "std::movable",                                                "<concepts>" },
                { "std::move_backward",                                          "<algorithm>" },
                { "std::move_constructible",                                     "<concepts>" },
                { "std::move_if_noexcept",                                       "<utility>" },
                { "std::move_iterator",                                          "<iterator>" },
                { "std::move_only_function",                                     "<functional>" },
                { "std::move_sentinel",                                          "<iterator>" },
                { "std::mt19937",                                                "<random>" },
                { "std::mt19937_64",                                             "<random>" },
                { "std::mul_sat",                                                "<numeric>" },
                { "std::multimap",                                               "<map>" },
                { "std::multiplies",                                             "<functional>" },
                { "std::multiset",                                               "<set>" },
                { "std::mutex",                                                  "<mutex>" },
                { "std::nan",                                                    "<cmath>" },
                { "nan",                                                         "<cmath>" },
                { "std::nanf",                                                   "<cmath>" },
                { "nanf",                                                        "<cmath>" },
                { "std::nanl",                                                   "<cmath>" },
                { "nanl",                                                        "<cmath>" },
                { "std::nano",                                                   "<ratio>" },
                { "std::nearbyint",                                              "<cmath>" },
                { "nearbyint",                                                   "<cmath>" },
                { "std::nearbyintf",                                             "<cmath>" },
                { "nearbyintf",                                                  "<cmath>" },
                { "std::nearbyintl",                                             "<cmath>" },
                { "nearbyintl",                                                  "<cmath>" },
                { "std::negate",                                                 "<functional>" },
                { "std::negation",                                               "<type_traits>" },
                { "std::negation_v",                                             "<type_traits>" },
                { "std::negative_binomial_distribution",                         "<random>" },
                { "std::nested_exception",                                       "<exception>" },
                { "std::new_handler",                                            "<new>" },
                { "std::next",                                                   "<iterator>" },
                { "std::next_permutation",                                       "<algorithm>" },
                { "std::nextafter",                                              "<cmath>" },
                { "nextafter",                                                   "<cmath>" },
                { "std::nextafterf",                                             "<cmath>" },
                { "nextafterf",                                                  "<cmath>" },
                { "std::nextafterl",                                             "<cmath>" },
                { "nextafterl",                                                  "<cmath>" },
                { "std::nexttoward",                                             "<cmath>" },
                { "nexttoward",                                                  "<cmath>" },
                { "std::nexttowardf",                                            "<cmath>" },
                { "nexttowardf",                                                 "<cmath>" },
                { "std::nexttowardl",                                            "<cmath>" },
                { "nexttowardl",                                                 "<cmath>" },
                { "std::noboolalpha",                                            "<ios>" },
                { "std::noemit_on_flush",                                        "<ostream>" },
                { "std::none_of",                                                "<algorithm>" },
                { "std::nontype",                                                "<utility>" },
                { "std::nontype_t",                                              "<utility>" },
                { "std::noop_coroutine",                                         "<coroutine>" },
                { "std::noop_coroutine_handle",                                  "<coroutine>" },
                { "std::noop_coroutine_promise",                                 "<coroutine>" },
                { "std::norm",                                                   "<complex>" },
                { "std::normal_distribution",                                    "<random>" },
                { "std::noshowbase",                                             "<ios>" },
                { "std::noshowpoint",                                            "<ios>" },
                { "std::noshowpos",                                              "<ios>" },
                { "std::noskipws",                                               "<ios>" },
                { "std::nostopstate",                                            "<stop_token>" },
                { "std::nostopstate_t",                                          "<stop_token>" },
                { "std::not1",                                                   "<functional>" },
                { "std::not2",                                                   "<functional>" },
                { "std::not_equal_to",                                           "<functional>" },
                { "std::not_fn",                                                 "<functional>" },
                { "std::nothrow",                                                "<new>" },
                { "std::nothrow_t",                                              "<new>" },
                { "std::notify_all_at_thread_exit",                              "<condition_variable>" },
                { "std::nounitbuf",                                              "<ios>" },
                { "std::nouppercase",                                            "<ios>" },
                { "std::nth_element",                                            "<algorithm>" },
                { "std::nullopt",                                                "<optional>" },
                { "std::nullopt_t",                                              "<optional>" },
                { "std::nullptr_t",                                              "<cstddef>" },
                { "nullptr_t",                                                   "<cstddef>" },
                { "std::num_get",                                                "<locale>" },
                { "std::num_put",                                                "<locale>" },
                { "std::numeric_limits",                                         "<limits>" },
                { "std::numpunct",                                               "<locale>" },
                { "std::numpunct_byname",                                        "<locale>" },
                { "std::oct",                                                    "<ios>" },
                { "std::ofstream",                                               "<fstream>" },
                { "std::once_flag",                                              "<mutex>" },
                { "std::op",                                                     "<functional>" },
                { "std::open_mode",                                              "<ios>" },
                { "std::optional",                                               "<optional>" },
                { "std::ospanstream",                                            "<spanstream>" },
                { "std::ostream",                                                "<ostream>" },
                { "std::ostream_iterator",                                       "<iterator>" },
                { "std::ostreambuf_iterator",                                    "<iterator>" },
                { "std::ostringstream",                                          "<sstream>" },
                { "std::ostrstream",                                             "<strstream>" },
                { "std::osyncstream",                                            "<syncstream>" },
                { "std::out_of_range",                                           "<stdexcept>" },
                { "std::out_ptr",                                                "<memory>" },
                { "std::out_ptr_t",                                              "<memory>" },
                { "std::output_iterator",                                        "<iterator>" },
                { "std::output_iterator_tag",                                    "<iterator>" },
                { "std::overflow_error",                                         "<stdexcept>" },
                { "std::owner_less",                                             "<memory>" },
                { "std::packaged_task",                                          "<future>" },
                { "std::pair",                                                   "<utility>" },
                { "std::partial_order",                                          "<compare>" },
                { "std::partial_ordering",                                       "<compare>" },
                { "std::partial_sort",                                           "<algorithm>" },
                { "std::partial_sort_copy",                                      "<algorithm>" },
                { "std::partial_sum",                                            "<numeric>" },
                { "std::partition",                                              "<algorithm>" },
                { "std::partition_copy",                                         "<algorithm>" },
                { "std::partition_point",                                        "<algorithm>" },
                { "std::permutable",                                             "<iterator>" },
                { "std::perror",                                                 "<cstdio>" },
                { "perror",                                                      "<cstdio>" },
                { "std::peta",                                                   "<ratio>" },
                { "std::pico",                                                   "<ratio>" },
                { "std::piecewise_constant_distribution",                        "<random>" },
                { "std::piecewise_construct",                                    "<utility>" },
                { "std::piecewise_construct_t",                                  "<utility>" },
                { "std::piecewise_linear_distribution",                          "<random>" },
                { "std::plus",                                                   "<functional>" },
                { "std::pointer_safety",                                         "<memory>" },
                { "std::pointer_traits",                                         "<memory>" },
                { "std::poisson_distribution",                                   "<random>" },
                { "std::polar",                                                  "<complex>" },
                { "std::pop_heap",                                               "<algorithm>" },
                { "std::popcount",                                               "<bit>" },
                { "std::pow",                                                    "<cmath>" },
                { "pow",                                                         "<cmath>" },
                { "std::powf",                                                   "<cmath>" },
                { "powf",                                                        "<cmath>" },
                { "std::powl",                                                   "<cmath>" },
                { "powl",                                                        "<cmath>" },
                { "std::predicate",                                              "<concepts>" },
                { "std::preferred",                                              "<memory>" },
                { "std::prev",                                                   "<iterator>" },
                { "std::prev_permutation",                                       "<algorithm>" },
                { "std::print",                                                  "<print>" },
                { "std::printf",                                                 "<cstdio>" },
                { "printf",                                                      "<cstdio>" },
                { "std::println",                                                "<print>" },
                { "std::priority_queue",                                         "<queue>" },
                { "std::proj",                                                   "<complex>" },
                { "std::projected",                                              "<iterator>" },
                { "std::promise",                                                "<future>" },
                { "std::ptr_fun",                                                "<functional>" },
                { "std::ptrdiff_t",                                              "<cstddef>" },
                { "ptrdiff_t",                                                   "<cstddef>" },
                { "std::push_heap",                                              "<algorithm>" },
                { "std::put_money",                                              "<iomanip>" },
                { "std::put_time",                                               "<iomanip>" },
                { "std::putc",                                                   "<cstdio>" },
                { "putc",                                                        "<cstdio>" },
                { "std::putchar",                                                "<cstdio>" },
                { "putchar",                                                     "<cstdio>" },
                { "std::puts",                                                   "<cstdio>" },
                { "puts",                                                        "<cstdio>" },
                { "std::putwc",                                                  "<cwchar>" },
                { "putwc",                                                       "<cwchar>" },
                { "std::putwchar",                                               "<cwchar>" },
                { "putwchar",                                                    "<cwchar>" },
                { "std::qsort",                                                  "<cstdlib>" },
                { "qsort",                                                       "<cstdlib>" },
                { "std::quecto",                                                 "<ratio>" },
                { "std::quetta",                                                 "<ratio>" },
                { "std::queue",                                                  "<queue>" },
                { "std::quick_exit",                                             "<cstdlib>" },
                { "quick_exit",                                                  "<cstdlib>" },
                { "std::quoted",                                                 "<iomanip>" },
                { "std::raise",                                                  "<csignal>" },
                { "raise",                                                       "<csignal>" },
                { "std::rand",                                                   "<cstdlib>" },
                { "rand",                                                        "<cstdlib>" },
                { "std::random_access_iterator",                                 "<iterator>" },
                { "std::random_access_iterator_tag",                             "<iterator>" },
                { "std::random_device",                                          "<random>" },
                { "std::random_shuffle",                                         "<algorithm>" },
                { "std::range_error",                                            "<stdexcept>" },
                { "std::range_format",                                           "<format>" },
                { "std::range_formatter",                                        "<format>" },
                { "std::rank",                                                   "<type_traits>" },
                { "std::rank_v",                                                 "<type_traits>" },
                { "std::ranlux24",                                               "<random>" },
                { "std::ranlux24_base",                                          "<random>" },
                { "std::ranlux48",                                               "<random>" },
                { "std::ranlux48_base",                                          "<random>" },
                { "std::ratio",                                                  "<ratio>" },
                { "std::ratio_add",                                              "<ratio>" },
                { "std::ratio_divide",                                           "<ratio>" },
                { "std::ratio_equal",                                            "<ratio>" },
                { "std::ratio_equal_v",                                          "<ratio>" },
                { "std::ratio_greater",                                          "<ratio>" },
                { "std::ratio_greater_equal",                                    "<ratio>" },
                { "std::ratio_greater_equal_v",                                  "<ratio>" },
                { "std::ratio_greater_v",                                        "<ratio>" },
                { "std::ratio_less",                                             "<ratio>" },
                { "std::ratio_less_equal",                                       "<ratio>" },
                { "std::ratio_less_equal_v",                                     "<ratio>" },
                { "std::ratio_less_v",                                           "<ratio>" },
                { "std::ratio_multiply",                                         "<ratio>" },
                { "std::ratio_not_equal",                                        "<ratio>" },
                { "std::ratio_not_equal_v",                                      "<ratio>" },
                { "std::ratio_subtract",                                         "<ratio>" },
                { "std::raw_storage_iterator",                                   "<memory>" },
                { "std::real",                                                   "<complex>" },
                { "std::realloc",                                                "<cstdlib>" },
                { "realloc",                                                     "<cstdlib>" },
                { "std::recursive_mutex",                                        "<mutex>" },
                { "std::recursive_timed_mutex",                                  "<mutex>" },
                { "std::reduce",                                                 "<numeric>" },
                { "std::ref",                                                    "<functional>" },
                { "std::reference_constructs_from_temporary",                    "<type_traits>" },
                { "std::reference_converts_from_temporary",                      "<type_traits>" },
                { "std::reference_wrapper",                                      "<functional>" },
                { "std::regex",                                                  "<regex>" },
                { "std::regex_error",                                            "<regex>" },
                { "std::regex_iterator",                                         "<regex>" },
                { "std::regex_match",                                            "<regex>" },
                { "std::regex_replace",                                          "<regex>" },
                { "std::regex_search",                                           "<regex>" },
                { "std::regex_token_iterator",                                   "<regex>" },
                { "std::regex_traits",                                           "<regex>" },
                { "std::regular",                                                "<concepts>" },
                { "std::regular_invocable",                                      "<concepts>" },
                { "std::reinterpret_pointer_cast",                               "<memory>" },
                { "std::relation",                                               "<concepts>" },
                { "std::relaxed",                                                "<memory>" },
                { "std::remainder",                                              "<cmath>" },
                { "remainder",                                                   "<cmath>" },
                { "std::remainderf",                                             "<cmath>" },
                { "remainderf",                                                  "<cmath>" },
                { "std::remainderl",                                             "<cmath>" },
                { "remainderl",                                                  "<cmath>" },
                { "std::remove_all_extents",                                     "<type_traits>" },
                { "std::remove_all_extents_t",                                   "<type_traits>" },
                { "std::remove_const",                                           "<type_traits>" },
                { "std::remove_const_t",                                         "<type_traits>" },
                { "std::remove_copy",                                            "<algorithm>" },
                { "std::remove_copy_if",                                         "<algorithm>" },
                { "std::remove_cv",                                              "<type_traits>" },
                { "std::remove_cv_t",                                            "<type_traits>" },
                { "std::remove_cvref",                                           "<type_traits>" },
                { "std::remove_cvref_t",                                         "<type_traits>" },
                { "std::remove_extent",                                          "<type_traits>" },
                { "std::remove_extent_t",                                        "<type_traits>" },
                { "std::remove_if",                                              "<algorithm>" },
                { "std::remove_pointer",                                         "<type_traits>" },
                { "std::remove_pointer_t",                                       "<type_traits>" },
                { "std::remove_reference",                                       "<type_traits>" },
                { "std::remove_reference_t",                                     "<type_traits>" },
                { "std::remove_volatile",                                        "<type_traits>" },
                { "std::remove_volatile_t",                                      "<type_traits>" },
                { "std::remquo",                                                 "<cmath>" },
                { "remquo",                                                      "<cmath>" },
                { "std::remquof",                                                "<cmath>" },
                { "remquof",                                                     "<cmath>" },
                { "std::remquol",                                                "<cmath>" },
                { "remquol",                                                     "<cmath>" },
                { "std::rename",                                                 "<cstdio>" },
                { "rename",                                                      "<cstdio>" },
                { "std::replace",                                                "<algorithm>" },
                { "std::replace_copy",                                           "<algorithm>" },
                { "std::replace_copy_if",                                        "<algorithm>" },
                { "std::replace_if",                                             "<algorithm>" },
                { "std::resetiosflags",                                          "<iomanip>" },
                { "std::result_of",                                              "<type_traits>" },
                { "std::result_of_t",                                            "<type_traits>" },
                { "std::rethrow_exception",                                      "<exception>" },
                { "std::rethrow_if_nested",                                      "<exception>" },
                { "std::return_temporary_buffer",                                "<memory>" },
                { "std::reverse",                                                "<algorithm>" },
                { "std::reverse_copy",                                           "<algorithm>" },
                { "std::reverse_iterator",                                       "<iterator>" },
                { "std::rewind",                                                 "<cstdio>" },
                { "rewind",                                                      "<cstdio>" },
                { "std::riemann_zeta",                                           "<cmath>" },
                { "std::riemann_zetaf",                                          "<cmath>" },
                { "std::riemann_zetal",                                          "<cmath>" },
                { "std::right",                                                  "<ios>" },
                { "std::rint",                                                   "<cmath>" },
                { "rint",                                                        "<cmath>" },
                { "std::rintf",                                                  "<cmath>" },
                { "rintf",                                                       "<cmath>" },
                { "std::rintl",                                                  "<cmath>" },
                { "rintl",                                                       "<cmath>" },
                { "std::ronna",                                                  "<ratio>" },
                { "std::ronto",                                                  "<ratio>" },
                { "std::rotate",                                                 "<algorithm>" },
                { "std::rotate_copy",                                            "<algorithm>" },
                { "std::rotl",                                                   "<bit>" },
                { "std::rotr",                                                   "<bit>" },
                { "std::round",                                                  "<cmath>" },
                { "round",                                                       "<cmath>" },
                { "std::round_indeterminate",                                    "<limits>" },
                { "std::round_to_nearest",                                       "<limits>" },
                { "std::round_toward_infinity",                                  "<limits>" },
                { "std::round_toward_neg_infinity",                              "<limits>" },
                { "std::round_toward_zero",                                      "<limits>" },
                { "std::roundf",                                                 "<cmath>" },
                { "roundf",                                                      "<cmath>" },
                { "std::roundl",                                                 "<cmath>" },
                { "roundl",                                                      "<cmath>" },
                { "std::runtime_error",                                          "<stdexcept>" },
                { "std::runtime_format",                                         "<format>" },
                { "std::same_as",                                                "<concepts>" },
                { "std::sample",                                                 "<algorithm>" },
                { "std::saturate_cast",                                          "<numeric>" },
                { "std::scalbln",                                                "<cmath>" },
                { "scalbln",                                                     "<cmath>" },
                { "std::scalblnf",                                               "<cmath>" },
                { "scalblnf",                                                    "<cmath>" },
                { "std::scalblnl",                                               "<cmath>" },
                { "scalblnl",                                                    "<cmath>" },
                { "std::scalbn",                                                 "<cmath>" },
                { "scalbn",                                                      "<cmath>" },
                { "std::scalbnf",                                                "<cmath>" },
                { "scalbnf",                                                     "<cmath>" },
                { "std::scalbnl",                                                "<cmath>" },
                { "scalbnl",                                                     "<cmath>" },
                { "std::scanf",                                                  "<cstdio>" },
                { "scanf",                                                       "<cstdio>" },
                { "std::scientific",                                             "<ios>" },
                { "std::scoped_allocator_adaptor",                               "<scoped_allocator>" },
                { "std::scoped_lock",                                            "<mutex>" },
                { "std::search",                                                 "<algorithm>" },
                { "std::search_n",                                               "<algorithm>" },
                { "std::seed_seq",                                               "<random>" },
                { "std::seek_dir",                                               "<ios>" },
                { "std::semiregular",                                            "<concepts>" },
                { "std::sentinel_for",                                           "<iterator>" },
                { "std::set",                                                    "<set>" },
                { "std::set_difference",                                         "<algorithm>" },
                { "std::set_intersection",                                       "<algorithm>" },
                { "std::set_new_handler",                                        "<new>" },
                { "std::set_symmetric_difference",                               "<algorithm>" },
                { "std::set_terminate",                                          "<exception>" },
                { "std::set_unexpected",                                         "<exception>" },
                { "std::set_union",                                              "<algorithm>" },
                { "std::setbase",                                                "<iomanip>" },
                { "std::setbuf",                                                 "<cstdio>" },
                { "setbuf",                                                      "<cstdio>" },
                { "std::setfill",                                                "<iomanip>" },
                { "std::setiosflags",                                            "<iomanip>" },
                { "std::setlocale",                                              "<clocale>" },
                { "setlocale",                                                   "<clocale>" },
                { "std::setprecision",                                           "<iomanip>" },
                { "std::setvbuf",                                                "<cstdio>" },
                { "setvbuf",                                                     "<cstdio>" },
                { "std::setw",                                                   "<iomanip>" },
                { "std::shared_future",                                          "<future>" },
                { "std::shared_lock",                                            "<shared_mutex>" },
                { "std::shared_mutex",                                           "<shared_mutex>" },
                { "std::shared_ptr",                                             "<memory>" },
                { "std::shared_timed_mutex",                                     "<shared_mutex>" },
                { "std::shift_left",                                             "<algorithm>" },
                { "std::shift_right",                                            "<algorithm>" },
                { "std::showbase",                                               "<ios>" },
                { "std::showpoint",                                              "<ios>" },
                { "std::showpos",                                                "<ios>" },
                { "std::shuffle",                                                "<algorithm>" },
                { "std::shuffle_order_engine",                                   "<random>" },
                { "std::sig_atomic_t",                                           "<csignal>" },
                { "sig_atomic_t",                                                "<csignal>" },
                { "std::signal",                                                 "<csignal>" },
                { "signal",                                                      "<csignal>" },
                { "std::signbit",                                                "<cmath>" },
                { "signbit",                                                     "<cmath>" },
                { "std::signed_integral",                                        "<concepts>" },
                { "std::sin",                                                    "<cmath>" },
                { "sin",                                                         "<cmath>" },
                { "std::sinf",                                                   "<cmath>" },
                { "sinf",                                                        "<cmath>" },
                { "std::sinh",                                                   "<cmath>" },
                { "sinh",                                                        "<cmath>" },
                { "std::sinhf",                                                  "<cmath>" },
                { "sinhf",                                                       "<cmath>" },
                { "std::sinhl",                                                  "<cmath>" },
                { "sinhl",                                                       "<cmath>" },
                { "std::sinl",                                                   "<cmath>" },
                { "sinl",                                                        "<cmath>" },
                { "std::sized_sentinel_for",                                     "<iterator>" },
                { "std::skipws",                                                 "<ios>" },
                { "std::slice",                                                  "<valarray>" },
                { "std::slice_array",                                            "<valarray>" },
                { "std::smatch",                                                 "<regex>" },
                { "std::snprintf",                                               "<cstdio>" },
                { "snprintf",                                                    "<cstdio>" },
                { "std::sort",                                                   "<algorithm>" },
                { "std::sort_heap",                                              "<algorithm>" },
                { "std::sortable",                                               "<iterator>" },
                { "std::source_location",                                        "<source_location>" },
                { "std::span",                                                   "<span>" },
                { "std::spanbuf",                                                "<spanstream>" },
                { "std::spanstream",                                             "<spanstream>" },
                { "std::sph_bessel",                                             "<cmath>" },
                { "sph_bessel",                                                  "<cmath>" },
                { "std::sph_besself",                                            "<cmath>" },
                { "sph_besself",                                                 "<cmath>" },
                { "std::sph_bessell",                                            "<cmath>" },
                { "sph_bessell",                                                 "<cmath>" },
                { "std::sph_legendre",                                           "<cmath>" },
                { "std::sph_legendref",                                          "<cmath>" },
                { "std::sph_legendrel",                                          "<cmath>" },
                { "std::sph_neumann",                                            "<cmath>" },
                { "std::sph_neumannf",                                           "<cmath>" },
                { "std::sph_neumannl",                                           "<cmath>" },
                { "std::sprintf",                                                "<cstdio>" },
                { "sprintf",                                                     "<cstdio>" },
                { "std::sqrt",                                                   "<cmath>" },
                { "sqrt",                                                        "<cmath>" },
                { "std::sqrtf",                                                  "<cmath>" },
                { "sqrtf",                                                       "<cmath>" },
                { "std::sqrtl",                                                  "<cmath>" },
                { "sqrtl",                                                       "<cmath>" },
                { "std::srand",                                                  "<cstdlib>" },
                { "srand",                                                       "<cstdlib>" },
                { "std::sregex_iterator",                                        "<regex>" },
                { "std::sregex_token_iterator",                                  "<regex>" },
                { "std::sscanf",                                                 "<cstdio>" },
                { "sscanf",                                                      "<cstdio>" },
                { "std::ssub_match",                                             "<regex>" },
                { "std::stable_partition",                                       "<algorithm>" },
                { "std::stable_sort",                                            "<algorithm>" },
                { "std::stack",                                                  "<stack>" },
                { "std::stacktrace",                                             "<stacktrace>" },
                { "std::stacktrace_entry",                                       "<stacktrace>" },
                { "std::start_lifetime_as",                                      "<memory>" },
                { "std::static_pointer_cast",                                    "<memory>" },
                { "std::stod",                                                   "<string>" },
                { "std::stof",                                                   "<string>" },
                { "std::stoi",                                                   "<string>" },
                { "std::stol",                                                   "<string>" },
                { "std::stold",                                                  "<string>" },
                { "std::stoll",                                                  "<string>" },
                { "std::stop_callback",                                          "<stop_token>" },
                { "std::stop_source",                                            "<stop_token>" },
                { "std::stop_token",                                             "<stop_token>" },
                { "std::stoul",                                                  "<string>" },
                { "std::stoull",                                                 "<string>" },
                { "std::strcat",                                                 "<cstring>" },
                { "strcat",                                                      "<cstring>" },
                { "std::strchr",                                                 "<cstring>" },
                { "strchr",                                                      "<cstring>" },
                { "std::strcmp",                                                 "<cstring>" },
                { "strcmp",                                                      "<cstring>" },
                { "std::strcoll",                                                "<cstring>" },
                { "strcoll",                                                     "<cstring>" },
                { "std::strcpy",                                                 "<cstring>" },
                { "strcpy",                                                      "<cstring>" },
                { "std::strcspn",                                                "<cstring>" },
                { "strcspn",                                                     "<cstring>" },
                { "std::streambuf",                                              "<streambuf>" },
                { "std::streamoff",                                              "<ios>" },
                { "std::streampos",                                              "<iosfwd>" },
                { "std::streamsize",                                             "<ios>" },
                { "std::strerror",                                               "<cstring>" },
                { "strerror",                                                    "<cstring>" },
                { "std::strftime",                                               "<ctime>" },
                { "strftime",                                                    "<ctime>" },
                { "std::strict",                                                 "<memory>" },
                { "std::strict_weak_order",                                      "<concepts>" },
                { "std::strided_slice",                                          "<mdspan>" },
                { "std::string",                                                 "<string>" },
                { "std::string_view",                                            "<string_view>" },
                { "std::stringbuf",                                              "<sstream>" },
                { "std::stringstream",                                           "<sstream>" },
                { "std::strlen",                                                 "<cstring>" },
                { "strlen",                                                      "<cstring>" },
                { "std::strncat",                                                "<cstring>" },
                { "strncat",                                                     "<cstring>" },
                { "std::strncmp",                                                "<cstring>" },
                { "strncmp",                                                     "<cstring>" },
                { "std::strncpy",                                                "<cstring>" },
                { "strncpy",                                                     "<cstring>" },
                { "std::strong_order",                                           "<compare>" },
                { "std::strong_ordering",                                        "<compare>" },
                { "std::strpbrk",                                                "<cstring>" },
                { "strpbrk",                                                     "<cstring>" },
                { "std::strrchr",                                                "<cstring>" },
                { "strrchr",                                                     "<cstring>" },
                { "std::strspn",                                                 "<cstring>" },
                { "strspn",                                                      "<cstring>" },
                { "std::strstr",                                                 "<cstring>" },
                { "strstr",                                                      "<cstring>" },
                { "std::strstream",                                              "<strstream>" },
                { "std::strstreambuf",                                           "<strstream>" },
                { "std::strtod",                                                 "<cstdlib>" },
                { "strtod",                                                      "<cstdlib>" },
                { "std::strtof",                                                 "<cstdlib>" },
                { "strtof",                                                      "<cstdlib>" },
                { "std::strtoimax",                                              "<cinttypes>" },
                { "strtoimax",                                                   "<cinttypes>" },
                { "std::strtok",                                                 "<cstring>" },
                { "strtok",                                                      "<cstring>" },
                { "std::strtol",                                                 "<cstdlib>" },
                { "strtol",                                                      "<cstdlib>" },
                { "std::strtold",                                                "<cstdlib>" },
                { "strtold",                                                     "<cstdlib>" },
                { "std::strtoll",                                                "<cstdlib>" },
                { "strtoll",                                                     "<cstdlib>" },
                { "std::strtoul",                                                "<cstdlib>" },
                { "strtoul",                                                     "<cstdlib>" },
                { "std::strtoull",                                               "<cstdlib>" },
                { "strtoull",                                                    "<cstdlib>" },
                { "std::strtoumax",                                              "<cinttypes>" },
                { "strtoumax",                                                   "<cinttypes>" },
                { "std::strxfrm",                                                "<cstring>" },
                { "strxfrm",                                                     "<cstring>" },
                { "std::student_t_distribution",                                 "<random>" },
                { "std::sub_match",                                              "<regex>" },
                { "std::sub_sat",                                                "<numeric>" },
                { "std::submdspan_mapping_result",                               "<mdspan>" },
                { "std::subtract_with_carry_engine",                             "<random>" },
                { "std::suspend_always",                                         "<coroutine>" },
                { "std::suspend_never",                                          "<coroutine>" },
                { "std::swap_ranges",                                            "<algorithm>" },
                { "std::swappable",                                              "<concepts>" },
                { "std::swappable_with",                                         "<concepts>" },
                { "std::swprintf",                                               "<cwchar>" },
                { "swprintf",                                                    "<cwchar>" },
                { "std::swscanf",                                                "<cwchar>" },
                { "swscanf",                                                     "<cwchar>" },
                { "std::syncbuf",                                                "<syncstream>" },
                { "std::system",                                                 "<cstdlib>" },
                { "system",                                                      "<cstdlib>" },
                { "std::system_category",                                        "<system_error>" },
                { "std::system_error",                                           "<system_error>" },
                { "std::tan",                                                    "<cmath>" },
                { "tan",                                                         "<cmath>" },
                { "std::tanf",                                                   "<cmath>" },
                { "tanf",                                                        "<cmath>" },
                { "std::tanh",                                                   "<cmath>" },
                { "tanh",                                                        "<cmath>" },
                { "std::tanhf",                                                  "<cmath>" },
                { "tanhf",                                                       "<cmath>" },
                { "std::tanhl",                                                  "<cmath>" },
                { "tanhl",                                                       "<cmath>" },
                { "std::tanl",                                                   "<cmath>" },
                { "tanl",                                                        "<cmath>" },
                { "std::tera",                                                   "<ratio>" },
                { "std::terminate",                                              "<exception>" },
                { "std::terminate_handler",                                      "<exception>" },
                { "std::text_encoding",                                          "<text_encoding>" },
                { "std::tgamma",                                                 "<cmath>" },
                { "tgamma",                                                      "<cmath>" },
                { "std::tgammaf",                                                "<cmath>" },
                { "tgammaf",                                                     "<cmath>" },
                { "std::tgammal",                                                "<cmath>" },
                { "tgammal",                                                     "<cmath>" },
                { "std::thread",                                                 "<thread>" },
                { "std::three_way_comparable",                                   "<compare>" },
                { "std::three_way_comparable_with",                              "<compare>" },
                { "std::throw_with_nested",                                      "<exception>" },
                { "std::tie",                                                    "<tuple>" },
                { "std::time",                                                   "<ctime>" },
                { "time",                                                        "<ctime>" },
                { "std::time_base",                                              "<locale>" },
                { "std::time_get",                                               "<locale>" },
                { "std::time_get_byname",                                        "<locale>" },
                { "std::time_put",                                               "<locale>" },
                { "std::time_put_byname",                                        "<locale>" },
                { "std::time_t",                                                 "<ctime>" },
                { "time_t",                                                      "<ctime>" },
                { "std::timed_mutex",                                            "<mutex>" },
                { "std::timespec",                                               "<ctime>" },
                { "timespec",                                                    "<ctime>" },
                { "std::timespec_get",                                           "<ctime>" },
                { "timespec_get",                                                "<ctime>" },
                { "std::tm",                                                     "<ctime>" },
                { "tm",                                                          "<ctime>" },
                { "std::tmpfile",                                                "<cstdio>" },
                { "tmpfile",                                                     "<cstdio>" },
                { "std::tmpnam",                                                 "<cstdio>" },
                { "tmpnam",                                                      "<cstdio>" },
                { "std::to_address",                                             "<memory>" },
                { "std::to_array",                                               "<array>" },
                { "std::to_chars",                                               "<charconv>" },
                { "std::to_chars_result",                                        "<charconv>" },
                { "std::to_integer",                                             "<cstddef>" },
                { "to_integer",                                                  "<cstddef>" },
                { "std::to_string",                                              "<string>" },
                { "std::to_underlying",                                          "<utility>" },
                { "std::to_wstring",                                             "<string>" },
                { "std::tolower",                                                "<cctype>" },
                { "tolower",                                                     "<cctype>" },
                { "std::totally_ordered",                                        "<concepts>" },
                { "std::totally_ordered_with",                                   "<concepts>" },
                { "std::toupper",                                                "<cctype>" },
                { "toupper",                                                     "<cctype>" },
                { "std::towctrans",                                              "<cwctype>" },
                { "towctrans",                                                   "<cwctype>" },
                { "std::towlower",                                               "<cwctype>" },
                { "towlower",                                                    "<cwctype>" },
                { "std::towupper",                                               "<cwctype>" },
                { "towupper",                                                    "<cwctype>" },
                { "std::transform",                                              "<algorithm>" },
                { "std::transform_exclusive_scan",                               "<numeric>" },
                { "std::transform_inclusive_scan",                               "<numeric>" },
                { "std::transform_reduce",                                       "<numeric>" },
                { "std::true_type",                                              "<type_traits>" },
                { "std::trunc",                                                  "<cmath>" },
                { "trunc",                                                       "<cmath>" },
                { "std::truncf",                                                 "<cmath>" },
                { "truncf",                                                      "<cmath>" },
                { "std::truncl",                                                 "<cmath>" },
                { "truncl",                                                      "<cmath>" },
                { "std::try_lock",                                               "<mutex>" },
                { "std::try_to_lock",                                            "<mutex>" },
                { "std::try_to_lock_t",                                          "<mutex>" },
                { "std::tuple",                                                  "<tuple>" },
                { "std::tuple_cat",                                              "<tuple>" },
                { "std::tuple_element_t",                                        "<tuple>" },
                { "std::tuple_size_v",                                           "<tuple>" },
                { "std::type_identity",                                          "<type_traits>" },
                { "std::type_identity_t",                                        "<type_traits>" },
                { "std::type_index",                                             "<typeindex>" },
                { "std::type_info",                                              "<typeinfo>" },
                { "std::u16streampos",                                           "<iosfwd>" },
                { "std::u16string",                                              "<string>" },
                { "std::u16string_view",                                         "<string_view>" },
                { "std::u32streampos",                                           "<iosfwd>" },
                { "std::u32string",                                              "<string>" },
                { "std::u32string_view",                                         "<string_view>" },
                { "std::u8streampos",                                            "<iosfwd>" },
                { "std::u8string",                                               "<string>" },
                { "std::u8string_view",                                          "<string_view>" },
                { "std::uint16_t",                                               "<cstdint>" },
                { "uint16_t",                                                    "<cstdint>" },
                { "std::uint32_t",                                               "<cstdint>" },
                { "uint32_t",                                                    "<cstdint>" },
                { "std::uint64_t",                                               "<cstdint>" },
                { "uint64_t",                                                    "<cstdint>" },
                { "std::uint8_t",                                                "<cstdint>" },
                { "uint8_t",                                                     "<cstdint>" },
                { "std::uint_fast16_t",                                          "<cstdint>" },
                { "uint_fast16_t",                                               "<cstdint>" },
                { "std::uint_fast32_t",                                          "<cstdint>" },
                { "uint_fast32_t",                                               "<cstdint>" },
                { "std::uint_fast64_t",                                          "<cstdint>" },
                { "uint_fast64_t",                                               "<cstdint>" },
                { "std::uint_fast8_t",                                           "<cstdint>" },
                { "uint_fast8_t",                                                "<cstdint>" },
                { "std::uint_least16_t",                                         "<cstdint>" },
                { "uint_least16_t",                                              "<cstdint>" },
                { "std::uint_least32_t",                                         "<cstdint>" },
                { "uint_least32_t",                                              "<cstdint>" },
                { "std::uint_least64_t",                                         "<cstdint>" },
                { "uint_least64_t",                                              "<cstdint>" },
                { "std::uint_least8_t",                                          "<cstdint>" },
                { "uint_least8_t",                                               "<cstdint>" },
                { "std::uintmax_t",                                              "<cstdint>" },
                { "uintmax_t",                                                   "<cstdint>" },
                { "std::uintptr_t",                                              "<cstdint>" },
                { "uintptr_t",                                                   "<cstdint>" },
                { "std::unary_function",                                         "<functional>" },
                { "std::unary_negate",                                           "<functional>" },
                { "std::uncaught_exception",                                     "<exception>" },
                { "std::uncaught_exceptions",                                    "<exception>" },
                { "std::undeclare_no_pointers",                                  "<memory>" },
                { "std::undeclare_reachable",                                    "<memory>" },
                { "std::underflow_error",                                        "<stdexcept>" },
                { "std::underlying_type",                                        "<type_traits>" },
                { "std::underlying_type_t",                                      "<type_traits>" },
                { "std::unexpect",                                               "<expected>" },
                { "std::unexpect_t",                                             "<expected>" },
                { "std::unexpected",                                             "<expected>" },
                { "std::unexpected_handler",                                     "<exception>" },
                { "std::ungetc",                                                 "<cstdio>" },
                { "ungetc",                                                      "<cstdio>" },
                { "std::ungetwc",                                                "<cwchar>" },
                { "ungetwc",                                                     "<cwchar>" },
                { "std::uniform_int_distribution",                               "<random>" },
                { "std::uniform_random_bit_generator",                           "<random>" },
                { "std::uniform_real_distribution",                              "<random>" },
                { "std::uninitialized_construct_using_allocator",                "<memory>" },
                { "std::uninitialized_copy",                                     "<memory>" },
                { "std::uninitialized_copy_n",                                   "<memory>" },
                { "std::uninitialized_default_construct",                        "<memory>" },
                { "std::uninitialized_default_construct_n",                      "<memory>" },
                { "std::uninitialized_fill",                                     "<memory>" },
                { "std::uninitialized_fill_n",                                   "<memory>" },
                { "std::uninitialized_move",                                     "<memory>" },
                { "std::uninitialized_move_n",                                   "<memory>" },
                { "std::uninitialized_value_construct",                          "<memory>" },
                { "std::uninitialized_value_construct_n",                        "<memory>" },
                { "std::unique",                                                 "<algorithm>" },
                { "std::unique_copy",                                            "<algorithm>" },
                { "std::unique_lock",                                            "<mutex>" },
                { "std::unique_ptr",                                             "<memory>" },
                { "std::unitbuf",                                                "<ios>" },
                { "std::unordered_map",                                          "<unordered_map>" },
                { "std::unordered_multimap",                                     "<unordered_map>" },
                { "std::unordered_multiset",                                     "<unordered_set>" },
                { "std::unordered_set",                                          "<unordered_set>" },
                { "std::unreachable",                                            "<utility>" },
                { "std::unreachable_sentinel",                                   "<iterator>" },
                { "std::unreachable_sentinel_t",                                 "<iterator>" },
                { "std::unsigned_integral",                                      "<concepts>" },
                { "std::upper_bound",                                            "<algorithm>" },
                { "std::uppercase",                                              "<ios>" },
                { "std::use_facet",                                              "<locale>" },
                { "std::uses_allocator",                                         "<memory>" },
                { "std::uses_allocator_construction_args",                       "<memory>" },
                { "std::uses_allocator_v",                                       "<memory>" },
                { "std::va_list",                                                "<cstdarg>" },
                { "va_list",                                                     "<cstdarg>" },
                { "std::valarray",                                               "<valarray>" },
                { "std::variant",                                                "<variant>" },
                { "std::variant_alternative",                                    "<variant>" },
                { "std::variant_alternative_t",                                  "<variant>" },
                { "std::variant_npos",                                           "<variant>" },
                { "std::variant_size",                                           "<variant>" },
                { "std::variant_size_v",                                         "<variant>" },
                { "std::vector",                                                 "<vector>" },
                { "std::vformat",                                                "<format>" },
                { "std::vformat_to",                                             "<format>" },
                { "std::vfprintf",                                               "<cstdio>" },
                { "vfprintf",                                                    "<cstdio>" },
                { "std::vfscanf",                                                "<cstdio>" },
                { "vfscanf",                                                     "<cstdio>" },
                { "std::vfwprintf",                                              "<cwchar>" },
                { "vfwprintf",                                                   "<cwchar>" },
                { "std::vfwscanf",                                               "<cwchar>" },
                { "vfwscanf",                                                    "<cwchar>" },
                { "std::visit",                                                  "<variant>" },
                { "std::visit_format_arg",                                       "<format>" },
                { "std::void_t",                                                 "<type_traits>" },
                { "std::vprint_nonunicode",                                      "<print>" },
                { "std::vprint_nonunicode_buffered",                             "<print>" },
                { "std::vprint_unicode",                                         "<print>" },
                { "std::vprint_unicode_buffered",                                "<print>" },
                { "std::vprintf",                                                "<cstdio>" },
                { "vprintf",                                                     "<cstdio>" },
                { "std::vscanf",                                                 "<cstdio>" },
                { "vscanf",                                                      "<cstdio>" },
                { "std::vsnprintf",                                              "<cstdio>" },
                { "vsnprintf",                                                   "<cstdio>" },
                { "std::vsprintf",                                               "<cstdio>" },
                { "vsprintf",                                                    "<cstdio>" },
                { "std::vsscanf",                                                "<cstdio>" },
                { "vsscanf",                                                     "<cstdio>" },
                { "std::vswprintf",                                              "<cwchar>" },
                { "vswprintf",                                                   "<cwchar>" },
                { "std::vswscanf",                                               "<cwchar>" },
                { "vswscanf",                                                    "<cwchar>" },
                { "std::vwprintf",                                               "<cwchar>" },
                { "vwprintf",                                                    "<cwchar>" },
                { "std::vwscanf",                                                "<cwchar>" },
                { "vwscanf",                                                     "<cwchar>" },
                { "std::wbuffer_convert",                                        "<locale>" },
                { "std::wcerr",                                                  "<iostream>" },
                { "std::wcin",                                                   "<iostream>" },
                { "std::wclog",                                                  "<iostream>" },
                { "std::wcmatch",                                                "<regex>" },
                { "std::wcout",                                                  "<iostream>" },
                { "std::wcregex_iterator",                                       "<regex>" },
                { "std::wcregex_token_iterator",                                 "<regex>" },
                { "std::wcrtomb",                                                "<cwchar>" },
                { "wcrtomb",                                                     "<cwchar>" },
                { "std::wcscat",                                                 "<cwchar>" },
                { "wcscat",                                                      "<cwchar>" },
                { "std::wcschr",                                                 "<cwchar>" },
                { "wcschr",                                                      "<cwchar>" },
                { "std::wcscmp",                                                 "<cwchar>" },
                { "wcscmp",                                                      "<cwchar>" },
                { "std::wcscoll",                                                "<cwchar>" },
                { "wcscoll",                                                     "<cwchar>" },
                { "std::wcscpy",                                                 "<cwchar>" },
                { "wcscpy",                                                      "<cwchar>" },
                { "std::wcscspn",                                                "<cwchar>" },
                { "wcscspn",                                                     "<cwchar>" },
                { "std::wcsftime",                                               "<cwchar>" },
                { "wcsftime",                                                    "<cwchar>" },
                { "std::wcslen",                                                 "<cwchar>" },
                { "wcslen",                                                      "<cwchar>" },
                { "std::wcsncat",                                                "<cwchar>" },
                { "wcsncat",                                                     "<cwchar>" },
                { "std::wcsncmp",                                                "<cwchar>" },
                { "wcsncmp",                                                     "<cwchar>" },
                { "std::wcsncpy",                                                "<cwchar>" },
                { "wcsncpy",                                                     "<cwchar>" },
                { "std::wcspbrk",                                                "<cwchar>" },
                { "wcspbrk",                                                     "<cwchar>" },
                { "std::wcsrchr",                                                "<cwchar>" },
                { "wcsrchr",                                                     "<cwchar>" },
                { "std::wcsrtombs",                                              "<cwchar>" },
                { "wcsrtombs",                                                   "<cwchar>" },
                { "std::wcsspn",                                                 "<cwchar>" },
                { "wcsspn",                                                      "<cwchar>" },
                { "std::wcsstr",                                                 "<cwchar>" },
                { "wcsstr",                                                      "<cwchar>" },
                { "std::wcstod",                                                 "<cwchar>" },
                { "wcstod",                                                      "<cwchar>" },
                { "std::wcstof",                                                 "<cwchar>" },
                { "wcstof",                                                      "<cwchar>" },
                { "std::wcstoimax",                                              "<cinttypes>" },
                { "wcstoimax",                                                   "<cinttypes>" },
                { "std::wcstok",                                                 "<cwchar>" },
                { "wcstok",                                                      "<cwchar>" },
                { "std::wcstol",                                                 "<cwchar>" },
                { "wcstol",                                                      "<cwchar>" },
                { "std::wcstold",                                                "<cwchar>" },
                { "wcstold",                                                     "<cwchar>" },
                { "std::wcstoll",                                                "<cwchar>" },
                { "wcstoll",                                                     "<cwchar>" },
                { "std::wcstombs",                                               "<cstdlib>" },
                { "wcstombs",                                                    "<cstdlib>" },
                { "std::wcstoul",                                                "<cwchar>" },
                { "wcstoul",                                                     "<cwchar>" },
                { "std::wcstoull",                                               "<cwchar>" },
                { "wcstoull",                                                    "<cwchar>" },
                { "std::wcstoumax",                                              "<cinttypes>" },
                { "wcstoumax",                                                   "<cinttypes>" },
                { "std::wcsub_match",                                            "<regex>" },
                { "std::wcsxfrm",                                                "<cwchar>" },
                { "wcsxfrm",                                                     "<cwchar>" },
                { "std::wctob",                                                  "<cwchar>" },
                { "wctob",                                                       "<cwchar>" },
                { "std::wctomb",                                                 "<cstdlib>" },
                { "wctomb",                                                      "<cstdlib>" },
                { "std::wctrans",                                                "<cwctype>" },
                { "wctrans",                                                     "<cwctype>" },
                { "std::wctrans_t",                                              "<cwctype>" },
                { "wctrans_t",                                                   "<cwctype>" },
                { "std::wctype",                                                 "<cwctype>" },
                { "wctype",                                                      "<cwctype>" },
                { "std::wctype_t",                                               "<cwctype>" },
                { "wctype_t",                                                    "<cwctype>" },
                { "std::weak_order",                                             "<compare>" },
                { "std::weak_ordering",                                          "<compare>" },
                { "std::weak_ptr",                                               "<memory>" },
                { "std::weakly_incrementable",                                   "<iterator>" },
                { "std::weibull_distribution",                                   "<random>" },
                { "std::wfilebuf",                                               "<fstream>" },
                { "std::wformat_args",                                           "<format>" },
                { "std::wformat_context",                                        "<format>" },
                { "std::wformat_parse_context",                                  "<format>" },
                { "std::wformat_string",                                         "<format>" },
                { "std::wfstream",                                               "<fstream>" },
                { "std::wifstream",                                              "<fstream>" },
                { "std::wios",                                                   "<ios>" },
                { "std::wiostream",                                              "<istream>" },
                { "std::wispanstream",                                           "<spanstream>" },
                { "std::wistream",                                               "<istream>" },
                { "std::wistringstream",                                         "<sstream>" },
                { "std::wmemchr",                                                "<cwchar>" },
                { "wmemchr",                                                     "<cwchar>" },
                { "std::wmemcmp",                                                "<cwchar>" },
                { "wmemcmp",                                                     "<cwchar>" },
                { "std::wmemcpy",                                                "<cwchar>" },
                { "wmemcpy",                                                     "<cwchar>" },
                { "std::wmemmove",                                               "<cwchar>" },
                { "wmemmove",                                                    "<cwchar>" },
                { "std::wmemset",                                                "<cwchar>" },
                { "wmemset",                                                     "<cwchar>" },
                { "std::wofstream",                                              "<fstream>" },
                { "std::wospanstream",                                           "<spanstream>" },
                { "std::wostream",                                               "<ostream>" },
                { "std::wostringstream",                                         "<sstream>" },
                { "std::wosyncstream",                                           "<syncstream>" },
                { "std::wprintf",                                                "<cwchar>" },
                { "wprintf",                                                     "<cwchar>" },
                { "std::wregex",                                                 "<regex>" },
                { "std::ws",                                                     "<istream>" },
                { "std::wscanf",                                                 "<cwchar>" },
                { "wscanf",                                                      "<cwchar>" },
                { "std::wsmatch",                                                "<regex>" },
                { "std::wspanbuf",                                               "<spanstream>" },
                { "std::wspanstream",                                            "<spanstream>" },
                { "std::wsregex_iterator",                                       "<regex>" },
                { "std::wsregex_token_iterator",                                 "<regex>" },
                { "std::wssub_match",                                            "<regex>" },
                { "std::wstreambuf",                                             "<streambuf>" },
                { "std::wstreampos",                                             "<iosfwd>" },
                { "std::wstring",                                                "<string>" },
                { "std::wstring_convert",                                        "<locale>" },
                { "std::wstring_view",                                           "<string_view>" },
                { "std::wstringbuf",                                             "<sstream>" },
                { "std::wstringstream",                                          "<sstream>" },
                { "std::wsyncbuf",                                               "<syncstream>" },
                { "std::yocto",                                                  "<ratio>" },
                { "std::yotta",                                                  "<ratio>" },
                { "std::zepto",                                                  "<ratio>" },
                { "std::zetta",                                                  "<ratio>" },
                { "std::chrono::April",                                          "<chrono>" },
                { "std::chrono::August",                                         "<chrono>" },
                { "std::chrono::December",                                       "<chrono>" },
                { "std::chrono::February",                                       "<chrono>" },
                { "std::chrono::Friday",                                         "<chrono>" },
                { "std::chrono::January",                                        "<chrono>" },
                { "std::chrono::July",                                           "<chrono>" },
                { "std::chrono::June",                                           "<chrono>" },
                { "std::chrono::March",                                          "<chrono>" },
                { "std::chrono::May",                                            "<chrono>" },
                { "std::chrono::Monday",                                         "<chrono>" },
                { "std::chrono::November",                                       "<chrono>" },
                { "std::chrono::October",                                        "<chrono>" },
                { "std::chrono::Saturday",                                       "<chrono>" },
                { "std::chrono::September",                                      "<chrono>" },
                { "std::chrono::Sunday",                                         "<chrono>" },
                { "std::chrono::Thursday",                                       "<chrono>" },
                { "std::chrono::Tuesday",                                        "<chrono>" },
                { "std::chrono::Wednesday",                                      "<chrono>" },
                { "std::chrono::abs",                                            "<chrono>" },
                { "std::chrono::ambiguous_local_time",                           "<chrono>" },
                { "std::chrono::ceil",                                           "<chrono>" },
                { "std::chrono::choose",                                         "<chrono>" },
                { "std::chrono::clock_cast",                                     "<chrono>" },
                { "std::chrono::clock_time_conversion",                          "<chrono>" },
                { "std::chrono::current_zone",                                   "<chrono>" },
                { "std::chrono::day",                                            "<chrono>" },
                { "std::chrono::duration",                                       "<chrono>" },
                { "std::chrono::duration_cast",                                  "<chrono>" },
                { "std::chrono::duration_values",                                "<chrono>" },
                { "std::chrono::file_clock",                                     "<chrono>" },
                { "std::chrono::file_seconds",                                   "<chrono>" },
                { "std::chrono::file_time",                                      "<chrono>" },
                { "std::chrono::floor",                                          "<chrono>" },
                { "std::chrono::from_stream",                                    "<chrono>" },
                { "std::chrono::get_leap_second_info",                           "<chrono>" },
                { "std::chrono::gps_clock",                                      "<chrono>" },
                { "std::chrono::gps_seconds",                                    "<chrono>" },
                { "std::chrono::gps_time",                                       "<chrono>" },
                { "std::chrono::hh_mm_ss",                                       "<chrono>" },
                { "std::chrono::high_resolution_clock",                          "<chrono>" },
                { "std::chrono::hours",                                          "<chrono>" },
                { "std::chrono::is_am",                                          "<chrono>" },
                { "std::chrono::is_clock",                                       "<chrono>" },
                { "std::chrono::is_clock_v",                                     "<chrono>" },
                { "std::chrono::is_pm",                                          "<chrono>" },
                { "std::chrono::last",                                           "<chrono>" },
                { "std::chrono::last_spec",                                      "<chrono>" },
                { "std::chrono::leap_second",                                    "<chrono>" },
                { "std::chrono::leap_second_info",                               "<chrono>" },
                { "std::chrono::local_info",                                     "<chrono>" },
                { "std::chrono::local_seconds",                                  "<chrono>" },
                { "std::chrono::local_t",                                        "<chrono>" },
                { "std::chrono::local_time",                                     "<chrono>" },
                { "std::chrono::local_time_format",                              "<chrono>" },
                { "std::chrono::locate_zone",                                    "<chrono>" },
                { "std::chrono::make12",                                         "<chrono>" },
                { "std::chrono::make24",                                         "<chrono>" },
                { "std::chrono::microseconds",                                   "<chrono>" },
                { "std::chrono::milliseconds",                                   "<chrono>" },
                { "std::chrono::minutes",                                        "<chrono>" },
                { "std::chrono::month",                                          "<chrono>" },
                { "std::chrono::month_day",                                      "<chrono>" },
                { "std::chrono::month_day_last",                                 "<chrono>" },
                { "std::chrono::month_weekday",                                  "<chrono>" },
                { "std::chrono::month_weekday_last",                             "<chrono>" },
                { "std::chrono::nanoseconds",                                    "<chrono>" },
                { "std::chrono::nonexistent_local_time",                         "<chrono>" },
                { "std::chrono::parse",                                          "<chrono>" },
                { "std::chrono::round",                                          "<chrono>" },
                { "std::chrono::seconds",                                        "<chrono>" },
                { "std::chrono::steady_clock",                                   "<chrono>" },
                { "std::chrono::sys_days",                                       "<chrono>" },
                { "std::chrono::sys_info",                                       "<chrono>" },
                { "std::chrono::sys_seconds",                                    "<chrono>" },
                { "std::chrono::sys_time",                                       "<chrono>" },
                { "std::chrono::system_clock",                                   "<chrono>" },
                { "std::chrono::tai_clock",                                      "<chrono>" },
                { "std::chrono::tai_seconds",                                    "<chrono>" },
                { "std::chrono::tai_time",                                       "<chrono>" },
                { "std::chrono::time_point",                                     "<chrono>" },
                { "std::chrono::time_point_cast",                                "<chrono>" },
                { "std::chrono::time_zone",                                      "<chrono>" },
                { "std::chrono::time_zone_link",                                 "<chrono>" },
                { "std::chrono::treat_as_floating_point",                        "<chrono>" },
                { "std::chrono::treat_as_floating_point_v",                      "<chrono>" },
                { "std::chrono::tzdb",                                           "<chrono>" },
                { "std::chrono::tzdb_list",                                      "<chrono>" },
                { "std::chrono::utc_clock",                                      "<chrono>" },
                { "std::chrono::utc_seconds",                                    "<chrono>" },
                { "std::chrono::utc_time",                                       "<chrono>" },
                { "std::chrono::weekday",                                        "<chrono>" },
                { "std::chrono::weekday_indexed",                                "<chrono>" },
                { "std::chrono::weekday_last",                                   "<chrono>" },
                { "std::chrono::year",                                           "<chrono>" },
                { "std::chrono::year_month",                                     "<chrono>" },
                { "std::chrono::year_month_day",                                 "<chrono>" },
                { "std::chrono::year_month_day_last",                            "<chrono>" },
                { "std::chrono::year_month_weekday",                             "<chrono>" },
                { "std::chrono::year_month_weekday_last",                        "<chrono>" },
                { "std::chrono::zoned_seconds",                                  "<chrono>" },
                { "std::chrono::zoned_time",                                     "<chrono>" },
                { "std::chrono::zoned_traits",                                   "<chrono>" },
                { "std::execution::par",                                         "<execution>" },
                { "std::execution::par_unseq",                                   "<execution>" },
                { "std::execution::parallel_policy",                             "<execution>" },
                { "std::execution::parallel_unsequenced_policy",                 "<execution>" },
                { "std::execution::seq",                                         "<execution>" },
                { "std::execution::sequenced_policy",                            "<execution>" },
                { "std::execution::unseq",                                       "<execution>" },
                { "std::execution::unsequenced_policy",                          "<execution>" },
                { "std::filesystem::absolute",                                   "<filesystem>" },
                { "std::filesystem::begin",                                      "<filesystem>" },
                { "std::filesystem::canonical",                                  "<filesystem>" },
                { "std::filesystem::copy",                                       "<filesystem>" },
                { "std::filesystem::copy_file",                                  "<filesystem>" },
                { "std::filesystem::copy_options",                               "<filesystem>" },
                { "std::filesystem::copy_symlink",                               "<filesystem>" },
                { "std::filesystem::create_directories",                         "<filesystem>" },
                { "std::filesystem::create_directory",                           "<filesystem>" },
                { "std::filesystem::create_directory_symlink",                   "<filesystem>" },
                { "std::filesystem::create_hard_link",                           "<filesystem>" },
                { "std::filesystem::create_symlink",                             "<filesystem>" },
                { "std::filesystem::current_path",                               "<filesystem>" },
                { "std::filesystem::directory_entry",                            "<filesystem>" },
                { "std::filesystem::directory_iterator",                         "<filesystem>" },
                { "std::filesystem::directory_options",                          "<filesystem>" },
                { "std::filesystem::end",                                        "<filesystem>" },
                { "std::filesystem::equivalent",                                 "<filesystem>" },
                { "std::filesystem::exists",                                     "<filesystem>" },
                { "std::filesystem::file_size",                                  "<filesystem>" },
                { "std::filesystem::file_status",                                "<filesystem>" },
                { "std::filesystem::file_time_type",                             "<filesystem>" },
                { "std::filesystem::file_type",                                  "<filesystem>" },
                { "std::filesystem::filesystem_error",                           "<filesystem>" },
                { "std::filesystem::hard_link_count",                            "<filesystem>" },
                { "std::filesystem::hash_value",                                 "<filesystem>" },
                { "std::filesystem::is_block_file",                              "<filesystem>" },
                { "std::filesystem::is_character_file",                          "<filesystem>" },
                { "std::filesystem::is_directory",                               "<filesystem>" },
                { "std::filesystem::is_empty",                                   "<filesystem>" },
                { "std::filesystem::is_fifo",                                    "<filesystem>" },
                { "std::filesystem::is_other",                                   "<filesystem>" },
                { "std::filesystem::is_regular_file",                            "<filesystem>" },
                { "std::filesystem::is_socket",                                  "<filesystem>" },
                { "std::filesystem::is_symlink",                                 "<filesystem>" },
                { "std::filesystem::last_write_time",                            "<filesystem>" },
                { "std::filesystem::path",                                       "<filesystem>" },
                { "std::filesystem::perm_options",                               "<filesystem>" },
                { "std::filesystem::permissions",                                "<filesystem>" },
                { "std::filesystem::perms",                                      "<filesystem>" },
                { "std::filesystem::proximate",                                  "<filesystem>" },
                { "std::filesystem::read_symlink",                               "<filesystem>" },
                { "std::filesystem::recursive_directory_iterator",               "<filesystem>" },
                { "std::filesystem::relative",                                   "<filesystem>" },
                { "std::filesystem::remove",                                     "<filesystem>" },
                { "std::filesystem::remove_all",                                 "<filesystem>" },
                { "std::filesystem::rename",                                     "<filesystem>" },
                { "std::filesystem::resize_file",                                "<filesystem>" },
                { "std::filesystem::space",                                      "<filesystem>" },
                { "std::filesystem::space_info",                                 "<filesystem>" },
                { "std::filesystem::status",                                     "<filesystem>" },
                { "std::filesystem::status_known",                               "<filesystem>" },
                { "std::filesystem::symlink_status",                             "<filesystem>" },
                { "std::filesystem::temp_directory_path",                        "<filesystem>" },
                { "std::filesystem::u8path",                                     "<filesystem>" },
                { "std::filesystem::weakly_canonical",                           "<filesystem>" },
                { "std::numbers::e",                                             "<numbers>" },
                { "std::numbers::e_v",                                           "<numbers>" },
                { "std::numbers::egamma",                                        "<numbers>" },
                { "std::numbers::egamma_v",                                      "<numbers>" },
                { "std::numbers::inv_pi",                                        "<numbers>" },
                { "std::numbers::inv_pi_v",                                      "<numbers>" },
                { "std::numbers::inv_sqrt3",                                     "<numbers>" },
                { "std::numbers::inv_sqrt3_v",                                   "<numbers>" },
                { "std::numbers::inv_sqrtpi",                                    "<numbers>" },
                { "std::numbers::inv_sqrtpi_v",                                  "<numbers>" },
                { "std::numbers::ln10",                                          "<numbers>" },
                { "std::numbers::ln10_v",                                        "<numbers>" },
                { "std::numbers::ln2",                                           "<numbers>" },
                { "std::numbers::ln2_v",                                         "<numbers>" },
                { "std::numbers::log10e",                                        "<numbers>" },
                { "std::numbers::log10e_v",                                      "<numbers>" },
                { "std::numbers::log2e",                                         "<numbers>" },
                { "std::numbers::log2e_v",                                       "<numbers>" },
                { "std::numbers::phi",                                           "<numbers>" },
                { "std::numbers::phi_v",                                         "<numbers>" },
                { "std::numbers::pi",                                            "<numbers>" },
                { "std::numbers::pi_v",                                          "<numbers>" },
                { "std::numbers::sqrt2",                                         "<numbers>" },
                { "std::numbers::sqrt2_v",                                       "<numbers>" },
                { "std::numbers::sqrt3",                                         "<numbers>" },
                { "std::numbers::sqrt3_v",                                       "<numbers>" },
                { "std::pmr::basic_string",                                      "<string>" },
                { "std::pmr::cmatch",                                            "<regex>" },
                { "std::pmr::deque",                                             "<deque>" },
                { "std::pmr::forward_list",                                      "<forward_list>" },
                { "std::pmr::get_default_resource",                              "<memory_resource>" },
                { "std::pmr::list",                                              "<list>" },
                { "std::pmr::map",                                               "<map>" },
                { "std::pmr::match_results",                                     "<regex>" },
                { "std::pmr::memory_resource",                                   "<memory_resource>" },
                { "std::pmr::monotonic_buffer_resource",                         "<memory_resource>" },
                { "std::pmr::multimap",                                          "<map>" },
                { "std::pmr::multiset",                                          "<set>" },
                { "std::pmr::new_delete_resource",                               "<memory_resource>" },
                { "std::pmr::null_memory_resource",                              "<memory_resource>" },
                { "std::pmr::polymorphic_allocator",                             "<memory_resource>" },
                { "std::pmr::pool_options",                                      "<memory_resource>" },
                { "std::pmr::set",                                               "<set>" },
                { "std::pmr::set_default_resource",                              "<memory_resource>" },
                { "std::pmr::smatch",                                            "<regex>" },
                { "std::pmr::stacktrace",                                        "<stacktrace>" },
                { "std::pmr::string",                                            "<string>" },
                { "std::pmr::synchronized_pool_resource",                        "<memory_resource>" },
                { "std::pmr::u16string",                                         "<string>" },
                { "std::pmr::u32string",                                         "<string>" },
                { "std::pmr::u8string",                                          "<string>" },
                { "std::pmr::unordered_map",                                     "<unordered_map>" },
                { "std::pmr::unordered_multimap",                                "<unordered_map>" },
                { "std::pmr::unordered_multiset",                                "<unordered_set>" },
                { "std::pmr::unordered_set",                                     "<unordered_set>" },
                { "std::pmr::unsynchronized_pool_resource",                      "<memory_resource>" },
                { "std::pmr::vector",                                            "<vector>" },
                { "std::pmr::wcmatch",                                           "<regex>" },
                { "std::pmr::wsmatch",                                           "<regex>" },
                { "std::pmr::wstring",                                           "<string>" },
                { "std::ranges::adjacent_find",                                  "<algorithm>" },
                { "std::ranges::adjacent_transform_view",                        "<ranges>" },
                { "std::ranges::adjacent_view",                                  "<ranges>" },
                { "std::ranges::advance",                                        "<iterator>" },
                { "std::ranges::all_of",                                         "<algorithm>" },
                { "std::ranges::any_of",                                         "<algorithm>" },
                { "std::ranges::as_const_view",                                  "<ranges>" },
                { "std::ranges::as_rvalue_view",                                 "<ranges>" },
                { "std::ranges::basic_istream_view",                             "<ranges>" },
                { "std::ranges::bidirectional_range",                            "<ranges>" },
                { "std::ranges::binary_transform_result",                        "<algorithm>" },
                { "std::ranges::borrowed_iterator_t",                            "<ranges>" },
                { "std::ranges::borrowed_range",                                 "<ranges>" },
                { "std::ranges::borrowed_subrange_t",                            "<ranges>" },
                { "std::ranges::cartesian_product_view",                         "<ranges>" },
                { "std::ranges::chunk_by_view",                                  "<ranges>" },
                { "std::ranges::chunk_view",                                     "<ranges>" },
                { "std::ranges::clamp",                                          "<algorithm>" },
                { "std::ranges::common_range",                                   "<ranges>" },
                { "std::ranges::common_view",                                    "<ranges>" },
                { "std::ranges::concat_view",                                    "<ranges>" },
                { "std::ranges::const_iterator_t",                               "<ranges>" },
                { "std::ranges::constant_range",                                 "<ranges>" },
                { "std::ranges::construct_at",                                   "<memory>" },
                { "std::ranges::contains",                                       "<algorithm>" },
                { "std::ranges::contains_subrange",                              "<algorithm>" },
                { "std::ranges::contiguous_range",                               "<ranges>" },
                { "std::ranges::copy",                                           "<algorithm>" },
                { "std::ranges::copy_backward",                                  "<algorithm>" },
                { "std::ranges::copy_backward_result",                           "<algorithm>" },
                { "std::ranges::copy_if",                                        "<algorithm>" },
                { "std::ranges::copy_if_result",                                 "<algorithm>" },
                { "std::ranges::copy_n",                                         "<algorithm>" },
                { "std::ranges::copy_n_result",                                  "<algorithm>" },
                { "std::ranges::copy_result",                                    "<algorithm>" },
                { "std::ranges::count",                                          "<algorithm>" },
                { "std::ranges::count_if",                                       "<algorithm>" },
                { "std::ranges::dangling",                                       "<ranges>" },
                { "std::ranges::destroy",                                        "<memory>" },
                { "std::ranges::destroy_at",                                     "<memory>" },
                { "std::ranges::destroy_n",                                      "<memory>" },
                { "std::ranges::disable_sized_range",                            "<ranges>" },
                { "std::ranges::distance",                                       "<iterator>" },
                { "std::ranges::drop_view",                                      "<ranges>" },
                { "std::ranges::drop_while_view",                                "<ranges>" },
                { "std::ranges::elements_of",                                    "<ranges>" },
                { "std::ranges::elements_view",                                  "<ranges>" },
                { "std::ranges::empty_view",                                     "<ranges>" },
                { "std::ranges::enable_borrowed_range",                          "<ranges>" },
                { "std::ranges::enable_view",                                    "<ranges>" },
                { "std::ranges::ends_with",                                      "<algorithm>" },
                { "std::ranges::enumerate_view",                                 "<ranges>" },
                { "std::ranges::equal",                                          "<algorithm>" },
                { "std::ranges::equal_to",                                       "<functional>" },
                { "std::ranges::fill",                                           "<algorithm>" },
                { "std::ranges::fill_n",                                         "<algorithm>" },
                { "std::ranges::filter_view",                                    "<ranges>" },
                { "std::ranges::find",                                           "<algorithm>" },
                { "std::ranges::find_end",                                       "<algorithm>" },
                { "std::ranges::find_first_of",                                  "<algorithm>" },
                { "std::ranges::find_if",                                        "<algorithm>" },
                { "std::ranges::find_if_not",                                    "<algorithm>" },
                { "std::ranges::find_last",                                      "<algorithm>" },
                { "std::ranges::find_last_if",                                   "<algorithm>" },
                { "std::ranges::find_last_if_not",                               "<algorithm>" },
                { "std::ranges::fold_left",                                      "<algorithm>" },
                { "std::ranges::fold_left_first",                                "<algorithm>" },
                { "std::ranges::fold_left_first_with_iter",                      "<algorithm>" },
                { "std::ranges::fold_left_with_iter",                            "<algorithm>" },
                { "std::ranges::fold_right",                                     "<algorithm>" },
                { "std::ranges::fold_right_last",                                "<algorithm>" },
                { "std::ranges::for_each",                                       "<algorithm>" },
                { "std::ranges::for_each_n",                                     "<algorithm>" },
                { "std::ranges::for_each_n_result",                              "<algorithm>" },
                { "std::ranges::for_each_result",                                "<algorithm>" },
                { "std::ranges::forward_range",                                  "<ranges>" },
                { "std::ranges::generate",                                       "<algorithm>" },
                { "std::ranges::generate_n",                                     "<algorithm>" },
                { "std::ranges::get",                                            "<ranges>" },
                { "std::ranges::greater",                                        "<functional>" },
                { "std::ranges::greater_equal",                                  "<functional>" },
                { "std::ranges::in_found_result",                                "<algorithm>" },
                { "std::ranges::in_fun_result",                                  "<algorithm>" },
                { "std::ranges::in_in_out_result",                               "<algorithm>" },
                { "std::ranges::in_in_result",                                   "<algorithm>" },
                { "std::ranges::in_out_out_result",                              "<algorithm>" },
                { "std::ranges::in_out_result",                                  "<algorithm>" },
                { "std::ranges::in_value_result",                                "<algorithm>" },
                { "std::ranges::includes",                                       "<algorithm>" },
                { "std::ranges::inplace_merge",                                  "<algorithm>" },
                { "std::ranges::input_range",                                    "<ranges>" },
                { "std::ranges::iota",                                           "<numeric>" },
                { "std::ranges::iota_result",                                    "<numeric>" },
                { "std::ranges::iota_view",                                      "<ranges>" },
                { "std::ranges::is_heap",                                        "<algorithm>" },
                { "std::ranges::is_heap_until",                                  "<algorithm>" },
                { "std::ranges::is_partitioned",                                 "<algorithm>" },
                { "std::ranges::is_permutation",                                 "<algorithm>" },
                { "std::ranges::is_sorted",                                      "<algorithm>" },
                { "std::ranges::is_sorted_until",                                "<algorithm>" },
                { "std::ranges::istream_view",                                   "<ranges>" },
                { "std::ranges::iter_move",                                      "<iterator>" },
                { "std::ranges::iter_swap",                                      "<iterator>" },
                { "std::ranges::iterator_t",                                     "<ranges>" },
                { "std::ranges::join_view",                                      "<ranges>" },
                { "std::ranges::join_with_view",                                 "<ranges>" },
                { "std::ranges::keys_view",                                      "<ranges>" },
                { "std::ranges::lazy_split_view",                                "<ranges>" },
                { "std::ranges::less",                                           "<functional>" },
                { "std::ranges::less_equal",                                     "<functional>" },
                { "std::ranges::lexicographical_compare",                        "<algorithm>" },
                { "std::ranges::make_heap",                                      "<algorithm>" },
                { "std::ranges::max",                                            "<algorithm>" },
                { "std::ranges::max_element",                                    "<algorithm>" },
                { "std::ranges::merge",                                          "<algorithm>" },
                { "std::ranges::merge_result",                                   "<algorithm>" },
                { "std::ranges::min",                                            "<algorithm>" },
                { "std::ranges::min_element",                                    "<algorithm>" },
                { "std::ranges::min_max_result",                                 "<algorithm>" },
                { "std::ranges::minmax",                                         "<algorithm>" },
                { "std::ranges::minmax_element",                                 "<algorithm>" },
                { "std::ranges::minmax_element_result",                          "<algorithm>" },
                { "std::ranges::minmax_result",                                  "<algorithm>" },
                { "std::ranges::mismatch",                                       "<algorithm>" },
                { "std::ranges::mismatch_result",                                "<algorithm>" },
                { "std::ranges::move",                                           "<algorithm>" },
                { "std::ranges::move_backward",                                  "<algorithm>" },
                { "std::ranges::move_backward_result",                           "<algorithm>" },
                { "std::ranges::move_result",                                    "<algorithm>" },
                { "std::ranges::next",                                           "<iterator>" },
                { "std::ranges::next_permutation",                               "<algorithm>" },
                { "std::ranges::next_permutation_result",                        "<algorithm>" },
                { "std::ranges::none_of",                                        "<algorithm>" },
                { "std::ranges::not_equal_to",                                   "<functional>" },
                { "std::ranges::nth_element",                                    "<algorithm>" },
                { "std::ranges::out_value_result",                               "<algorithm>" },
                { "std::ranges::output_range",                                   "<ranges>" },
                { "std::ranges::owning_view",                                    "<ranges>" },
                { "std::ranges::partial_sort",                                   "<algorithm>" },
                { "std::ranges::partial_sort_copy",                              "<algorithm>" },
                { "std::ranges::partial_sort_copy_result",                       "<algorithm>" },
                { "std::ranges::partition",                                      "<algorithm>" },
                { "std::ranges::partition_copy",                                 "<algorithm>" },
                { "std::ranges::partition_copy_result",                          "<algorithm>" },
                { "std::ranges::partition_point",                                "<algorithm>" },
                { "std::ranges::pop_heap",                                       "<algorithm>" },
                { "std::ranges::prev",                                           "<iterator>" },
                { "std::ranges::prev_permutation",                               "<algorithm>" },
                { "std::ranges::prev_permutation_result",                        "<algorithm>" },
                { "std::ranges::push_heap",                                      "<algorithm>" },
                { "std::ranges::random_access_range",                            "<ranges>" },
                { "std::ranges::range",                                          "<ranges>" },
                { "std::ranges::range_adaptor_closure",                          "<ranges>" },
                { "std::ranges::range_const_reference_t",                        "<ranges>" },
                { "std::ranges::range_difference_t",                             "<ranges>" },
                { "std::ranges::range_reference_t",                              "<ranges>" },
                { "std::ranges::range_rvalue_reference_t",                       "<ranges>" },
                { "std::ranges::range_size_t",                                   "<ranges>" },
                { "std::ranges::range_value_t",                                  "<ranges>" },
                { "std::ranges::ref_view",                                       "<ranges>" },
                { "std::ranges::remove",                                         "<algorithm>" },
                { "std::ranges::remove_copy",                                    "<algorithm>" },
                { "std::ranges::remove_copy_if",                                 "<algorithm>" },
                { "std::ranges::remove_copy_if_result",                          "<algorithm>" },
                { "std::ranges::remove_copy_result",                             "<algorithm>" },
                { "std::ranges::remove_if",                                      "<algorithm>" },
                { "std::ranges::repeat_view",                                    "<ranges>" },
                { "std::ranges::replace",                                        "<algorithm>" },
                { "std::ranges::replace_copy",                                   "<algorithm>" },
                { "std::ranges::replace_copy_if",                                "<algorithm>" },
                { "std::ranges::replace_copy_if_result",                         "<algorithm>" },
                { "std::ranges::replace_copy_result",                            "<algorithm>" },
                { "std::ranges::replace_if",                                     "<algorithm>" },
                { "std::ranges::reverse",                                        "<algorithm>" },
                { "std::ranges::reverse_copy",                                   "<algorithm>" },
                { "std::ranges::reverse_copy_result",                            "<algorithm>" },
                { "std::ranges::reverse_view",                                   "<ranges>" },
                { "std::ranges::rotate",                                         "<algorithm>" },
                { "std::ranges::rotate_copy",                                    "<algorithm>" },
                { "std::ranges::rotate_copy_result",                             "<algorithm>" },
                { "std::ranges::sample",                                         "<algorithm>" },
                { "std::ranges::search",                                         "<algorithm>" },
                { "std::ranges::search_n",                                       "<algorithm>" },
                { "std::ranges::sentinel_t",                                     "<ranges>" },
                { "std::ranges::set_difference",                                 "<algorithm>" },
                { "std::ranges::set_difference_result",                          "<algorithm>" },
                { "std::ranges::set_intersection",                               "<algorithm>" },
                { "std::ranges::set_intersection_result",                        "<algorithm>" },
                { "std::ranges::set_symmetric_difference",                       "<algorithm>" },
                { "std::ranges::set_symmetric_difference_result",                "<algorithm>" },
                { "std::ranges::set_union",                                      "<algorithm>" },
                { "std::ranges::set_union_result",                               "<algorithm>" },
                { "std::ranges::shift_left",                                     "<algorithm>" },
                { "std::ranges::shift_right",                                    "<algorithm>" },
                { "std::ranges::shuffle",                                        "<algorithm>" },
                { "std::ranges::single_view",                                    "<ranges>" },
                { "std::ranges::sized_range",                                    "<ranges>" },
                { "std::ranges::slide_view",                                     "<ranges>" },
                { "std::ranges::sort",                                           "<algorithm>" },
                { "std::ranges::sort_heap",                                      "<algorithm>" },
                { "std::ranges::split_view",                                     "<ranges>" },
                { "std::ranges::stable_partition",                               "<algorithm>" },
                { "std::ranges::stable_sort",                                    "<algorithm>" },
                { "std::ranges::starts_with",                                    "<algorithm>" },
                { "std::ranges::stride_view",                                    "<ranges>" },
                { "std::ranges::subrange",                                       "<ranges>" },
                { "std::ranges::subrange_kind",                                  "<ranges>" },
                { "std::ranges::swap",                                           "<concepts>" },
                { "std::ranges::swap_ranges",                                    "<algorithm>" },
                { "std::ranges::swap_ranges_result",                             "<algorithm>" },
                { "std::ranges::take_view",                                      "<ranges>" },
                { "std::ranges::take_while_view",                                "<ranges>" },
                { "std::ranges::to",                                             "<ranges>" },
                { "std::ranges::transform",                                      "<algorithm>" },
                { "std::ranges::transform_view",                                 "<ranges>" },
                { "std::ranges::unary_transform_result",                         "<algorithm>" },
                { "std::ranges::uninitialized_copy",                             "<memory>" },
                { "std::ranges::uninitialized_copy_n",                           "<memory>" },
                { "std::ranges::uninitialized_copy_n_result",                    "<memory>" },
                { "std::ranges::uninitialized_copy_result",                      "<memory>" },
                { "std::ranges::uninitialized_default_construct",                "<memory>" },
                { "std::ranges::uninitialized_default_construct_n",              "<memory>" },
                { "std::ranges::uninitialized_fill",                             "<memory>" },
                { "std::ranges::uninitialized_fill_n",                           "<memory>" },
                { "std::ranges::uninitialized_move",                             "<memory>" },
                { "std::ranges::uninitialized_move_n",                           "<memory>" },
                { "std::ranges::uninitialized_move_n_result",                    "<memory>" },
                { "std::ranges::uninitialized_move_result",                      "<memory>" },
                { "std::ranges::uninitialized_value_construct",                  "<memory>" },
                { "std::ranges::uninitialized_value_construct_n",                "<memory>" },
                { "std::ranges::unique",                                         "<algorithm>" },
                { "std::ranges::unique_copy",                                    "<algorithm>" },
                { "std::ranges::unique_copy_result",                             "<algorithm>" },
                { "std::ranges::values_view",                                    "<ranges>" },
                { "std::ranges::view",                                           "<ranges>" },
                { "std::ranges::view_base",                                      "<ranges>" },
                { "std::ranges::view_interface",                                 "<ranges>" },
                { "std::ranges::viewable_range",                                 "<ranges>" },
                { "std::ranges::wistream_view",                                  "<ranges>" },
                { "std::ranges::zip_transform_view",                             "<ranges>" },
                { "std::ranges::zip_view",                                       "<ranges>" },
                { "std::ranges::views::adjacent",                                "<ranges>" },
                { "std::ranges::views::adjacent_transform",                      "<ranges>" },
                { "std::ranges::views::all",                                     "<ranges>" },
                { "std::ranges::views::all_t",                                   "<ranges>" },
                { "std::ranges::views::as_const",                                "<ranges>" },
                { "std::ranges::views::as_rvalue",                               "<ranges>" },
                { "std::ranges::views::cartesian_product",                       "<ranges>" },
                { "std::ranges::views::chunk",                                   "<ranges>" },
                { "std::ranges::views::chunk_by",                                "<ranges>" },
                { "std::ranges::views::common",                                  "<ranges>" },
                { "std::ranges::views::concat",                                  "<ranges>" },
                { "std::ranges::views::counted",                                 "<ranges>" },
                { "std::ranges::views::drop",                                    "<ranges>" },
                { "std::ranges::views::drop_while",                              "<ranges>" },
                { "std::ranges::views::elements",                                "<ranges>" },
                { "std::ranges::views::empty",                                   "<ranges>" },
                { "std::ranges::views::enumerate",                               "<ranges>" },
                { "std::ranges::views::filter",                                  "<ranges>" },
                { "std::ranges::views::iota",                                    "<ranges>" },
                { "std::ranges::views::istream",                                 "<ranges>" },
                { "std::ranges::views::join",                                    "<ranges>" },
                { "std::ranges::views::join_with",                               "<ranges>" },
                { "std::ranges::views::keys",                                    "<ranges>" },
                { "std::ranges::views::lazy_split",                              "<ranges>" },
                { "std::ranges::views::pairwise",                                "<ranges>" },
                { "std::ranges::views::pairwise_transform",                      "<ranges>" },
                { "std::ranges::views::repeat",                                  "<ranges>" },
                { "std::ranges::views::reverse",                                 "<ranges>" },
                { "std::ranges::views::single",                                  "<ranges>" },
                { "std::ranges::views::slide",                                   "<ranges>" },
                { "std::ranges::views::split",                                   "<ranges>" },
                { "std::ranges::views::stride",                                  "<ranges>" },
                { "std::ranges::views::take",                                    "<ranges>" },
                { "std::ranges::views::take_while",                              "<ranges>" },
                { "std::ranges::views::transform",                               "<ranges>" },
                { "std::ranges::views::values",                                  "<ranges>" },
                { "std::ranges::views::zip",                                     "<ranges>" },
                { "std::ranges::views::zip_transform",                           "<ranges>" },
                { "std::regex_constants::ECMAScript",                            "<regex>" },
                { "std::regex_constants::awk",                                   "<regex>" },
                { "std::regex_constants::basic",                                 "<regex>" },
                { "std::regex_constants::collate",                               "<regex>" },
                { "std::regex_constants::egrep",                                 "<regex>" },
                { "std::regex_constants::error_backref",                         "<regex>" },
                { "std::regex_constants::error_badbrace",                        "<regex>" },
                { "std::regex_constants::error_badrepeat",                       "<regex>" },
                { "std::regex_constants::error_brace",                           "<regex>" },
                { "std::regex_constants::error_brack",                           "<regex>" },
                { "std::regex_constants::error_collate",                         "<regex>" },
                { "std::regex_constants::error_complexity",                      "<regex>" },
                { "std::regex_constants::error_ctype",                           "<regex>" },
                { "std::regex_constants::error_escape",                          "<regex>" },
                { "std::regex_constants::error_paren",                           "<regex>" },
                { "std::regex_constants::error_range",                           "<regex>" },
                { "std::regex_constants::error_space",                           "<regex>" },
                { "std::regex_constants::error_stack",                           "<regex>" },
                { "std::regex_constants::error_type",                            "<regex>" },
                { "std::regex_constants::extended",                              "<regex>" },
                { "std::regex_constants::format_default",                        "<regex>" },
                { "std::regex_constants::format_first_only",                     "<regex>" },
                { "std::regex_constants::format_no_copy",                        "<regex>" },
                { "std::regex_constants::format_sed",                            "<regex>" },
                { "std::regex_constants::grep",                                  "<regex>" },
                { "std::regex_constants::icase",                                 "<regex>" },
                { "std::regex_constants::match_any",                             "<regex>" },
                { "std::regex_constants::match_continuous",                      "<regex>" },
                { "std::regex_constants::match_default",                         "<regex>" },
                { "std::regex_constants::match_flag_type",                       "<regex>" },
                { "std::regex_constants::match_not_bol",                         "<regex>" },
                { "std::regex_constants::match_not_bow",                         "<regex>" },
                { "std::regex_constants::match_not_eol",                         "<regex>" },
                { "std::regex_constants::match_not_eow",                         "<regex>" },
                { "std::regex_constants::match_not_null",                        "<regex>" },
                { "std::regex_constants::match_prev_avail",                      "<regex>" },
                { "std::regex_constants::multiline",                             "<regex>" },
                { "std::regex_constants::nosubs",                                "<regex>" },
                { "std::regex_constants::optimize",                              "<regex>" },
                { "std::regex_constants::syntax_option_type",                    "<regex>" },
                { "std::this_thread::get_id",                                    "<thread>" },
                { "std::this_thread::sleep_for",                                 "<thread>" },
                { "std::this_thread::sleep_until",                               "<thread>" },
                { "std::this_thread::yield",                                     "<thread>" },
                { "std::views::adjacent",                                        "<ranges>" },
                { "std::views::adjacent_transform",                              "<ranges>" },
                { "std::views::all",                                             "<ranges>" },
                { "std::views::all_t",                                           "<ranges>" },
                { "std::views::as_const",                                        "<ranges>" },
                { "std::views::as_rvalue",                                       "<ranges>" },
                { "std::views::cartesian_product",                               "<ranges>" },
                { "std::views::chunk",                                           "<ranges>" },
                { "std::views::chunk_by",                                        "<ranges>" },
                { "std::views::common",                                          "<ranges>" },
                { "std::views::concat",                                          "<ranges>" },
                { "std::views::counted",                                         "<ranges>" },
                { "std::views::drop",                                            "<ranges>" },
                { "std::views::drop_while",                                      "<ranges>" },
                { "std::views::elements",                                        "<ranges>" },
                { "std::views::empty",                                           "<ranges>" },
                { "std::views::enumerate",                                       "<ranges>" },
                { "std::views::filter",                                          "<ranges>" },
                { "std::views::iota",                                            "<ranges>" },
                { "std::views::istream",                                         "<ranges>" },
                { "std::views::join",                                            "<ranges>" },
                { "std::views::join_with",                                       "<ranges>" },
                { "std::views::keys",                                            "<ranges>" },
                { "std::views::lazy_split",                                      "<ranges>" },
                { "std::views::pairwise",                                        "<ranges>" },
                { "std::views::pairwise_transform",                              "<ranges>" },
                { "std::views::repeat",                                          "<ranges>" },
                { "std::views::reverse",                                         "<ranges>" },
                { "std::views::single",                                          "<ranges>" },
                { "std::views::slide",                                           "<ranges>" },
                { "std::views::split",                                           "<ranges>" },
                { "std::views::stride",                                          "<ranges>" },
                { "std::views::take",                                            "<ranges>" },
                { "std::views::take_while",                                      "<ranges>" },
                { "std::views::transform",                                       "<ranges>" },
                { "std::views::values",                                          "<ranges>" },
                { "std::views::zip",                                             "<ranges>" },
                { "std::views::zip_transform",                                   "<ranges>" },
                { "std::experimental::filesystem::absolute",                     "<experimental/filesystem>" },
                { "std::experimental::filesystem::canonical",                    "<experimental/filesystem>" },
                { "std::experimental::filesystem::copy",                         "<experimental/filesystem>" },
                { "std::experimental::filesystem::copy_file",                    "<experimental/filesystem>" },
                { "std::experimental::filesystem::copy_options",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::copy_symlink",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::create_directories",           "<experimental/filesystem>" },
                { "std::experimental::filesystem::create_directory",             "<experimental/filesystem>" },
                { "std::experimental::filesystem::create_directory_symlink",     "<experimental/filesystem>" },
                { "std::experimental::filesystem::create_hard_link",             "<experimental/filesystem>" },
                { "std::experimental::filesystem::create_symlink",               "<experimental/filesystem>" },
                { "std::experimental::filesystem::current_path",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::directory_entry",              "<experimental/filesystem>" },
                { "std::experimental::filesystem::directory_iterator",           "<experimental/filesystem>" },
                { "std::experimental::filesystem::directory_options",            "<experimental/filesystem>" },
                { "std::experimental::filesystem::equivalent",                   "<experimental/filesystem>" },
                { "std::experimental::filesystem::exists",                       "<experimental/filesystem>" },
                { "std::experimental::filesystem::file_size",                    "<experimental/filesystem>" },
                { "std::experimental::filesystem::file_status",                  "<experimental/filesystem>" },
                { "std::experimental::filesystem::file_time_type",               "<experimental/filesystem>" },
                { "std::experimental::filesystem::file_type",                    "<experimental/filesystem>" },
                { "std::experimental::filesystem::filesystem_error",             "<experimental/filesystem>" },
                { "std::experimental::filesystem::hard_link_count",              "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_block_file",                "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_character_file",            "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_directory",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_empty",                     "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_fifo",                      "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_other",                     "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_regular_file",              "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_socket",                    "<experimental/filesystem>" },
                { "std::experimental::filesystem::is_symlink",                   "<experimental/filesystem>" },
                { "std::experimental::filesystem::last_write_time",              "<experimental/filesystem>" },
                { "std::experimental::filesystem::path",                         "<experimental/filesystem>" },
                { "std::experimental::filesystem::permissions",                  "<experimental/filesystem>" },
                { "std::experimental::filesystem::perms",                        "<experimental/filesystem>" },
                { "std::experimental::filesystem::read_symlink",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::recursive_directory_iterator", "<experimental/filesystem>" },
                { "std::experimental::filesystem::remove",                       "<experimental/filesystem>" },
                { "std::experimental::filesystem::remove_all",                   "<experimental/filesystem>" },
                { "std::experimental::filesystem::rename",                       "<experimental/filesystem>" },
                { "std::experimental::filesystem::resize_file",                  "<experimental/filesystem>" },
                { "std::experimental::filesystem::space",                        "<experimental/filesystem>" },
                { "std::experimental::filesystem::space_info",                   "<experimental/filesystem>" },
                { "std::experimental::filesystem::status",                       "<experimental/filesystem>" },
                { "std::experimental::filesystem::status_known",                 "<experimental/filesystem>" },
                { "std::experimental::filesystem::symlink_status",               "<experimental/filesystem>" },
                { "std::experimental::filesystem::system_complete",              "<experimental/filesystem>" },
                { "std::experimental::filesystem::temp_directory_path",          "<experimental/filesystem>" },
                { "std::experimental::filesystem::u8path",                       "<experimental/filesystem>" },
        };

        return standardHeaders;
    }

    static std::optional<std::string> getCommandOutput (const std::string& command, const char* workingDirectory)
    {
        auto output { ling::Subprocess::getOutput (command, workingDirectory) };

        if (output.has_value())
        {
            const std::string lineEnds { static_cast<char> (Chars::newline), static_cast<char> (Chars::carriageReturn) };

            output->erase (output->find_last_not_of (lineEnds) + 1);
        }

        return output;
    }

    static std::string getQuoted (const std::string& text)
    {
        const std::string quote (quoteLength, static_cast<char> (Chars::doubleQuote));

        return quote + text + quote;
    }

    static std::string getVersionInstallDirectory (const std::string& versionText)
    {
        const std::string_view prefix { ToolchainWord::installDirectoryPrefix };
        const auto prefixStart { versionText.find (prefix) };
        std::string installDirectory;

        if (prefixStart != std::string::npos)
        {
            const auto start { versionText.find_first_not_of (static_cast<char> (Chars::space), prefixStart + prefix.size()) };

            if (start != std::string::npos)
            {
                const std::string lineEnds { static_cast<char> (Chars::newline), static_cast<char> (Chars::carriageReturn) };
                const auto end { versionText.find_first_of (lineEnds, start) };

                installDirectory = versionText.substr (start, end - start);
            }
        }

        return installDirectory;
    }

    static std::string getDriver (const std::string& installDirectory, std::string_view argument)
    {
        const std::string name (std::filesystem::path (argument).filename().string());

        if (getDrivers().contains (name))
        {
            return (std::filesystem::path (installDirectory) / static_cast<const char*> (getDrivers().getAddress (name))).string();
        }

        return std::string (argument);
    }

    static std::string getOutputPath (const char* const* arguments, int argumentCount, const char* directory)
    {
        const std::string_view emitFlag { ToolchainWord::precompiledEmitFlag };
        const std::string_view outputFlag { ToolchainWord::outputFlag };
        const bool isPrecompiled { std::any_of (arguments, arguments + argumentCount, [emitFlag] (const char* argument) { return emitFlag.compare (argument) == 0; }) };
        const auto output { std::find_if (arguments, arguments + argumentCount, [outputFlag] (const char* argument) { return outputFlag.compare (argument) == 0; }) };

        if (isPrecompiled and output != arguments + argumentCount and output + 1 != arguments + argumentCount)
            return (std::filesystem::path (directory) / *(output + 1)).string();

        return {};
    }

    static ling::Texts getArguments (const char* const* arguments, int argumentCount, const char* directory)
    {
        const bool isClangCl { std::filesystem::path (arguments[0]).filename().string().compare (0, std::string_view (ToolchainWord::clangClDriver).size(), ToolchainWord::clangClDriver) == 0 };
        const std::string prefix { isClangCl ? ToolchainWord::clangDriverPrefix : "" };
        ling::Texts argumentTexts;

        argumentTexts.add (arguments[0]);
        argumentTexts.add (prefix + ToolchainWord::workingDirectoryFlag);
        argumentTexts.add (prefix + directory);

        getArgumentAdditions().applyToEntries ([&argumentTexts, &prefix] (std::string_view key, unsigned long long)
        {
            argumentTexts.add (prefix + std::string (key));
        });

        for (int position { 1 }; position < argumentCount; ++position)
        {
            const std::string_view argument { arguments[position] };

            if (getArgumentRemovals().contains (argument))
                position += static_cast<int> (getArgumentRemovals().at (argument));
            else
            {
                bool isRemoved { false };

                getArgumentPrefixRemovals().applyToEntries ([&argument, &isRemoved] (std::string_view key, unsigned long long)
                {
                    if (argument.size() >= key.size() and argument.compare (0, key.size(), key) == 0)
                        isRemoved = true;
                });

                if (not isRemoved)
                    argumentTexts.add (argument);
            }
        }

        return argumentTexts;
    }

    static std::string_view getFlagValue (const char* const* begin, const char* const* end, std::string_view flag)
    {
        const auto flagPosition { std::find_if (begin, end, [flag] (std::string_view argument) { return argument.compare (flag) == 0; }) };

        if (flagPosition != end and std::next (flagPosition) != end)
            return *std::next (flagPosition);

        return {};
    }

    static std::string_view getFieldValue (std::string_view declaration, const char* field)
    {
        const std::string_view fieldName { field };
        const auto fieldStart { declaration.find (fieldName) };
        const auto valueStart { fieldStart != std::string_view::npos ? fieldStart + fieldName.size() : declaration.size() };
        const auto valueEnd { std::min (declaration.find (static_cast<char> (Chars::newline), valueStart), declaration.size()) };
        const std::string_view line { declaration.substr (valueStart, valueEnd - valueStart) };
        const std::string blanks { static_cast<char> (Chars::space), static_cast<char> (Chars::tab), static_cast<char> (Chars::carriageReturn) };
        const auto first { line.find_first_not_of (blanks) };
        const auto last { line.find_last_not_of (blanks) };

        return first != std::string_view::npos ? line.substr (first, last - first + 1) : std::string_view {};
    }

    static int getFlagPosition (const ling::Texts& texts, const ling::WordLists& unitArguments, int unit, std::string_view flag)
    {
        const auto key { static_cast<unsigned long long> (unit) };

        for (int position { 0 }; position + 1 < unitArguments.getSize (key); ++position)
            if (texts.get (static_cast<int> (unitArguments.at (key, position))).compare (flag) == 0) return position + 1;

        return invalidPosition;
    }

    static int getPrefixPosition (const ling::Texts& texts, const ling::WordLists& unitArguments, int unit, std::string_view prefix)
    {
        const auto key { static_cast<unsigned long long> (unit) };

        for (int position { 0 }; position < unitArguments.getSize (key); ++position)
        {
            const auto argument { texts.get (static_cast<int> (unitArguments.at (key, position))) };

            if (argument.size() > prefix.size() and argument.compare (0, prefix.size(), prefix) == 0) return position;
        }

        return invalidPosition;
    }

    static void applyToRows (const char* const* arguments, const int* argumentCounts, int rowCount, const std::function<void (const char* const* row, int argumentCount)>& function)
    {
        int offset { 0 };

        for (int rowIndex { 0 }; rowIndex < rowCount; ++rowIndex)
        {
            function (arguments + offset, argumentCounts[rowIndex]);
            offset += argumentCounts[rowIndex];
        }
    }

    static std::string getManifestDriver (const std::string& compilerManifest)
    {
        const std::string content { ling::File (compilerManifest.c_str()).loadFileAsString() };
        const auto commandPosition { content.find (ToolchainWord::commandKey) };
        const auto keyPosition { commandPosition != std::string::npos ? commandPosition : content.find (ToolchainWord::argumentsKey) };
        std::string driver;

        if (keyPosition != std::string::npos)
        {
            const auto colon { content.find (static_cast<char> (Chars::colon), keyPosition) };
            const auto quote { colon != std::string::npos ? content.find (static_cast<char> (Chars::doubleQuote), colon + 1) : std::string::npos };

            if (quote != std::string::npos)
            {
                std::string value;

                for (std::size_t index { quote + 1 }; index < content.size(); ++index)
                {
                    const char character { content.at (index) };

                    if (character == static_cast<char> (Chars::backslash) and index + 1 < content.size())
                        value.push_back (content.at (++index));
                    else if (character == static_cast<char> (Chars::doubleQuote))
                        break;
                    else
                        value.push_back (character);
                }

                if (not value.empty())
                {
                    if (commandPosition == std::string::npos)
                        driver = value;
                    else if (value.at (0) == static_cast<char> (Chars::doubleQuote))
                    {
                        const auto end { value.find (static_cast<char> (Chars::doubleQuote), 1) };

                        driver = end != std::string::npos ? value.substr (1, end - 1) : std::string {};
                    }
                    else
                    {
                        const auto end { value.find (static_cast<char> (Chars::space)) };

                        driver = value.substr (0, end);
                    }
                }
            }
        }

        return driver;
    }

    static std::string findInstallDirectoryOnPath (std::string_view driverName)
    {
        const char* pathValue { std::getenv (ToolchainWord::pathVariable) };

        if (pathValue != nullptr and not driverName.empty() and getLibraryPaths().contains (currentPlatform))
        {
            const char delimiter { static_cast<char> (currentPlatform == platformWindows ? Chars::semicolon : Chars::colon) };
            const char* const libraryRelativePath { static_cast<const char*> (getLibraryPaths().getAddress (currentPlatform)) };
            const bool needsExtension { currentPlatform == platformWindows and std::filesystem::path (driverName).extension().empty() };
            std::string_view remaining { pathValue };

            while (not remaining.empty())
            {
                const auto separator { remaining.find (delimiter) };
                const auto segment { separator == std::string_view::npos ? remaining : remaining.substr (0, separator) };
                remaining = separator == std::string_view::npos ? std::string_view {} : remaining.substr (separator + 1);

                if (not segment.empty())
                {
                    const std::filesystem::path folder { segment };
                    std::error_code errorCode;
                    const bool hasDriver { std::filesystem::exists (folder / driverName, errorCode)
                                           or (needsExtension and std::filesystem::exists (folder / (std::string (driverName) + ToolchainWord::executableExtension), errorCode)) };

                    if (hasDriver and std::filesystem::exists (folder / libraryRelativePath, errorCode))
                        return folder.string();
                }
            }
        }

        return {};
    }

    static std::string getInstallDirectory (const char* const* arguments, const int* argumentCounts, int rowCount, const char* directory)
    {
        std::string driver;

        applyToRows (arguments, argumentCounts, rowCount, [directory, &driver] (const char* const* row, int argumentCount)
        {
            if (driver.empty() and argumentCount > 0 and row[0] != nullptr and std::string_view (row[0]).compare (ToolchainWord::compilerManifestCommand) == 0)
            {
                const auto buildFlag { getFlagValue (row + 1, row + argumentCount, ToolchainWord::flagBuildDirectory) };

                if (not buildFlag.empty())
                {
                    const auto buildDirectory { getNormalPath ((std::filesystem::path (directory) / std::string (buildFlag)).string()) };
                    const auto compilerManifest { getNormalPath ((std::filesystem::path (buildDirectory) / ToolchainWord::compilerManifest).string()) };
                    std::error_code errorCode;

                    if (std::filesystem::exists (compilerManifest, errorCode))
                        driver = getManifestDriver (compilerManifest);
                }
            }
        });

        if (not driver.empty())
        {
            const auto driverParent { std::filesystem::path (driver).parent_path() };
            std::error_code errorCode;

            if (not driverParent.empty() and getLibraryPaths().contains (currentPlatform) and std::filesystem::exists (driverParent / static_cast<const char*> (getLibraryPaths().getAddress (currentPlatform)), errorCode))
                return driverParent.string();

            if (driverParent.empty())
                if (const auto pathInstallDirectory { findInstallDirectoryOnPath (driver) }; not pathInstallDirectory.empty())
                    return pathInstallDirectory;

            return getVersionInstallDirectory (getCommandOutput (getQuoted (driver) + static_cast<char> (Chars::space) + ToolchainWord::versionFlag, directory).value_or (std::string {}));
        }

        const std::string_view defaultDriver { static_cast<const char*> (getDatabaseDrivers().getAddress (currentPlatform)) };

        if (const auto pathInstallDirectory { findInstallDirectoryOnPath (defaultDriver) }; not pathInstallDirectory.empty())
            return pathInstallDirectory;

        static const std::string defaultInstallDirectory { getVersionInstallDirectory (getCommandOutput (std::string (defaultDriver) + static_cast<char> (Chars::space) + ToolchainWord::versionFlag, directory).value_or (std::string {})) };
        return defaultInstallDirectory;
    }

    static void setArchitecture (const ling::Texts& texts, ling::WordLists& unitArguments, int unit)
    {
    #if defined (__aarch64__) or defined (_M_ARM64)
        const std::string_view hostArchitecture { ToolchainWord::architectureArm64 };
    #else
        const std::string_view hostArchitecture { ToolchainWord::architectureX64 };
    #endif
        const std::string_view prefix { ToolchainWord::architecturePrefix };
        const auto key { static_cast<unsigned long long> (unit) };

        for (int position { 0 }; position < unitArguments.getSize (key);)
        {
            const auto argument { texts.get (static_cast<int> (unitArguments.at (key, position))) };
            const bool isLast { position + 1 == unitArguments.getSize (key) };
            const bool isFlag { argument.compare (ToolchainWord::architectureFlag) == 0 };
            const bool isPrefixed { argument.compare (0, prefix.size(), prefix) == 0 };
            const std::string_view architecture { isPrefixed ? argument.substr (prefix.size()) : isFlag and not isLast ? texts.get (static_cast<int> (unitArguments.at (key, position + 1))) : std::string_view {} };
            const bool isHost { architecture.compare (hostArchitecture) == 0 };
            const int width { isLast ? 1 : 2 };
            const int count { isPrefixed ? (isHost ? 1 : width) : (isFlag and not isHost ? width : 0) };

            if (count > 0)
                unitArguments.removeRange (key, position, count);
            else
                ++position;
        }
    }

    static void setPrecompiledHeader (ling::Texts& texts, ling::WordLists& unitArguments, int unit, const std::string& directory)
    {
        const auto key { static_cast<unsigned long long> (unit) };
        const std::string_view includeFlag { ToolchainWord::includeFlag };

        for (int position { 0 }; position < unitArguments.getSize (key); ++position)
        {
            const auto argument { texts.get (static_cast<int> (unitArguments.at (key, position))) };

            if (argument.size() > includeFlag.size() and argument.compare (0, includeFlag.size(), includeFlag) == 0)
            {
                const std::string header { argument.substr (includeFlag.size()) };
                const std::string precompiledHeader { (std::filesystem::path (directory) / (header + ToolchainWord::precompiledSuffix)).string() };

                if (std::filesystem::exists (precompiledHeader))
                {
                    int insertPosition { position };

                    unitArguments.removeRange (key, position, 1);

                    for (const std::string_view text : { std::string_view (ToolchainWord::frontendFlag), std::string_view (ToolchainWord::precompiledIncludeFlag), std::string_view (ToolchainWord::frontendFlag), std::string_view (precompiledHeader), std::string_view (ToolchainWord::frontendFlag), includeFlag, std::string_view (ToolchainWord::frontendFlag), std::string_view (header) })
                        unitArguments.insert (key, insertPosition++, static_cast<unsigned long long> (texts.add (text)));
                }

                return;
            }
        }
    }

    static void setToolchain (ling::Texts& texts, ling::WordLists& unitArguments, int unit, const std::string& installDirectory, const std::string& sdkPath)
    {
        const auto key { static_cast<unsigned long long> (unit) };

        unitArguments.set (key, 0, static_cast<unsigned long long> (texts.add (getDriver (installDirectory, texts.get (static_cast<int> (unitArguments.at (key, 0)))))));

        if (not sdkPath.empty())
        {
            unitArguments.add (key, static_cast<unsigned long long> (texts.add (static_cast<const char*> (getSdkFlags().getAddress (currentPlatform)))));
            unitArguments.add (key, static_cast<unsigned long long> (texts.add (sdkPath)));
        }
    }

    static bool isIgnoredUnit (std::string_view path, const ling::Texts& ignoredUnits)
    {
        bool isIgnored { false };

        for (int index { 0 }; index < ignoredUnits.size() and not isIgnored; ++index)
            if (path.find (ignoredUnits.get (index)) != std::string_view::npos)
                isIgnored = true;

        return isIgnored;
    }

    static void addUnitCommand (ling::Texts& texts, ling::Words& unitRows, ling::WordLists& unitArguments, ling::TextMap& paths, const LibClang& libclang, const std::string& installDirectory, const std::string& sdkPath, const ling::Texts& ignoredUnits, void* compileCommand, const LanguageCallbacks& callbacks)
    {
        const auto unitDirectory { getText (libclang, libclang.getCompileCommandDirectory (compileCommand)) };
        const auto path { getNormalPath ((std::filesystem::path (unitDirectory) / getText (libclang, libclang.getCompileCommandFilename (compileCommand))).string()) };

        if (not isIgnoredUnit (path, ignoredUnits))
        {
            if (std::filesystem::exists (path))
            {
                if (not paths.contains (path))
                {
                    const auto unit { unitRows.size() / unitStride };
                    const auto directoryText { texts.add (unitDirectory) };

                    for (unsigned argumentIndex { 0 }; argumentIndex < libclang.getCompileCommandNumArgs (compileCommand); ++argumentIndex)
                        unitArguments.add (static_cast<unsigned long long> (unit), static_cast<unsigned long long> (texts.add (getText (libclang, libclang.getCompileCommandArg (compileCommand, argumentIndex)))));

                    setArchitecture (texts, unitArguments, unit);
                    setPrecompiledHeader (texts, unitArguments, unit, unitDirectory);
                    setToolchain (texts, unitArguments, unit, installDirectory, sdkPath);

                    const auto outputPosition { getFlagPosition (texts, unitArguments, unit, ToolchainWord::outputFlag) };
                    const auto prefixPosition { outputPosition == invalidPosition ? getPrefixPosition (texts, unitArguments, unit, ToolchainWord::outputPrefix) : invalidPosition };
                    const std::string_view outputValue { outputPosition != invalidPosition ? texts.get (static_cast<int> (unitArguments.at (static_cast<unsigned long long> (unit), outputPosition))) : prefixPosition != invalidPosition ? texts.get (static_cast<int> (unitArguments.at (static_cast<unsigned long long> (unit), prefixPosition))).substr (std::string_view (ToolchainWord::outputPrefix).size()) : std::string_view {} };
                    const auto outputText { not outputValue.empty() ? texts.add (getNormalPath ((std::filesystem::path (unitDirectory) / std::string (outputValue)).string())) : invalidPosition };

                    paths.add (path, static_cast<unsigned long long> (unit));
                    unitRows.add (ling::HalfWords::pack (texts.add (path), directoryText));
                    unitRows.add (ling::HalfWords::pack (outputText, 0));
                }
            }
            else
                callbacks.addMessage (callbacks.context, (path + ToolchainWord::messageSeparator + ToolchainWord::unitNotFound).c_str());
        }
    }

    static void addUnitCommands (ling::Texts& texts, ling::Words& unitRows, ling::WordLists& unitArguments, ling::TextMap& paths, const LibClang& libclang, const std::string& installDirectory, const std::string& sdkPath, const ling::Texts& ignoredUnits, const char* const* row, int argumentCount, const char* directory, const LanguageCallbacks& callbacks)
    {
        if (std::string_view (row[0]).compare (ToolchainWord::compilerManifestCommand) == 0 and not getFlagValue (row + 1, row + argumentCount, ToolchainWord::flagBuildDirectory).empty())
        {
            const auto buildDirectory { getNormalPath ((std::filesystem::path (directory) / std::string (getFlagValue (row + 1, row + argumentCount, ToolchainWord::flagBuildDirectory))).string()) };
            const auto compilerManifest { getNormalPath ((std::filesystem::path (buildDirectory) / ToolchainWord::compilerManifest).string()) };

            callbacks.addBuildFile (callbacks.context, compilerManifest.c_str());

            if (std::filesystem::exists (compilerManifest))
            {
                int errorCode { 0 };
                const std::unique_ptr<void, decltype (LibClang::disposeCompilationDatabase)> database { libclang.createCompilationDatabase (buildDirectory.c_str(), &errorCode), libclang.disposeCompilationDatabase };

                if (database != nullptr)
                {
                    const std::unique_ptr<void, decltype (LibClang::disposeCompileCommands)> compileCommands { libclang.getAllCompileCommands (database.get()), libclang.disposeCompileCommands };

                    for (unsigned commandIndex { 0 }; commandIndex < libclang.getCompileCommandsSize (compileCommands.get()); ++commandIndex)
                        addUnitCommand (texts, unitRows, unitArguments, paths, libclang, installDirectory, sdkPath, ignoredUnits, libclang.getCompileCommand (compileCommands.get(), commandIndex), callbacks);
                }
                else
                    callbacks.addMessage (callbacks.context, (compilerManifest + ToolchainWord::messageSeparator + ToolchainWord::compilerManifestInvalid).c_str());
            }
            else
                callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestNotFound);
        }
    }

    static void addOutputs (const ling::Texts& texts, const ling::Words& unitRows, ling::TextMap& outputs)
    {
        for (int unit { 0 }; unit < unitRows.size() / unitStride; ++unit)
        {
            const auto outputText { ling::HalfWords::unpackFirst (unitRows.at (unit * unitStride + 1)) };

            if (outputText != invalidPosition)
                outputs.add (texts.get (outputText), static_cast<unsigned long long> (unit));
        }
    }

    static std::string getCachePath (const std::string& cacheDirectory, const std::string& output)
    {
        const auto extension { std::filesystem::path (output).extension().string() };

        return (std::filesystem::path (cacheDirectory) / (std::to_string (ling::Wyhash::hashBytes (output.data(), output.size())) + extension)).string();
    }

    static void setCachePath (ling::Texts& texts, ling::Words& unitRows, ling::WordLists& unitArguments, int producer, const std::string& cachePath)
    {
        const auto cacheText { texts.add (cachePath) };
        const auto outputPosition { getFlagPosition (texts, unitArguments, producer, ToolchainWord::outputFlag) };

        unitRows.set (producer * unitStride + 1, ling::HalfWords::pack (cacheText, 0));

        if (outputPosition != invalidPosition)
            unitArguments.set (static_cast<unsigned long long> (producer), outputPosition, static_cast<unsigned long long> (cacheText));
        else
        {
            const auto prefixPosition { getPrefixPosition (texts, unitArguments, producer, ToolchainWord::outputPrefix) };

            assert (prefixPosition != invalidPosition);
            unitArguments.set (static_cast<unsigned long long> (producer), prefixPosition, static_cast<unsigned long long> (texts.add (std::string (ToolchainWord::outputPrefix) + cachePath)));
        }
    }

    static void addPrerequisites (ling::Texts& texts, ling::Words& unitRows, ling::WordLists& unitArguments, const ling::TextMap& outputs, const char* cacheDirectory, ling::WordLists& prerequisites)
    {
        outputs.applyToEntries ([&texts, &unitRows, &unitArguments, cacheDirectory] (std::string_view output, unsigned long long producer)
        {
            const int producerUnit { static_cast<int> (producer) };

            if (getFlagPosition (texts, unitArguments, producerUnit, ToolchainWord::precompiledEmitFlag) != invalidPosition)
            {
                setCachePath (texts, unitRows, unitArguments, producerUnit, getCachePath (cacheDirectory, std::string { output }));
            }
            else
            {
                unitRows.set (producerUnit * unitStride + 1, ling::HalfWords::pack (invalidPosition, 0));
                const auto outputPosition { getFlagPosition (texts, unitArguments, producerUnit, ToolchainWord::outputFlag) };
                const auto prefixPosition { outputPosition == invalidPosition ? getPrefixPosition (texts, unitArguments, producerUnit, ToolchainWord::outputPrefix) : invalidPosition };

                if (outputPosition != invalidPosition)
                    unitArguments.removeRange (producer, outputPosition - 1, 2);
                else if (prefixPosition != invalidPosition)
                    unitArguments.removeRange (producer, prefixPosition, 1);
            }
        });

        for (int unit { 0 }; unit < unitRows.size() / unitStride; ++unit)
        {
            const auto key { static_cast<unsigned long long> (unit) };
            const std::string unitDirectory { texts.get (ling::HalfWords::unpackSecond (unitRows.at (unit * unitStride))) };

            for (int position { 0 }; position < unitArguments.getSize (key); ++position)
            {
                const auto argumentPath { getNormalPath ((std::filesystem::path (unitDirectory) / std::string (texts.get (static_cast<int> (unitArguments.at (key, position))))).string()) };

                if (outputs.contains (argumentPath) and static_cast<int> (outputs.at (argumentPath)) != unit)
                {
                    prerequisites.add (key, outputs.at (argumentPath));
                    unitArguments.set (key, position, static_cast<unsigned long long> (texts.add (getCachePath (cacheDirectory, argumentPath))));
                }
            }
        }
    }

    static std::size_t addRecord (ling::Texts& texts, ling::WordLists& dependencies, const std::string& record, std::size_t position, const std::string& buildDirectory, const ling::TextMap& outputs)
    {
        const auto headEnd { std::min (record.find (static_cast<char> (Chars::newline), position), record.size()) };
        std::string head { record.substr (position, headEnd - position) };

        if (not head.empty() and head.back() == static_cast<char> (Chars::carriageReturn))
            head.pop_back();

        const auto outputEnd { head.find (ToolchainWord::dependencyHead) };
        const auto unitOutput { outputEnd != std::string::npos ? getNormalPath ((std::filesystem::path (buildDirectory) / head.substr (0, outputEnd)).string()) : std::string {} };
        const bool isUnit { outputEnd != std::string::npos and outputs.contains (unitOutput) };
        auto lineStart { headEnd + 1 };

        while (lineStart < record.size() and record.at (lineStart) == static_cast<char> (Chars::space))
        {
            const auto lineEnd { std::min (record.find (static_cast<char> (Chars::newline), lineStart), record.size()) };
            std::string line { record.substr (lineStart, lineEnd - lineStart) };

            if (not line.empty() and line.back() == static_cast<char> (Chars::carriageReturn))
                line.pop_back();

            const auto pathStart { line.find_first_not_of (static_cast<char> (Chars::space)) };

            if (isUnit)
                dependencies.add (outputs.at (unitOutput), static_cast<unsigned long long> (texts.add (getNormalPath ((std::filesystem::path (buildDirectory) / line.substr (pathStart)).string()))));

            lineStart = lineEnd + 1;
        }

        return lineStart;
    }

    static void addDependencies (const char* const* row, int argumentCount, const char* directory, ling::Texts& texts, const ling::Words& unitRows, const ling::TextMap& outputs, ling::WordLists& dependencies, const LanguageCallbacks& callbacks)
    {
        const auto buildDirectory { getNormalPath ((std::filesystem::path (directory) / std::string (getFlagValue (row + 1, row + argumentCount, ToolchainWord::flagDependencyDirectory))).string()) };

        callbacks.addBuildFile (callbacks.context, getNormalPath ((std::filesystem::path (buildDirectory) / ToolchainWord::dependencyRecord).string()).c_str());

        if (unitRows.size() > 0)
        {
            std::string commandLine { getQuoted (row[0]) };

            for (int position { 1 }; position < argumentCount; ++position)
                commandLine += static_cast<char> (Chars::space) + getQuoted (std::string_view (row[position - 1]).compare (ToolchainWord::flagDependencyDirectory) == 0 ? buildDirectory : std::string (row[position]));

            commandLine += static_cast<char> (Chars::space) + std::string (ToolchainWord::dependencyFlag);

            if (const auto output { getCommandOutput (commandLine, directory) }; output.has_value())
            {
                for (std::size_t position { 0 }; position < output->size();)
                    position = addRecord (texts, dependencies, *output, position, buildDirectory, outputs);

                for (int unit { 0 }; unit < unitRows.size() / unitStride; ++unit)
                    if (not dependencies.contains (static_cast<unsigned long long> (unit)))
                        callbacks.addMessage (callbacks.context, (std::string (texts.get (ling::HalfWords::unpackFirst (unitRows.at (unit * unitStride)))) + ToolchainWord::messageSeparator + ToolchainWord::dependenciesNotFound).c_str());
            }
            else
            {
                callbacks.addMessage (callbacks.context, ToolchainWord::compilerManifestNotFound);
            }
        }
    }

    static void addUnitRows (const ling::Texts& texts, const ling::Words& unitRows, const ling::WordLists& unitArguments, const ling::WordLists& dependencies, const ling::WordLists& prerequisites, const LanguageCallbacks& callbacks)
    {
        ling::WordLists consumers;

        for (int unit { 0 }; unit < unitRows.size() / unitStride; ++unit)
        {
            const auto key { static_cast<unsigned long long> (unit) };

            for (int position { 0 }; position < prerequisites.getSize (key); ++position)
                consumers.add (prerequisites.at (key, position), key);
        }

        for (int unit { 0 }; unit < unitRows.size() / unitStride; ++unit)
        {
            const auto key { static_cast<unsigned long long> (unit) };
            const auto row { unitRows.at (unit * unitStride) };
            const auto outputText { ling::HalfWords::unpackFirst (unitRows.at (unit * unitStride + 1)) };
            ling::Pointers commandLine;
            ling::Pointers unitDependencies;
            ling::Pointers unitPrerequisites;

            for (int position { 0 }; position < unitArguments.getSize (key); ++position)
                commandLine.add (texts.getPointer (static_cast<int> (unitArguments.at (key, position))));

            for (int position { 0 }; position < dependencies.getSize (key); ++position)
                unitDependencies.add (texts.getPointer (static_cast<int> (dependencies.at (key, position))));

            for (int position { 0 }; position < prerequisites.getSize (key); ++position)
                unitPrerequisites.add (texts.getPointer (ling::HalfWords::unpackFirst (unitRows.at (static_cast<int> (prerequisites.at (key, position)) * unitStride))));

            if (getFlagPosition (texts, unitArguments, unit, ToolchainWord::precompiledEmitFlag) == invalidPosition or consumers.contains (key))
                callbacks.addUnit (callbacks.context, texts.getPointer (ling::HalfWords::unpackFirst (row)), texts.getPointer (ling::HalfWords::unpackSecond (row)), outputText != invalidPosition ? texts.getPointer (outputText) : "", commandLine.begin(), commandLine.size(), unitDependencies.begin(), unitDependencies.size(), unitPrerequisites.begin(), unitPrerequisites.size());
        }
    }

    static std::string_view getTextBetween (std::string_view text, std::string_view beginMarker, std::string_view endMarker)
    {
        const auto begin { text.find (beginMarker) };
        const auto end { text.find (endMarker, begin) };

        return begin != std::string_view::npos and end != std::string_view::npos ? text.substr (begin + beginMarker.size(), end - begin - beginMarker.size()) : std::string_view {};
    }

    static std::string_view getModuleDeclaration (std::string_view headerText, const ling::Texts& moduleDeclarations)
    {
        for (int index { 0 }; index + ToolchainValue::moduleDeclarationStride <= moduleDeclarations.size(); index += ToolchainValue::moduleDeclarationStride)
        {
            const std::string_view declaration { getTextBetween (headerText, moduleDeclarations.get (index), moduleDeclarations.get (index + ToolchainValue::moduleDeclarationEndOffset)) };

            if (not declaration.empty())
                return declaration;
        }

        return {};
    }

    static void addSearchPaths (ling::Texts& searchDirectories, std::string_view declaration, const std::filesystem::path& moduleFolder)
    {
        const std::string_view searchPaths { getFieldValue (declaration, ToolchainWord::moduleSearchPathsField) };
        const std::string_view separators { ToolchainWord::dependencySeparators };
        std::size_t start { searchPaths.find_first_not_of (separators) };

        while (start != std::string_view::npos)
        {
            const std::size_t end { std::min (searchPaths.find_first_of (separators, start), searchPaths.size()) };
            const std::string searchDirectory { getNormalPath ((moduleFolder / std::string (searchPaths.substr (start, end - start))).string()) };

            if (not searchDirectories.contains (searchDirectory))
                searchDirectories.add (searchDirectory);

            start = searchPaths.find_first_not_of (separators, end);
        }
    }

    static void addModuleClosure (ling::Texts& closure, ling::Texts& searchDirectories, std::string_view declaration, const std::filesystem::path& moduleParent, const ling::Texts& moduleDeclarations, const ling::Texts& modulePaths)
    {
        const std::string_view dependencyText { getFieldValue (declaration, ToolchainWord::moduleDependenciesField) };
        const std::string_view separators { ToolchainWord::dependencySeparators };
        std::size_t start { dependencyText.find_first_not_of (separators) };

        while (start != std::string_view::npos)
        {
            const std::size_t end { std::min (dependencyText.find_first_of (separators, start), dependencyText.size()) };
            const std::string dependencyName { dependencyText.substr (start, end - start) };
            std::filesystem::path dependencyFolder { moduleParent / dependencyName };

            for (int pathIndex { 0 }; pathIndex + ToolchainValue::modulePathStride <= modulePaths.size(); pathIndex += ToolchainValue::modulePathStride)
            {
                const std::string_view prefix { modulePaths.get (pathIndex) };

                if (not prefix.empty() and std::string_view (dependencyName).compare (0, prefix.size(), prefix) == 0)
                {
                    dependencyFolder = std::filesystem::path (modulePaths.get (pathIndex + ToolchainValue::modulePathTargetOffset)) / dependencyName;
                    break;
                }
            }

            if (const auto dependencyFolderText { dependencyFolder.string() }; not closure.contains (dependencyFolderText))
            {
                const std::string dependencyHeaderText { ling::File ((dependencyFolder / (dependencyName + ToolchainWord::headerExtension)).string().c_str()).loadFileAsString() };
                const auto dependencyDeclaration { getModuleDeclaration (dependencyHeaderText, moduleDeclarations) };

                closure.add (dependencyFolderText);
                addSearchPaths (searchDirectories, dependencyDeclaration, dependencyFolder);
                addModuleClosure (closure, searchDirectories, dependencyDeclaration, dependencyFolder.parent_path(), moduleDeclarations, modulePaths);
            }

            start = dependencyText.find_first_not_of (separators, end);
        }
    }

    static void addModuleAvailable (ling::Texts& arguments, std::string_view headerText, std::string_view moduleId, const ling::Texts& moduleDeclarations)
    {
        for (int index { 0 }; index + ToolchainValue::moduleDeclarationStride <= moduleDeclarations.size(); index += ToolchainValue::moduleDeclarationStride)
        {
            if (not getTextBetween (headerText, moduleDeclarations.get (index), moduleDeclarations.get (index + ToolchainValue::moduleDeclarationEndOffset)).empty())
            {
                const std::string_view available { moduleDeclarations.get (index + ToolchainValue::moduleDeclarationAvailableOffset) };
                const std::string_view define { moduleDeclarations.get (index + ToolchainValue::moduleDeclarationDefineOffset) };

                if (not available.empty())
                {
                    const std::string availableFlag { std::string (ToolchainWord::defineFlag) + std::string (available) + std::string (moduleId) + ToolchainWord::moduleAvailableValue };

                    if (not arguments.contains (availableFlag))
                        arguments.add (availableFlag);
                }

                if (not define.empty())
                {
                    const std::string defineFlag { std::string (ToolchainWord::defineFlag) + std::string (define) };

                    if (not arguments.contains (defineFlag))
                        arguments.add (defineFlag);
                }
            }
        }
    }

    static std::string_view getModuleStandard (std::string_view declaration)
    {
        const std::string_view declaredStandard { getFieldValue (declaration, ToolchainWord::moduleStandardField) };

        return declaredStandard.empty() ? std::string_view (static_cast<const char*> (getCppStandards().getAddress (currentPlatform))) : declaredStandard;
    }

    static ling::Texts getModuleArguments (std::string_view declaration, std::string_view headerText, const std::filesystem::path& moduleFolder, std::string_view moduleId, const ling::Texts& closure, const ling::Texts& searchDirectories, const ling::Texts& moduleDeclarations, const std::string& installDirectory, const std::string& sdkPath)
    {
        ling::Texts arguments;

        arguments.add (getDriver (installDirectory, static_cast<const char*> (getDatabaseDrivers().getAddress (currentPlatform))));
        arguments.add (std::string (ToolchainWord::standardFlag) + std::string (getModuleStandard (declaration)));
        arguments.add (std::string (ToolchainWord::includeDirectoryFlag) + moduleFolder.parent_path().string());

        addModuleAvailable (arguments, headerText, moduleId, moduleDeclarations);

        for (int index { 0 }; index < closure.size(); ++index)
        {
            const std::filesystem::path dependencyPath (closure.get (index));
            const std::string dependencyIncludeFlag { std::string (ToolchainWord::includeDirectoryFlag) + dependencyPath.parent_path().string() };

            if (not arguments.contains (dependencyIncludeFlag))
                arguments.add (dependencyIncludeFlag);

            const std::string dependencyName { dependencyPath.filename().string() };
            const std::string dependencyHeaderText { ling::File ((dependencyPath / (dependencyName + ToolchainWord::headerExtension)).string().c_str()).loadFileAsString() };

            addModuleAvailable (arguments, dependencyHeaderText, dependencyName, moduleDeclarations);
        }

        for (int index { 0 }; index < searchDirectories.size(); ++index)
            arguments.add (std::string (ToolchainWord::includeDirectoryFlag) + std::string (searchDirectories.get (index)));

        if (getSdkFlags().contains (currentPlatform) and not sdkPath.empty())
        {
            arguments.add (static_cast<const char*> (getSdkFlags().getAddress (currentPlatform)));
            arguments.add (sdkPath);
        }

        return arguments;
    }

    static bool isModuleAvailable (const std::filesystem::path& path, const std::filesystem::path& moduleFolder, const ling::Texts& closure)
    {
        const auto moduleParent { moduleFolder.parent_path() };
        const auto relativePath { path.lexically_relative (moduleParent).generic_string() };
        const auto folder { moduleParent / relativePath.substr (0, relativePath.find (static_cast<char> (Chars::slash))) };

        return folder == moduleFolder or closure.contains (folder.string()) or not std::filesystem::exists (folder / (folder.filename().string() + ToolchainWord::headerExtension));
    }

    static unsigned long long getNameWord (std::string_view name)
    {
        return ling::Wyhash::hashBytes (name.data(), name.size());
    }

    struct FileIncludes
    {
        FileIncludes (const char* file, const ling::Texts& moduleDeclarations)
        {
            const std::string text { ling::File (file).loadFileAsString() };
            const std::string_view contents { text };
            ling::Texts seenMarkers;
            textSize = contents.size();

            for (std::string_view rest { contents }; not rest.empty();)
            {
                const auto line { getDirectiveLine (rest, 0) };
                const auto headerName { getIncludedName (line) };

                rest.remove_prefix (std::min (line.size() + 1, rest.size()));

                if (not headerName.empty())
                    headerNames.add (headerName);
            }

            for (int index { 0 }; index + ToolchainValue::moduleDeclarationStride <= moduleDeclarations.size(); index += ToolchainValue::moduleDeclarationStride)
            {
                const std::string_view marker { moduleDeclarations.get (index + ToolchainValue::moduleDeclarationAvailableOffset) };

                if (not marker.empty() and not seenMarkers.contains (marker))
                {
                    seenMarkers.add (marker);

                    for (auto start { contents.find (marker) }; start != std::string_view::npos; start = contents.find (marker, start))
                    {
                        const auto definition { getRestatedDefinition (contents, start, marker) };

                        if (definition.empty())
                        {
                            testedModules.add (getNameWord (getTestedModule (contents.substr (start), marker)));
                            start += marker.size();
                        }
                        else
                            start = static_cast<std::size_t> (definition.data() - contents.data()) + definition.size();
                    }
                }
            }
        }

        ling::Texts headerNames;
        ling::Words testedModules;
        unsigned long long textSize { 0 };
    };

    struct ModuleIncludes
    {
        ModuleIncludes (const ling::Texts& folderFiles, const ling::Texts& newModuleDeclarations)
            : moduleDeclarations { newModuleDeclarations }
        {
            std::vector<std::unique_ptr<const FileIncludes>> loadedFiles (static_cast<std::size_t> (folderFiles.size()));
            std::vector<std::future<void>> tasks;
            std::atomic<int> nextFile { 0 };

            const auto loadFiles { [this, &folderFiles, &loadedFiles, &nextFile]
            {
                for (int index { nextFile++ }; index < folderFiles.size(); index = nextFile++)
                    loadedFiles.at (static_cast<std::size_t> (index)) = std::make_unique<const FileIncludes> (folderFiles.getPointer (index), moduleDeclarations);
            } };

            for (unsigned task { 0 }; task < std::max (1u, std::thread::hardware_concurrency()); ++task)
                tasks.push_back (std::async (std::launch::async, loadFiles));

            for (auto& task : tasks)
                task.get();

            for (int index { 0 }; index < folderFiles.size(); ++index)
                fileIncludes.emplace (getNameWord (folderFiles.get (index)), std::move (loadedFiles.at (static_cast<std::size_t> (index))));
        }

        ling::Texts texts;
        ling::Words files;
        const ling::Texts& moduleDeclarations;

        const FileIncludes& getOrCreateFileIncludes (const std::string& file)
        {
            auto [entry, isInserted] = fileIncludes.try_emplace (getNameWord (file));
            auto& [fileWord, includes] { *entry };

            if (isInserted)
                includes = std::make_unique<const FileIncludes> (file.c_str(), moduleDeclarations);

            return *includes;
        }

        unsigned long long getFileRange (const std::string& file, const std::string& moduleParent, const ling::Texts& searchDirectories)
        {
            const auto fileWord { getNameWord (file) };
            const auto nameRange { getOrCreateNameRange (file) };
            const auto key { spelledFiles.contains (fileWord) ? ling::Wyhash::mix (fileWord, getSearchWord (moduleParent, searchDirectories)) : fileWord };

            if (not fileRanges.contains (key))
            {
                const int start { files.size() };

                addFiles (nameRange, moduleParent, searchDirectories);
                fileRanges.add (key, ling::HalfWords::pack (start, files.size()));
            }

            return fileRanges.at (key);
        }

    private:
        std::map<unsigned long long, std::unique_ptr<const FileIncludes>> fileIncludes;
        ling::Words names;
        ling::WordMap nameRanges;
        ling::WordMap fileRanges;
        ling::WordMap paths;
        ling::WordSet spelledFiles;

        static unsigned long long getSearchWord (const std::string& moduleParent, const ling::Texts& searchDirectories)
        {
            auto word { getNameWord (moduleParent) };

            for (int index { 0 }; index < searchDirectories.size(); ++index)
                word = ling::Wyhash::mix (word, getNameWord (searchDirectories.get (index)));

            return word;
        }

        int getOrCreatePath (std::string_view name, std::string_view directory)
        {
            const auto key { ling::Wyhash::mix (getNameWord (name), getNameWord (directory)) };

            if (not paths.contains (key))
            {
                const auto path { getNormalPath ((std::filesystem::path (directory) / std::filesystem::path (name)).string()) };

                paths.add (key, static_cast<unsigned long long> (std::filesystem::is_regular_file (path) ? texts.add (path) : invalidPosition));
            }

            return static_cast<int> (paths.at (key));
        }

        unsigned long long getOrCreateNameRange (const std::string& file)
        {
            const auto fileWord { getNameWord (file) };

            if (not nameRanges.contains (fileWord))
            {
                const int start { names.size() };

                addNames (file);
                nameRanges.add (fileWord, ling::HalfWords::pack (start, names.size()));
            }

            return nameRanges.at (fileWord);
        }

        void addNames (const std::string& file)
        {
            const auto folder { std::filesystem::path (file).parent_path().string() };
            const auto& headerNames { getOrCreateFileIncludes (file).headerNames };

            for (int index { 0 }; index < headerNames.size(); ++index)
            {
                const auto headerName { headerNames.get (index) };
                const auto name { headerName.substr (1, headerName.size() - 2) };
                const int path { headerName.front() == Chars::doubleQuote ? getOrCreatePath (name, folder) : invalidPosition };
                const bool isFound { path != invalidPosition };

                names.add (ling::HalfWords::pack (isFound ? path : texts.add (name), isFound ? 1 : 0));

                if (not isFound)
                    spelledFiles.add (getNameWord (file));
            }
        }

        void addFiles (unsigned long long nameRange, const std::string& moduleParent, const ling::Texts& searchDirectories)
        {
            for (int index { ling::HalfWords::unpackFirst (nameRange) }; index < ling::HalfWords::unpackSecond (nameRange); ++index)
            {
                const auto name { names.at (index) };
                const int text { ling::HalfWords::unpackFirst (name) };
                const int path { ling::HalfWords::unpackSecond (name) != 0 ? text : getOrCreateSearchedPath (texts.get (text), moduleParent, searchDirectories) };

                if (path != invalidPosition)
                    files.add (static_cast<unsigned long long> (path));
            }
        }

        int getOrCreateSearchedPath (std::string_view name, const std::string& moduleParent, const ling::Texts& searchDirectories)
        {
            int path { getOrCreatePath (name, moduleParent) };

            for (int index { 0 }; index < searchDirectories.size() and path == invalidPosition; ++index)
                path = getOrCreatePath (name, searchDirectories.get (index));

            return path;
        }
    };

    static void addModuleFiles (ling::Texts& moduleFiles, ModuleIncludes& includes, const std::string& file, const std::filesystem::path& moduleFolder, const ling::Texts& closure, const ling::Texts& searchDirectories)
    {
        const auto range { includes.getFileRange (file, moduleFolder.parent_path().string(), searchDirectories) };

        for (int index { ling::HalfWords::unpackFirst (range) }; index < ling::HalfWords::unpackSecond (range); ++index)
        {
            const auto path { includes.texts.get (static_cast<int> (includes.files.at (index))) };

            if (not moduleFiles.contains (path) and isModuleAvailable (path, moduleFolder, closure))
                moduleFiles.add (path);
        }
    }

    static void addReachableFiles (ling::Texts& moduleFiles, int firstFile, ModuleIncludes& includes, const std::filesystem::path& moduleFolder, const ling::Texts& closure, const ling::Texts& searchDirectories)
    {
        for (int index { firstFile }; index < moduleFiles.size(); ++index)
            addModuleFiles (moduleFiles, includes, std::string (moduleFiles.get (index)), moduleFolder, closure, searchDirectories);
    }

    static void addFolderFiles (ling::Texts& moduleFiles, const std::filesystem::path& moduleFolder)
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator (moduleFolder))
        {
            if (entry.is_regular_file())
            {
                const std::string extension { entry.path().extension().string() };
                const std::string_view extensionName { extension.empty() ? std::string_view {} : std::string_view (extension).substr (1) };

                for (const char* const* name { extensionPairs }; *name != nullptr; ++name)
                {
                    if (std::string_view (*name).compare (extensionName) == 0)
                    {
                        if (const auto path { getNormalPath (entry.path().string()) }; not moduleFiles.contains (path))
                            moduleFiles.add (path);

                        break;
                    }
                }
            }
        }
    }

    static ling::Texts getModuleFiles (const std::set<std::string>& units, const std::filesystem::path& moduleFolder, const ling::Texts& closure, const ling::Texts& searchDirectories, ModuleIncludes& includes)
    {
        ling::Texts knownFiles;
        ling::Texts moduleFiles;

        for (auto unit { std::next (units.begin()) }; unit != units.end(); ++unit)
            knownFiles.add (*unit);

        addReachableFiles (knownFiles, 0, includes, moduleFolder, closure, searchDirectories);

        moduleFiles.add (*units.begin());
        addReachableFiles (moduleFiles, 0, includes, moduleFolder, closure, searchDirectories);

        for (int index { 0 }; index < moduleFiles.size(); ++index)
            if (not knownFiles.contains (moduleFiles.get (index)))
                knownFiles.add (moduleFiles.get (index));

        const int firstFolderFile { knownFiles.size() };

        addFolderFiles (knownFiles, moduleFolder);
        addReachableFiles (knownFiles, firstFolderFile, includes, moduleFolder, closure, searchDirectories);

        for (int index { firstFolderFile }; index < knownFiles.size(); ++index)
            moduleFiles.add (knownFiles.get (index));

        return moduleFiles;
    }

    static ling::Texts getModuleCandidates (const char* directory)
    {
        std::set<std::string> folders;
        ling::Texts candidates;

        for (const auto& entry : std::filesystem::directory_iterator (directory))
            if (entry.is_directory()) folders.insert (entry.path().string());

        for (const auto& folder : folders)
            candidates.add (folder);

        candidates.add (directory);

        for (std::filesystem::path ancestor { directory }; ancestor != ancestor.parent_path(); ancestor = ancestor.parent_path())
            candidates.add (ancestor.parent_path().string());

        return candidates;
    }

    static bool isModuleUnit (const std::filesystem::path& path, std::string_view moduleId, const ling::Texts& ignoredUnits)
    {
        const char* const nativeExtension { static_cast<const char*> (getModuleExtensions().getAddress (currentPlatform)) };
        const std::string name { path.stem().string() };
        const std::string extension { path.extension().string() };
        const std::string_view extensionName { extension.empty() ? std::string_view {} : std::string_view (extension).substr (1) };
        const bool isNamed { name.compare (0, moduleId.size(), moduleId) == 0 and (name.size() == moduleId.size() or name.at (moduleId.size()) == static_cast<char> (Chars::underscore)) };
        const bool isNative { extensionName.compare (nativeExtension) == 0 };
        const bool isSource { getModuleSources().contains (extensionName) and not std::filesystem::exists (std::filesystem::path (path).replace_extension (nativeExtension)) };

        return isNamed and (isNative or isSource) and not isIgnoredUnit (path.string(), ignoredUnits);
    }

    static std::set<std::string> getModuleUnits (const std::filesystem::path& moduleFolder, std::string_view moduleId, const ling::Texts& ignoredUnits)
    {
        std::set<std::string> units;

        for (const auto& entry : std::filesystem::directory_iterator (moduleFolder))
            if (entry.is_regular_file() and isModuleUnit (entry.path(), moduleId, ignoredUnits))
                units.insert (getNormalPath (entry.path().string()));

        return units;
    }

    static std::string getModuleHeader (const std::filesystem::path& moduleFolder)
    {
        return getNormalPath ((moduleFolder / (moduleFolder.filename().string() + ToolchainWord::headerExtension)).string());
    }

    static std::string getRootFolder (const ling::Texts& closure, const ling::Texts& moduleDeclarations)
    {
        for (int index { 0 }; index < closure.size(); ++index)
        {
            const std::filesystem::path moduleFolder (closure.get (index));
            const std::string header { getModuleHeader (moduleFolder) };
            const std::string headerText { ling::File (header.c_str()).loadFileAsString() };
            const auto declaration { getModuleDeclaration (headerText, moduleDeclarations) };

            if (not declaration.empty() and getFieldValue (declaration, ToolchainWord::moduleDependenciesField).empty())
                return moduleFolder.string();
        }

        return {};
    }

    static std::string_view getIncludedName (std::string_view line)
    {
        static constexpr std::string_view includeOpenings { "\"<" };
        const auto opening { isDirective (line, ToolchainWord::includeWord) ? line.find_first_of (includeOpenings) : std::string_view::npos };

        return getHeaderName (line.substr (std::min (opening, line.size())));
    }

    static bool isIncludeFirst (const char* path)
    {
        const std::string contents { ling::File (path).loadFileAsString() };

        for (std::string_view rest { contents }; not rest.empty();)
        {
            const auto line { getDirectiveLine (rest, 0) };

            if (isDirective (line, ToolchainWord::defineDirective)) return false;

            if (isDirective (line, ToolchainWord::includeWord))
            {
                const auto includedName { getIncludedName (line) };
                const bool isQuoted { not includedName.empty() and includedName.front() == Chars::doubleQuote };
                const std::filesystem::path includedPath { isQuoted ? includedName.substr (1, includedName.size() - 2) : std::string_view {} };
                const std::string extension { includedPath.extension().string() };

                return extension.empty() or not getModuleSources().contains (std::string_view (extension).substr (1))
                       or isIncludeFirst ((std::filesystem::path (path).parent_path() / includedPath).string().c_str());
            }

            rest.remove_prefix (std::min (line.size() + 1, rest.size()));
        }

        return false;
    }

    static std::string_view getTestedModule (std::string_view tested, std::string_view marker)
    {
        const auto name { tested.substr (marker.size()) };
        const auto nameEnd { std::find_if_not (name.begin(), name.end(), [] (char character) { return isIdentifierCharacter (character); }) };

        return name.substr (0, static_cast<std::size_t> (std::distance (name.begin(), nameEnd)));
    }

    static std::string_view getRestatedDefinition (std::string_view contents, std::size_t start, std::string_view marker)
    {
        const auto tested { contents.substr (start) };
        const auto word { tested.substr (0, marker.size() + getTestedModule (tested, marker).size()) };
        const auto definitionStart { start + getDirectiveLine (tested, 0).size() + 1 };
        const auto definition { getDirectiveLine (contents, static_cast<unsigned> (definitionStart)) };
        const auto closing { getDirectiveLine (contents, static_cast<unsigned> (definitionStart + definition.size() + 1)) };
        const bool isRestated { isDirective (definition, ToolchainWord::defineDirective) and definition.find (word) != std::string_view::npos and isDirective (closing, ToolchainWord::endDirective) };

        return isRestated ? definition : std::string_view {};
    }

    struct Module
    {
        Module (const std::filesystem::path& newFolder, const ling::Texts& moduleDeclarations, const ling::Texts& modulePaths, const ling::Texts& ignoredUnits, const std::string& installDirectory, const std::string& sdkPath)
            : folder { newFolder }
            , header { getModuleHeader (folder) }
        {
            const std::string headerText { ling::File (header.c_str()).loadFileAsString() };
            const auto declaration { getModuleDeclaration (headerText, moduleDeclarations) };

            if (not declaration.empty())
            {
                name = getFieldValue (declaration, ToolchainWord::moduleIdField);
                standard = getModuleStandard (declaration);
                units = getModuleUnits (folder, name, ignoredUnits);
                addSearchPaths (searchDirectories, declaration, folder);
                addModuleClosure (closure, searchDirectories, declaration, folder.parent_path(), moduleDeclarations, modulePaths);
                rootFolder = getRootFolder (closure, moduleDeclarations);
                arguments = getModuleArguments (declaration, headerText, folder, name, closure, searchDirectories, moduleDeclarations, installDirectory, sdkPath);
            }
        }

        std::filesystem::path folder;
        std::string header;
        std::string name;
        std::string standard;
        std::string rootFolder;
        std::set<std::string> units;
        ling::Texts closure;
        ling::Texts searchDirectories;
        ling::Texts arguments;
    };

    static ling::WordLists getModuleTexts (ModuleIncludes& includes, const std::vector<Module>& modules)
    {
        ling::WordLists moduleTexts;

        for (const auto& unitModule : modules)
        {
            for (int index { 0 }; index < unitModule.closure.size(); ++index)
            {
                const std::filesystem::path folder (unitModule.closure.get (index));
                const auto key { getNameWord (unitModule.closure.get (index)) };

                if (not moduleTexts.contains (key))
                {
                    ling::Texts files;
                    unsigned long long textSize { 0 };

                    files.add (getModuleHeader (folder));
                    addReachableFiles (files, 0, includes, folder, ling::Texts {}, unitModule.searchDirectories);

                    for (int file { 0 }; file < files.size(); ++file)
                        textSize += includes.getOrCreateFileIncludes (std::string (files.get (file))).textSize;

                    moduleTexts.add (key, textSize);

                    for (int file { 0 }; file < files.size(); ++file)
                        for (const auto testedModule : includes.getOrCreateFileIncludes (std::string (files.get (file))).testedModules)
                            moduleTexts.add (key, testedModule);
                }
            }
        }

        return moduleTexts;
    }

    static bool usesModules (const Module& unitModule, const ling::Texts& sharedModules, const ling::WordSet& testedModules)
    {
        bool isUsed { not testedModules.contains (getNameWord (unitModule.name)) };

        for (int index { 0 }; index < sharedModules.size() and isUsed; ++index)
            isUsed = unitModule.closure.contains (sharedModules.get (index));

        for (int index { 0 }; index < unitModule.closure.size() and isUsed; ++index)
        {
            const auto dependency { unitModule.closure.get (index) };

            isUsed = sharedModules.contains (dependency) or not testedModules.contains (getNameWord (std::filesystem::path (dependency).filename().string()));
        }

        return isUsed;
    }

    static bool hasSameRootHeader (const Module& first, const Module& second)
    {
        const bool isSameRoot { first.rootFolder.compare (second.rootFolder) == 0 and first.standard.compare (second.standard) == 0 };

        return isSameRoot and std::filesystem::path (*first.units.begin()).extension() == std::filesystem::path (*second.units.begin()).extension();
    }

    static void addModuleHeaders (ling::Texts& headers, ModuleIncludes& includes, const Module& headerModule)
    {
        ling::Texts closureHeaders;
        ling::Texts includedFiles;

        for (int index { 0 }; index < headerModule.closure.size(); ++index)
            closureHeaders.add (getModuleHeader (std::filesystem::path (headerModule.closure.get (index))));

        addModuleFiles (includedFiles, includes, headerModule.header, headerModule.folder, headerModule.closure, headerModule.searchDirectories);

        for (int index { 0 }; index < includedFiles.size(); ++index)
            if (closureHeaders.contains (includedFiles.get (index)))
                headers.add (includedFiles.get (index));
    }

    static void addPrecompiledInclude (ling::Pointers& commandLine, const std::string& precompiledHeader, const std::string& wrapper)
    {
        for (const char* argument : { ToolchainWord::frontendFlag, ToolchainWord::precompiledIncludeFlag, ToolchainWord::frontendFlag, precompiledHeader.c_str(), ToolchainWord::frontendFlag, ToolchainWord::includeFlag, ToolchainWord::frontendFlag, wrapper.c_str() })
            commandLine.add (argument);
    }

    struct SharedHeader
    {
        SharedHeader (ModuleIncludes& includes, const std::filesystem::path& folder, const std::string& newCacheDirectory, const ling::Texts& newModuleDeclarations, const ling::Texts& modulePaths, const std::string& installDirectory, const std::string& sdkPath)
            : headerModule { folder, newModuleDeclarations, modulePaths, ling::Texts {}, installDirectory, sdkPath }
            , cacheDirectory { newCacheDirectory }
            , moduleDeclarations { newModuleDeclarations }
        {
            if (headerModule.rootFolder.empty())
                files.add (headerModule.header);
            else
                addModuleHeaders (files, includes, headerModule);

            headerCount = files.size();
            addReachableFiles (files, 0, includes, headerModule.folder, headerModule.closure, headerModule.searchDirectories);

            for (int index { 0 }; index < files.size(); ++index)
                for (const auto testedModule : includes.getOrCreateFileIncludes (std::string (files.get (index))).testedModules)
                    testedModules.add (testedModule);
        }

        bool isShared (const Module& unitModule) const
        {
            if (headerModule.rootFolder.empty())
            {
                ling::Texts sharedModules;

                sharedModules.add (headerModule.folder.string());

                return headerModule.standard.compare (unitModule.standard) == 0 and usesModules (unitModule, sharedModules, testedModules);
            }

            return hasSameRootHeader (headerModule, unitModule) and usesModules (unitModule, headerModule.closure, testedModules);
        }

        bool isIncludedBy (const ling::Texts& moduleFiles) const
        {
            bool isIncluded { headerCount > 0 };

            for (int index { 0 }; index < headerCount and isIncluded; ++index)
                isIncluded = moduleFiles.contains (files.get (index));

            return isIncluded;
        }

        std::string getOrCreateWrapper (std::string_view unitExtension, SharedHeader* rootHeader, const LanguageCallbacks& callbacks)
        {
            const bool isObjectiveCpp { unitExtension.compare (ToolchainWord::objectiveCppExtension) == 0 };
            const std::string wrapper { getCachePath (cacheDirectory, headerModule.header + (isObjectiveCpp ? ToolchainWord::objectiveCppExtension : ToolchainWord::cppExtension)) };

            if (not wrappers.contains (wrapper))
            {
                wrappers.add (wrapper);
                addWrapper (wrapper, rootHeader != nullptr ? rootHeader->getOrCreateWrapper (unitExtension, nullptr, callbacks) : std::string {}, isObjectiveCpp ? ToolchainWord::objectiveCppHeaderFlag : ToolchainWord::cppHeaderFlag, callbacks);
            }

            return wrapper;
        }

    private:
        Module headerModule;
        std::string cacheDirectory;
        ling::Texts files;
        int headerCount { 0 };
        ling::Texts wrappers;
        ling::WordSet testedModules;
        const ling::Texts& moduleDeclarations;

        void addWrapper (const std::string& wrapper, const std::string& rootWrapper, const char* languageFlag, const LanguageCallbacks& callbacks) const
        {
            const std::string output { wrapper + ToolchainWord::precompiledSuffix };
            const std::string rootOutput { rootWrapper + ToolchainWord::precompiledSuffix };
            const std::string folder { headerModule.folder.string() };
            std::string text;
            ling::Texts ownArguments;
            ling::Pointers commandLine;
            ling::Pointers dependencies;
            ling::Pointers prerequisites;

            for (int index { 0 }; index < headerCount; ++index)
                text += "#include \"" + std::string (files.get (index)) + "\"\n";

            if (ling::File (wrapper.c_str()).loadFileAsString().compare (text) != 0)
            {
                std::filesystem::create_directories (cacheDirectory);
                ling::File (wrapper.c_str()).replaceWithText (text);
            }

            if (not headerModule.rootFolder.empty())
                addModuleAvailable (ownArguments, ling::File (headerModule.header.c_str()).loadFileAsString(), headerModule.name, moduleDeclarations);

            for (int index { 0 }; index < headerModule.arguments.size(); ++index)
                if (not ownArguments.contains (headerModule.arguments.get (index)))
                    commandLine.add (headerModule.arguments.getPointer (index));

            if (not rootWrapper.empty())
            {
                addPrecompiledInclude (commandLine, rootOutput, rootWrapper);
                prerequisites.add (rootWrapper.c_str());
            }

            for (const char* argument : { languageFlag, ToolchainWord::frontendFlag, ToolchainWord::instantiateTemplatesFlag, ToolchainWord::frontendFlag, ToolchainWord::precompiledEmitFlag, ToolchainWord::outputFlag, output.c_str(), wrapper.c_str() })
                commandLine.add (argument);

            for (int index { 0 }; index < files.size(); ++index)
                dependencies.add (files.getPointer (index));

            callbacks.addUnit (callbacks.context, wrapper.c_str(), folder.c_str(), output.c_str(), commandLine.begin(), commandLine.size(), dependencies.begin(), dependencies.size(), prerequisites.begin(), prerequisites.size());
        }
    };

    static void addModuleUnit (const Module& unitModule, const ling::Texts& moduleFiles, SharedHeader* rootHeader, SharedHeader* sharedHeader, const LanguageCallbacks& callbacks)
    {
        const char* const unitPath { moduleFiles.getPointer (0) };
        const std::string folder { unitModule.folder.string() };
        const std::string extension { std::filesystem::path (unitPath).extension().string() };
        const bool isC { extension.compare (ToolchainWord::cExtension) == 0 };
        const bool isRootUsed { rootHeader != nullptr and not isC and rootHeader->isIncludedBy (moduleFiles) and isIncludeFirst (unitPath) };
        const bool isSharedUsed { isRootUsed and sharedHeader != nullptr and sharedHeader->isIncludedBy (moduleFiles) };
        const std::string rootWrapper { isRootUsed ? rootHeader->getOrCreateWrapper (extension, nullptr, callbacks) : std::string {} };
        const std::string wrapper { isSharedUsed ? sharedHeader->getOrCreateWrapper (extension, rootHeader, callbacks) : rootWrapper };
        const std::string precompiledHeader { wrapper + ToolchainWord::precompiledSuffix };
        ling::Pointers commandLine;
        ling::Pointers dependencies;
        ling::Pointers prerequisites;

        for (int index { 0 }; index < unitModule.arguments.size(); ++index)
            commandLine.add (unitModule.arguments.getPointer (index));

        if (isC)
        {
            commandLine.add (ToolchainWord::cLanguageFlag);
            commandLine.add (ToolchainWord::cStandardFlag);
        }

        if (isRootUsed)
        {
            addPrecompiledInclude (commandLine, precompiledHeader, wrapper);
            prerequisites.add (rootWrapper.c_str());
        }

        if (isSharedUsed)
            prerequisites.add (wrapper.c_str());

        commandLine.add (unitPath);

        for (int index { 1 }; index < moduleFiles.size(); ++index)
            dependencies.add (moduleFiles.getPointer (index));

        callbacks.addUnit (callbacks.context, unitPath, folder.c_str(), "", commandLine.begin(), commandLine.size(), dependencies.begin(), dependencies.size(), prerequisites.begin(), prerequisites.size());
    }

    static const Module* getLargestHeaderModule (const std::vector<const Module*>& unitModules, const ling::WordLists& moduleTexts)
    {
        const Module* largest { nullptr };
        auto largestSaving { static_cast<unsigned long long> (ToolchainValue::minimumSharedText) };

        for (const auto* headerModule : unitModules)
        {
            ling::WordSet testedModules;
            unsigned long long textSize { 0 };

            for (int index { 0 }; index < headerModule->closure.size(); ++index)
            {
                const auto folder { headerModule->closure.get (index) };
                const auto key { getNameWord (folder) };

                if (folder.compare (headerModule->rootFolder) != 0)
                    textSize += moduleTexts.at (key, 0);

                for (int position { 1 }; position < moduleTexts.getSize (key); ++position)
                    testedModules.add (moduleTexts.at (key, position));
            }

            if (textSize * unitModules.size() > largestSaving)
            {
                const auto userCount { std::count_if (unitModules.begin(), unitModules.end(), [headerModule, &testedModules] (const Module* unitModule) { return hasSameRootHeader (*headerModule, *unitModule) and usesModules (*unitModule, headerModule->closure, testedModules); }) };
                const auto saving { userCount > 1 ? static_cast<unsigned long long> (userCount - 1) * textSize : 0 };

                if (saving > largestSaving)
                {
                    largest = headerModule;
                    largestSaving = saving;
                }
            }
        }

        return largest;
    }

    static std::vector<SharedHeader*> getSharedHeaders (ModuleIncludes& includes, std::map<std::string, SharedHeader>& sharedHeaders, const std::vector<Module>& modules, const ling::Texts& moduleDeclarations, const ling::Texts& modulePaths, const std::string& installDirectory, const std::string& sdkPath, const std::string& cacheDirectory)
    {
        const auto moduleTexts { getModuleTexts (includes, modules) };
        std::vector<const Module*> unitModules;
        std::vector<SharedHeader*> chosenHeaders;

        for (const auto& unitModule : modules)
            if (not unitModule.rootFolder.empty()) unitModules.push_back (&unitModule);

        for (const auto* headerModule { getLargestHeaderModule (unitModules, moduleTexts) }; headerModule != nullptr; headerModule = getLargestHeaderModule (unitModules, moduleTexts))
        {
            auto [headerEntry, isInserted] = sharedHeaders.try_emplace (headerModule->folder.string(), includes, headerModule->folder, cacheDirectory, moduleDeclarations, modulePaths, installDirectory, sdkPath);
            auto& [folder, candidate] { *headerEntry };
            const auto& sharedHeader { candidate };

            chosenHeaders.push_back (&candidate);
            unitModules.erase (std::remove_if (unitModules.begin(), unitModules.end(), [headerModule, &sharedHeader] (const Module* unitModule) { return unitModule == headerModule or sharedHeader.isShared (*unitModule); }), unitModules.end());
        }

        return chosenHeaders;
    }

    static void addModule (ModuleIncludes& includes, std::map<std::string, SharedHeader>& sharedHeaders, const std::vector<SharedHeader*>& chosenHeaders, const Module& unitModule, const ling::Texts& moduleDeclarations, const ling::Texts& modulePaths, const std::string& installDirectory, const std::string& sdkPath, const std::string& cacheDirectory, const LanguageCallbacks& callbacks)
    {
        const auto chosenHeader { std::find_if (chosenHeaders.begin(), chosenHeaders.end(), [&unitModule] (const SharedHeader* candidate) { return candidate->isShared (unitModule); }) };
        SharedHeader* const sharedHeader { chosenHeader != chosenHeaders.end() ? *chosenHeader : nullptr };
        SharedHeader* rootHeader { nullptr };

        if (not unitModule.rootFolder.empty())
        {
            auto [rootEntry, isInserted] = sharedHeaders.try_emplace (unitModule.rootFolder, includes, unitModule.rootFolder, cacheDirectory, moduleDeclarations, modulePaths, installDirectory, sdkPath);
            auto& [folder, candidate] { *rootEntry };

            if (candidate.isShared (unitModule))
                rootHeader = &candidate;
        }

        addModuleUnit (unitModule, getModuleFiles (unitModule.units, unitModule.folder, unitModule.closure, unitModule.searchDirectories, includes), rootHeader, sharedHeader, callbacks);

        for (auto unit { std::next (unitModule.units.begin()) }; unit != unitModule.units.end(); ++unit)
        {
            ling::Texts unitFiles;

            unitFiles.add (*unit);
            addReachableFiles (unitFiles, 0, includes, unitModule.folder, unitModule.closure, unitModule.searchDirectories);
            addModuleUnit (unitModule, unitFiles, rootHeader, sharedHeader, callbacks);
        }
    }

    static bool hasDependencies (const ling::Texts& closure)
    {
        for (int index { 0 }; index < closure.size(); ++index)
            if (not std::filesystem::exists (std::filesystem::path (closure.get (index)))) return false;

        return true;
    }

    static void addModuleUnits (const std::string& installDirectory, const std::string& sdkPath, const std::string& cacheDirectory, const char* directory, const ling::Texts& moduleDeclarations, const ling::Texts& modulePaths, const ling::Texts& ignoredUnits, const LanguageCallbacks& callbacks)
    {
        const auto candidates { getModuleCandidates (directory) };
        std::vector<Module> modules;
        ling::Texts folderFiles;
        std::map<std::string, SharedHeader> sharedHeaders;

        for (int index { 0 }; index < candidates.size(); ++index)
            if (Module candidate { std::filesystem::path (candidates.get (index)), moduleDeclarations, modulePaths, ignoredUnits, installDirectory, sdkPath }; not candidate.units.empty())
                modules.push_back (std::move (candidate));

        std::stable_sort (modules.begin(), modules.end(), [] (const Module& first, const Module& second) { return first.closure.size() > second.closure.size(); });
        std::stable_partition (modules.begin(), modules.end(), [] (const Module& unitModule) { return hasDependencies (unitModule.closure); });

        for (const auto& unitModule : modules)
            addFolderFiles (folderFiles, unitModule.folder);

        ModuleIncludes includes { folderFiles, moduleDeclarations };

        const auto chosenHeaders { getSharedHeaders (includes, sharedHeaders, modules, moduleDeclarations, modulePaths, installDirectory, sdkPath, cacheDirectory) };

        for (const auto& unitModule : modules)
            addModule (includes, sharedHeaders, chosenHeaders, unitModule, moduleDeclarations, modulePaths, installDirectory, sdkPath, cacheDirectory, callbacks);
    }

    static std::string getNormalPath (std::string_view path)
    {
        auto normal { std::filesystem::path (path).lexically_normal().generic_string() };

        normal.erase (normal.find_last_not_of (static_cast<char> (Chars::slash)) + 1);

        return normal;
    }

    static unsigned long long getPathKey (const LibClang& libclang, SourceFile file)
    {
        return getNameWord (getNormalPath (getText (libclang, libclang.getFileName (file))));
    }

    static bool isIdentifierCharacter (char character)
    {
        return std::isalnum (static_cast<unsigned char> (character)) != 0 or character == static_cast<char> (Chars::underscore);
    }

    struct PrecompiledHeader
    {
        PrecompiledHeader (const LibClang& libclang, TranslationUnit translationUnit, const std::string& newPath, std::filesystem::file_time_type newTime, const char* wrapper, const PrecompiledHeader* baseHeader, bool isTextual)
            : path { newPath }
            , time { newTime }
        {
            auto* const wrapperFile { libclang.getFile (translationUnit, wrapper) };
            ling::Words fileWords;

            files.add (wrapper);

            if (wrapperFile != nullptr)
                fileWords.add (getFileWord (wrapperFile));

            for (int index { 0 }; index < fileWords.size(); ++index)
            {
                auto* const file { getSourceFile (fileWords.at (index)) };
                std::size_t size { 0 };
                const auto* const text { libclang.getFileContents (translationUnit, file, &size) };
                const std::string_view contents { text != nullptr ? std::string_view (text, size) : std::string_view {} };

                addReadWords (contents, readWords);

                if (isSelfContained (libclang, translationUnit, file, contents))
                    selfContainedFiles.add (files.get (index));

                applyToInclusions (libclang, translationUnit, file, [this, &libclang, &fileWords, index] (Cursor cursor)
                {
                    auto* const includedFile { libclang.getIncludedFile (cursor) };

                    if (includedFile != nullptr and libclang.isInSystemHeader (libclang.getCursorLocation (cursor)) == 0)
                    {
                        const auto includedPath { getText (libclang, libclang.getFileName (includedFile)) };

                        if (not includers.contains (includedPath))
                        {
                            includers.add (includedPath, static_cast<unsigned long long> (index));
                            files.add (includedPath);
                            fileWords.add (getFileWord (includedFile));
                        }
                    }
                });
            }

            if (isTextual and (baseHeader == nullptr or baseHeader->skippedNames.has_value()))
                skippedNames = getSkippedNames (libclang, translationUnit, files, baseHeader);
        }

        std::string path;
        std::filesystem::file_time_type time;
        ling::Texts files;
        ling::TextMap includers;
        ling::Texts selfContainedFiles;
        std::optional<ling::WordSet> skippedNames;
        ling::WordSet readWords;
    };

    struct IndexContext
    {
        const LibClang& libclang;
        const LanguageCallbacks& callbacks;
        TranslationUnit translationUnit;
        ling::Words hoverPositions;
        ling::WordMap passings;
        ling::WordLists hoverTexts;
        ling::WordLists hoverParts;
        ling::WordLists definitionIndices;
        ling::Words definitions;
        ling::WordLists declarationFiles;
        ling::WordMap includers;
        std::shared_ptr<const PrecompiledHeader> precompiledHeader;
        std::filesystem::file_time_type headerTime { std::filesystem::file_time_type::min() };
        ling::WordMap precompiledIncluders;
        ling::WordMap selfContainedFiles;
        ling::WordLists includeDirectives;
        ling::Words searchDirectories;
        ling::WordMap hoverIndices;
        ling::WordMap providers;
        ling::WordSet preprocessedFiles;
        ling::WordLists fileContents;
        ling::Words recordRows;
        ling::Words typeSymbols;
        ling::WordLists records;
        ling::Texts texts;
        ling::Words cursors;
        ling::WordMap outlines;
        ling::Words completionRows;
        ling::WordLists completionsByScope;
        ling::WordLists completionBases;
        ling::WordSet occurrences;
        ling::Words derivedClasses;
        ling::WordMap derivedPaths;
        ling::WordMap foreignFiles;
        ling::WordLists keptRanges;
        ling::WordMap pathKeys;
        ling::WordMap pathFiles;
        ling::WordLists macros;
        ling::WordSet ownedContainers;
        ling::WordMap classCursors;
        ling::WordSet populatedBases;
        ling::WordSet emittedScopes;

        bool isForeign (SourceFile file)
        {
            assert (file != nullptr);

            const auto fileWord { getFileWord (file) };

            if (not foreignFiles.contains (fileWord))
            {
                const auto normalPath { getNormalPath (getText (libclang, libclang.getFileName (file))) };

                foreignFiles.add (fileWord, static_cast<unsigned long long> (callbacks.isForeign (callbacks.context, normalPath.c_str())));
            }

            return foreignFiles.at (fileWord) != 0;
        }

        bool isForeign (SourceLocation location)
        {
            SourceFile file { nullptr };

            libclang.getSpellingLocation (location, &file, nullptr, nullptr, nullptr);

            return file != nullptr and isForeign (file);
        }

        bool isPrecompiled (const std::string& path) const
        {
            return precompiledHeader != nullptr and precompiledHeader->includers.contains (path);
        }

        unsigned long long getOrCreatePathKey (SourceFile file)
        {
            assert (file != nullptr);

            const auto fileWord { getFileWord (file) };

            if (not pathKeys.contains (fileWord))
            {
                const auto pathKey { getPathKey (libclang, file) };

                pathKeys.add (fileWord, pathKey);
                pathFiles.add (pathKey, fileWord);
            }

            return pathKeys.at (fileWord);
        }

        int getKeptPosition (SourceFile file, unsigned offset)
        {
            const auto pathKey { getOrCreatePathKey (file) };

            for (int position { 0 }; position < keptRanges.getSize (pathKey); ++position)
            {
                const auto range { keptRanges.at (pathKey, position) };

                if (static_cast<unsigned> (ling::HalfWords::unpackFirst (range)) <= offset and offset < static_cast<unsigned> (ling::HalfWords::unpackSecond (range))) return position;
            }

            return invalidPosition;
        }

        bool isKept (SourceFile file, unsigned offset)
        {
            return keptRanges.isEmpty() or getKeptPosition (file, offset) != invalidPosition;
        }

        bool isExtentKept (SourceFile file, SourceRange extent)
        {
            assert (file != nullptr);

            if (not keptRanges.isEmpty())
            {
                const auto pathKey { getOrCreatePathKey (file) };
                unsigned startOffset { 0 };
                unsigned endOffset { 0 };

                libclang.getSpellingLocation (libclang.getRangeStart (extent), nullptr, nullptr, nullptr, &startOffset);
                libclang.getSpellingLocation (libclang.getRangeEnd (extent), nullptr, nullptr, nullptr, &endOffset);

                for (int position { 0 }; position < keptRanges.getSize (pathKey); ++position)
                {
                    const auto range { keptRanges.at (pathKey, position) };
                    const auto keptStart { static_cast<unsigned> (ling::HalfWords::unpackFirst (range)) };
                    const auto keptEnd { static_cast<unsigned> (ling::HalfWords::unpackSecond (range)) };

                    if (startOffset < keptEnd and keptStart <= endOffset) return true;
                }

                return false;
            }

            return true;
        }

        static unsigned long long getSymbolHash (const char* symbol)
        {
            return ling::Wyhash::hashBytes (symbol, std::strlen (symbol));
        }

        void addFileContents (SourceFile file, TranslationUnit activeUnit)
        {
            const auto fileWord { getFileWord (file) };

            if (not fileContents.contains (fileWord))
            {
                std::size_t size { 0 };
                const auto* contents { libclang.getFileContents (activeUnit, file, &size) };

                if (contents != nullptr)
                {
                    fileContents.add (fileWord, static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (contents)));
                    fileContents.add (fileWord, static_cast<unsigned long long> (size));
                }
            }
        }

        void addPreprocessedFile (SourceFile file, TranslationUnit activeUnit = nullptr)
        {
            const auto active { activeUnit != nullptr ? activeUnit : translationUnit };

            if (file != nullptr)
            {
                if (not preprocessedFiles.contains (getFileWord (file)))
                    preprocessedFiles.add (getFileWord (file));

                if (active != nullptr)
                    addFileContents (file, active);
            }
        }

        void addOwnedContainers()
        {
            preprocessedFiles.applyToKeys ([this] (unsigned long long fileWord)
            {
                auto current { fileWord };

                while (includers.contains (current) and not ownedContainers.contains (includers.at (current)))
                {
                    current = includers.at (current);
                    ownedContainers.add (current);
                }
            });
        }

        std::string_view getOrCreateFileContents (SourceFile file)
        {
            const auto fileWord { getFileWord (file) };

            if (file != nullptr and translationUnit != nullptr)
            {
                addFileContents (file, translationUnit);
            }

            if (fileContents.contains (fileWord))
                return std::string_view (reinterpret_cast<const char*> (static_cast<std::uintptr_t> (fileContents.at (fileWord, 0))), static_cast<std::size_t> (fileContents.at (fileWord, 1)));

            return {};
        }

        int addSymbol (IndexLocation location, const char* symbol, Cursor entity, int role, int type, const char* name, int hoverPosition)
        {
            return addSymbol (libclang.indexLocSourceLocation (location), symbol, entity, role, type, name, hoverPosition);
        }

        int addSymbol (SourceLocation location, const char* symbol, Cursor entity, int role, int type, const char* name, int hoverPosition)
        {
            SourceFile file { nullptr };
            unsigned line { 0 };
            unsigned column { 0 };
            unsigned offset { 0 };

            libclang.getSpellingLocation (location, &file, &line, &column, &offset);

            if (file != nullptr and symbol != nullptr and *symbol != Chars::nullCharacter and not isForeign (file) and isKept (file, offset))
            {
                const auto fileWord { getFileWord (file) };
                const auto symbolHash { getSymbolHash (symbol) };
                const auto occurrence { ling::Wyhash::mix (ling::Wyhash::mix (fileWord, static_cast<unsigned long long> (offset)), ling::Wyhash::mix (symbolHash, static_cast<unsigned long long> (role))) };

                if (not occurrences.contains (occurrence))
                {
                    addPreprocessedFile (file, translationUnit != nullptr ? translationUnit : libclang.getCursorTranslationUnit (entity));
                    const auto contents { getOrCreateFileContents (file) };
                    const std::size_t end { name != nullptr ? offset + std::strlen (name) : offset };
                    int nameLength { 0 };

                    occurrences.add (occurrence);

                    if (name != nullptr and end > offset and end <= contents.size() and contents.compare (offset, end - offset, name) == 0 and (end == contents.size() or not isIdentifierCharacter (contents.at (end))))
                        nameLength = static_cast<int> (end - offset);

                    const int nameStart { nameLength > 0 and contents.at (offset) == static_cast<char> (Chars::tilde) ? 1 : 0 };

                    const auto record { recordRows.size() / recordStride };

                    records.add (fileWord, static_cast<unsigned long long> (record));
                    recordRows.add (ling::HalfWords::pack (static_cast<int> (offset) + nameStart, nameLength - nameStart));
                    recordRows.add (ling::HalfWords::pack (static_cast<int> (line), static_cast<int> (column) + nameStart));
                    recordRows.add (ling::HalfWords::pack (role, type));
                    recordRows.add (symbolHash);
                    recordRows.add (ling::HalfWords::pack (hoverPosition, 0));
                    recordRows.add (ling::HalfWords::pack (typeSymbols.size(), 0));

                    return record;
                }
            }

            return invalidPosition;
        }

        int addHover (IndexLocation location, const char* symbol, Cursor cursor)
        {
            return addHover (libclang.indexLocSourceLocation (location), symbol, cursor);
        }

        int addHover (SourceLocation location, const char* symbol, Cursor cursor)
        {
            assert (symbol != nullptr);

            SourceFile file { nullptr };
            unsigned line { 0 };
            unsigned column { 0 };
            unsigned offset { 0 };

            libclang.getSpellingLocation (location, &file, &line, &column, &offset);

            if (libclang.isInvalid (static_cast<int> (libclang.getCursorKind (cursor))) == 0 and (file == nullptr or (not isForeign (file) and isKept (file, offset))))
            {
                const auto position { hoverPositions.size() / hoverPositionStride };

                hoverPositions.add (getFileWord (file));
                hoverPositions.add (ling::HalfWords::pack (static_cast<int> (line), static_cast<int> (column)));
                hoverPositions.add (ling::HalfWords::pack (static_cast<int> (offset), addCursor (cursors, cursor)));
                hoverPositions.add (getSymbolHash (symbol));
                hoverPositions.add (ling::HalfWords::pack (invalidPosition, 0));

                return position;
            }

            return invalidPosition;
        }

        bool isOutsideMacro (SourceLocation location) const
        {
            SourceFile spellingFile { nullptr };
            SourceFile expansionFile { nullptr };
            unsigned spellingOffset { 0 };
            unsigned expansionOffset { 0 };

            libclang.getSpellingLocation (location, &spellingFile, nullptr, nullptr, &spellingOffset);
            libclang.getExpansionLocation (location, &expansionFile, nullptr, nullptr, &expansionOffset);

            return spellingFile == expansionFile and spellingOffset == expansionOffset;
        }

        void addHint (SourceLocation location, const std::string& label, int type, bool paddingLeft, bool paddingRight)
        {
            SourceFile file { nullptr };
            unsigned line { 0 };
            unsigned column { 0 };

            libclang.getSpellingLocation (location, &file, &line, &column, nullptr);

            if (file != nullptr and isOutsideMacro (location) and not isForeign (file) and keptRanges.isEmpty())
            {
                const auto normalPath { getNormalPath (getText (libclang, libclang.getFileName (file))) };

                callbacks.addInlayHint (callbacks.context, normalPath.c_str(), static_cast<int> (line), static_cast<int> (column), label.c_str(), type, static_cast<int> (paddingLeft), static_cast<int> (paddingRight));
            }
        }

        void addInlayHint (Cursor argument, const std::string& label, int type, bool paddingLeft, bool paddingRight)
        {
            const auto extent { libclang.getCursorExtent (argument) };

            if (isOutsideMacro (libclang.getRangeEnd (extent)))
                addHint (libclang.getRangeStart (extent), label, type, paddingLeft, paddingRight);
        }

        std::string_view getPassing (SourceFile file, unsigned offset) const
        {
            const auto key { ling::Wyhash::mix (getFileWord (file), static_cast<unsigned long long> (offset)) };

            return passings.contains (key) ? texts.get (static_cast<int> (passings.at (key))) : std::string_view {};
        }
    };

    static std::string getText (const LibClang& libclang, OwnedString text)
    {
        const char* characters { libclang.getCString (text) };
        std::string result (characters != nullptr ? std::string_view (characters) : std::string_view {});

        libclang.disposeString (text);

        return result;
    }

    static unsigned long long getFileWord (SourceFile file)
    {
        return static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (file));
    }

    static SourceFile getSourceFile (unsigned long long word)
    {
        return reinterpret_cast<SourceFile> (static_cast<std::uintptr_t> (word));
    }

    static int addCursor (ling::Words& cursors, Cursor cursor)
    {
        const auto position { cursors.size() / cursorStride };

        cursors.add (ling::HalfWords::pack (static_cast<int> (cursor.type), cursor.xdata));
        cursors.add (static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (cursor.data[0])));
        cursors.add (static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (cursor.data[1])));
        cursors.add (static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (cursor.data[2])));
        return position;
    }

    static Cursor getCursor (const ling::Words& cursors, int position)
    {
        const auto row { position * cursorStride };

        return Cursor { static_cast<CursorType> (ling::HalfWords::unpackFirst (cursors.at (row))), ling::HalfWords::unpackSecond (cursors.at (row)),
                        { reinterpret_cast<const void*> (static_cast<std::uintptr_t> (cursors.at (row + 1))), reinterpret_cast<const void*> (static_cast<std::uintptr_t> (cursors.at (row + 2))), reinterpret_cast<const void*> (static_cast<std::uintptr_t> (cursors.at (row + 3))) } };
    }

    template <typename Function>
    static ChildVisitResult onChild (Cursor child, Cursor, ClientData clientData)
    {
        return (*static_cast<Function*> (clientData)) (child);
    }

    template <typename Function>
    static void applyToChildren (const LibClang& libclang, Cursor parent, Function function)
    {
        libclang.visitChildren (parent, onChild<Function>, &function);
    }

    static inline const ling::LookupTable hoverScopes {
        {
                { static_cast<int> (CursorType::unexposedDeclaration),               static_cast<int> (HoverScope::none) },
                { static_cast<int> (CursorType::classDeclaration),                   static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::structDeclaration),                  static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::unionDeclaration),                   static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::enumerationDeclaration),             static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::classTemplate),                      static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::classTemplatePartialSpecialization), static_cast<int> (HoverScope::record) },
                { static_cast<int> (CursorType::functionDeclaration),                static_cast<int> (HoverScope::function) },
                { static_cast<int> (CursorType::cxxMethod),                          static_cast<int> (HoverScope::function) },
                { static_cast<int> (CursorType::constructor),                        static_cast<int> (HoverScope::function) },
                { static_cast<int> (CursorType::destructor),                         static_cast<int> (HoverScope::function) },
                { static_cast<int> (CursorType::conversionFunction),                 static_cast<int> (HoverScope::function) },
                { static_cast<int> (CursorType::functionTemplate),                   static_cast<int> (HoverScope::function) },
        }
    };

    static int getHoverCursorType (const LibClang& libclang, Cursor cursor)
    {
        const int cursorType { libclang.getCursorKind (cursor) };
        const bool isTemplate { cursorType == static_cast<int> (CursorType::functionTemplate) or cursorType == static_cast<int> (CursorType::classTemplate) or cursorType == static_cast<int> (CursorType::classTemplatePartialSpecialization) };

        return isTemplate ? libclang.getTemplateCursorKind (cursor) : cursorType;
    }

    static std::string_view getHoverWord (const LibClang& libclang, Cursor cursor)
    {
        static const ling::AddressTable hoverWords {
            {
                { static_cast<int> (CursorType::unexposedDeclaration),           "variable" },
                { static_cast<int> (CursorType::cursorNamespace),                "namespace" },
                { static_cast<int> (CursorType::namespaceAlias),                 "namespace-alias" },
                { static_cast<int> (CursorType::classDeclaration),               "class" },
                { static_cast<int> (CursorType::structDeclaration),              "struct" },
                { static_cast<int> (CursorType::unionDeclaration),               "union" },
                { static_cast<int> (CursorType::enumerationDeclaration),         "enum" },
                { static_cast<int> (CursorType::enumerationConstantDeclaration), "enumerator" },
                { static_cast<int> (CursorType::typeDefinitionDeclaration),      "type-alias" },
                { static_cast<int> (CursorType::typeAliasDeclaration),           "type-alias" },
                { static_cast<int> (CursorType::functionDeclaration),            "function" },
                { static_cast<int> (CursorType::cxxMethod),                      "instance-method" },
                { static_cast<int> (CursorType::constructor),                    "constructor" },
                { static_cast<int> (CursorType::destructor),                     "destructor" },
                { static_cast<int> (CursorType::conversionFunction),             "conversion-func" },
                { static_cast<int> (CursorType::fieldDeclaration),               "field" },
                { static_cast<int> (CursorType::variableDeclaration),            "variable" },
                { static_cast<int> (CursorType::parameterDeclaration),           "param" },
                { static_cast<int> (CursorType::templateTypeParameter),          "template-type-param" },
                { static_cast<int> (CursorType::nonTypeTemplateParameter),       "non-type-template-param" },
                { static_cast<int> (CursorType::templateTemplateParameter),      "template-template-param" },
                { static_cast<int> (CursorType::usingDeclaration),               "using" },
                { static_cast<int> (CursorType::macroDefinition),                "macro" },
            }
        };
        static const ling::AddressTable hoverStaticWords {
            {
                { static_cast<int> (CursorType::unexposedDeclaration), "" },
                { static_cast<int> (CursorType::cxxMethod),            "static-method" },
                { static_cast<int> (CursorType::variableDeclaration),  "static-property" },
            }
        };

        const int hoverCursorType { getHoverCursorType (libclang, cursor) };
        const bool isStaticFunction { hoverCursorType == static_cast<int> (CursorType::cxxMethod) and libclang.isStaticMethod (cursor) != 0 };
        const bool isStaticVariable { hoverCursorType == static_cast<int> (CursorType::variableDeclaration) and static_cast<HoverScope> (hoverScopes[libclang.getCursorKind (libclang.getCursorSemanticParent (cursor))]) == HoverScope::record };

        return isStaticFunction or isStaticVariable ? static_cast<const char*> (hoverStaticWords[hoverCursorType]) : static_cast<const char*> (hoverWords[hoverCursorType]);
    }

    static std::string getHoverOwnerName (const LibClang& libclang, Cursor owner)
    {
        std::string name;

        if (libclang.isAnonymous (owner) == 0)
            name = getText (libclang, libclang.getCursorSpelling (owner));
        else if (owner.type != CursorType::enumerationDeclaration)
            name = std::string (HoverLabel::anonymous) + static_cast<char> (Chars::space) + std::string (getHoverWord (libclang, owner)) + HoverLabel::anonymousClose;

        return name;
    }

    static std::string getHoverScope (const LibClang& libclang, Cursor cursor)
    {
        const char space { static_cast<char> (Chars::space) };
        ling::Texts ownerNames;
        ling::Texts namespaceNames;
        const auto getJoined { [] (const ling::Texts& names)
        {
            std::string joined;

            for (int position { names.size() - 1 }; position >= 0; --position)
            {
                const auto name { names.get (position) };

                if (not name.empty()) joined += std::string (joined.empty() ? std::string_view {} : std::string_view (HoverLabel::scopeSeparator)) + std::string (name);
            }

            return joined;
        } };

        for (auto parent { libclang.getCursorSemanticParent (cursor) }; libclang.isInvalid (static_cast<int> (parent.type)) == 0 and parent.type != CursorType::translationUnit; parent = libclang.getCursorSemanticParent (parent))
        {
            if (parent.type == CursorType::cursorNamespace) { if (libclang.isInlineNamespace (parent) == 0) namespaceNames.add (getText (libclang, libclang.getCursorSpelling (parent))); }
            else if (static_cast<HoverScope> (hoverScopes[static_cast<int> (parent.type)]) != HoverScope::none) ownerNames.add (getHoverOwnerName (libclang, parent));
        }

        const auto owners { getJoined (ownerNames) };
        const auto namespaces { getJoined (namespaceNames) };

        if (not owners.empty()) return std::string (HoverLabel::scope) + space + owners;
        if (not namespaces.empty()) return std::string (HoverLabel::namespaceScope) + space + namespaces;
        return {};
    }

    static constexpr std::string_view horizontalSpaces { " \t" };
    static constexpr std::string_view lineSpaces { " \t\r" };

    static std::size_t getMarkerLength (std::string_view line, bool isInBlock)
    {
        const auto markerStart { line.find_first_not_of (horizontalSpaces) };
        const auto isByteAt { [&line] (std::size_t position, int byte) { return position < line.size() and line.at (position) == byte; } };
        const bool isMarked { not isInBlock and isByteAt (markerStart, Chars::slash) };
        const bool isBlockStart { isMarked and isByteAt (markerStart + 1, Chars::asterisk) };
        const bool isLineStart { isMarked and isByteAt (markerStart + 1, Chars::slash) };
        std::size_t length { 0 };

        if (isInBlock) length = isByteAt (markerStart, Chars::asterisk) and not isByteAt (markerStart + 1, Chars::slash) ? markerStart + 1 : 0;
        else if (isBlockStart or isLineStart) length = markerStart + 2;

        if (isBlockStart) length += (isByteAt (length, Chars::asterisk) and not isByteAt (length + 1, Chars::slash)) or isByteAt (length, Chars::exclamation) ? 1 : 0;
        if (isLineStart) length += isByteAt (length, Chars::slash) or isByteAt (length, Chars::exclamation) ? 1 : 0;
        if (isBlockStart or isLineStart) length += isByteAt (length, Chars::lessThan) ? 1 : 0;

        return length;
    }

    static std::string getFormattedComment (std::string_view raw)
    {
        std::string formatted;
        std::size_t indentColumn { 0 };
        bool isInBlock { false };

        for (bool isFirstLine { true }; not raw.empty(); isFirstLine = false)
        {
            const auto line { raw.substr (0, std::min (raw.find (static_cast<char> (Chars::newline)), raw.size())) };
            const auto blockOpen { line.find (Chars::cssCommentOpen) };
            const bool isBlockStart { not isInBlock and blockOpen != std::string_view::npos and blockOpen == line.find_first_not_of (horizontalSpaces) };
            const auto skip { getMarkerLength (line, isInBlock) };
            const auto closing { isInBlock or isBlockStart ? line.find (Chars::cssCommentClose, skip) : std::string_view::npos };
            const auto text { line.substr (skip, std::min (closing, line.size()) - skip) };
            const auto whitespaceLength { std::min (text.find_first_not_of (horizontalSpaces), text.size()) };
            const auto skipLength { isFirstLine ? whitespaceLength : std::min (whitespaceLength, indentColumn > skip ? indentColumn - skip : std::size_t { 0 }) };

            raw.remove_prefix (std::min (line.size() + 1, raw.size()));
            isInBlock = (isInBlock or isBlockStart) and closing == std::string_view::npos;

            if (isFirstLine and not text.empty()) indentColumn = skip + whitespaceLength;
            formatted.append (text.substr (skipLength)).push_back (static_cast<char> (Chars::newline));
        }

        formatted.erase (formatted.find_last_not_of (static_cast<char> (Chars::newline)) + 1);

        return formatted;
    }

    static bool isParagraphEnd (std::string_view line, std::string_view rest)
    {
        static constexpr std::string_view sentenceEnds { ".:,;!?" };
        static constexpr std::string_view listStarts { "-*@\\>#`" };
        static constexpr std::string_view digits { "0123456789" };
        const auto next { rest.substr (std::min (rest.find_first_not_of (lineSpaces), rest.size())) };
        const auto lastByte { line.find_last_not_of (lineSpaces) };
        const auto digitsEnd { next.find_first_not_of (digits) };
        const bool isNumbered { digitsEnd > 0 and digitsEnd < next.size() and (next.at (digitsEnd) == Chars::dot or next.at (digitsEnd) == Chars::closeParen) };
        const bool isBreakNext { not next.empty() and (next.front() == Chars::newline or listStarts.find (next.front()) != std::string_view::npos or isNumbered) };
        const bool isSentenceEnd { lastByte != std::string_view::npos and sentenceEnds.find (line.at (lastByte)) != std::string_view::npos };

        return isBreakNext or isSentenceEnd;
    }

    static std::string getCommentParagraphs (std::string_view formatted)
    {
        static constexpr std::string_view blankBytes { "/*-= \t\r\n" };
        std::string paragraphs;
        std::string paragraph;
        std::string_view rest { formatted.find_first_not_of (blankBytes) == std::string_view::npos ? std::string_view {} : formatted };

        while (not rest.empty())
        {
            auto line { rest.substr (0, std::min (rest.find (static_cast<char> (Chars::newline)), rest.size())) };

            rest.remove_prefix (std::min (line.size() + 1, rest.size()));
            line.remove_prefix (std::min (line.find_first_not_of (lineSpaces), line.size()));
            paragraph.append (static_cast<std::size_t> (not (paragraph.empty() or line.empty())), static_cast<char> (Chars::space)).append (line);

            if ((rest.empty() or isParagraphEnd (line, rest)) and not paragraph.empty())
            {
                std::replace_if (paragraph.begin(), paragraph.end(), [] (char byte) { return lineSpaces.find (byte) != std::string_view::npos; }, static_cast<char> (Chars::space));
                paragraph.erase (std::unique (paragraph.begin(), paragraph.end(), [] (char first, char second) { return first == Chars::space and second == Chars::space; }), paragraph.end());
                paragraph.erase (paragraph.find_last_not_of (static_cast<char> (Chars::space)) + 1);
                paragraphs.append (static_cast<std::size_t> (not paragraphs.empty()), static_cast<char> (Chars::newline)).append (paragraph);
                paragraph.clear();
            }
        }

        return paragraphs;
    }

    static unsigned getInitializerTokenCount (IndexContext& context, Cursor variable)
    {
        unsigned tokenCount { 0 };

        applyToChildren (context.libclang, variable, [&context, &tokenCount, variable] (Cursor child)
        {
            if (child.type >= CursorType::unexposedExpression and child.type < CursorType::firstStatement)
            {
                SourceToken* tokens { nullptr };
                unsigned childTokenCount { 0 };

                context.libclang.tokenize (context.libclang.getCursorTranslationUnit (variable), context.libclang.getCursorExtent (child), &tokens, &childTokenCount);
                context.libclang.disposeTokens (context.libclang.getCursorTranslationUnit (variable), tokens, childTokenCount);
                tokenCount = childTokenCount;
            }

            return ChildVisitResult::visitContinue;
        });

        return tokenCount;
    }

    static bool isTokenByte (const LibClang& libclang, TranslationUnit translationUnit, SourceToken token, int byte)
    {
        const auto spelling { getText (libclang, libclang.getTokenSpelling (translationUnit, token)) };

        return spelling.size() == 1 and static_cast<int> (spelling.at (0)) == byte;
    }

    static unsigned getClosingIndex (const LibClang& libclang, TranslationUnit translationUnit, SourceToken* tokens, unsigned tokenCount, unsigned open, int openByte, int closeByte)
    {
        assert (open < tokenCount);

        int depth { 0 };
        unsigned index { open };

        do
        {
            depth += static_cast<int> (isTokenByte (libclang, translationUnit, tokens[index], openByte)) - static_cast<int> (isTokenByte (libclang, translationUnit, tokens[index], closeByte));
            ++index;
        }
        while (depth > 0 and index < tokenCount);

        return index - 1;
    }

    static SourceRange getDefinitionRange (IndexContext& context, Cursor cursor)
    {
        static const ling::LookupTable scopeDefinitionTypes {
            {
                { static_cast<int> (CursorType::unexposedDeclaration),               false },
                { static_cast<int> (CursorType::classDeclaration),                   true },
                { static_cast<int> (CursorType::structDeclaration),                  true },
                { static_cast<int> (CursorType::unionDeclaration),                   true },
                { static_cast<int> (CursorType::enumerationDeclaration),             true },
                { static_cast<int> (CursorType::cursorNamespace),                    true },
                { static_cast<int> (CursorType::classTemplate),                      true },
                { static_cast<int> (CursorType::classTemplatePartialSpecialization), true },
            }
        };

        const auto& libclang { context.libclang };
        const auto translationUnit { libclang.getCursorTranslationUnit (cursor) };
        const auto extent { libclang.getCursorExtent (cursor) };
        SourceFile extentFile { nullptr };
        unsigned extentStart { 0 };

        libclang.getExpansionLocation (libclang.getRangeStart (extent), &extentFile, nullptr, nullptr, &extentStart);

        const bool isScopeDefinition { scopeDefinitionTypes[static_cast<int> (cursor.type)] != 0 };
        const bool isLongInitializer { cursor.type == CursorType::variableDeclaration and getInitializerTokenCount (context, cursor) > static_cast<unsigned> (ToolchainValue::initializerTokenLimit) };
        const bool isObjCInterface { cursor.type == CursorType::objCInterfaceDeclaration };
        SourceLocation bodyStart {};
        bool hasBody { false };

        applyToChildren (libclang, cursor, [&libclang, extentFile, extentStart, &bodyStart, &hasBody] (Cursor child)
        {
            if (child.type == CursorType::compoundStatement)
            {
                const auto start { libclang.getRangeStart (libclang.getCursorExtent (child)) };
                SourceFile bodyFile { nullptr };
                unsigned bodyOffset { 0 };

                libclang.getExpansionLocation (start, &bodyFile, nullptr, nullptr, &bodyOffset);

                if (bodyFile == extentFile and bodyOffset > extentStart)
                {
                    bodyStart = start;
                    hasBody = true;
                }
            }

            return ChildVisitResult::visitContinue;
        });

        SourceRange definitionRange { extent };

        if (hasBody or isScopeDefinition or isLongInitializer or isObjCInterface)
        {
            SourceToken* tokens { nullptr };
            unsigned tokenCount { 0 };

            libclang.tokenize (translationUnit, hasBody ? libclang.getRange (libclang.getRangeStart (extent), bodyStart) : extent, &tokens, &tokenCount);

            unsigned cutIndex { tokenCount };

            if (isObjCInterface)
            {
                const auto nameStart { libclang.getRangeStart (libclang.getSpellingNameRange (cursor, 0, 0)) };
                unsigned index { 0 };

                while (index < tokenCount and libclang.equalLocations (libclang.getRangeStart (libclang.getTokenExtent (translationUnit, tokens[index])), nameStart) == 0)
                    ++index;

                ++index;

                while (index < tokenCount and (isTokenByte (libclang, translationUnit, tokens[index], Chars::lessThan) or isTokenByte (libclang, translationUnit, tokens[index], Chars::colon)))
                {
                    if (isTokenByte (libclang, translationUnit, tokens[index], Chars::colon))
                        index += 2;
                    else
                        index = getClosingIndex (libclang, translationUnit, tokens, tokenCount, index, Chars::lessThan, Chars::greaterThan) + 1;
                }

                cutIndex = index;
            }
            else if (hasBody)
            {
                cutIndex = tokenCount > 0 and libclang.equalLocations (libclang.getRangeStart (libclang.getTokenExtent (translationUnit, tokens[tokenCount - 1])), bodyStart) != 0 ? tokenCount - 1 : tokenCount;
            }
            else
            {
                for (unsigned index { 0 }; index < tokenCount and cutIndex == tokenCount; ++index)
                    if (isTokenByte (libclang, translationUnit, tokens[index], Chars::openBrace) or (isLongInitializer and isTokenByte (libclang, translationUnit, tokens[index], Chars::equals)))
                        cutIndex = index;
            }

            assert (cutIndex > 0 or cutIndex == tokenCount);

            if (cutIndex < tokenCount or (hasBody and tokenCount > 0))
            {
                const auto rangeEnd { libclang.getRangeEnd (libclang.getTokenExtent (translationUnit, tokens[cutIndex - 1])) };
                SourceFile endFile { nullptr };

                libclang.getExpansionLocation (rangeEnd, &endFile, nullptr, nullptr, nullptr);

                if (endFile == extentFile)
                    definitionRange = libclang.getRange (libclang.getRangeStart (extent), rangeEnd);
            }

            libclang.disposeTokens (translationUnit, tokens, tokenCount);
        }

        return definitionRange;
    }

    static std::string getHoverDesugaredType (const LibClang& libclang, ValueType type)
    {
        const char space { static_cast<char> (Chars::space) };
        bool isAka { false };
        bool isConst { false };
        bool isVolatile { false };
        bool isDesugaring { true };

        while (isDesugaring)
        {
            const auto underlying { type.type == ValueCategory::typeDefinition ? libclang.getTypedefDeclUnderlyingType (libclang.getTypeDeclaration (type)) : type };
            const bool isOpaque { underlying.type == ValueCategory::vector or underlying.type == ValueCategory::extendedVector or (underlying.type == ValueCategory::record and libclang.isAnonymous (libclang.getTypeDeclaration (underlying)) != 0) };

            isConst = isConst or libclang.isConstQualifiedType (type) != 0;
            isVolatile = isVolatile or libclang.isVolatileQualifiedType (type) != 0;

            if (type.type == ValueCategory::elaborated) type = libclang.getNamedType (type);
            else if (type.type == ValueCategory::attributed) type = libclang.getModifiedType (type);
            else if (type.type == ValueCategory::typeDefinition and not isOpaque) { type = underlying; isAka = true; }
            else isDesugaring = false;
        }

        const bool isPointerLike { type.type == ValueCategory::pointer or type.type == ValueCategory::lValueReference or type.type == ValueCategory::rValueReference };
        const auto pointee { isPointerLike ? getHoverDesugaredType (libclang, libclang.getPointeeType (type)) : std::string() };
        const char* suffix { type.type == ValueCategory::pointer ? HoverLabel::akaPointer : type.type == ValueCategory::lValueReference ? HoverLabel::akaReference : HoverLabel::akaRvalueReference };
        const auto text { pointee.empty() ? getText (libclang, libclang.getTypeSpelling (libclang.getUnqualifiedType (type))) : pointee + space + suffix };
        const auto qualifiers { (isConst ? std::string (HoverLabel::passedConst) + space : std::string()) + (isVolatile ? std::string (HoverLabel::volatileQualifier) + space : std::string()) };

        return isAka or not pointee.empty() ? qualifiers + text : std::string();
    }

    static std::string getHoverType (const LibClang& libclang, ValueType type, bool isAkaShown)
    {
        const char space { static_cast<char> (Chars::space) };
        const bool isTag { type.type == ValueCategory::record or type.type == ValueCategory::enumeration };
        const bool isQualified { libclang.isConstQualifiedType (type) != 0 or libclang.isVolatileQualifiedType (type) != 0 or libclang.isRestrictQualifiedType (type) != 0 };
        const auto spelling { getText (libclang, libclang.getTypeSpelling (type)) };
        const auto aka { isAkaShown ? getHoverDesugaredType (libclang, type) : std::string() };
        const auto text { isTag and not isQualified ? std::string (getHoverWord (libclang, libclang.getTypeDeclaration (type))) + space + spelling : spelling };

        return aka.empty() ? text : text + space + HoverLabel::akaOpen + space + aka + HoverLabel::akaClose;
    }

    static std::string getHoverName (const LibClang& libclang, Cursor cursor)
    {
        const auto lexicalParent { libclang.getCursorLexicalParent (cursor) };
        const bool isSpecialization { static_cast<HoverScope> (hoverScopes[libclang.getCursorKind (cursor)]) == HoverScope::record and libclang.isInvalid (static_cast<int> (libclang.getSpecializedCursorTemplate (cursor).type)) == 0 };
        std::string qualifier;

        for (auto parent { libclang.getCursorSemanticParent (cursor) }; libclang.equalCursors (parent, lexicalParent) == 0 and libclang.isInvalid (static_cast<int> (parent.type)) == 0 and parent.type != CursorType::translationUnit; parent = libclang.getCursorSemanticParent (parent))
            qualifier = getText (libclang, libclang.getCursorSpelling (parent)) + HoverLabel::scopeSeparator + qualifier;

        return qualifier + getText (libclang, isSpecialization ? libclang.getCursorDisplayName (cursor) : libclang.getCursorSpelling (cursor));
    }

    static std::string getEnumeratorName (IndexContext& context, Cursor enumeration, long long value)
    {
        std::string enumeratorName;

        applyToChildren (context.libclang, enumeration, [&context, &enumeratorName, value] (Cursor child)
        {
            if (child.type == CursorType::enumerationConstantDeclaration and context.libclang.getEnumConstantDeclValue (child) == value)
            {
                enumeratorName = getText (context.libclang, context.libclang.getCursorSpelling (child));
                return ChildVisitResult::visitBreak;
            }

            return ChildVisitResult::visitContinue;
        });

        return enumeratorName;
    }

    static std::string getHoverValue (IndexContext& context, Cursor cursor)
    {
        const char space { static_cast<char> (Chars::space) };
        const int cursorType { context.libclang.getCursorKind (cursor) };
        const auto result { cursorType == static_cast<int> (CursorType::variableDeclaration) or cursorType == static_cast<int> (CursorType::fieldDeclaration) ? context.libclang.evaluate (cursor) : nullptr };
        std::string line;

        if (result != nullptr)
        {
            if (context.libclang.getEvalResultKind (result) == static_cast<int> (EvaluationResultType::integer))
            {
                const bool isUnsigned { context.libclang.isEvalResultUnsigned (result) != 0 };
                const long long number { isUnsigned ? static_cast<long long> (context.libclang.getEvalResultAsUnsigned (result)) : context.libclang.getEvalResultAsLongLong (result) };
                const bool isNegative { not isUnsigned and number < 0 };
                const auto bits { static_cast<unsigned long long> (number) };
                const auto type { context.libclang.getCanonicalType (context.libclang.getCursorType (cursor)) };
                const auto enumerator { type.type == ValueCategory::enumeration ? getEnumeratorName (context, context.libclang.getTypeDeclaration (type), number) : std::string() };
                const bool isHex { not enumerator.empty() or isNegative or bits >= static_cast<unsigned long long> (ToolchainValue::hexThreshold) };
                std::ostringstream hex;

                hex << std::hex << (isNegative and number >= std::numeric_limits<std::int32_t>::min() ? static_cast<std::uint32_t> (number) : bits);
                line = std::string (HoverLabel::value) + space + (enumerator.empty() ? (isUnsigned ? std::to_string (bits) : std::to_string (number)) : enumerator);
                line += (isHex ? space + std::string (HoverLabel::valueOpen) + HoverLabel::hexPrefix + hex.str() + HoverLabel::valueClose : std::string()) + static_cast<char> (Chars::newline);
            }

            context.libclang.disposeEvalResult (result);
        }

        return line;
    }

    static std::string getHoverParameters (IndexContext& context, Cursor cursor)
    {
        const char space { static_cast<char> (Chars::space) };
        const char newline { static_cast<char> (Chars::newline) };
        const std::string defaultMarker (space + std::string (HoverLabel::defaultValue) + space);
        std::string parameters;

        const auto canonical { context.libclang.getCanonicalCursor (cursor) };

        for (int index { 0 }; index < context.libclang.getNumArguments (cursor); ++index)
        {
            const auto parameter { context.libclang.getArgument (cursor, static_cast<unsigned> (index)) };
            const auto canonicalParameter { context.libclang.getArgument (canonical, static_cast<unsigned> (index)) };
            const auto parameterType { context.libclang.getCursorType (parameter) };
            const auto aka { getHoverDesugaredType (context.libclang, parameterType) };
            const auto canonicalName { getText (context.libclang, context.libclang.getCursorSpelling (canonicalParameter)) };
            auto name { getText (context.libclang, context.libclang.getCursorSpelling (parameter)) };

            if (name.empty()) name = canonicalName;

            const auto definitionRange { context.libclang.getCursorExtent (canonicalParameter) };
            SourceFile definitionFile { nullptr };
            unsigned definitionStart { 0 };
            unsigned definitionEnd { 0 };
            unsigned nameStart { 0 };

            context.libclang.getSpellingLocation (context.libclang.getRangeStart (definitionRange), &definitionFile, nullptr, nullptr, &definitionStart);
            context.libclang.getSpellingLocation (context.libclang.getRangeEnd (definitionRange), nullptr, nullptr, nullptr, &definitionEnd);
            context.libclang.getSpellingLocation (context.libclang.getCursorLocation (canonicalParameter), nullptr, nullptr, nullptr, &nameStart);

            const bool isEndingAtName { not canonicalName.empty() and definitionEnd == nameStart + canonicalName.size() };
            const auto contents { definitionFile != nullptr and not isEndingAtName ? context.getOrCreateFileContents (definitionFile) : std::string_view {} };
            const std::string_view definition { definitionEnd <= contents.size() and definitionStart <= definitionEnd ? contents.substr (definitionStart, definitionEnd - definitionStart) : std::string_view {} };
            const auto defaultStart { definition.find (defaultMarker) };

            parameters += (parameters.empty() ? std::string() : std::string (1, newline)) + HoverLabel::bullet + space + getHoverType (context.libclang, parameterType, false);
            parameters += name.empty() ? std::string() : space + name;
            parameters += defaultStart == std::string::npos ? std::string() : std::string (definition.substr (defaultStart));
            parameters += aka.empty() ? std::string() : space + std::string (HoverLabel::akaOpen) + space + aka + HoverLabel::akaClose;
        }

        return parameters;
    }

    static std::string getHoverComment (const LibClang& libclang, Cursor cursor)
    {
        const auto getParagraphs { [&libclang] (Cursor commentCursor)
        {
            return getCommentParagraphs (getFormattedComment (getText (libclang, libclang.getRawCommentText (commentCursor))));
        } };
        const auto comment { getParagraphs (libclang.getCanonicalCursor (cursor)) };

        return comment.empty() ? getParagraphs (cursor) : comment;
    }

    static std::string getHoverLines (IndexContext& context, Cursor cursor)
    {
        static const ling::LookupTable hoverTypes {
            {
                { static_cast<int> (CursorType::unexposedDeclaration),           static_cast<int> (HoverType::none) },
                { static_cast<int> (CursorType::variableDeclaration),            static_cast<int> (HoverType::value) },
                { static_cast<int> (CursorType::fieldDeclaration),               static_cast<int> (HoverType::value) },
                { static_cast<int> (CursorType::parameterDeclaration),           static_cast<int> (HoverType::value) },
                { static_cast<int> (CursorType::enumerationConstantDeclaration), static_cast<int> (HoverType::value) },
                { static_cast<int> (CursorType::nonTypeTemplateParameter),       static_cast<int> (HoverType::value) },
                { static_cast<int> (CursorType::typeDefinitionDeclaration),      static_cast<int> (HoverType::alias) },
                { static_cast<int> (CursorType::typeAliasDeclaration),           static_cast<int> (HoverType::alias) },
            }
        };

        const char space { static_cast<char> (Chars::space) };
        const char newline { static_cast<char> (Chars::newline) };
        const int cursorType { context.libclang.getCursorKind (cursor) };
        const int hoverCursorType { getHoverCursorType (context.libclang, cursor) };
        const bool isFunction { static_cast<HoverScope> (hoverScopes[hoverCursorType]) == HoverScope::function };
        const bool hasResult { isFunction and hoverCursorType != static_cast<int> (CursorType::constructor) and hoverCursorType != static_cast<int> (CursorType::destructor) and hoverCursorType != static_cast<int> (CursorType::conversionFunction) };
        const auto parameters { isFunction ? getHoverParameters (context, cursor) : std::string() };
        const auto type { static_cast<HoverType> (hoverTypes[cursorType]) == HoverType::alias ? context.libclang.getCanonicalType (context.libclang.getTypedefDeclUnderlyingType (cursor)) : context.libclang.getCursorType (cursor) };
        std::string lines;

        lines += hasResult ? std::string (HoverLabel::arrow) + space + getHoverType (context.libclang, context.libclang.getCursorResultType (cursor), true) + newline : std::string();
        lines += parameters.empty() ? std::string() : std::string (HoverLabel::parameters) + newline + parameters + newline;
        lines += static_cast<HoverType> (hoverTypes[cursorType]) == HoverType::none ? std::string() : std::string (HoverLabel::type) + space + getHoverType (context.libclang, type, true) + newline;
        lines += cursorType == static_cast<int> (CursorType::enumerationConstantDeclaration) ? std::string (HoverLabel::value) + space + std::to_string (context.libclang.getEnumConstantDeclValue (cursor)) + newline : std::string();
        lines += getHoverValue (context, cursor);

        return lines;
    }

    static std::string getHoverBlock (const LibClang& libclang, Cursor cursor, bool hasDefinition)
    {
        static const ling::AddressTable hoverAccess {
            {
                { static_cast<int> (AccessSpecifier::cxxInvalidAccessSpecifier), "" },
                { static_cast<int> (AccessSpecifier::cxxPublic),                 "public" },
                { static_cast<int> (AccessSpecifier::cxxProtected),              "protected" },
                { static_cast<int> (AccessSpecifier::cxxPrivate),                "private" },
            }
        };

        const char space { static_cast<char> (Chars::space) };
        const char newline { static_cast<char> (Chars::newline) };
        const char colon { static_cast<char> (Chars::colon) };
        std::string block;

        if (hasDefinition)
        {
            const auto scope { getHoverScope (libclang, cursor) };
            const std::string access (static_cast<const char*> (hoverAccess[libclang.getCXXAccessSpecifier (cursor)]));

            block = (scope.empty() ? std::string() : scope + newline) + (access.empty() ? std::string() : access + colon + space);
            block += cursor.type == CursorType::macroDefinition ? std::string (HoverLabel::define) + space : std::string();
        }

        return block;
    }

    static int getOrCreateHoverParts (IndexContext& context, Cursor cursor, bool hasDefinition)
    {
        const auto key { static_cast<unsigned long long> (context.libclang.hashCursor (cursor)) };

        for (int candidate { 0 }; candidate < context.hoverParts.getSize (key); ++candidate)
        {
            const auto word { context.hoverParts.at (key, candidate) };

            if (context.libclang.equalCursors (getCursor (context.cursors, ling::HalfWords::unpackFirst (word)), cursor) != 0)
                return ling::HalfWords::unpackSecond (word);
        }

        const std::string word (getHoverWord (context.libclang, cursor));
        const auto name { getHoverName (context.libclang, cursor) };
        const auto lines { getHoverLines (context, cursor) };
        const auto comment { context.libclang.getCursorKind (cursor) == static_cast<int> (CursorType::cursorNamespace) ? std::string() : getHoverComment (context.libclang, cursor) };
        const auto block { getHoverBlock (context.libclang, cursor, hasDefinition) };
        const auto parts { context.texts.add (word.empty() ? name : word + static_cast<char> (Chars::space) + name) };

        context.texts.add (lines);
        context.texts.add (comment);
        context.texts.add (block);
        context.hoverParts.add (key, ling::HalfWords::pack (addCursor (context.cursors, cursor), parts));

        return parts;
    }

    static std::string getHover (const IndexContext& context, int parts, std::string_view passing, std::string_view provider, bool hasDefinition)
    {
        const char space { static_cast<char> (Chars::space) };
        const char newline { static_cast<char> (Chars::newline) };
        const std::string paragraphBreak { newline, newline };
        const auto comment { context.texts.get (parts + HoverPart::comment) };
        const auto block { context.texts.get (parts + HoverPart::block) };
        std::string lines (context.texts.get (parts + HoverPart::lines));
        std::string text (context.texts.get (parts + HoverPart::title));

        lines += passing.empty() ? std::string() : std::string (passing) + newline;
        lines += comment.empty() ? std::string() : std::string (comment) + newline;
        lines.erase (lines.find_last_not_of (newline) + 1);

        text += provider.empty() ? std::string() : newline + std::string (HoverLabel::providedBy) + space + std::string (provider);
        text += lines.empty() ? std::string() : paragraphBreak + lines;
        text += hasDefinition or not block.empty() ? paragraphBreak + std::string (block) : std::string();

        return text;
    }

    static inline const ling::LookupTable definitionTypes {
        {
                { static_cast<int> (CursorType::unexposedDeclaration),   false },
                { static_cast<int> (CursorType::structDeclaration),      true },
                { static_cast<int> (CursorType::unionDeclaration),       true },
                { static_cast<int> (CursorType::classDeclaration),       true },
                { static_cast<int> (CursorType::enumerationDeclaration), true },
                { static_cast<int> (CursorType::classTemplate),          true },
                { static_cast<int> (CursorType::functionTemplate),       true },
        }
    };

    static inline const ling::LookupTable templateParameterTypes {
        {
                { static_cast<int> (CursorType::unexposedDeclaration),      0 },
                { static_cast<int> (CursorType::templateTypeParameter),     map::SyntaxTokenType::classToken },
                { static_cast<int> (CursorType::nonTypeTemplateParameter),  map::SyntaxTokenType::variable },
                { static_cast<int> (CursorType::templateTemplateParameter), map::SyntaxTokenType::classToken },
        }
    };

    static void addSearchDirectory (IndexContext& context, const std::filesystem::path& workingDirectory, std::string_view value, int group)
    {
        context.searchDirectories.add (ling::HalfWords::pack (context.texts.add (getNormalPath ((workingDirectory / std::string (value)).string())), group));
    }

    static void addSearchDirectories (IndexContext& context, const ling::Pointers& commandLine, const char* directory)
    {
        static const ling::LookupTable searchRanks {
            {
                { SearchGroup::quoted,          0 },
                { SearchGroup::angled,          1 },
                { SearchGroup::angledFramework, 1 },
                { SearchGroup::system,          2 },
                { SearchGroup::systemFramework, 2 },
                { SearchGroup::after,           3 },
            }
        };

        const std::filesystem::path workingDirectory (directory);
        const std::string_view sdkFlag { getSdkFlags().contains (currentPlatform) ? std::string_view (static_cast<const char*> (getSdkFlags().getAddress (currentPlatform))) : std::string_view {} };
        std::string sysroot;

        for (int position { 0 }; position < commandLine.size(); ++position)
        {
            const std::string_view argument { commandLine.at (position) };
            const std::string_view next { position + 1 < commandLine.size() ? std::string_view (commandLine.at (position + 1)) : std::string_view {} };

            getSearchFlags().applyToEntries ([&argument, &context, &next, &workingDirectory] (std::string_view key, unsigned long long word)
            {
                if (argument.compare (0, key.size(), key) == 0) addSearchDirectory (context, workingDirectory, argument.size() > key.size() ? argument.substr (key.size()) : next, static_cast<int> (word));
            });

            if (not sdkFlag.empty() and argument.compare (sdkFlag) == 0) sysroot = next;
        }

        if (not sysroot.empty())
        {
            addSearchDirectory (context, workingDirectory, (std::filesystem::path (sysroot) / ToolchainWord::sdkIncludeDirectory).string(), SearchGroup::system);
            addSearchDirectory (context, workingDirectory, (std::filesystem::path (sysroot) / ToolchainWord::sdkFrameworkDirectory).string(), SearchGroup::systemFramework);
        }

        context.searchDirectories.sort ([] (unsigned long long first, unsigned long long second)
        {
            return searchRanks[ling::HalfWords::unpackSecond (first)] < searchRanks[ling::HalfWords::unpackSecond (second)];
        });
    }

    static void onInclusion (SourceFile includedFile, SourceLocation* inclusionStack, unsigned includeLength, ClientData clientData)
    {
        auto& context { *static_cast<IndexContext*> (clientData) };

        if (includeLength > 0)
        {
            SourceFile includer { nullptr };
            unsigned offset { 0 };

            context.libclang.getFileLocation (*inclusionStack, &includer, nullptr, nullptr, &offset);

            if (includer != nullptr)
            {
                context.includers.add (getFileWord (includedFile), getFileWord (includer));

                if (not context.isForeign (includer))
                {
                    const auto contents { context.getOrCreateFileContents (includer) };
                    const auto headerName { getHeaderName (contents.substr (std::min (static_cast<std::size_t> (offset), contents.size()), ToolchainValue::sniffByteCount)) };

                    if (not headerName.empty())
                    {
                        const int spelledText { context.texts.add (headerName.substr (1, headerName.size() - 2)) };

                        context.includeDirectives.add (getFileWord (includer), getFileWord (includedFile));
                        context.includeDirectives.add (getFileWord (includer), ling::HalfWords::pack (spelledText, headerName.front() == Chars::lessThan ? 1 : 0));
                    }
                }
            }
        }
    }

    template <typename Function>
    static RangeVisitResult onPrecompiledInclusion (void* clientData, Cursor cursor, SourceRange)
    {
        (*static_cast<Function*> (clientData)) (cursor);

        return RangeVisitResult::visitContinue;
    }

    template <typename Function>
    static void applyToInclusions (const LibClang& libclang, TranslationUnit translationUnit, SourceFile file, Function function)
    {
        libclang.findIncludesInFile (translationUnit, file, { &function, onPrecompiledInclusion<Function> });
    }

    static int getArgumentPosition (const ling::Pointers& commandLine, std::string_view argument, int start)
    {
        for (int position { start }; position < commandLine.size(); ++position)
            if (argument.compare (commandLine.at (position)) == 0) return position;

        return commandLine.size();
    }

    static std::shared_ptr<const PrecompiledHeader> getOrCreatePrecompiledHeader (const LibClang& libclang, TranslationUnit translationUnit, const std::string& path, std::filesystem::file_time_type time, const char* wrapper, const PrecompiledHeader* baseHeader, bool isTextual)
    {
        static constexpr std::size_t maxCachedHeaders { 8 };
        static std::mutex headersMutex;
        static std::vector<std::shared_ptr<const PrecompiledHeader>> headers;

        const std::scoped_lock<std::mutex> lock { headersMutex };
        const auto stored { std::find_if (headers.begin(), headers.end(), [&path] (const std::shared_ptr<const PrecompiledHeader>& header) { return header->path.compare (path) == 0; }) };

        if (stored != headers.end() and (*stored)->time == time)
        {
            std::rotate (stored, std::next (stored), headers.end());
            return headers.back();
        }

        const auto candidate { std::make_shared<const PrecompiledHeader> (libclang, translationUnit, path, time, wrapper, baseHeader, isTextual) };

        if (stored != headers.end())
        {
            *stored = candidate;
            std::rotate (stored, std::next (stored), headers.end());
        }
        else if (time != std::filesystem::file_time_type::min())
        {
            if (headers.size() >= maxCachedHeaders)
                headers.erase (headers.begin());

            headers.push_back (candidate);
        }

        return candidate;
    }

    static void addIncludes (const LibClang& libclang, IndexContext& context, TranslationUnit translationUnit, const ling::Pointers& commandLine)
    {
        const int valueOffset { static_cast<int> (ToolchainValue::frontendValueOffset) };
        const int headerPosition { getArgumentPosition (commandLine, ToolchainWord::precompiledIncludeFlag, 0) };
        const int wrapperPosition { getArgumentPosition (commandLine, ToolchainWord::includeFlag, headerPosition) + valueOffset };

        libclang.getInclusions (translationUnit, onInclusion, &context);
        context.addOwnedContainers();

        if (wrapperPosition < commandLine.size())
            context.precompiledHeader = getOrCreatePrecompiledHeader (libclang, translationUnit, commandLine.at (headerPosition + valueOffset), context.headerTime, commandLine.at (wrapperPosition), nullptr, false);
    }

    static SourceFile getOrCreateIncluder (IndexContext& context, SourceFile file)
    {
        const auto fileWord { getFileWord (file) };

        if (context.includers.contains (fileWord)) return getSourceFile (context.includers.at (fileWord));

        if (not context.precompiledIncluders.contains (fileWord))
        {
            const auto path { getText (context.libclang, context.libclang.getFileName (file)) };
            auto* const includer { context.isPrecompiled (path) ? context.libclang.getFile (context.translationUnit, context.precompiledHeader->files.getPointer (static_cast<int> (context.precompiledHeader->includers.at (path)))) : nullptr };

            context.precompiledIncluders.add (fileWord, getFileWord (includer));
        }

        return getSourceFile (context.precompiledIncluders.at (fileWord));
    }

    static bool isDirective (std::string_view line, std::string_view word)
    {
        const auto hash { line.find_first_not_of (horizontalSpaces) };
        const auto start { hash != std::string_view::npos and line.at (hash) == Chars::hash ? line.find_first_not_of (horizontalSpaces, hash + 1) : std::string_view::npos };

        return start != std::string_view::npos and line.compare (start, word.size(), word) == 0;
    }

    static bool isSelfContained (const LibClang& libclang, TranslationUnit translationUnit, SourceFile file, std::string_view contents)
    {
        const std::string_view includeWord { ToolchainWord::includeWord };
        bool isDontIncludeMe { false };
        std::string_view content { contents.substr (0, ToolchainValue::sniffByteCount) };

        for (int index { 0 }; index < ToolchainValue::sniffLineCount and not content.empty() and not isDontIncludeMe; ++index)
        {
            const auto line { getDirectiveLine (content, 0) };

            content.remove_prefix (std::min (line.size() + 1, content.size()));

            const auto next { getDirectiveLine (content, 0) };

            isDontIncludeMe = isDirective (line, ToolchainWord::conditionalDirective) and isDirective (next, ToolchainWord::errorDirective)
                          and std::search (next.begin(), next.end(), includeWord.begin(), includeWord.end(), [] (char first, char second) { return std::tolower (static_cast<unsigned char> (first)) == std::tolower (static_cast<unsigned char> (second)); }) != next.end();
        }

        return libclang.isFileMultipleIncludeGuarded (translationUnit, file) != 0 and not isDontIncludeMe;
    }

    static bool getOrCreateSelfContained (IndexContext& context, SourceFile file)
    {
        const auto fileWord { getFileWord (file) };

        if (not context.selfContainedFiles.contains (fileWord))
        {
            const auto path { getText (context.libclang, context.libclang.getFileName (file)) };
            const bool isPublic { context.isPrecompiled (path) ? context.precompiledHeader->selfContainedFiles.contains (path) : isSelfContained (context.libclang, context.translationUnit, file, context.getOrCreateFileContents (file)) };

            context.selfContainedFiles.add (fileWord, static_cast<unsigned long long> (isPublic ? 1 : 0));
        }

        return context.selfContainedFiles.at (fileWord) != 0;
    }

    static const char* getStandardHeader (const LibClang& libclang, Cursor cursor)
    {
        auto name { getText (libclang, libclang.getCursorSpelling (cursor)) };
        auto parent { libclang.getCursorSemanticParent (cursor) };
        std::string scope;

        for (; libclang.isInvalid (static_cast<int> (parent.type)) == 0 and parent.type != CursorType::cursorNamespace and parent.type != CursorType::translationUnit; parent = libclang.getCursorSemanticParent (parent))
        {
            const auto owner { getText (libclang, libclang.getCursorSpelling (parent)) };

            if (libclang.isAnonymous (parent) == 0 and not owner.empty()) name = owner;
        }

        const bool isAnonymousScope { parent.type == CursorType::cursorNamespace and libclang.isAnonymous (parent) != 0 };

        for (; libclang.isInvalid (static_cast<int> (parent.type)) == 0 and parent.type == CursorType::cursorNamespace; parent = libclang.getCursorSemanticParent (parent))
            if (libclang.isInlineNamespace (parent) == 0 and libclang.isAnonymous (parent) == 0)
                scope = getText (libclang, libclang.getCursorSpelling (parent)) + HoverLabel::scopeSeparator + scope;

        const auto qualifiedName { scope + name };

        if (not isAnonymousScope and getStandardHeaders().contains (qualifiedName))
        {
            return static_cast<const char*> (getStandardHeaders().getAddress (qualifiedName));
        }

        return nullptr;
    }

    static std::string getFrameworkSpelling (std::string_view relativePath)
    {
        const std::string_view frameworkSuffix { ToolchainWord::frameworkSuffix };
        const std::filesystem::path relative (relativePath);
        std::string spelling;

        for (auto component { relative.begin() }; component != relative.end() and spelling.empty(); ++component)
        {
            const auto text { component->generic_string() };
            const auto headers { std::next (component) };
            const bool isSuffixed { text.size() > frameworkSuffix.size() and text.compare (text.size() - frameworkSuffix.size(), frameworkSuffix.size(), frameworkSuffix) == 0 };

            if (isSuffixed and headers != relative.end() and headers->generic_string().compare (ToolchainWord::frameworkHeaders) == 0)
            {
                spelling = text.substr (0, text.size() - frameworkSuffix.size());

                for (auto rest { std::next (headers) }; rest != relative.end(); ++rest)
                    spelling += static_cast<char> (Chars::slash) + rest->generic_string();
            }
        }

        return spelling;
    }

    static std::string getSpelledHeader (const IndexContext& context, SourceFile header, SourceFile mainFile)
    {
        static const ling::LookupTable angledGroups {
            {
                { SearchGroup::quoted,          false },
                { SearchGroup::angled,          false },
                { SearchGroup::angledFramework, true },
                { SearchGroup::system,          true },
                { SearchGroup::systemFramework, true },
                { SearchGroup::after,           false },
            }
        };
        static const ling::LookupTable frameworkGroups {
            {
                { SearchGroup::quoted,          false },
                { SearchGroup::angled,          false },
                { SearchGroup::angledFramework, true },
                { SearchGroup::system,          false },
                { SearchGroup::systemFramework, true },
                { SearchGroup::after,           false },
            }
        };

        const std::string path { getNormalPath (getText (context.libclang, context.libclang.getFileName (header))) };
        const auto getPrefixLength { [&path] (std::string_view directory)
        {
            return path.size() > directory.size() + 1 and path.compare (0, directory.size(), directory) == 0 and path.at (directory.size()) == Chars::slash ? directory.size() + 1 : 0;
        } };
        std::size_t bestLength { 0 };
        int bestGroup { SearchGroup::quoted };

        for (const auto& word : context.searchDirectories)
        {
            const std::string_view directory { context.texts.get (ling::HalfWords::unpackFirst (word)) };

            if (getPrefixLength (directory) > bestLength) { bestLength = getPrefixLength (directory); bestGroup = ling::HalfWords::unpackSecond (word); }
        }

        const bool isFallback { bestLength == 0 };
        const bool isAngled { not isFallback and angledGroups[bestGroup] != 0 };
        const bool isFramework { not isFallback and frameworkGroups[bestGroup] != 0 };

        bestLength = isFallback ? getPrefixLength (getNormalPath (std::filesystem::path (getText (context.libclang, context.libclang.getFileName (mainFile))).parent_path().string())) : bestLength;

        const auto relativePath { path.substr (bestLength) };
        const auto frameworkSpelling { isFramework ? getFrameworkSpelling (relativePath) : std::string() };
        const auto spelled { frameworkSpelling.empty() ? relativePath : frameworkSpelling };

        return isAngled ? static_cast<char> (Chars::lessThan) + spelled + static_cast<char> (Chars::greaterThan) : static_cast<char> (Chars::doubleQuote) + spelled + static_cast<char> (Chars::doubleQuote);
    }

    static ling::Words getRankedHeaders (const LibClang& libclang, IndexContext& context, Cursor cursor, unsigned long long symbol, SourceFile mainFile)
    {
        ling::Words headers;
        const auto* standardHeader { getStandardHeader (libclang, cursor) };
        const auto symbolName { getText (libclang, libclang.getCursorSpelling (cursor)) };

        if (standardHeader != nullptr)
        {
            headers.add (static_cast<unsigned long long> (HeaderHint::publicHeader | HeaderHint::origin | HeaderHint::preferred | HeaderHint::complete));
            headers.add (getFileWord (nullptr));
            headers.add (static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (standardHeader)));
        }
        else
        {
            for (int position { 0 }; position < context.declarationFiles.getSize (symbol); position += declarationFileStride)
                addPhysicalHeaders (context, headers, getSourceFile (context.declarationFiles.at (symbol, position)), context.declarationFiles.at (symbol, position + 1) != 0, mainFile);

            const auto addPrecompiledHeaders { [&libclang, &context, &headers, mainFile] (Cursor declaration, bool isComplete)
            {
                const auto location { libclang.getCursorLocation (declaration) };
                SourceFile file { nullptr };

                libclang.getSpellingLocation (location, &file, nullptr, nullptr, nullptr);

                if (file != nullptr and file != mainFile and libclang.isInSystemHeader (location) == 0 and not context.includers.contains (getFileWord (file)))
                    addPhysicalHeaders (context, headers, file, isComplete, mainFile);
            } };

            if (cursor.type != CursorType::macroDefinition and context.precompiledHeader != nullptr)
            {
                addPrecompiledHeaders (libclang.getCanonicalCursor (cursor), definitionTypes[static_cast<int> (cursor.type)] == 0);
                addPrecompiledHeaders (libclang.getCursorDefinition (cursor), true);
            }
        }

        for (int position { 0 }; position < headers.size(); position += headerStride)
        {
            const auto file { getSourceFile (headers.at (position + 1)) };

            if (file != nullptr and (headers.at (position) & HeaderHint::origin) != 0 and isPreferredHeader (libclang, file, symbolName)) headers.set (position, headers.at (position) | HeaderHint::preferred);
        }

        ling::Words order;

        for (int position { 0 }; position < headers.size() / headerStride; ++position)
            order.add (static_cast<unsigned long long> (position));

        order.sort ([&libclang, &headers] (unsigned long long first, unsigned long long second)
        {
            const auto firstHint { headers.at (static_cast<int> (first) * headerStride) };
            const auto secondHint { headers.at (static_cast<int> (second) * headerStride) };
            const auto firstFile { getSourceFile (headers.at (static_cast<int> (first) * headerStride + 1)) };
            const auto secondFile { getSourceFile (headers.at (static_cast<int> (second) * headerStride + 1)) };

            return firstHint != secondHint ? firstHint > secondHint : getText (libclang, libclang.getFileName (firstFile)) < getText (libclang, libclang.getFileName (secondFile));
        });

        ling::Words rankedHeaders;

        for (int position { 0 }; position < order.size(); ++position)
            for (int index { 0 }; index < headerStride; ++index)
                rankedHeaders.add (headers.at (static_cast<int> (order.at (position)) * headerStride + index));

        return rankedHeaders;
    }

    static void addPhysicalHeaders (IndexContext& context, ling::Words& headers, SourceFile file, bool isComplete, SourceFile mainFile)
    {
        int origin { HeaderHint::origin };
        const auto addHeader { [&headers] (int hint, SourceFile candidate)
        {
            int found { invalidPosition };

            for (int position { 0 }; position < headers.size(); position += headerStride)
                if (headers.at (position + 1) == getFileWord (candidate)) found = position;

            if (found != invalidPosition) headers.set (found, headers.at (found) | static_cast<unsigned long long> (hint));
            else
            {
                headers.add (static_cast<unsigned long long> (hint));
                headers.add (getFileWord (candidate));
                headers.add (static_cast<unsigned long long> (reinterpret_cast<std::uintptr_t> (nullptr)));
            }
        } };

        while (file != nullptr)
        {
            const bool isPublic { getOrCreateSelfContained (context, file) };

            addHeader ((isPublic ? HeaderHint::publicHeader : 0) | origin | (isComplete ? HeaderHint::complete : 0), file);
            origin = 0;
            file = isPublic or file == mainFile ? nullptr : getOrCreateIncluder (context, file);
        }
    }

    static bool isSameText (std::string_view first, std::string_view second)
    {
        return first.size() == second.size() and std::equal (first.begin(), first.end(), second.begin(), [] (char firstCharacter, char secondCharacter) { return std::tolower (static_cast<unsigned char> (firstCharacter)) == std::tolower (static_cast<unsigned char> (secondCharacter)); });
    }

    static bool isPreferredHeader (const LibClang& libclang, SourceFile file, std::string_view symbolName)
    {
        const auto fileName { std::filesystem::path (getText (libclang, libclang.getFileName (file))).filename().string() };
        const auto stem { fileName.substr (0, fileName.find (static_cast<char> (Chars::dot))) };

        return isSameText (stem, symbolName);
    }

    static std::string getHoverProvider (const LibClang& libclang, IndexContext& context, Cursor cursor, unsigned long long symbol, SourceFile mainFile)
    {
        const auto headers (cursor.type == CursorType::cursorNamespace ? ling::Words() : getRankedHeaders (libclang, context, cursor, symbol, mainFile));
        const auto includer { getFileWord (mainFile) };
        const auto getMatch { [&context, includer] (SourceFile file, const char* standardName)
        {
            std::string match;

            for (int position { 0 }; position < context.includeDirectives.getSize (includer); position += includeDirectiveStride)
            {
                const auto includedFile { getSourceFile (context.includeDirectives.at (includer, position)) };
                const auto spelledWord { context.includeDirectives.at (includer, position + 1) };
                const std::string_view spelled { context.texts.get (ling::HalfWords::unpackFirst (spelledWord)) };
                const bool isAngled { ling::HalfWords::unpackSecond (spelledWord) != 0 };

                if (match.empty() and (file != nullptr ? includedFile == file : std::string_view (standardName).substr (1, std::string_view (standardName).size() - 2).compare (spelled) == 0))
                    match = (isAngled ? static_cast<char> (Chars::lessThan) : static_cast<char> (Chars::doubleQuote)) + std::string (spelled) + (isAngled ? static_cast<char> (Chars::greaterThan) : static_cast<char> (Chars::doubleQuote));
            }

            return match;
        } };
        std::string provider;
        bool isStopped { false };

        for (int position { 0 }; position < headers.size() and provider.empty() and not isStopped; position += headerStride)
        {
            const auto file { getSourceFile (headers.at (position + 1)) };
            const auto standardName { reinterpret_cast<const char*> (static_cast<std::uintptr_t> (headers.at (position + 2))) };

            isStopped = file == mainFile;
            provider = isStopped ? std::string() : getMatch (file, standardName);
        }

        if (provider.empty() and headers.size() > 0)
        {
            const auto frontFile { getSourceFile (headers.at (1)) };
            const auto frontName { reinterpret_cast<const char*> (static_cast<std::uintptr_t> (headers.at (2))) };

            provider = frontFile == mainFile ? std::string() : frontFile == nullptr ? std::string (frontName) : getSpelledHeader (context, frontFile, mainFile);
        }

        return provider;
    }

    static int getOrCreateProvider (const LibClang& libclang, IndexContext& context, Cursor cursor, unsigned long long symbol, SourceFile mainFile)
    {
        const auto key { ling::Wyhash::mix (symbol, getFileWord (mainFile)) };

        if (context.providers.contains (key)) return static_cast<int> (context.providers.at (key));

        const auto textIndex { context.texts.add (getHoverProvider (libclang, context, cursor, symbol, mainFile)) };

        context.providers.add (key, static_cast<unsigned long long> (textIndex));

        return textIndex;
    }

    static int getIdentifierStart (std::string_view contents, int end)
    {
        int start { end };

        while (start > 0 and isIdentifierCharacter (contents.at (start - 1)))
            --start;

        return start;
    }

    static bool isScopeOperatorBefore (std::string_view contents, int position)
    {
        return position >= 2 and position <= static_cast<int> (contents.size()) and static_cast<int> (contents.at (position - 1)) == Chars::colon and static_cast<int> (contents.at (position - 2)) == Chars::colon;
    }

    static int getOutlineQualifierStart (std::string_view contents, int offset)
    {
        int qualifierStart { offset };

        while (isScopeOperatorBefore (contents, qualifierStart) and getIdentifierStart (contents, qualifierStart - 2) < qualifierStart - 2)
            qualifierStart = getIdentifierStart (contents, qualifierStart - 2);

        return qualifierStart;
    }

    static int getOutlineNameLength (const LibClang& libclang, Cursor cursor, unsigned offset, std::string_view name)
    {
        const auto translationUnit { libclang.getCursorTranslationUnit (cursor) };
        const auto nameRange { libclang.getSpellingNameRange (cursor, 0, 0) };
        unsigned nameEnd { 0 };
        SourceToken* tokens { nullptr };
        unsigned tokenCount { 0 };

        libclang.getSpellingLocation (libclang.getRangeEnd (nameRange), nullptr, nullptr, nullptr, &nameEnd);
        libclang.tokenize (translationUnit, nameRange, &tokens, &tokenCount);

        const auto firstToken { tokenCount > 0 ? getText (libclang, libclang.getTokenSpelling (translationUnit, tokens[0])) : std::string {} };
        const bool isSpelled { not firstToken.empty() and name.compare (0, firstToken.size(), firstToken) == 0 };

        libclang.disposeTokens (translationUnit, tokens, tokenCount);

        return isSpelled ? static_cast<int> (nameEnd) - static_cast<int> (offset) : 0;
    }

    static Cursor getOutlineContainer (const LibClang& libclang, const IndexDeclarationInfo* declaration)
    {
        auto container { declaration->lexicalContainer->cursor };

        while (container.type == CursorType::linkageSpecification)
            container = libclang.getCursorLexicalParent (container);

        return container;
    }

    static bool isOutlineParent (const IndexContext& context, const IndexDeclarationInfo* declaration)
    {
        const auto parent { getOutlineContainer (context.libclang, declaration) };

        return parent.type == CursorType::translationUnit or context.outlines.contains (static_cast<unsigned long long> (context.libclang.hashCursor (parent)));
    }

    static int getOutlineType (const LibClang& libclang, Cursor cursor, int type)
    {
        const auto parent { libclang.getCursorLexicalParent (cursor) };
        const bool isStaticMember { type == map::SyntaxTokenType::staticVariable and (parent.type == CursorType::classDeclaration or parent.type == CursorType::structDeclaration) };

        return isStaticMember ? lsp::SymbolType::Property : symbolTypes[type];
    }

    static int getOutlineParent (const IndexContext& context, const IndexDeclarationInfo* declaration)
    {
        const auto parent { getOutlineContainer (context.libclang, declaration) };

        return parent.type == CursorType::translationUnit ? invalidPosition : static_cast<int> (context.outlines.at (static_cast<unsigned long long> (context.libclang.hashCursor (parent))));
    }

    static std::pair<unsigned, unsigned> getEndPosition (const LibClang& libclang, SourceRange range, SourceFile file, unsigned line, unsigned column)
    {
        SourceFile endFile { nullptr };
        unsigned endLine { 0 };
        unsigned endColumn { 0 };

        libclang.getSpellingLocation (libclang.getRangeEnd (range), &endFile, &endLine, &endColumn, nullptr);

        if (endFile == file) return { endLine, endColumn };

        return { line, column };
    }

    static void reportOutline (IndexContext& context, const IndexDeclarationInfo* declaration, int type)
    {
        static const ling::LookupTable outlineContainerTypes {
            {
                { map::SyntaxTokenType::variable,       false },
                { map::SyntaxTokenType::namespaceToken, true },
                { map::SyntaxTokenType::classToken,     true },
                { map::SyntaxTokenType::structToken,    true },
                { map::SyntaxTokenType::enumToken,      true },
            }
        };

        const auto& libclang { context.libclang };
        SourceFile file { nullptr };
        unsigned line { 0 };
        unsigned column { 0 };
        unsigned offset { 0 };
        int index { invalidPosition };

        libclang.getSpellingLocation (libclang.indexLocSourceLocation (declaration->loc), &file, &line, &column, &offset);

        const bool isContainer { outlineContainerTypes[type] != 0 };

        if (context.callbacks.addOutline != nullptr and file != nullptr and not context.isForeign (file) and (context.isKept (file, offset) or (isContainer and context.isExtentKept (file, libclang.getCursorExtent (declaration->cursor)))))
        {
            context.addPreprocessedFile (file, context.translationUnit != nullptr ? context.translationUnit : libclang.getCursorTranslationUnit (declaration->cursor));

            const auto contents { context.getOrCreateFileContents (file) };
            const auto qualifierLength { static_cast<int> (offset) - getOutlineQualifierStart (contents, static_cast<int> (offset)) };
            const auto nameLength { getOutlineNameLength (libclang, declaration->cursor, offset, declaration->entityInfo->name) };

            if (nameLength > 0)
            {
                const auto normalPath { getNormalPath (getText (libclang, libclang.getFileName (file))) };
                const auto [endLine, endColumn] { getEndPosition (libclang, libclang.getCursorExtent (declaration->cursor), file, line, column + static_cast<unsigned> (nameLength)) };

                index = context.callbacks.addOutline (context.callbacks.context, normalPath.c_str(), static_cast<int> (line), static_cast<int> (column), static_cast<int> (endLine), static_cast<int> (endColumn), nameLength, qualifierLength, getOutlineType (libclang, declaration->cursor, type), getOutlineParent (context, declaration));
            }
        }

        if (isContainer)
            context.outlines.set (static_cast<unsigned long long> (libclang.hashCursor (declaration->cursor)), static_cast<unsigned long long> (index));
    }

    static bool isNamedDeclaration (const IndexDeclarationInfo* declaration)
    {
        return declaration->entityInfo->name != nullptr and *declaration->entityInfo->name != Chars::nullCharacter;
    }

    static void addOutline (IndexContext& context, const IndexDeclarationInfo* declaration)
    {
        SourceFile file { nullptr };
        const auto type { getEntityType (static_cast<int> (declaration->entityInfo->type)) };

        context.libclang.getSpellingLocation (context.libclang.indexLocSourceLocation (declaration->loc), &file, nullptr, nullptr, nullptr);

        if (file != nullptr and context.libclang.isInSystemHeader (context.libclang.indexLocSourceLocation (declaration->loc)) == 0 and (roles[type] & LanguageRole::declaration) != 0 and declaration->cursor.type != CursorType::parameterDeclaration and isNamedDeclaration (declaration) and isOutlineParent (context, declaration))
            reportOutline (context, declaration, type);
    }

    static bool isArrowOperator (const LibClang& libclang, Cursor cursor)
    {
        return cursor.type == CursorType::cxxMethod and not libclang.isStaticMethod (cursor) and getText (libclang, libclang.getCursorSpelling (cursor)).compare (HoverLabel::arrowOperator) == 0;
    }

    static bool hasArrowOperator (IndexContext& context, Cursor pattern)
    {
        bool hasArrow { false };

        applyToChildren (context.libclang, pattern, [&context, &hasArrow] (Cursor child)
        {
            hasArrow = isArrowOperator (context.libclang, child);
            return hasArrow ? ChildVisitResult::visitBreak : ChildVisitResult::visitContinue;
        });

        return hasArrow;
    }

    static ValueType getSmartPointee (IndexContext& context, ValueType type)
    {
        const auto& libclang { context.libclang };
        const bool hasPointee { libclang.getNumTemplateArguments (type) > 0 and hasArrowOperator (context, getTemplatePattern (context, libclang.getTypeDeclaration (type))) };

        return hasPointee ? libclang.getTemplateArgumentType (type, 0) : ValueType { ValueCategory::invalid, {} };
    }

    static void reportTypeSymbol (IndexContext& context, int record, Cursor typeCursor)
    {
        const auto& libclang { context.libclang };
        const auto usr { libclang.getCursorUSR (typeCursor) };
        const char* usrText { libclang.getCString (usr) };

        if (libclang.isInvalid (static_cast<int> (typeCursor.type)) == 0 and usrText != nullptr and *usrText != Chars::nullCharacter)
        {
            const auto row { record * recordStride + 5 };
            const auto start { ling::HalfWords::unpackFirst (context.recordRows.at (row)) };
            const auto count { ling::HalfWords::unpackSecond (context.recordRows.at (row)) };

            assert (start + count == context.typeSymbols.size());

            context.typeSymbols.add (IndexContext::getSymbolHash (usrText));
            context.recordRows.set (row, ling::HalfWords::pack (start, count + 1));
        }

        libclang.disposeString (usr);
    }

    static void reportTypeOf (IndexContext& context, int record, ValueType type)
    {
        static const ling::LookupTable indirectTypes {
            {
                { static_cast<int> (ValueCategory::invalid),           false },
                { static_cast<int> (ValueCategory::pointer),           true },
                { static_cast<int> (ValueCategory::objCObjectPointer), true },
                { static_cast<int> (ValueCategory::lValueReference),   true },
                { static_cast<int> (ValueCategory::rValueReference),   true },
            }
        };

        const auto& libclang { context.libclang };
        const auto declaration { libclang.getTypeDeclaration (type) };
        const auto canonical { libclang.getCanonicalType (type) };

        if (indirectTypes[static_cast<int> (type.type)] != 0)
        {
            reportTypeOf (context, record, libclang.getPointeeType (type));
        }
        else if (libclang.isInvalid (static_cast<int> (declaration.type)) != 0 and canonical.type != type.type)
        {
            reportTypeOf (context, record, canonical);
        }
        else
        {
            const auto pointee { getSmartPointee (context, type) };

            reportTypeSymbol (context, record, getTemplatePattern (context, declaration));

            if (pointee.type != ValueCategory::invalid)
                reportTypeOf (context, record, pointee);
        }
    }

    static ValueType getDeclarationValueType (const LibClang& libclang, Cursor cursor)
    {
        if (cursor.type == CursorType::functionDeclaration or cursor.type == CursorType::cxxMethod)
            return libclang.getCursorResultType (cursor);

        return libclang.getCursorType (cursor);
    }

    static Cursor getMemberPattern (IndexContext& context, Cursor parentPattern, Cursor member)
    {
        const auto& libclang { context.libclang };
        Cursor pattern { member };

        applyToChildren (libclang, parentPattern, [&libclang, &pattern, member] (Cursor child)
        {
            if (child.type == member.type and libclang.equalLocations (libclang.getCursorLocation (child), libclang.getCursorLocation (member)) != 0)
            {
                pattern = child;
                return ChildVisitResult::visitBreak;
            }

            return ChildVisitResult::visitContinue;
        });

        return pattern;
    }

    static Cursor getTemplatePattern (IndexContext& context, Cursor cursor)
    {
        const auto& libclang { context.libclang };
        const auto pattern { libclang.getSpecializedCursorTemplate (cursor) };
        const auto parentPattern { libclang.getSpecializedCursorTemplate (libclang.getCursorSemanticParent (cursor)) };

        if (libclang.isInvalid (static_cast<int> (pattern.type)) == 0)
            return pattern;

        if (libclang.isInvalid (static_cast<int> (parentPattern.type)) == 0)
            return getMemberPattern (context, parentPattern, cursor);

        return cursor;
    }

    static void addTypeDefinition (IndexContext& context, int record, Cursor cursor)
    {
        static const ling::LookupTable typedDeclarationTypes {
            {
                { static_cast<int> (CursorType::translationUnit),                false },
                { static_cast<int> (CursorType::unexposedDeclaration),           true },
                { static_cast<int> (CursorType::variableDeclaration),            true },
                { static_cast<int> (CursorType::fieldDeclaration),               true },
                { static_cast<int> (CursorType::parameterDeclaration),           true },
                { static_cast<int> (CursorType::functionDeclaration),            true },
                { static_cast<int> (CursorType::cxxMethod),                      true },
                { static_cast<int> (CursorType::enumerationConstantDeclaration), true },
                { static_cast<int> (CursorType::typeDefinitionDeclaration),      true },
                { static_cast<int> (CursorType::typeAliasDeclaration),           true },
            }
        };
        static const ling::LookupTable selfTypeDeclarationTypes {
            {
                { static_cast<int> (CursorType::unexposedDeclaration),     false },
                { static_cast<int> (CursorType::classDeclaration),         true },
                { static_cast<int> (CursorType::structDeclaration),        true },
                { static_cast<int> (CursorType::unionDeclaration),         true },
                { static_cast<int> (CursorType::enumerationDeclaration),   true },
                { static_cast<int> (CursorType::classTemplate),            true },
                { static_cast<int> (CursorType::templateTypeParameter),    true },
                { static_cast<int> (CursorType::objCInterfaceDeclaration), true },
            }
        };

        if (record != invalidPosition)
        {
            if (typedDeclarationTypes[static_cast<int> (cursor.type)] != 0)
                reportTypeOf (context, record, getDeclarationValueType (context.libclang, cursor));

            if (selfTypeDeclarationTypes[static_cast<int> (cursor.type)] != 0)
                reportTypeSymbol (context, record, getTemplatePattern (context, cursor));
        }
    }

    static void addFixIts (const LibClang& libclang, IndexContext& context, Diagnostic diagnostic)
    {
        for (unsigned position { 0 }; position < libclang.getDiagnosticNumFixIts (diagnostic); ++position)
        {
            SourceRange range {};
            const auto text { getText (libclang, libclang.getDiagnosticFixIt (diagnostic, position, &range)) };
            SourceFile file { nullptr };
            unsigned line { 0 };
            unsigned column { 0 };

            libclang.getSpellingLocation (libclang.getRangeStart (range), &file, &line, &column, nullptr);
            const auto [endLine, endColumn] { getEndPosition (libclang, range, file, line, column) };

            if (file != nullptr and context.callbacks.addFixIt != nullptr and not context.isForeign (file))
            {
                const auto normalPath { getNormalPath (getText (libclang, libclang.getFileName (file))) };

                context.callbacks.addFixIt (context.callbacks.context, normalPath.c_str(), static_cast<int> (line), static_cast<int> (column), static_cast<int> (endLine), static_cast<int> (endColumn), text.c_str());
            }
        }
    }

    static void onDeclaration (ClientData clientData, const IndexDeclarationInfo* declaration)
    {
        auto& context { *static_cast<IndexContext*> (clientData) };
        const auto location { context.libclang.indexLocSourceLocation (declaration->loc) };

        if (context.libclang.isInSystemHeader (location) == 0)
        {
            SourceFile file { nullptr };

            context.libclang.getSpellingLocation (location, &file, nullptr, nullptr, nullptr);

            const auto symbolHash { IndexContext::getSymbolHash (declaration->entityInfo->USR) };
            const bool isComplete { declaration->isDefinition != 0 or definitionTypes[static_cast<int> (declaration->cursor.type)] == 0 };

            context.declarationFiles.add (symbolHash, getFileWord (file));
            context.declarationFiles.add (symbolHash, static_cast<unsigned long long> (isComplete ? 1 : 0));

            if (context.keptRanges.isEmpty())
                addCompletionBases (context, declaration, file);

            if (file == nullptr or not context.isForeign (file))
            {
                if (context.keptRanges.isEmpty())
                    addCompletionRecord (context, declaration, file);

                const auto* classInfo { context.libclang.getCXXClassDeclInfo (declaration) };
                const auto record { context.addSymbol (declaration->loc, declaration->entityInfo->USR, declaration->cursor, LanguageRole::declaration | (isComplete ? LanguageRole::definition : 0), getEntityType (static_cast<int> (declaration->entityInfo->type)), declaration->entityInfo->name, context.addHover (declaration->loc, declaration->entityInfo->USR, declaration->cursor)) };

                addOutline (context, declaration);
                addTypeDefinition (context, record, declaration->cursor);

                if (classInfo != nullptr)
                    std::for_each (classInfo->bases, classInfo->bases + classInfo->numBases,
                                   [&context] (const IndexBaseClassInfo* base)
                                   {
                                       if (base->base != nullptr)
                                       {
                                           const auto baseCursor { context.libclang.getCursorReferenced (base->cursor) };

                                           context.addSymbol (base->loc, base->base->USR, baseCursor, LanguageRole::reference | LanguageRole::base, getEntityType (static_cast<int> (base->base->type)), base->base->name, context.addHover (base->loc, base->base->USR, baseCursor));
                                       }
                                   });
            }
        }
    }

    static inline const ling::LookupTable completionScopeTypes {
        {
                { static_cast<int> (CursorType::unexposedDeclaration),   false },
                { static_cast<int> (CursorType::translationUnit),        true },
                { static_cast<int> (CursorType::cursorNamespace),        true },
                { static_cast<int> (CursorType::classDeclaration),       true },
                { static_cast<int> (CursorType::structDeclaration),      true },
                { static_cast<int> (CursorType::enumerationDeclaration), true },
                { static_cast<int> (CursorType::classTemplate),          true },
                { static_cast<int> (CursorType::functionDeclaration),    true },
                { static_cast<int> (CursorType::cxxMethod),              true },
                { static_cast<int> (CursorType::constructor),            true },
                { static_cast<int> (CursorType::destructor),             true },
                { static_cast<int> (CursorType::conversionFunction),     true },
                { static_cast<int> (CursorType::functionTemplate),       true },
        }
    };

    static unsigned long long getScopeSymbol (const LibClang& libclang, Cursor parent)
    {
        const auto usr { getText (libclang, libclang.getCursorUSR (parent)) };

        return parent.type == CursorType::translationUnit ? 0 : ling::Wyhash::hashBytes (usr.data(), usr.size());
    }

    static std::string getSnippetParameters (const LibClang& libclang, Cursor cursor)
    {
        std::string parameters;

        for (int index { 0 }; index < libclang.getNumArguments (cursor); ++index)
        {
            const auto parameter { libclang.getArgument (cursor, static_cast<unsigned> (index)) };

            if (index > 0)
                parameters += ", ";

            parameters += "${" + std::to_string (index + 1) + ":" + getText (libclang, libclang.getCursorSpelling (parameter)) + "}";
        }

        return parameters;
    }

    static std::string getInsertText (const LibClang& libclang, Cursor cursor, std::string_view name, int type)
    {
        const bool isFunction { (roles[type] & LanguageRole::function) != 0 };

        return isFunction ? std::string (name) + "(" + getSnippetParameters (libclang, cursor) + ")" : std::string (name);
    }

    static void addCompletionRow (IndexContext& context, unsigned long long scope, unsigned long long symbol, const std::string& name, const std::string& insertText, int type, int flags, SourceFile file)
    {
        const auto row { static_cast<unsigned long long> (context.completionRows.size() / completionStride) };

        context.completionRows.add (scope);
        context.completionRows.add (symbol);
        context.completionRows.add (ling::HalfWords::pack (context.texts.add (name), context.texts.add (insertText)));
        context.completionRows.add (ling::HalfWords::pack (type, flags));
        context.completionRows.add (getFileWord (file));
        context.completionsByScope.add (scope, row);
    }

    static void addCompletionRow (IndexContext& context, const IndexDeclarationInfo* declaration, Cursor parent, int type, SourceFile file)
    {
        const auto& libclang { context.libclang };
        const int flags { libclang.getCXXAccessSpecifier (declaration->cursor) == static_cast<int> (AccessSpecifier::cxxPrivate) ? completionPrivateFlag : 0 };
        const auto symbol { ling::Wyhash::hashBytes (declaration->entityInfo->USR, std::strlen (declaration->entityInfo->USR)) };

        addCompletionRow (context, getScopeSymbol (libclang, parent), symbol, declaration->entityInfo->name, getInsertText (libclang, declaration->cursor, declaration->entityInfo->name, type), type, flags, file);
    }

    static void addEnumeratorCompletion (IndexContext& context, const IndexDeclarationInfo* declaration, Cursor enumeration, int type, SourceFile file)
    {
        const auto enclosing { context.libclang.getCursorLexicalParent (enumeration) };

        if (context.libclang.isScopedEnum (enumeration) == 0 and completionScopeTypes[static_cast<int> (enclosing.type)] != 0)
            addCompletionRow (context, declaration, enclosing, type, file);
    }

    static void addMacroCompletion (IndexContext& context, CursorType type, std::string_view usr, std::string_view name, SourceFile file)
    {
        if (type == CursorType::macroDefinition and not name.empty())
        {
            const std::string nameText (name);

            addCompletionRow (context, 0, ling::Wyhash::hashBytes (usr.data(), usr.size()), nameText, nameText, map::SyntaxTokenType::macro, 0, file);
        }
    }

    static void addCompletionRecord (IndexContext& context, const IndexDeclarationInfo* declaration, SourceFile file)
    {
        const auto parent { context.libclang.getCursorLexicalParent (declaration->cursor) };
        const auto type { getEntityType (static_cast<int> (declaration->entityInfo->type)) };

        if (completionScopeTypes[static_cast<int> (parent.type)] != 0 and (roles[type] & LanguageRole::declaration) != 0 and isNamedDeclaration (declaration))
        {
            addCompletionRow (context, declaration, parent, type, file);

            if (type == map::SyntaxTokenType::enumConstant and parent.type == CursorType::enumerationDeclaration)
                addEnumeratorCompletion (context, declaration, parent, type, file);
        }
    }

    static void addBaseCursor (IndexContext& context, unsigned long long symbol, Cursor base)
    {
        const auto& libclang { context.libclang };
        const auto definition { libclang.getCursorDefinition (base) };

        if (not context.classCursors.contains (symbol) and libclang.isInvalid (static_cast<int> (definition.type)) == 0 and libclang.isInSystemHeader (libclang.getCursorLocation (definition)) == 0)
        {
            context.classCursors.set (symbol, static_cast<unsigned long long> (addCursor (context.cursors, definition)));

            applyToChildren (libclang, definition, [&context, &libclang, symbol] (Cursor child)
            {
                if (child.type == CursorType::baseSpecifier)
                {
                    const auto referenced { libclang.getCursorReferenced (child) };
                    const auto pattern { libclang.getSpecializedCursorTemplate (referenced) };
                    const auto parent { libclang.isInvalid (static_cast<int> (pattern.type)) == 0 ? pattern : referenced };
                    const auto usr { getText (libclang, libclang.getCursorUSR (parent)) };

                    if (not usr.empty())
                    {
                        const auto parentSymbol { ling::Wyhash::hashBytes (usr.data(), usr.size()) };

                        context.completionBases.add (symbol, parentSymbol);
                        addBaseCursor (context, parentSymbol, parent);
                    }
                }

                return ChildVisitResult::visitContinue;
            });
        }
    }

    static void addCompletionBases (IndexContext& context, const IndexDeclarationInfo* declaration, SourceFile file)
    {
        if (declaration->isDefinition != 0)
        {
            const auto* classInfo { context.libclang.getCXXClassDeclInfo (declaration) };

            if (classInfo != nullptr)
            {
                const auto derived { ling::Wyhash::hashBytes (declaration->entityInfo->USR, std::strlen (declaration->entityInfo->USR)) };

                context.classCursors.set (derived, static_cast<unsigned long long> (addCursor (context.cursors, declaration->cursor)));

                if (classInfo->numBases != 0)
                {
                    std::for_each (classInfo->bases, classInfo->bases + classInfo->numBases,
                                   [&context, derived] (const IndexBaseClassInfo* base)
                                   {
                                       if (base->base != nullptr)
                                       {
                                           const auto baseSymbol { ling::Wyhash::hashBytes (base->base->USR, std::strlen (base->base->USR)) };

                                           context.completionBases.add (derived, baseSymbol);
                                           addBaseCursor (context, baseSymbol, base->base->cursor);
                                       }
                                   });

                    if (file == nullptr or not context.isForeign (file))
                    {
                        context.derivedClasses.add (derived);
                        context.derivedPaths.add (derived, getFileWord (file));
                    }
                }
            }
        }
    }

    static void addCompletion (IndexContext& context, unsigned long long scope, unsigned long long row, unsigned long long fileWord)
    {
        const auto file { getSourceFile (fileWord) };

        if (file == nullptr or not context.isForeign (file))
        {
            const auto base { static_cast<int> (row) * completionStride };
            const auto texts { ling::HalfWords::unpackFirst (context.completionRows.at (base + 2)) };
            const auto insertTexts { ling::HalfWords::unpackSecond (context.completionRows.at (base + 2)) };
            const auto pathText { getNormalPath (getText (context.libclang, context.libclang.getFileName (file))) };

            static constexpr int privateCompletionCallbackFlag { 1 };
            const int flags { (ling::HalfWords::unpackSecond (context.completionRows.at (base + 3)) & completionPrivateFlag) != 0 ? privateCompletionCallbackFlag : 0 };

            context.emittedScopes.add (scope);
            context.callbacks.addCompletion (context.callbacks.context, pathText.c_str(), scope, context.completionRows.at (base + 1), context.texts.getPointer (texts), context.texts.getPointer (insertTexts), ling::HalfWords::unpackFirst (context.completionRows.at (base + 3)), flags);
        }
    }

    static void addForeignBaseCompletions (IndexContext& context, unsigned long long base)
    {
        static const ling::LookupTable memberEntityTypes {
            {
                { static_cast<int> (CursorType::cxxMethod), static_cast<int> (IndexEntityType::cxxInstanceMethod) },
                { static_cast<int> (CursorType::functionTemplate), static_cast<int> (IndexEntityType::function) },
                { static_cast<int> (CursorType::fieldDeclaration), static_cast<int> (IndexEntityType::field) },
                { static_cast<int> (CursorType::variableDeclaration), static_cast<int> (IndexEntityType::cxxStaticVariable) },
                { static_cast<int> (CursorType::enumerationDeclaration), static_cast<int> (IndexEntityType::enumeration) },
                { static_cast<int> (CursorType::typeAliasDeclaration), static_cast<int> (IndexEntityType::cxxTypeAlias) },
                { static_cast<int> (CursorType::typeDefinitionDeclaration), static_cast<int> (IndexEntityType::typeDefinition) },
                { static_cast<int> (CursorType::classDeclaration), static_cast<int> (IndexEntityType::cxxClass) },
                { static_cast<int> (CursorType::structDeclaration), static_cast<int> (IndexEntityType::structure) },
                { static_cast<int> (CursorType::unionDeclaration), static_cast<int> (IndexEntityType::entityUnion) },
                { static_cast<int> (CursorType::classTemplate), static_cast<int> (IndexEntityType::cxxClass) }
            }
        };

        if (not context.populatedBases.contains (base) and not context.emittedScopes.contains (base) and context.classCursors.contains (base))
        {
            context.populatedBases.add (base);

            const auto& libclang { context.libclang };
            const auto baseCursor { getCursor (context.cursors, static_cast<int> (context.classCursors.at (base))) };

            applyToChildren (libclang, baseCursor, [&context, &libclang, base] (Cursor child)
            {
                const int entityType { memberEntityTypes[static_cast<int> (child.type)] };

                if (entityType != 0 and libclang.getCXXAccessSpecifier (child) != static_cast<int> (AccessSpecifier::cxxPrivate))
                {
                    const auto name { getText (libclang, libclang.getCursorSpelling (child)) };
                    const auto usr { getText (libclang, libclang.getCursorUSR (child)) };
                    const int type { getEntityType (child.type == CursorType::cxxMethod and libclang.isStaticMethod (child) != 0 ? static_cast<int> (IndexEntityType::cxxStaticMethod) : entityType) };

                    if (not name.empty() and not usr.empty() and (roles[type] & LanguageRole::declaration) != 0)
                        addCompletionRow (context, base, ling::Wyhash::hashBytes (usr.data(), usr.size()), name, getInsertText (libclang, child, name, type), type, 0, nullptr);
                }

                return ChildVisitResult::visitContinue;
            });
        }
    }

    static void populateBaseHierarchy (IndexContext& context, unsigned long long base, ling::WordSet& visitedBases)
    {
        if (not visitedBases.contains (base))
        {
            visitedBases.add (base);
            addForeignBaseCompletions (context, base);

            for (int basePosition { 0 }; basePosition < context.completionBases.getSize (base); ++basePosition)
                populateBaseHierarchy (context, context.completionBases.at (base, basePosition), visitedBases);
        }
    }

    static void addBaseEdges (IndexContext& context, unsigned long long derived, const std::string& derivedPath, ling::WordSet& visitedBases)
    {
        for (int basePosition { 0 }; basePosition < context.completionBases.getSize (derived); ++basePosition)
        {
            const auto base { context.completionBases.at (derived, basePosition) };

            if (context.callbacks.addBase != nullptr)
                context.callbacks.addBase (context.callbacks.context, derivedPath.c_str(), derived, base);

            populateBaseHierarchy (context, base, visitedBases);
        }
    }

    static void addCompletions (IndexContext& context)
    {
        if (context.callbacks.addCompletion != nullptr)
        {
            const int initialCount { context.completionRows.size() / completionStride };

            for (int row { 0 }; row < initialCount; ++row)
                addCompletion (context, context.completionRows.at (row * completionStride), static_cast<unsigned long long> (row), context.completionRows.at (row * completionStride + 4));

            for (int position { 0 }; position < context.derivedClasses.size(); ++position)
            {
                const auto derived { context.derivedClasses.at (position) };
                const auto derivedFile { getSourceFile (context.derivedPaths.at (derived)) };

                if (derivedFile == nullptr or not context.isForeign (derivedFile))
                {
                    const auto derivedPath { getNormalPath (getText (context.libclang, context.libclang.getFileName (derivedFile))) };
                    ling::WordSet visitedBases;

                    visitedBases.add (derived);
                    addBaseEdges (context, derived, derivedPath, visitedBases);
                }
            }

            const int finalCount { context.completionRows.size() / completionStride };

            for (int row { initialCount }; row < finalCount; ++row)
                addCompletion (context, context.completionRows.at (row * completionStride), static_cast<unsigned long long> (row), context.completionRows.at (row * completionStride + 4));
        }
    }

    static void onReference (ClientData clientData, const IndexEntityReferenceInfo* reference)
    {
        auto& context { *static_cast<IndexContext*> (clientData) };
        const auto location { context.libclang.indexLocSourceLocation (reference->loc) };

        if (context.libclang.isInSystemHeader (location) == 0)
        {
            SourceFile file { nullptr };

            context.libclang.getSpellingLocation (location, &file, nullptr, nullptr, nullptr);

            if (file != nullptr and not context.isForeign (file))
            {
                const int role { referenceRoles[static_cast<int> (reference->role) & static_cast<int> (SymbolRole::call)] | (reference->cursor.type == CursorType::usingDeclaration ? LanguageRole::declaration : 0) };
                const auto referenced { context.libclang.getCursorReferenced (reference->cursor) };
                const auto referencedCursor { context.libclang.isInvalid (static_cast<int> (context.libclang.getCursorKind (referenced))) == 0 ? referenced : reference->referencedEntity->cursor };
                const auto entityCursor { reference->referencedEntity->cursor };
                const auto pattern { context.libclang.getSpecializedCursorTemplate (entityCursor) };
                const bool hasPattern { (entityCursor.type == CursorType::functionTemplate or entityCursor.type == CursorType::classTemplate or entityCursor.type == CursorType::classTemplatePartialSpecialization) and context.libclang.isInvalid (static_cast<int> (pattern.type)) == 0 };
                const std::string patternSymbol { hasPattern ? getText (context.libclang, context.libclang.getCursorUSR (pattern)) : std::string {} };
                const char* symbol { hasPattern ? patternSymbol.c_str() : reference->referencedEntity->USR };

                if (referenced.type != CursorType::overloadedDeclarationReference)
                {
                    const auto record { context.addSymbol (reference->loc, symbol, referencedCursor, role, getEntityType (static_cast<int> (reference->referencedEntity->type)), reference->referencedEntity->name, context.addHover (reference->loc, symbol, referencedCursor)) };

                    addTypeDefinition (context, record, referenced);
                }
            }
        }
    }

    static ChildVisitResult onMacro (Cursor cursor, Cursor, ClientData clientData)
    {
        auto& context { *static_cast<IndexContext*> (clientData) };
        const auto& libclang { context.libclang };

        if (cursor.type == CursorType::macroDefinition or cursor.type == CursorType::macroExpansion)
        {
            const auto location { libclang.getCursorLocation (cursor) };

            if (libclang.isInSystemHeader (location) == 0)
            {
                SourceFile file { nullptr };
                unsigned offset { 0 };

                libclang.getSpellingLocation (location, &file, nullptr, nullptr, &offset);

                if (file != nullptr)
                {
                    const bool isDefinition { cursor.type == CursorType::macroDefinition };

                    if (isDefinition)
                    {
                        const auto name { getText (libclang, libclang.getCursorSpelling (cursor)) };
                        const auto nameHash { ling::Wyhash::hashBytes (name.data(), name.size()) };

                        context.macros.add (nameHash, getFileWord (file));
                        context.macros.add (nameHash, ling::HalfWords::pack (static_cast<int> (offset), addCursor (context.cursors, cursor)));
                    }

                    if (context.preprocessedFiles.contains (getFileWord (file)) and not context.isForeign (file) and context.isKept (file, offset))
                    {
                        const auto hoverCursor { isDefinition ? cursor : libclang.getCursorReferenced (cursor) };
                        const auto usr { libclang.getCursorUSR (hoverCursor) };
                        const auto spelling { libclang.getCursorSpelling (cursor) };
                        const char* usrText { libclang.getCString (usr) };
                        const char* spellingText { libclang.getCString (spelling) };
                        const std::string_view usrView { usrText != nullptr ? std::string_view (usrText) : std::string_view {} };
                        const std::string_view spellingView { spellingText != nullptr ? std::string_view (spellingText) : std::string_view {} };

                        context.addSymbol (location, usrText, hoverCursor, isDefinition ? LanguageRole::declaration : LanguageRole::reference, map::SyntaxTokenType::macro, spellingText, context.addHover (location, usrText, hoverCursor));

                        if (isDefinition and context.keptRanges.isEmpty())
                            addMacroCompletion (context, cursor.type, usrView, spellingView, file);

                        libclang.disposeString (spelling);
                        libclang.disposeString (usr);
                    }
                }
            }
        }

        return ChildVisitResult::visitContinue;
    }

    static bool isContinuedLine (std::string_view line)
    {
        static constexpr std::string_view trailingSpaces { " \t\r" };
        const auto last { line.find_last_not_of (trailingSpaces) };

        return last != std::string_view::npos and line.at (last) == static_cast<char> (Chars::backslash);
    }

    static std::string_view getDirectiveText (std::string_view contents, std::size_t start)
    {
        auto line { getDirectiveLine (contents, static_cast<unsigned> (start)) };
        auto end { start + line.size() };

        while (end < contents.size() and isContinuedLine (line))
        {
            line = getDirectiveLine (contents, static_cast<unsigned> (end + 1));
            end += line.size() + 1;
        }

        return contents.substr (start, end - start);
    }

    static bool isMacroDirective (std::string_view line)
    {
        const auto hash { line.find_first_not_of (horizontalSpaces) };

        if (hash == std::string_view::npos or line.at (hash) != Chars::hash) return false;

        const auto keyword { getDirectiveKeyword (line) };

        return getConditionActions().contains (keyword) or keyword.compare (ToolchainWord::defineDirective) == 0 or keyword.compare (ToolchainWord::undefineDirective) == 0;
    }

    static std::size_t getMacroBodyStart (std::string_view directive)
    {
        const auto keyword { getDirectiveKeyword (getDirectiveLine (directive, 0)) };
        const auto keywordEnd { static_cast<std::size_t> (keyword.data() - directive.data()) + keyword.size() };
        const auto nameStart { directive.find_first_not_of (horizontalSpaces, keywordEnd) };

        if (keyword.compare (ToolchainWord::defineDirective) != 0 or nameStart == std::string_view::npos) return keywordEnd;

        auto nameEnd { nameStart };

        while (nameEnd < directive.size() and isIdentifierCharacter (directive.at (nameEnd)))
            ++nameEnd;

        const bool hasParameters { nameEnd < directive.size() and directive.at (nameEnd) == static_cast<char> (Chars::openParen) };

        return hasParameters ? std::min (directive.find (static_cast<char> (Chars::closeParen), nameEnd), directive.size()) : nameEnd;
    }

    static Cursor getMacro (const IndexContext& context, unsigned long long nameHash, SourceFile file, unsigned offset)
    {
        int macro { invalidPosition };
        bool isLocal { false };

        for (int position { 0 }; position < context.macros.getSize (nameHash); position += macroStride)
        {
            const auto place { context.macros.at (nameHash, position + 1) };
            const bool isBefore { context.macros.at (nameHash, position) == getFileWord (file) and static_cast<unsigned> (ling::HalfWords::unpackFirst (place)) < offset };

            if (isBefore or not isLocal) macro = ling::HalfWords::unpackSecond (place);

            isLocal = isLocal or isBefore;
        }

        assert (macro != invalidPosition);

        return getCursor (context.cursors, macro);
    }

    static void addDirectiveSymbols (const LibClang& libclang, IndexContext& context, SourceFile file, const ling::WordSet& recordedOffsets, std::string_view directive, std::size_t start)
    {
        const auto bodyStart { getMacroBodyStart (directive) };
        bool hasMacro { false };

        applyToWords (directive.substr (bodyStart), [&context, &hasMacro] (std::string_view word)
        {
            hasMacro = hasMacro or context.macros.contains (ling::Wyhash::hashBytes (word.data(), word.size()));
        });

        if (hasMacro)
        {
            const auto translationUnit { context.translationUnit };
            const auto range { libclang.getRange (libclang.getLocationForOffset (translationUnit, file, static_cast<unsigned> (start)), libclang.getLocationForOffset (translationUnit, file, static_cast<unsigned> (start + directive.size()))) };
            SourceToken* tokens { nullptr };
            unsigned tokenCount { 0 };
            ling::WordSet declaredNames;

            libclang.tokenize (translationUnit, range, &tokens, &tokenCount);

            for (unsigned index { 0 }; index < tokenCount; ++index)
            {
                const auto name { getText (libclang, libclang.getTokenSpelling (translationUnit, tokens[index])) };
                const auto nameHash { ling::Wyhash::hashBytes (name.data(), name.size()) };
                const auto location { libclang.getRangeStart (libclang.getTokenExtent (translationUnit, tokens[index])) };
                unsigned offset { 0 };

                libclang.getSpellingLocation (location, nullptr, nullptr, nullptr, &offset);

                if (offset < start + bodyStart)
                    declaredNames.add (nameHash);
                else if (context.macros.contains (nameHash) and not declaredNames.contains (nameHash) and not recordedOffsets.contains (offset))
                {
                    const auto macro { getMacro (context, nameHash, file, offset) };
                    const auto usr { getText (libclang, libclang.getCursorUSR (macro)) };

                    context.addSymbol (location, usr.c_str(), macro, LanguageRole::reference, map::SyntaxTokenType::macro, name.c_str(), context.addHover (location, usr.c_str(), macro));
                }
            }

            libclang.disposeTokens (translationUnit, tokens, tokenCount);
        }
    }

    static void addMacroUses (const LibClang& libclang, IndexContext& context)
    {
        context.preprocessedFiles.applyToKeys ([&libclang, &context] (unsigned long long fileWord)
        {
            auto* const file { getSourceFile (fileWord) };
            const auto contents { context.getOrCreateFileContents (file) };
            ling::WordSet recordedOffsets;

            for (int position { 0 }; position < context.records.getSize (fileWord); ++position)
                recordedOffsets.add (static_cast<unsigned long long> (ling::HalfWords::unpackFirst (context.recordRows.at (static_cast<int> (context.records.at (fileWord, position)) * recordStride))));

            for (std::size_t start { 0 }; start < contents.size();)
            {
                const auto line { getDirectiveLine (contents, static_cast<unsigned> (start)) };
                const bool isDirectiveLine { isMacroDirective (line) };
                const auto directive { isDirectiveLine ? getDirectiveText (contents, start) : line };

                if (isDirectiveLine)
                    addDirectiveSymbols (libclang, context, file, recordedOffsets, directive, start);

                start += directive.size() + 1;
            }
        });
    }

    static bool hasDefinitionText (const LibClang& libclang, Cursor cursor)
    {
        return cursor.type == CursorType::macroDefinition or libclang.equalRanges (libclang.getCursorExtent (cursor), libclang.getSpellingNameRange (cursor, 0, 0)) == 0;
    }

    static int getOrCreateDefinition (IndexContext& context, Cursor cursor)
    {
        const auto key { static_cast<unsigned long long> (context.libclang.hashCursor (cursor)) };

        for (int candidate { 0 }; candidate < context.definitionIndices.getSize (key); ++candidate)
        {
            const auto word { context.definitionIndices.at (key, candidate) };

            if (context.libclang.equalCursors (getCursor (context.cursors, ling::HalfWords::unpackFirst (word)), cursor) != 0)
                return ling::HalfWords::unpackSecond (word);
        }

        const auto definitionRange { getDefinitionRange (context, cursor) };
        SourceFile definitionFile { nullptr };
        unsigned line { 0 };
        unsigned column { 0 };
        unsigned endLine { 0 };
        unsigned endColumn { 0 };

        context.libclang.getExpansionLocation (context.libclang.getRangeStart (definitionRange), &definitionFile, &line, &column, nullptr);
        context.libclang.getExpansionLocation (context.libclang.getRangeEnd (definitionRange), nullptr, &endLine, &endColumn, nullptr);

        const bool hasDefinition { definitionFile != nullptr and hasDefinitionText (context.libclang, cursor) };
        const auto definition { static_cast<int> (context.definitions.size()) / definitionStride };

        context.definitions.add (ling::HalfWords::pack (hasDefinition ? context.texts.add (getNormalPath (getText (context.libclang, context.libclang.getFileName (definitionFile)))) : invalidPosition, 0));
        context.definitions.add (ling::HalfWords::pack (hasDefinition ? static_cast<int> (line) : 0, hasDefinition ? static_cast<int> (column) : 0));
        context.definitions.add (ling::HalfWords::pack (hasDefinition ? static_cast<int> (endLine) : 0, hasDefinition ? static_cast<int> (endColumn) : 0));
        context.definitionIndices.add (key, ling::HalfWords::pack (addCursor (context.cursors, cursor), definition));

        return definition;
    }

    static void addPositionSymbols (IndexContext& context, const std::string& path, SourceFile file, int start, int end)
    {
        const auto key { getFileWord (file) };
        const auto getRow { [&context, key] (int position) { return static_cast<int> (context.records.at (key, position)) * recordStride; } };
        const auto isNamed { [&context, &getRow] (int position) { return ling::HalfWords::unpackSecond (context.recordRows.at (getRow (position))) != 0; } };
        const auto getType { [&context, &getRow] (int position) { return ling::HalfWords::unpackSecond (context.recordRows.at (getRow (position) + 2)); } };
        const auto getRank { [&isNamed, &getType] (int position) { return std::make_pair (isNamed (position), precedences[getType (position)]); } };
        int best { start };
        bool isMacroUse { false };

        for (int position { start }; position < end; ++position)
        {
            if (getRank (best) < getRank (position))
                best = position;

            isMacroUse = isMacroUse or (getType (position) == map::SyntaxTokenType::macro and isNamed (position));
        }

        for (int position { start }; position < end; ++position)
        {
            const auto row { getRow (position) };
            const auto types { context.recordRows.at (row + 5) };

            if (isMacroUse or position == best or isNamed (position))
            {
                const auto hoverPosition { ling::HalfWords::unpackFirst (context.recordRows.at (row + 4)) };
                const bool isLocalFile { file == nullptr or not context.isForeign (file) };
                const auto textIndex { isLocalFile and hoverPosition != invalidPosition ? getHoverTextIndex (context.libclang, context, hoverPosition) : invalidPosition };
                const auto hoverKey { static_cast<unsigned long long> (textIndex) };
                const bool hasHover { textIndex != invalidPosition };

                if (hasHover and not context.hoverIndices.contains (hoverKey))
                {
                    const auto hoverCursor { getCursor (context.cursors, ling::HalfWords::unpackSecond (context.hoverPositions.at (hoverPosition * hoverPositionStride + 2))) };
                    const auto definition { getOrCreateDefinition (context, hoverCursor) * definitionStride };
                    const auto pathText { ling::HalfWords::unpackFirst (context.definitions.at (definition)) };
                    const auto definitionStart { context.definitions.at (definition + 1) };
                    const auto definitionEnd { context.definitions.at (definition + 2) };

                    context.hoverIndices.add (hoverKey, static_cast<unsigned long long> (context.callbacks.addHover (context.callbacks.context, path.c_str(), context.texts.getPointer (textIndex), pathText != invalidPosition ? context.texts.getPointer (pathText) : nullptr, ling::HalfWords::unpackFirst (definitionStart), ling::HalfWords::unpackSecond (definitionStart), ling::HalfWords::unpackFirst (definitionEnd), ling::HalfWords::unpackSecond (definitionEnd))));
                }

                const auto hover { hasHover ? static_cast<int> (context.hoverIndices.at (hoverKey)) : LanguageCallbacks::noHover };

                context.callbacks.addSymbol (context.callbacks.context, path.c_str(), ling::HalfWords::unpackFirst (context.recordRows.at (row + 1)), ling::HalfWords::unpackSecond (context.recordRows.at (row + 1)), context.recordRows.at (row + 3), ling::HalfWords::unpackSecond (context.recordRows.at (row)), ling::HalfWords::unpackFirst (context.recordRows.at (row + 2)), getType (position), hover, context.typeSymbols.begin() + ling::HalfWords::unpackFirst (types), ling::HalfWords::unpackSecond (types));
            }
        }
    }

    static void addChosenSymbols (const LibClang& libclang, IndexContext& context)
    {
        context.records.applyToKeys ([&libclang, &context] (unsigned long long key)
        {
            const auto file { getSourceFile (key) };
            const auto path { getNormalPath (getText (libclang, libclang.getFileName (file))) };
            const auto getRow { [&context, key] (int position) { return static_cast<int> (context.records.at (key, position)) * recordStride; } };

            context.records.sort (key, [&context] (unsigned long long first, unsigned long long second)
            {
                return ling::HalfWords::unpackFirst (context.recordRows.at (static_cast<int> (first) * recordStride)) < ling::HalfWords::unpackFirst (context.recordRows.at (static_cast<int> (second) * recordStride));
            });

            for (int start { 0 }; start < context.records.getSize (key);)
            {
                int end { start + 1 };

                while (end < context.records.getSize (key) and ling::HalfWords::unpackFirst (context.recordRows.at (getRow (end))) == ling::HalfWords::unpackFirst (context.recordRows.at (getRow (start))))
                    ++end;

                addPositionSymbols (context, path, file, start, end);
                start = end;
            }
        });
    }

    static Cursor getInnerArgument (IndexContext& context, Cursor argument)
    {
        static const ling::LookupTable innerArgumentTypes {
            {
                { static_cast<int> (CursorType::unexposedDeclaration),           false },
                { static_cast<int> (CursorType::declarationReferenceExpression), true },
                { static_cast<int> (CursorType::memberReferenceExpression),      true },
                { static_cast<int> (CursorType::unexposedExpression),            true },
                { static_cast<int> (CursorType::callExpression),                 true },
            }
        };

        Cursor found { argument };
        Cursor previous { argument };

        do
        {
            previous = found;

            applyToChildren (context.libclang, previous, [&context, &found, previous] (Cursor child)
            {
                if (innerArgumentTypes[static_cast<int> (child.type)] != 0 and context.libclang.equalRanges (context.libclang.getCursorExtent (child), context.libclang.getCursorExtent (previous)) != 0)
                {
                    found = child;
                    return ChildVisitResult::visitBreak;
                }

                return ChildVisitResult::visitContinue;
            });
        } while (context.libclang.equalCursors (previous, found) == 0 and found.type != CursorType::declarationReferenceExpression and found.type != CursorType::memberReferenceExpression);

        return found;
    }

    static ValueType getBareType (const LibClang& libclang, ValueType type)
    {
        const bool isReference { type.type == ValueCategory::lValueReference or type.type == ValueCategory::rValueReference };

        return libclang.getUnqualifiedType (libclang.getCanonicalType (isReference ? libclang.getPointeeType (type) : type));
    }

    static std::string getHoverPassing (const LibClang& libclang, Cursor parameter, Cursor inner)
    {
        static const ling::LookupTable typeFamilies {
            {
                { static_cast<int> (ValueCategory::invalid),             0 },
                { static_cast<int> (ValueCategory::record),              1 },
                { static_cast<int> (ValueCategory::pointer),             2 },
                { static_cast<int> (ValueCategory::constantArray),       2 },
                { static_cast<int> (ValueCategory::incompleteArray),     2 },
                { static_cast<int> (ValueCategory::functionPrototype),   2 },
                { static_cast<int> (ValueCategory::functionNoPrototype), 2 },
                { static_cast<int> (ValueCategory::nullPointer),         2 },
            }
        };

        const char space { static_cast<char> (Chars::space) };
        const auto parameterType { libclang.getCursorType (parameter) };
        const auto name { getText (libclang, libclang.getCursorSpelling (parameter)) };
        const auto innerType { getBareType (libclang, libclang.getCursorType (inner)) };
        const auto bareType { getBareType (libclang, parameterType) };
        const int family { typeFamilies[static_cast<int> (bareType.type)] };
        const bool isConverted { libclang.equalTypes (innerType, bareType) == 0 and not (family != 0 and family == typeFamilies[static_cast<int> (innerType.type)]) };
        const bool isValue { isConverted or not (parameterType.type == ValueCategory::lValueReference or parameterType.type == ValueCategory::rValueReference) };
        const auto reference { isValue ? std::string() : std::string (HoverLabel::passedBy) + space + (libclang.isConstQualifiedType (libclang.getPointeeType (parameterType)) != 0 ? std::string (HoverLabel::passedConst) + space : std::string()) + HoverLabel::passedReference + space };
        const auto subject { name.empty() ? (isValue ? std::string (HoverLabel::passedByValue) : std::string()) : std::string (HoverLabel::passedAs) + space + name };
        const auto conversion { isConverted ? space + std::string (HoverLabel::convertedTo) + space + getHoverType (libclang, parameterType, false) + HoverLabel::convertedClose : std::string() };

        return std::string (HoverLabel::passed) + space + reference + subject + conversion;
    }

    static const ling::TextMap& getSimpleBuiltins()
    {
        static const ling::TextMap simpleBuiltins { std::initializer_list<std::pair<std::string_view, int>> {
                { "addressof",        1 },
                { "as_const",         1 },
                { "forward",          1 },
                { "move",             1 },
                { "move_if_noexcept", 1 },
        } };

        return simpleBuiltins;
    }

    static std::string_view getStrippedName (std::string_view text)
    {
        return text.substr (std::min (text.find_first_not_of (static_cast<char> (Chars::underscore)), text.size()));
    }

    static std::string getParameterLabel (IndexContext& context, Cursor parameter, Cursor argument)
    {
        const auto& libclang { context.libclang };
        const auto trimFront { [] (std::string_view text, bool (*isTrimmed) (char))
        {
            while (not text.empty() and isTrimmed (text.front()))
                text.remove_prefix (1);

            return text;
        } };
        const auto trimBack { [] (std::string_view text, bool (*isTrimmed) (char))
        {
            while (not text.empty() and isTrimmed (text.back()))
                text.remove_suffix (1);

            return text;
        } };
        const auto endsWith { [] (std::string_view text, std::string_view suffix)
        {
            return text.size() >= suffix.size() and text.compare (text.size() - suffix.size(), suffix.size(), suffix) == 0;
        } };
        const auto isWhitespace { [] (char character) { return std::isspace (static_cast<unsigned char> (character)) != 0; } };
        const auto isIgnored { [] (char character) { return static_cast<int> (character) == Chars::space or static_cast<int> (character) == Chars::equals or static_cast<int> (character) == Chars::dot; } };
        const auto parameterName { getText (libclang, libclang.getCursorSpelling (parameter)) };
        const std::string_view name { getStrippedName (parameterName) };
        const auto extent { libclang.getCursorExtent (argument) };
        const auto parameterType { libclang.getCursorType (parameter) };
        SourceFile file { nullptr };
        SourceFile endFile { nullptr };
        unsigned offset { 0 };
        unsigned endOffset { 0 };
        bool isSpelledName { false };
        bool isNamedByComment { false };

        libclang.getSpellingLocation (libclang.getRangeStart (extent), &file, nullptr, nullptr, &offset);
        libclang.getSpellingLocation (libclang.getRangeEnd (extent), &endFile, nullptr, nullptr, &endOffset);

        if (file != nullptr and not name.empty())
        {
            context.addPreprocessedFile (file, libclang.getCursorTranslationUnit (argument));

            const auto contents { context.getOrCreateFileContents (file) };

            if (file == endFile and endOffset > offset and endOffset <= contents.size())
            {
                const auto trimmed { trimBack (trimFront (contents.substr (offset, endOffset - offset), isWhitespace), isWhitespace) };

                isSpelledName = trimmed.compare (name) == 0;
            }

            auto prefix { trimBack (contents.substr (0, std::min (static_cast<std::size_t> (offset), contents.size())), isWhitespace) };

            if (endsWith (prefix, Chars::cssCommentClose))
            {
                prefix = trimBack (prefix.substr (0, prefix.size() - std::string_view (Chars::cssCommentClose).size()), isIgnored);

                if (endsWith (prefix, name))
                {
                    prefix = trimBack (prefix.substr (0, prefix.size() - name.size()), isIgnored);
                    isNamedByComment = endsWith (prefix, Chars::cssCommentOpen);
                }
            }
        }

        const bool isReference { parameterType.type == ValueCategory::lValueReference and libclang.isConstQualifiedType (libclang.getPointeeType (parameterType)) == 0 };
        const bool hasName { not name.empty() and not isSpelledName and not isNamedByComment };

        return isReference or hasName ? std::string (isReference ? std::string_view (InlayHintLabel::reference) : std::string_view {}) + std::string (hasName ? name : std::string_view {}) + InlayHintLabel::parameterSuffix : std::string();
    }

    static void addParameterHints (const LibClang& libclang, IndexContext& context, Cursor call, Cursor callee, std::string_view name)
    {
        const auto getEndOffset { [&libclang] (Cursor cursor)
        {
            unsigned offset { 0 };

            libclang.getSpellingLocation (libclang.getRangeEnd (libclang.getCursorExtent (cursor)), nullptr, nullptr, nullptr, &offset);

            return offset;
        } };
        const int parameterCount { libclang.getNumArguments (callee) };
        const auto parameterName { parameterCount == 1 ? getText (libclang, libclang.getCursorSpelling (libclang.getArgument (callee, 0))) : std::string {} };
        const std::string_view operatorName { HoverLabel::operatorName };
        const std::string_view setterPrefix { InlayHintLabel::setterPrefix };
        const int objectArgumentCount { static_cast<int> (name.compare (HoverLabel::callOperator) == 0) };
        auto parent { libclang.getCursorSemanticParent (callee) };

        while (parent.type == CursorType::cursorNamespace and libclang.isInlineNamespace (parent) != 0)
            parent = libclang.getCursorSemanticParent (parent);

        const bool isStandard { parent.type == CursorType::cursorNamespace and getText (libclang, libclang.getCursorSpelling (parent)).compare (InlayHintLabel::standardNamespace) == 0 };
        const bool isBuiltin { isStandard and getSimpleBuiltins().contains (name) };
        const bool isOperator { name.compare (0, operatorName.size(), operatorName) == 0 and name.compare (HoverLabel::callOperator) != 0 };
        const bool isCopyOrMove { libclang.isCopyConstructor (callee) != 0 or libclang.isMoveConstructor (callee) != 0 };
        const bool isSetter { parameterCount == 1 and name.size() >= setterPrefix.size() and isSameText (name.substr (0, setterPrefix.size()), setterPrefix) and isSameText (getStrippedName (name.substr (setterPrefix.size())), getStrippedName (parameterName)) };
        const bool isHinted { not (isOperator or isCopyOrMove or isBuiltin or isSetter) };
        const int count { std::min (libclang.getNumArguments (call) - objectArgumentCount, parameterCount) };
        const auto callEndOffset { getEndOffset (call) };

        for (int index { 0 }; isHinted and index < count and libclang.getArgument (call, static_cast<unsigned> (index + objectArgumentCount)).type != CursorType::packExpansionExpression; ++index)
        {
            const auto argument { libclang.getArgument (call, static_cast<unsigned> (index + objectArgumentCount)) };
            const auto label { getParameterLabel (context, libclang.getArgument (callee, static_cast<unsigned> (index)), argument) };

            if (not label.empty() and getEndOffset (argument) != callEndOffset)
                context.addInlayHint (argument, label, ToolchainValue::parameterHintType, false, true);
        }
    }

    static ValueType getPointeeRoot (const LibClang& libclang, ValueType type)
    {
        ValueType root { type };

        while (root.type == ValueCategory::pointer or root.type == ValueCategory::lValueReference or root.type == ValueCategory::rValueReference)
            root = libclang.getPointeeType (root);

        return root;
    }

    static bool isDeducedType (const LibClang& libclang, ValueType type)
    {
        const auto canonical { libclang.getCanonicalType (type) };
        const bool isDeduced { getPointeeRoot (libclang, type).type == ValueCategory::typeAuto and getPointeeRoot (libclang, canonical).type != ValueCategory::typeAuto };

        return isDeduced and getText (libclang, libclang.getTypeSpelling (canonical)).find (ToolchainWord::templateParameterSpelling) == std::string::npos;
    }

    static std::string getTypeHintDeclaration (const LibClang& libclang, Cursor cursor)
    {
        static const ling::Words typeHintPrinting {
                ling::HalfWords::pack (static_cast<int> (PrintingPolicyProperty::anonymousTagLocations), static_cast<int> (0)),
                ling::HalfWords::pack (static_cast<int> (PrintingPolicyProperty::suppressScope),         static_cast<int> (1)),
                ling::HalfWords::pack (static_cast<int> (PrintingPolicyProperty::suppressInitializers),  static_cast<int> (1)),
                ling::HalfWords::pack (static_cast<int> (PrintingPolicyProperty::suppressSpecifiers),    static_cast<int> (1)),
                ling::HalfWords::pack (static_cast<int> (PrintingPolicyProperty::terseOutput),           static_cast<int> (1)),
        };

        const auto policy { libclang.getCursorPrintingPolicy (cursor) };

        for (const auto word : typeHintPrinting)
            libclang.setPrintingPolicyProperty (policy, ling::HalfWords::unpackFirst (word), static_cast<unsigned> (ling::HalfWords::unpackSecond (word)));

        const auto declaration { getText (libclang, libclang.getCursorPrettyPrinted (cursor, policy)) };

        libclang.disposePrintingPolicy (policy);

        return declaration;
    }

    static std::string getReturnTypeText (const LibClang& libclang, Cursor function)
    {
        const char space { static_cast<char> (Chars::space) };
        const auto declaration { getTypeHintDeclaration (libclang, function) };
        const auto position { declaration.find (getText (libclang, libclang.getCursorSpelling (function)) + HoverLabel::valueOpen) };
        const std::string_view type { std::string_view (declaration).substr (0, position != std::string::npos ? position : 0) };

        return std::string (type.substr (0, type.find_last_not_of (space) + 1));
    }

    static void addTypeHint (IndexContext& context, SourceLocation location, std::string_view prefix, std::string_view type)
    {
        if (not type.empty() and type.size() < static_cast<std::size_t> (ToolchainValue::typeNameLimit))
            context.addHint (location, std::string (prefix) + std::string (type), ToolchainValue::typeHintType, false, false);
    }

    static void addVariableTypeHint (const LibClang& libclang, IndexContext& context, Cursor variable)
    {
        const char space { static_cast<char> (Chars::space) };
        const auto name { getText (libclang, libclang.getCursorSpelling (variable)) };

        if (not name.empty() and isDeducedType (libclang, libclang.getCursorType (variable)))
        {
            const auto declaration { getTypeHintDeclaration (libclang, variable) };
            const bool isNamed { declaration.size() >= name.size() and declaration.compare (declaration.size() - name.size(), name.size(), name) == 0 };

            if (isNamed)
            {
                const std::string_view type { std::string_view (declaration).substr (0, declaration.size() - name.size()) };

                addTypeHint (context, libclang.getRangeEnd (libclang.getSpellingNameRange (variable, 0, 0)), InlayHintLabel::typePrefix, type.substr (0, type.find_last_not_of (space) + 1));
            }
        }
    }

    static Cursor getCallOperator (IndexContext& context, Cursor lambda)
    {
        Cursor callOperator {};

        applyToChildren (context.libclang, context.libclang.getTypeDeclaration (context.libclang.getCursorType (lambda)), [&context, &callOperator] (Cursor child)
        {
            if (child.type == CursorType::cxxMethod and getText (context.libclang, context.libclang.getCursorSpelling (child)).compare (HoverLabel::callOperator) == 0)
            {
                callOperator = child;
                return ChildVisitResult::visitBreak;
            }

            return ChildVisitResult::visitContinue;
        });

        return callOperator;
    }

    static void addLambdaReturnHint (const LibClang& libclang, IndexContext& context, Cursor lambda)
    {
        const auto callOperator { getCallOperator (context, lambda) };

        if (isDeducedType (libclang, libclang.getCursorResultType (callOperator)))
        {
            const auto translationUnit { libclang.getCursorTranslationUnit (lambda) };
            SourceToken* tokens { nullptr };
            unsigned tokenCount { 0 };

            libclang.tokenize (translationUnit, libclang.getCursorExtent (lambda), &tokens, &tokenCount);

            if (tokenCount > 0 and isTokenByte (libclang, translationUnit, tokens[0], Chars::openBracket))
            {
                const auto introducerEnd { getClosingIndex (libclang, translationUnit, tokens, tokenCount, 0, Chars::openBracket, Chars::closeBracket) };
                const bool hasParameters { introducerEnd + 1 < tokenCount and isTokenByte (libclang, translationUnit, tokens[introducerEnd + 1], Chars::openParen) };
                const auto listEnd { hasParameters ? getClosingIndex (libclang, translationUnit, tokens, tokenCount, introducerEnd + 1, Chars::openParen, Chars::closeParen) : introducerEnd };

                addTypeHint (context, libclang.getRangeEnd (libclang.getTokenExtent (translationUnit, tokens[listEnd])), InlayHintLabel::returnPrefix, getReturnTypeText (libclang, callOperator));
            }

            libclang.disposeTokens (translationUnit, tokens, tokenCount);
        }
    }

    static void addFunctionReturnHint (const LibClang& libclang, IndexContext& context, Cursor function)
    {
        if (isDeducedType (libclang, libclang.getCursorResultType (function)))
        {
            const auto translationUnit { libclang.getCursorTranslationUnit (function) };
            const auto nameEnd { libclang.getRangeEnd (libclang.getSpellingNameRange (function, 0, 0)) };
            SourceToken* tokens { nullptr };
            unsigned tokenCount { 0 };

            libclang.tokenize (translationUnit, libclang.getRange (nameEnd, libclang.getRangeEnd (libclang.getCursorExtent (function))), &tokens, &tokenCount);

            if (tokenCount > 0 and isTokenByte (libclang, translationUnit, tokens[0], Chars::openParen))
            {
                const auto listEnd { getClosingIndex (libclang, translationUnit, tokens, tokenCount, 0, Chars::openParen, Chars::closeParen) };

                addTypeHint (context, libclang.getRangeEnd (libclang.getTokenExtent (translationUnit, tokens[listEnd])), InlayHintLabel::returnPrefix, getReturnTypeText (libclang, function));
            }

            libclang.disposeTokens (translationUnit, tokens, tokenCount);
        }
    }

    static ChildVisitResult onBinding (Cursor cursor, Cursor, ClientData clientData)
    {
        auto& context { *static_cast<IndexContext*> (clientData) };
        const auto& libclang { context.libclang };

        if (cursor.type == CursorType::unexposedDeclaration)
        {
            const auto usr { libclang.getCursorUSR (cursor) };
            const auto spelling { libclang.getCursorSpelling (cursor) };

            const auto record { context.addSymbol (libclang.getCursorLocation (cursor), libclang.getCString (usr), cursor, LanguageRole::declaration, getEntityType (static_cast<int> (IndexEntityType::variable)), libclang.getCString (spelling), invalidPosition) };
            addTypeDefinition (context, record, cursor);
            libclang.disposeString (spelling);
            libclang.disposeString (usr);
        }

        return ChildVisitResult::visitContinue;
    }

    static void addBindingSymbols (const LibClang& libclang, IndexContext& context, Cursor cursor)
    {
        libclang.visitChildren (cursor, onBinding, &context);
    }

    static void addPrototypeParameterSymbols (const LibClang& libclang, IndexContext& context, Cursor cursor)
    {
        const auto function { libclang.getCursorSemanticParent (cursor) };

        if (libclang.equalCursors (libclang.getCursorDefinition (function), function) == 0)
        {
            const auto name { getText (libclang, libclang.getCursorSpelling (cursor)) };

            if (not name.empty())
            {
                const auto location { libclang.getCursorLocation (cursor) };
                const auto usr { getText (libclang, libclang.getCursorUSR (cursor)) };
                const auto record { context.addSymbol (location, usr.c_str(), cursor, LanguageRole::declaration, getEntityType (static_cast<int> (IndexEntityType::variable)), name.c_str(), context.addHover (location, usr.c_str(), cursor)) };

                addTypeDefinition (context, record, cursor);
            }
        }
    }

    static void addTemplateParameterSymbols (const LibClang& libclang, IndexContext& context, Cursor cursor)
    {
        const auto parameter { libclang.getCursorReferenced (cursor) };
        const int type { templateParameterTypes[static_cast<int> (parameter.type)] };

        if (type != 0)
        {
            const int role { parameter.type == cursor.type ? LanguageRole::declaration | LanguageRole::definition : LanguageRole::reference };
            const auto usr { libclang.getCursorUSR (parameter) };
            const auto spelling { libclang.getCursorSpelling (parameter) };

            const auto record { context.addSymbol (libclang.getCursorLocation (cursor), libclang.getCString (usr), parameter, role, type, libclang.getCString (spelling), context.addHover (libclang.getCursorLocation (cursor), libclang.getCString (usr), parameter)) };
            addTypeDefinition (context, record, parameter);
            libclang.disposeString (spelling);
            libclang.disposeString (usr);
        }
    }

    static void addCallRecords (const LibClang& libclang, IndexContext& context, Cursor cursor)
    {
        const auto callee { libclang.getCursorReferenced (cursor) };
        const auto calleeName { getText (libclang, libclang.getCursorSpelling (callee)) };
        const std::string_view operatorName { HoverLabel::operatorName };
        const bool isImplicit { libclang.getNumArguments (cursor) == 1 and libclang.equalRanges (libclang.getCursorExtent (cursor), libclang.getCursorExtent (libclang.getArgument (cursor, 0))) != 0 };
        const bool isSkipped { isImplicit or libclang.isVariadic (callee) != 0 or calleeName.compare (0, operatorName.size(), operatorName) == 0 };

        if (context.keptRanges.isEmpty())
            addParameterHints (libclang, context, cursor, callee, calleeName);

        for (int index { 0 }; not isSkipped and index < std::min (libclang.getNumArguments (cursor), libclang.getNumArguments (callee)); ++index)
        {
            const auto inner { getInnerArgument (context, libclang.getArgument (cursor, static_cast<unsigned> (index))) };
            SourceFile file { nullptr };
            unsigned offset { 0 };

            libclang.getSpellingLocation (libclang.getCursorLocation (inner), &file, nullptr, nullptr, &offset);

            if (inner.type == CursorType::declarationReferenceExpression or inner.type == CursorType::memberReferenceExpression)
                context.passings.set (ling::Wyhash::mix (getFileWord (file), static_cast<unsigned long long> (offset)), static_cast<unsigned long long> (context.texts.add (getHoverPassing (libclang, libclang.getArgument (callee, static_cast<unsigned> (index)), inner))));
        }
    }

    static ChildVisitResult onCursor (Cursor cursor, Cursor parent, ClientData clientData)
    {
        using AddRecord = void (*) (const LibClang&, IndexContext&, Cursor);

        static const ling::AddressTable cursorRecords {
            {
                { static_cast<int> (CursorType::unexposedExpression),            reinterpret_cast<const void*> (static_cast<AddRecord> (nullptr)) },
                { static_cast<int> (CursorType::unexposedDeclaration),           reinterpret_cast<const void*> (static_cast<AddRecord> (addBindingSymbols)) },
                { static_cast<int> (CursorType::variableDeclaration),            reinterpret_cast<const void*> (static_cast<AddRecord> (addVariableTypeHint)) },
                { static_cast<int> (CursorType::parameterDeclaration),           reinterpret_cast<const void*> (static_cast<AddRecord> (addPrototypeParameterSymbols)) },
                { static_cast<int> (CursorType::functionDeclaration),            reinterpret_cast<const void*> (static_cast<AddRecord> (addFunctionReturnHint)) },
                { static_cast<int> (CursorType::cxxMethod),                      reinterpret_cast<const void*> (static_cast<AddRecord> (addFunctionReturnHint)) },
                { static_cast<int> (CursorType::lambdaExpression),               reinterpret_cast<const void*> (static_cast<AddRecord> (addLambdaReturnHint)) },
                { static_cast<int> (CursorType::templateTypeParameter),          reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::nonTypeTemplateParameter),       reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::templateTemplateParameter),      reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::typeReference),                  reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::templateReference),              reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::declarationReferenceExpression), reinterpret_cast<const void*> (static_cast<AddRecord> (addTemplateParameterSymbols)) },
                { static_cast<int> (CursorType::callExpression),                 reinterpret_cast<const void*> (static_cast<AddRecord> (addCallRecords)) },
            }
        };

        auto& context { *static_cast<IndexContext*> (clientData) };

        if (context.callbacks.shouldExit (context.callbacks.context) != 0)
            return ChildVisitResult::visitBreak;

        if (cursor.type == CursorType::macroDefinition or cursor.type == CursorType::macroExpansion)
            return onMacro (cursor, parent, clientData);

        if (static_cast<int> (cursor.type) >= static_cast<int> (CursorType::macroDefinition))
            return ChildVisitResult::visitContinue;

        const auto& libclang { context.libclang };
        const bool isContainer { cursor.type == CursorType::cursorNamespace or cursor.type == CursorType::linkageSpecification };
        const auto location { libclang.getCursorLocation (cursor) };

        if (not isContainer and libclang.isInSystemHeader (location) != 0)
            return ChildVisitResult::visitContinue;

        SourceFile file { nullptr };

        libclang.getSpellingLocation (location, &file, nullptr, nullptr, nullptr);

        if (file != nullptr and context.preprocessedFiles.contains (getFileWord (file)))
        {
            const bool isOwned { libclang.isInSystemHeader (location) == 0 and not context.isForeign (file) };

            if (isOwned and (isContainer or context.isExtentKept (file, libclang.getCursorExtent (cursor))))
            {
                const auto addCursorRecord { reinterpret_cast<AddRecord> (reinterpret_cast<std::uintptr_t> (cursorRecords[static_cast<int> (cursor.type)])) };

                if (addCursorRecord != nullptr)
                    addCursorRecord (libclang, context, cursor);

                return ChildVisitResult::recurse;
            }
        }

        if (file == nullptr or (isContainer and context.ownedContainers.contains (getFileWord (file))))
            return ChildVisitResult::recurse;

        return ChildVisitResult::visitContinue;
    }

    static void addCallPassings (const LibClang& libclang, IndexContext& context, TranslationUnit translationUnit)
    {
        libclang.visitChildren (libclang.getTranslationUnitCursor (translationUnit), onCursor, &context);
    }

    static int getOrCreateHoverText (const LibClang& libclang, IndexContext& context, Cursor cursor, unsigned long long symbol, SourceFile mainFile, bool hasDefinition)
    {
        const auto key { ling::Wyhash::mix (static_cast<unsigned long long> (libclang.hashCursor (cursor)), getFileWord (mainFile)) };

        for (int candidate { 0 }; candidate < context.hoverTexts.getSize (key); ++candidate)
        {
            const auto word { context.hoverTexts.at (key, candidate) };

            if (libclang.equalCursors (getCursor (context.cursors, ling::HalfWords::unpackFirst (word)), cursor) != 0)
                return ling::HalfWords::unpackSecond (word);
        }

        const auto provider { getOrCreateProvider (libclang, context, cursor, symbol, mainFile) };
        const auto parts { getOrCreateHoverParts (context, cursor, hasDefinition) };
        const auto textIndex { context.texts.add (getHover (context, parts, std::string_view {}, context.texts.get (provider), hasDefinition)) };

        context.hoverTexts.add (key, ling::HalfWords::pack (addCursor (context.cursors, cursor), textIndex));

        return textIndex;
    }

    static int getHoverTextIndex (const LibClang& libclang, IndexContext& context, int hoverPosition)
    {
        const auto base { hoverPosition * hoverPositionStride };
        const auto cached { context.hoverPositions.at (base + 4) };

        if (ling::HalfWords::unpackSecond (cached) == invalidPosition)
            return ling::HalfWords::unpackFirst (cached);

        const auto file { getSourceFile (context.hoverPositions.at (base)) };
        const auto cursor { getCursor (context.cursors, ling::HalfWords::unpackSecond (context.hoverPositions.at (base + 2))) };
        const auto symbol { context.hoverPositions.at (base + 3) };
        SourceFile definitionFile { nullptr };

        libclang.getExpansionLocation (libclang.getRangeStart (libclang.getCursorExtent (cursor)), &definitionFile, nullptr, nullptr, nullptr);

        const bool hasDefinition { definitionFile != nullptr and hasDefinitionText (libclang, cursor) };
        const auto offset { static_cast<unsigned> (ling::HalfWords::unpackFirst (context.hoverPositions.at (base + 2))) };
        int textIndex { invalidPosition };

        if (context.getPassing (file, offset).empty())
        {
            textIndex = getOrCreateHoverText (libclang, context, cursor, symbol, file, hasDefinition);
        }
        else
        {
            const auto provider { getOrCreateProvider (libclang, context, cursor, symbol, file) };
            const auto parts { getOrCreateHoverParts (context, cursor, hasDefinition) };

            textIndex = context.texts.add (getHover (context, parts, context.getPassing (file, offset), context.texts.get (provider), hasDefinition));
        }

        context.hoverPositions.set (base + 4, ling::HalfWords::pack (textIndex, invalidPosition));
        return textIndex;
    }

    static void addDiagnostics (const LibClang& libclang, IndexContext& context, TranslationUnit translationUnit)
    {
        for (unsigned position { 0 }; position < libclang.getNumDiagnostics (translationUnit); ++position)
        {
            const std::unique_ptr<void, decltype (LibClang::disposeDiagnostic)> diagnostic { libclang.getDiagnostic (translationUnit, position), libclang.disposeDiagnostic };
            const auto severity { libclang.getDiagnosticSeverity (diagnostic.get()) };
            const auto location { libclang.getDiagnosticLocation (diagnostic.get()) };
            SourceFile file { nullptr };
            unsigned line { 0 };
            unsigned column { 0 };

            libclang.getSpellingLocation (location, &file, &line, &column, nullptr);
            const auto [endLine, endColumn] { libclang.getDiagnosticNumRanges (diagnostic.get()) > 0 ? getEndPosition (libclang, libclang.getDiagnosticRange (diagnostic.get(), 0), file, line, column) : std::make_pair (line, column) };

            if (file != nullptr and severity >= ToolchainValue::reportedSeverity and libclang.isInSystemHeader (location) == 0)
            {
                if (not context.isForeign (file))
                {
                    const auto normalPath { getNormalPath (getText (libclang, libclang.getFileName (file))) };
                    const auto message { libclang.getDiagnosticSpelling (diagnostic.get()) };

                    context.callbacks.addDiagnostic (context.callbacks.context, normalPath.c_str(), static_cast<int> (line), static_cast<int> (column), static_cast<int> (endLine), static_cast<int> (endColumn), diagnosticSeverities[severity], libclang.getCString (message));
                    libclang.disposeString (message);
                }

                addFixIts (libclang, context, diagnostic.get());
            }
        }
    }

    static void addUnitRecords (const LibClang& libclang, IndexContext& context, const ling::Pointers& commandLine, const char* directory, TranslationUnit translationUnit)
    {
        addSearchDirectories (context, commandLine, directory);
        addIncludes (libclang, context, translationUnit, commandLine);
        addCallPassings (libclang, context, translationUnit);
        addMacroUses (libclang, context);
        addChosenSymbols (libclang, context);
        addCompletions (context);
        addDiagnostics (libclang, context, translationUnit);
    }

    static IndexerCallbacks getIndexerCallbacks()
    {
        return {
            [] (ClientData clientData, void*)
            {
                const auto& indexContext { *static_cast<IndexContext*> (clientData) };

                return indexContext.callbacks.shouldExit (indexContext.callbacks.context);
            },
            nullptr,
            [] (ClientData clientData, SourceFile mainFile, void*) -> IndexClientFile
            {
                auto& indexContext { *static_cast<IndexContext*> (clientData) };

                indexContext.addPreprocessedFile (mainFile);
                return nullptr;
            },
            [] (ClientData clientData, const IncludedFileInfo* includedFile) -> IndexClientFile
            {
                auto& indexContext { *static_cast<IndexContext*> (clientData) };

                if (includedFile->file != nullptr and not indexContext.isForeign (includedFile->file))
                    indexContext.addPreprocessedFile (includedFile->file);

                return nullptr;
            },
            nullptr, nullptr, onDeclaration, onReference
        };
    }

    static void applyToSkippedRanges (const LibClang& libclang, TranslationUnit translationUnit, SourceFile file, const std::function<void (SourceRange range, unsigned start, unsigned end)>& function)
    {
        auto* skipped { libclang.getSkippedRanges (translationUnit, file) };

        if (skipped != nullptr)
        {
            for (unsigned index { 0 }; index < skipped->count; ++index)
            {
                const auto range { *(skipped->ranges + index) };
                const auto rangeStart { libclang.getRangeStart (range) };

                if (libclang.isInSystemHeader (rangeStart) == 0)
                {
                    unsigned start { 0 };
                    unsigned end { 0 };

                    libclang.getSpellingLocation (rangeStart, nullptr, nullptr, nullptr, &start);
                    libclang.getSpellingLocation (libclang.getRangeEnd (range), nullptr, nullptr, nullptr, &end);
                    function (range, start, end);
                }
            }

            libclang.disposeSourceRangeList (skipped);
        }
    }

    static ling::WordLists getSkippedRanges (const LibClang& libclang, IndexContext& context)
    {
        ling::WordLists ranges;

        context.preprocessedFiles.applyToKeys ([&libclang, &context, &ranges] (unsigned long long fileWord)
        {
            auto* const file { getSourceFile (fileWord) };

            if (file != nullptr and not context.isForeign (file))
            {
                applyToSkippedRanges (libclang, context.translationUnit, file, [&context, &ranges, file] (SourceRange, unsigned start, unsigned end)
                {
                    ranges.add (context.getOrCreatePathKey (file), ling::HalfWords::pack (static_cast<int> (start), static_cast<int> (end)));
                });
            }
        });

        return ranges;
    }

    static ling::WordLists getRemainingRanges (IndexContext& context, const ling::WordLists& skippedRanges)
    {
        const auto isInside { [] (unsigned long long inner, unsigned long long outer)
        {
            return ling::HalfWords::unpackFirst (outer) <= ling::HalfWords::unpackFirst (inner) and ling::HalfWords::unpackSecond (inner) <= ling::HalfWords::unpackSecond (outer);
        } };
        ling::WordLists remaining;

        context.preprocessedFiles.applyToKeys ([&context] (unsigned long long fileWord)
        {
            context.getOrCreatePathKey (getSourceFile (fileWord));
        });

        context.keptRanges.applyToKeys ([&context, &skippedRanges, &remaining, &isInside] (unsigned long long pathKey)
        {
            const bool isRead { context.pathFiles.contains (pathKey) };

            for (int keptPosition { 0 }; keptPosition < context.keptRanges.getSize (pathKey); ++keptPosition)
            {
                const auto kept { context.keptRanges.at (pathKey, keptPosition) };
                bool isStillSkipped { not isRead };

                for (int position { 0 }; position < skippedRanges.getSize (pathKey); ++position)
                    isStillSkipped = isStillSkipped or isInside (kept, skippedRanges.at (pathKey, position));

                if (isStillSkipped)
                    remaining.add (pathKey, kept);
                else
                {
                    for (int position { 0 }; position < skippedRanges.getSize (pathKey); ++position)
                        if (isInside (skippedRanges.at (pathKey, position), kept)) remaining.add (pathKey, skippedRanges.at (pathKey, position));
                }
            }
        });

        return remaining;
    }

    static ling::Pointers getTextualCommandLine (const ling::Pointers& commandLine)
    {
        const std::string_view frontendFlag { ToolchainWord::frontendFlag };
        const std::string_view precompiledIncludeFlag { ToolchainWord::precompiledIncludeFlag };
        ling::Pointers textualCommandLine;

        for (int position { 0 }; position < commandLine.size(); ++position)
        {
            if (position + 1 < commandLine.size() and frontendFlag.compare (commandLine.at (position)) == 0 and precompiledIncludeFlag.compare (commandLine.at (position + 1)) == 0)
                position += static_cast<int> (ToolchainValue::precompiledIncludeWidth) - 1;
            else
                textualCommandLine.add (commandLine.at (position));
        }

        return textualCommandLine;
    }

    static ling::Pointers getContextCommandLine (const ling::Pointers& commandLine, const ling::Pointers& flags)
    {
        ling::Pointers contextCommandLine;

        for (int position { 0 }; position < commandLine.size(); ++position)
            contextCommandLine.add (commandLine.at (position));

        for (int position { 0 }; position < flags.size(); ++position)
            contextCommandLine.add (flags.at (position));

        return contextCommandLine;
    }

    static std::string_view getDirectiveLine (std::string_view contents, unsigned offset)
    {
        const auto line { contents.substr (std::min (static_cast<std::size_t> (offset), contents.size())) };

        return line.substr (0, std::min (line.find (static_cast<char> (Chars::newline)), line.size()));
    }

    static std::string_view getHeaderName (std::string_view text)
    {
        const bool isAngled { not text.empty() and text.front() == Chars::lessThan };
        const bool isQuoted { not text.empty() and text.front() == Chars::doubleQuote };
        const auto closing { isAngled or isQuoted ? text.find (static_cast<char> (isAngled ? Chars::greaterThan : Chars::doubleQuote), 1) : std::string_view::npos };

        return closing == std::string_view::npos ? std::string_view {} : text.substr (0, closing + 1);
    }

    static void applyToWords (std::string_view text, const std::function<void (std::string_view word)>& function)
    {
        std::size_t position { 0 };

        while (position < text.size())
        {
            if (isIdentifierCharacter (text.at (position)))
            {
                const auto start { position };

                while (position < text.size() and isIdentifierCharacter (text.at (position)))
                    ++position;

                if (std::isdigit (static_cast<unsigned char> (text.at (start))) == 0)
                    function (text.substr (start, position - start));
            }
            else
                ++position;
        }
    }

    static void applyToDirectiveWords (std::string_view line, const std::function<void (std::string_view word)>& function)
    {
        static constexpr std::string_view operatorSeparators { " \t(" };
        const auto code { line.substr (0, std::min (line.find (Chars::doubleSlash), line.find (Chars::cssCommentOpen))) };
        std::size_t headerEnd { 0 };

        applyToWords (code, [code, &headerEnd, &function] (std::string_view word)
        {
            const auto start { static_cast<std::size_t> (word.data() - code.data()) };

            if (start >= headerEnd)
            {
                function (word);

                if (word.compare (ToolchainWord::hasIncludeOperator) == 0)
                {
                    const auto opening { std::min (code.find_first_not_of (operatorSeparators, start + word.size()), code.size()) };

                    headerEnd = opening + getHeaderName (code.substr (opening)).size();
                }
            }
        });
    }

    static std::string_view getDirectiveKeyword (std::string_view line)
    {
        std::string_view keyword;

        applyToDirectiveWords (line, [&keyword] (std::string_view word)
        {
            if (keyword.empty()) keyword = word;
        });

        return keyword;
    }

    static std::string_view getOpeningDirective (std::string_view contents, unsigned offset)
    {
        int depth { 0 };
        std::size_t end { std::min (static_cast<std::size_t> (offset), contents.size()) };

        while (end > 0)
        {
            const auto newline { contents.rfind (static_cast<char> (Chars::newline), end - 1) };
            const std::size_t lineStart { newline == std::string_view::npos ? 0 : newline + 1 };
            const auto line { contents.substr (lineStart, end - lineStart) };

            if (isDirective (line, ToolchainWord::endDirective))
                ++depth;
            else if (isDirective (line, ToolchainWord::conditionalDirective))
            {
                if (depth == 0) return line;

                --depth;
            }

            end = lineStart == 0 ? 0 : lineStart - 1;
        }

        return {};
    }

    static std::size_t getCommentEnd (std::string_view text, std::size_t position)
    {
        const std::string_view lineOpening { Chars::doubleSlash };
        const std::string_view blockOpening { Chars::cssCommentOpen };
        const std::string_view blockClosing { Chars::cssCommentClose };

        if (text.compare (position, lineOpening.size(), lineOpening) == 0)
            return std::min (text.find (static_cast<char> (Chars::newline), position), text.size());

        if (text.compare (position, blockOpening.size(), blockOpening) == 0)
        {
            const auto closing { text.find (blockClosing, position + blockOpening.size()) };

            return closing == std::string_view::npos ? text.size() : closing + blockClosing.size();
        }

        return position;
    }

    static void applyToCodeWords (std::string_view text, const std::function<void (std::string_view word)>& function)
    {
        std::size_t codeStart { 0 };
        std::size_t position { 0 };

        while (position < text.size())
        {
            const auto slash { std::min (text.find (static_cast<char> (Chars::slash), position), text.size()) };
            const auto commentEnd { getCommentEnd (text, slash) };

            if (commentEnd > slash)
            {
                applyToWords (text.substr (codeStart, slash - codeStart), function);
                codeStart = commentEnd;
            }

            position = std::max (commentEnd, slash + 1);
        }

        applyToWords (text.substr (codeStart), function);
    }

    static const ling::TextMap& getKeywordKeys()
    {
        static const auto keywordKeys ([]
        {
            ling::TextMap keys;

            for (int key { 0 }; keywords[key] != nullptr; ++key)
                keys.add (keywords[key], static_cast<unsigned long long> (key));

            return keys;
        }());

        return keywordKeys;
    }

    static ling::Tokens getTokens (const LibClang& libclang, TranslationUnit translationUnit, SourceRange range, std::string_view contents)
    {
        static const ling::LookupTable tokenTypes {
            {
                { static_cast<int> (SourceTokenType::punctuation), map::SyntaxTokenType::punctuation },
                { static_cast<int> (SourceTokenType::keyword), map::SyntaxTokenType::identifier },
                { static_cast<int> (SourceTokenType::identifier), map::SyntaxTokenType::identifier },
                { static_cast<int> (SourceTokenType::literal), map::SyntaxTokenType::string },
                { static_cast<int> (SourceTokenType::comment), map::SyntaxTokenType::comment },
            }
        };
        ling::Tokens tokens;
        SourceToken* sourceTokens { nullptr };
        unsigned tokenCount { 0 };

        libclang.tokenize (translationUnit, range, &sourceTokens, &tokenCount);

        for (unsigned index { 0 }; index < tokenCount; ++index)
        {
            const auto extent { libclang.getTokenExtent (translationUnit, sourceTokens[index]) };
            const auto type { tokenTypes[libclang.getTokenKind (sourceTokens[index])] };
            unsigned line { 0 };
            unsigned start { 0 };
            unsigned end { 0 };

            libclang.getSpellingLocation (libclang.getRangeStart (extent), nullptr, &line, nullptr, &start);
            libclang.getSpellingLocation (libclang.getRangeEnd (extent), nullptr, nullptr, nullptr, &end);

            const auto text { contents.substr (start, end - start) };
            const bool isKeywordText { type == map::SyntaxTokenType::identifier and getKeywordKeys().contains (text) };
            const auto width { type == map::SyntaxTokenType::punctuation ? 1u : end - start };

            for (unsigned offset { start }; offset < end; offset += width)
                tokens.add ({ static_cast<int> (offset), static_cast<int> (offset + width), isKeywordText ? map::SyntaxTokenType::keyword : type, isKeywordText ? static_cast<int> (getKeywordKeys().at (text)) : -1, static_cast<int> (line) });
        }

        libclang.disposeTokens (translationUnit, sourceTokens, tokenCount);
        return tokens;
    }

    static void addSkippedNames (std::string_view contents, const ling::Tokens& tokens, const ling::WordSet& activeNames, ling::WordSet& skippedNames)
    {
        CLanguageDocument document { contents, {}, {} };

        document.callbacks.context = &document;
        document.callbacks.addElement = [] (void* context, int, int, const LanguageToken*, int, int, int, int, int) { return static_cast<CLanguageDocument*> (context)->elements.size() / elementStride; };
        document.callbacks.addComment = [] (void*, int, const LanguageToken*, int) {};
        document.callbacks.addParameters = [] (void*, int, const LanguageToken*, int) {};
        document.callbacks.addMember = [] (void*, int) {};
        document.callbacks.addLinkEndpoints = [] (void*, int, int) {};
        addSourceElements (document, tokens.begin(), tokens.size());

        for (int element { 1 }; element < document.elements.size() / elementStride; ++element)
        {
            const auto scope { ling::HalfWords::unpackFirst (document.elements.at (element * elementStride)) };

            if ((roles[getElementType (document, element)] & LanguageRole::declaration) != 0 and not isFunctionScope (document, scope))
            {
                const auto& name { getLastNameToken (document, element) };
                const auto nameWord { getNameWord (contents.substr (static_cast<std::size_t> (name.start), static_cast<std::size_t> (name.end - name.start))) };

                if (not activeNames.contains (nameWord))
                    skippedNames.add (nameWord);
            }
        }
    }

    static void addReadWords (std::string_view contents, ling::WordSet& readWords)
    {
        for (std::size_t start { 0 }; start < contents.size();)
        {
            const auto line { getDirectiveLine (contents, static_cast<unsigned> (start)) };
            const bool isDirectiveLine { isMacroDirective (line) };
            const auto text { isDirectiveLine ? getDirectiveText (contents, start) : line };

            applyToWords (isDirectiveLine ? text.substr (getMacroBodyStart (text)) : text, [&readWords] (std::string_view word)
            {
                readWords.add (getNameWord (word));
            });

            start += text.size() + 1;
        }
    }

    static ling::WordSet getSkippedNames (const LibClang& libclang, TranslationUnit translationUnit, const ling::Texts& files, const PrecompiledHeader* baseHeader)
    {
        const auto getContents { [&libclang, translationUnit] (SourceFile file)
        {
            std::size_t size { 0 };
            const auto* const text { libclang.getFileContents (translationUnit, file, &size) };

            return text != nullptr ? std::string_view (text, size) : std::string_view {};
        } };
        ling::WordSet activeNames;
        ling::WordSet skippedNames;

        for (int index { 0 }; index < files.size(); ++index)
        {
            const bool isBaseFile { baseHeader != nullptr and baseHeader->files.contains (files.get (index)) };
            auto* const file { isBaseFile ? nullptr : libclang.getFile (translationUnit, files.getPointer (index)) };

            if (const auto contents { file != nullptr ? getContents (file) : std::string_view {} }; not contents.empty())
            {
                const auto addActiveName { [&activeNames] (std::string_view word) { activeNames.add (getNameWord (word)); } };
                std::size_t activeStart { 0 };

                applyToSkippedRanges (libclang, translationUnit, file, [contents, &addActiveName, &activeStart] (SourceRange, unsigned start, unsigned end)
                {
                    const auto activeEnd { std::max (activeStart, static_cast<std::size_t> (start)) };

                    applyToCodeWords (contents.substr (activeStart, activeEnd - activeStart), addActiveName);
                    activeStart = std::max (activeEnd, static_cast<std::size_t> (end));
                });

                applyToCodeWords (contents.substr (std::min (activeStart, contents.size())), addActiveName);
            }
        }

        for (int index { 0 }; index < files.size(); ++index)
        {
            const bool isBaseFile { baseHeader != nullptr and baseHeader->files.contains (files.get (index)) };
            auto* const file { isBaseFile ? nullptr : libclang.getFile (translationUnit, files.getPointer (index)) };

            if (const auto contents { file != nullptr ? getContents (file) : std::string_view {} }; not contents.empty())
            {
                applyToSkippedRanges (libclang, translationUnit, file, [&libclang, translationUnit, contents, &activeNames, &skippedNames] (SourceRange range, unsigned, unsigned)
                {
                    addSkippedNames (contents, getTokens (libclang, translationUnit, range, contents), activeNames, skippedNames);
                });
            }
        }

        if (baseHeader != nullptr)
        {
            baseHeader->skippedNames->applyToKeys ([&activeNames, &skippedNames] (unsigned long long nameWord)
            {
                if (not activeNames.contains (nameWord))
                    skippedNames.add (nameWord);
            });
        }

        return skippedNames;
    }

    static bool usesSkippedName (const IndexContext& context, std::string_view body)
    {
        const auto* const header { context.precompiledHeader.get() };
        bool usesName { header != nullptr and not header->skippedNames.has_value() };

        if (header != nullptr and header->skippedNames.has_value())
        {
            applyToCodeWords (body, [header, &usesName] (std::string_view word)
            {
                usesName = usesName or header->skippedNames->contains (getNameWord (word));
            });
        }

        return usesName;
    }

    static bool hasNonDirectiveCode (std::string_view body, const ling::TextMap& directives)
    {
        static constexpr std::string_view whitespaces { " \t\r\n\v\f" };

        for (std::size_t position { body.find_first_not_of (whitespaces) }; position != std::string_view::npos; position = body.find_first_not_of (whitespaces, position))
        {
            const auto commentEnd { getCommentEnd (body, position) };
            const auto directive { getDirectiveText (body, position) };
            const bool isComment { commentEnd > position };

            if (not isComment and (directive.front() != Chars::hash or not directives.contains (getDirectiveKeyword (getDirectiveLine (directive, 0)))))
                return true;

            position = isComment ? commentEnd : position + directive.size();
        }

        return false;
    }

    static unsigned addSkippedDirectives (IndexContext& mainContext, const ling::WordLists& keptRanges, ling::Texts& directiveTexts, ling::WordMap& directiveEntries, ling::WordSet& codeRanges, ling::WordSet& textualRanges, const ling::TextMap& platformMacros)
    {
        unsigned platformMask { 0 };

        keptRanges.applyToKeys ([&mainContext, &keptRanges, &directiveTexts, &directiveEntries, &codeRanges, &textualRanges, &platformMask, &platformMacros] (unsigned long long pathKey)
        {
            const auto contents { mainContext.getOrCreateFileContents (getSourceFile (mainContext.pathFiles.at (pathKey))) };

            for (int position { 0 }; position < keptRanges.getSize (pathKey); ++position)
            {
                const auto range { keptRanges.at (pathKey, position) };
                const auto start { static_cast<unsigned> (ling::HalfWords::unpackFirst (range)) };
                const auto end { static_cast<unsigned> (ling::HalfWords::unpackSecond (range)) };
                const auto line { getDirectiveLine (contents, start) };
                const auto bodyStart { std::min (static_cast<std::size_t> (start) + line.size() + 1, contents.size()) };
                const auto bodyEnd { std::min (static_cast<std::size_t> (end), contents.size()) };
                const auto body { bodyStart < bodyEnd ? contents.substr (bodyStart, bodyEnd - bodyStart) : std::string_view {} };
                const auto keyword { getDirectiveKeyword (line) };

                if (getConditionActions().contains (keyword) and hasNonDirectiveCode (body, getSkippedDirectives()))
                {
                    const auto action { static_cast<ConditionAction> (getConditionActions().at (keyword)) };
                    const auto sourceLine { action == ConditionAction::invert ? getOpeningDirective (contents, start) : line };

                    applyToDirectiveWords (sourceLine, [&platformMask, &platformMacros] (std::string_view word)
                    {
                        if (platformMacros.contains (word))
                            platformMask |= 1u << static_cast<unsigned> (platformMacros.at (word));
                    });

                    const auto rangeKey { ling::Wyhash::mix (pathKey, range) };

                    directiveEntries.add (rangeKey, ling::HalfWords::pack (directiveTexts.add (std::string (sourceLine)), static_cast<int> (action)));

                    if (hasNonDirectiveCode (body, getMacroDirectives()))
                    {
                        codeRanges.add (rangeKey);

                        if (usesSkippedName (mainContext, body))
                            textualRanges.add (rangeKey);
                    }
                }
            }
        });

        return platformMask;
    }

    static bool usesPrecompiledHeader (const ling::Pointers& commandLine)
    {
        return getArgumentPosition (commandLine, ToolchainWord::precompiledIncludeFlag, 0) < commandLine.size();
    }

    static bool isCommandDefinition (const ling::Pointers& commandLine, std::string_view word)
    {
        const std::string_view prefix { ToolchainWord::defineFlag };

        return std::any_of (commandLine.begin(), commandLine.begin() + commandLine.size(), [prefix, word] (const char* argument)
        {
            const std::string_view text { argument };
            const auto end { prefix.size() + word.size() };

            return text.compare (0, prefix.size(), prefix) == 0 and text.size() >= end and text.compare (prefix.size(), word.size(), word) == 0 and (text.size() == end or not isIdentifierCharacter (text.at (end)));
        });
    }

    static void addConditionFlags (std::map<std::string, ConditionAction>& conditionFlags, std::string_view line, ConditionAction action, const ling::Pointers& commandLine, const ling::TextMap& platformMacros, const ling::TextMap& ignoredConditionMacros)
    {
        const auto keyword { getDirectiveKeyword (line) };

        applyToDirectiveWords (line, [line, &conditionFlags, keyword, action, &commandLine, &platformMacros, &ignoredConditionMacros] (std::string_view word)
        {
            const auto afterWord { static_cast<std::size_t> (word.data() - line.data()) + word.size() };
            const auto nextToken { line.find_first_not_of (static_cast<char> (Chars::space), afterWord) };
            const bool isFunctionLike { nextToken != std::string_view::npos and line.at (nextToken) == static_cast<char> (Chars::openParen) };

            if (word.data() != keyword.data() and word.at (0) != static_cast<char> (Chars::underscore) and not isFunctionLike and word.compare (ToolchainWord::definedOperator) != 0 and not platformMacros.contains (word) and not ignoredConditionMacros.contains (word) and not getKeywordKeys().contains (word) and (action == ConditionAction::define or isCommandDefinition (commandLine, word)))
                conditionFlags.insert_or_assign (std::string (word), action);
        });
    }

    static ling::Texts getConditionFlags (const ling::WordLists& keptRanges, const ling::Texts& directiveTexts, const ling::WordMap& directiveEntries, const ling::WordSet& codeRanges, bool isInverted, const ling::Pointers& commandLine, const ling::TextMap& platformMacros, const ling::TextMap& ignoredConditionMacros)
    {
        std::map<std::string, ConditionAction> conditionFlags;
        ling::Texts flagTexts;

        const auto addRangeFlags { [&keptRanges, &directiveTexts, &directiveEntries, &codeRanges, &conditionFlags, isInverted, &commandLine, &platformMacros, &ignoredConditionMacros] (bool hasCode)
        {
            keptRanges.applyToKeys ([&keptRanges, &directiveTexts, &directiveEntries, &codeRanges, &conditionFlags, isInverted, &commandLine, &platformMacros, &ignoredConditionMacros, hasCode] (unsigned long long pathKey)
            {
                for (int position { 0 }; position < keptRanges.getSize (pathKey); ++position)
                {
                    const auto key { ling::Wyhash::mix (pathKey, keptRanges.at (pathKey, position)) };

                    if (directiveEntries.contains (key) and codeRanges.contains (key) == hasCode)
                    {
                        const auto entry { directiveEntries.at (key) };
                        const auto line { directiveTexts.get (ling::HalfWords::unpackFirst (entry)) };
                        const auto action { static_cast<ConditionAction> (ling::HalfWords::unpackSecond (entry)) };

                        if (isInverted and action == ConditionAction::invert)
                        {
                            const auto openingKeyword { getDirectiveKeyword (line) };

                            if (getConditionActions().contains (openingKeyword))
                                addConditionFlags (conditionFlags, line, static_cast<ConditionAction> (getConditionActions().at (openingKeyword)) == ConditionAction::define ? ConditionAction::undefine : ConditionAction::define, commandLine, platformMacros, ignoredConditionMacros);
                        }
                        else if (not isInverted and action != ConditionAction::invert)
                            addConditionFlags (conditionFlags, line, action, commandLine, platformMacros, ignoredConditionMacros);
                    }
                }
            });
        } };

        addRangeFlags (true);

        if (not conditionFlags.empty())
            addRangeFlags (false);

        for (const auto& [word, action] : conditionFlags)
            flagTexts.add (std::string (action == ConditionAction::define ? ToolchainWord::defineFlag : ToolchainWord::undefineFlag) + word);

        return flagTexts;
    }

    static int applyToTranslationUnit (const IndexSession& session, const ling::Pointers& commandLine, UnsavedFile* unsavedFiles, int bufferCount, unsigned options, IndexContext& context, const std::function<int (TranslationUnit translationUnit)>& function)
    {
        const auto& libclang { *session.libclang };
        TranslationUnit translationUnit { nullptr };
        auto indexerCallbacks { getIndexerCallbacks() };
        const std::unique_ptr<void, decltype (LibClang::disposeIndexAction)> action { libclang.createIndexAction (session.indexHandle.get()), libclang.disposeIndexAction };
        int result { 0 };
        const bool usesPrecompiled { usesPrecompiledHeader (commandLine) };
        const int headerPosition { getArgumentPosition (commandLine, ToolchainWord::precompiledIncludeFlag, 0) + static_cast<int> (ToolchainValue::frontendValueOffset) };

        if (headerPosition < commandLine.size())
        {
            std::error_code timeError;

            context.headerTime = std::filesystem::last_write_time (commandLine.at (headerPosition), timeError);
        }

        if (bufferCount == 0 and not usesPrecompiled)
            result = libclang.indexSourceFileFullArgv (action.get(), &context, &indexerCallbacks, static_cast<unsigned> (sizeof (IndexerCallbacks)), indexOptions, nullptr, commandLine.begin(), commandLine.size(), nullptr, 0, &translationUnit, options);
        else
        {
            result = libclang.parseTranslationUnit2FullArgv (session.indexHandle.get(), nullptr, commandLine.begin(), commandLine.size(), unsavedFiles, static_cast<unsigned> (bufferCount), options, &translationUnit);

            if (result == 0 and translationUnit != nullptr)
            {
                context.translationUnit = translationUnit;
                result = libclang.indexTranslationUnit (action.get(), &context, &indexerCallbacks, static_cast<unsigned> (sizeof (IndexerCallbacks)), indexOptions, translationUnit);
            }
        }

        const std::unique_ptr<void, decltype (LibClang::disposeTranslationUnit)> unit { translationUnit, libclang.disposeTranslationUnit };

        if (result == 0 and translationUnit == nullptr)
            result = unitFailure;

        if (result == 0)
        {
            context.translationUnit = translationUnit;
            result = function (translationUnit);
        }

        return result;
    }

    static bool changesHeader (const ling::Texts& flagTexts, const ling::Pointers& commandLine)
    {
        for (int position { 0 }; position < flagTexts.size(); ++position)
            if (isCommandDefinition (commandLine, flagTexts.get (position).substr (std::string_view (ToolchainWord::defineFlag).size()))) return true;

        return false;
    }

    static bool hasTextualRange (const ling::WordLists& keptRanges, const ling::WordSet& textualRanges)
    {
        bool hasRange { false };

        keptRanges.applyToKeys ([&keptRanges, &textualRanges, &hasRange] (unsigned long long pathKey)
        {
            for (int position { 0 }; position < keptRanges.getSize (pathKey); ++position)
                hasRange = hasRange or textualRanges.contains (ling::Wyhash::mix (pathKey, keptRanges.at (pathKey, position)));
        });

        return hasRange;
    }

    static bool readsFlagWord (const PrecompiledHeader& precompiledHeader, const ling::Texts& flagTexts)
    {
        for (int position { 0 }; position < flagTexts.size(); ++position)
            if (precompiledHeader.readWords.contains (getNameWord (flagTexts.get (position).substr (std::string_view (ToolchainWord::defineFlag).size())))) return true;

        return false;
    }

    static ling::WordLists addContextPass (const IndexSession& session, const ling::Pointers& commandLine, const LanguageCallbacks& callbacks, UnsavedFile* unsavedFiles, int bufferCount, ling::WordLists keptRanges)
    {
        const auto& libclang { *session.libclang };
        IndexContext context { libclang, callbacks, nullptr };
        ling::WordLists remaining;

        context.keptRanges = std::move (keptRanges);

        const int result { applyToTranslationUnit (session, commandLine, unsavedFiles, bufferCount, contextOptions, context, [&libclang, &context, &remaining, &commandLine] (TranslationUnit translationUnit)
        {
            addIncludes (libclang, context, translationUnit, commandLine);
            addCallPassings (libclang, context, translationUnit);
            addChosenSymbols (libclang, context);
            remaining = getRemainingRanges (context, getSkippedRanges (libclang, context));
            return 0;
        }) };

        if (result != 0 and usesPrecompiledHeader (commandLine) and callbacks.shouldExit (callbacks.context) == 0)
            return addContextPass (session, getTextualCommandLine (commandLine), callbacks, unsavedFiles, bufferCount, std::move (context.keptRanges));

        return result == 0 ? std::move (remaining) : std::move (context.keptRanges);
    }

    static void addContextPasses (const IndexSession& session, const ling::Pointers& commandLine, const LanguageCallbacks& callbacks, UnsavedFile* unsavedFiles, int bufferCount, ling::WordLists keptRanges, const ling::Texts& directiveTexts, const ling::WordMap& directiveEntries, unsigned platformMask, const ling::WordSet& codeRanges, const ling::WordSet& textualRanges, const std::shared_ptr<const PrecompiledHeader>& precompiledHeader, const ling::TextMap& platformMacros, const ling::TextMap& ignoredConditionMacros)
    {
        const auto textualCommandLine (getTextualCommandLine (commandLine));

        for (const int platform : { platformMac, platformWindows, platformLinux })
        {
            if (platform != currentPlatform and (platformMask & (1u << static_cast<unsigned> (platform))) != 0 and not keptRanges.isEmpty() and callbacks.shouldExit (callbacks.context) == 0)
            {
                ling::Pointers flags;

                flags.add (static_cast<const char*> (getPlatformTargets().getAddress (platform)));
                keptRanges = addContextPass (session, getContextCommandLine (textualCommandLine, flags), callbacks, unsavedFiles, bufferCount, std::move (keptRanges));
            }
        }

        for (const bool isInverted : { false, true })
        {
            if (not keptRanges.isEmpty() and callbacks.shouldExit (callbacks.context) == 0)
            {
                const auto flagTexts (getConditionFlags (keptRanges, directiveTexts, directiveEntries, codeRanges, isInverted, commandLine, platformMacros, ignoredConditionMacros));

                if (flagTexts.size() > 0)
                {
                    ling::Pointers flags;

                    for (int position { 0 }; position < flagTexts.size(); ++position)
                        flags.add (flagTexts.getPointer (position));

                    const bool keepsHeader { not changesHeader (flagTexts, commandLine) and not (hasTextualRange (keptRanges, textualRanges) and readsFlagWord (*precompiledHeader, flagTexts)) };

                    keptRanges = addContextPass (session, getContextCommandLine (keepsHeader ? commandLine : textualCommandLine, flags), callbacks, unsavedFiles, bufferCount, std::move (keptRanges));
                }
            }
        }
    }

    static int indexSource (const IndexSession& session, const ling::Pointers& commandLine, const LanguageCallbacks& callbacks, const char* directory, const std::string& precompiledPath, const char* const* bufferPaths, const char* const* bufferTexts, int bufferCount, const ling::TextMap& platformMacros, const ling::TextMap& ignoredConditionMacros)
    {
        const auto& libclang { *session.libclang };
        const auto options { precompiledPath.empty() ? translationUnitOptions : translationUnitOptions | precompiledOptions };
        const auto unsavedFiles { std::make_unique<UnsavedFile[]> (static_cast<size_t> (bufferCount)) };

        for (int i { 0 }; i < bufferCount; ++i)
        {
            unsavedFiles[i].filename = bufferPaths[i];
            unsavedFiles[i].contents = bufferTexts[i];
            unsavedFiles[i].length = static_cast<unsigned long> (std::strlen (bufferTexts[i]));
        }

        int result { 0 };
        ling::WordLists keptRanges;
        ling::Texts directiveTexts;
        ling::WordMap directiveEntries;
        ling::WordSet textualRanges;
        ling::WordSet codeRanges;
        std::shared_ptr<const PrecompiledHeader> precompiledHeader;
        unsigned platformMask { 0 };

        {
            IndexContext context { libclang, callbacks, nullptr };

            assert (callbacks.isForeign != nullptr);

            result = applyToTranslationUnit (session, commandLine, unsavedFiles.get(), bufferCount, options, context, [&libclang, &context, &commandLine, directory, &precompiledPath, &keptRanges, &directiveTexts, &directiveEntries, &codeRanges, &textualRanges, &precompiledHeader, &platformMask, &platformMacros] (TranslationUnit translationUnit)
            {
                const int saveResult { precompiledPath.empty() ? 0 : libclang.saveTranslationUnit (translationUnit, precompiledPath.c_str(), libclang.defaultSaveOptions (translationUnit)) };

                if (saveResult == 0)
                {
                    addUnitRecords (libclang, context, commandLine, directory, translationUnit);
                    keptRanges = getSkippedRanges (libclang, context);
                    platformMask = addSkippedDirectives (context, keptRanges, directiveTexts, directiveEntries, codeRanges, textualRanges, platformMacros);
                    precompiledHeader = context.precompiledHeader;

                    if (not precompiledPath.empty())
                    {
                        std::error_code timeError;
                        const auto headerTime { std::filesystem::last_write_time (precompiledPath, timeError) };
                        const std::string stem { precompiledPath.substr (0, precompiledPath.size() - std::string_view (ToolchainWord::precompiledSuffix).size()) };
                        const int wrapperPosition { getArgumentPosition (commandLine, ToolchainWord::includeFlag, 0) + static_cast<int> (ToolchainValue::frontendValueOffset) };
                        const bool isWrapperUnit { stem.compare (commandLine.at (commandLine.size() - 1)) == 0 };
                        const char* const wrapper { isWrapperUnit or wrapperPosition >= commandLine.size() ? stem.c_str() : commandLine.at (wrapperPosition) };

                        getOrCreatePrecompiledHeader (libclang, translationUnit, precompiledPath, headerTime, wrapper, context.precompiledHeader.get(), true);
                    }
                }

                return saveResult == 0 ? 0 : saveFailure;
            });
        }

        if (result != 0 and usesPrecompiledHeader (commandLine) and callbacks.shouldExit (callbacks.context) == 0)
            return indexSource (session, getTextualCommandLine (commandLine), callbacks, directory, precompiledPath, bufferPaths, bufferTexts, bufferCount, platformMacros, ignoredConditionMacros);

        if (result == 0 and not keptRanges.isEmpty())
            addContextPasses (session, commandLine, callbacks, unsavedFiles.get(), bufferCount, std::move (keptRanges), directiveTexts, directiveEntries, platformMask, codeRanges, textualRanges, precompiledHeader, platformMacros, ignoredConditionMacros);

        return result;
    }

};

#if defined (_WIN32)
extern "C" __declspec (dllexport) const void* ling_get_language (const char* name);
#else
extern "C" __attribute__ ((visibility ("default"))) const void* ling_get_language (const char* name);
#endif

extern "C" const void* ling_get_language (const char* name)
{
    static const ling::TextMap languageEntries {
        { LanguageEntry::build, reinterpret_cast<const void*> (&CLanguageDocument::build) },
        { LanguageEntry::index, reinterpret_cast<const void*> (&CLanguageDocument::index) },
        { LanguageEntry::addUnits, reinterpret_cast<const void*> (&CLanguageDocument::addUnits) },
        { LanguageEntry::code, code.begin() },
        { LanguageEntry::commentOpen, Chars::cssCommentOpen },
        { LanguageEntry::commentClose, Chars::cssCommentClose },
        { LanguageEntry::lineCommentOpen, Chars::doubleSlash },
        { LanguageEntry::escape, &Chars::backslash },
        { LanguageEntry::rawStringOpen, Chars::rawStringOpen },
        { LanguageEntry::keywords, keywords },
        { LanguageEntry::roles, roles.begin() },
        { LanguageEntry::symbolTypes, symbolTypes.begin() },
        { LanguageEntry::completionTypes, completionTypes.begin() },
        { LanguageEntry::semanticTokenTypes, semanticTokenTypes },
        { LanguageEntry::semanticTokenModifiers, semanticTokenModifiers },
        { LanguageEntry::semanticTypes, semanticTypes.begin() },
        { LanguageEntry::semanticModifiers, semanticModifiers.begin() },
        { LanguageEntry::extensionPairs, extensionPairs }
    };

    return languageEntries.contains (name) ? languageEntries.getAddress (name) : nullptr;
}

}
