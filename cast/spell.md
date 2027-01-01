## index

+------------------+-----------------------------------+
| alias            | symbol                            |
+==================+===================================+
| @code            | ../../jam/cast/code.cast          |
| @modules         | ../../jam/modules.md              |
| @jam             | ../../jam/cast/jam.cast           |
| @cmake           | cmake.cast                        |
| @installer       | installer.cast                    |
| @project-info    | ../project-info.md                |
| @profile-info    | ../profile-info.md                |
| @signing         | signing.md                        |
| @ProjectInfo     | ../Source/generated/ProjectInfo.h |
| @Entitlements    | ../entitlements.plist             |
| @CMakeLists      | ../CMakeLists.txt                 |
| @semicolon       | ;                                 |
| @Distribution    | installer/mac/distribution.xml    |
| @Installer       | installer/win/installer.nsi       |
| @Gh              | ../gh.cmake                       |
| @LanguageBundle  | ../languageBundle.cmake           |
| @Release         | ../RELEASE.md                     |
| @source          | source.cast                       |
| @identifiers     | identifiers.md                    |
| @Identifiers     | ../Source/generated/Identifiers.h |
| @text            | text.md                           |
| @banner          | banner.md                         |
| @binaryFiles     | files.md                          |
| @Text            | ../Source/generated/Text.h        |
| @Files           | ../Source/generated/Files.h       |
| @HashMaps        | ../Source/generated/HashMaps.h    |
| @GeneratedSource | ../Source/generated/Generated.cpp |
| @Generated       | ../Source/generated/Generated.h   |
| @scopes          | scopes.md                         |
| @parameters      | parameters.md                     |
| @lsp             | lsp.md                            |
| @Lsp             | ../Source/generated/Lsp.h         |
| @language        | language.md                       |
| @slot            | int                               |
| @roleType        | jam::Union<uint8_t, uint8_t>      |
| @id              | jam::Identifier                   |
| @string          | jam::String                       |
| @bimap           | jam::Bimap<int>                   |
| @help            | ../Source/HELP.md                 |
| @tools           | tools.cast                        |
| @Tools           | ../Source/tools.json              |
+------------------+-----------------------------------+

## headers

+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| file          | brief                                                                      | description                               |
+===============+============================================================================+===========================================+
| ProjectInfo.h | ```                                                                        | Product name, version, and source commit. |
|               | @file ProjectInfo.h                                                        |                                           |
|               | @brief Project metadata — the generated ProjectInfo namespace.             |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| Identifiers.h | ```                                                                        | Every Id:: name.                          |
|               | @file Identifiers.h                                                        |                                           |
|               | @brief LING vocabulary.                                                    |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| Text.h        | ```                                                                        | One string per failure.                   |
|               | @file Text.h                                                               |                                           |
|               | @brief ling message strings — one constant per failure.                    |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| Files.h       | ```                                                                        | File names ling reads.                    |
|               | @file Files.h                                                              |                                           |
|               | @brief ling's own file names, referenced by the program.                   |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| HashMaps.h    | ```                                                                        | Banner rows and indexing scope maps.      |
|               | @file HashMaps.h                                                           |                                           |
|               | @brief ling's banner rows and indexing scope maps.                         |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| Lsp.h         | ```                                                                        | LSP 3.17 values.                          |
|               | @file Lsp.h                                                                |                                           |
|               | @brief The LSP 3.17 method names, types, and codes that ling serves.       |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+
| Generated.h   | ```                                                                        | Include umbrella for every generated      |
|               | @file Generated.h                                                          | header.                                   |
|               | @brief ling's generated-header umbrella — includes every generated header. |                                           |
|               | ```                                                                        |                                           |
+---------------+----------------------------------------------------------------------------+-------------------------------------------+

## output

+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| list                                          | separator                 | structure                                  | file             |
+===============================================+===========================+============================================+==================+
| - [list]: @project-info:cmake                 | - [list]: @semicolon      | @cmake:cmake                               | @CMakeLists      |
| - [list]: @project-info:project info          |                           |                                            |                  |
| - [list]: @signing:signing                    |                           |                                            |                  |
| - [list]: @modules:framework                  |                           |                                            |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:mac                       |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:mac                       |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:mac                       |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:win                       |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:win                       |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:win                       |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:clangCl                   |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:win                       |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:clangCl                   |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:linux                     |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:linux                     |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:linux                     |                  |
| - [list]: @project-info:modules               |                           | - [list]: @jam:module                      |                  |
| - [list]: @project-info:help modules          |                           | - [list]: @jam:module                      |                  |
| - [list]: @project-info:modules               |                           | - [list]: @jam:module-link                 |                  |
| - [list]: @project-info:help modules          |                           | - [list]: @jam:module-link                 |                  |
| - [list]: @project-info:source glob           |                           | - [list]: @cmake:glob-pattern              |                  |
| - [list]: @project-info:macro                 |                           | - [list]: @cmake:value                     |                  |
| - [list]: @project-info:include               |                           | - [list]: @cmake:value                     |                  |
| - [list]: @project-info:modules               |                           | - [list]: @cmake:link                      |                  |
| - [list]: @project-info:help modules          |                           | - [list]: @cmake:link                      |                  |
| - [list]: @project-info:modules               |                           | - [list]: @cmake:link                      |                  |
| - [list]: @project-info:library               |                           | - [list]: @cmake:value                     |                  |
| - [list]: @modules:source flag                |                           | - [list]: @jam:source-flag                 |                  |
| - [list]: @project-info:help                  |                           | - [list]: @cmake:value                     |                  |
| - [list]: @project-info:pack                  |                           | - [list]: @cmake:pack-value                |                  |
| - [list]: @project-info:binary                |                           | - [list]: @cmake:value                     |                  |
|                                               |                           | - strip: @cmake:strip                      |                  |
|                                               |                           | - codesign: @cmake:codesign                |                  |
|                                               |                           | - notarize: @cmake:notarize                |                  |
|                                               |                           | - install: @jam:install                    |                  |
|                                               |                           | - doxygen: @jam:doxygen                    |                  |
|                                               |                           | - postinstall: @cmake:postinstall          |                  |
|                                               |                           | - xattr: @cmake:xattr                      |                  |
|                                               |                           | - verify: @cmake:verify                    |                  |
|                                               |                           | - pkg-staging: @cmake:pkg-staging          |                  |
|                                               |                           | - pkgbuild: @cmake:pkgbuild                |                  |
|                                               |                           | - productbuild: @cmake:productbuild        |                  |
|                                               |                           | - productsign: @cmake:productsign          |                  |
|                                               |                           | - makensis: @cmake:makensis                |                  |
|                                               |                           | - staple: @cmake:staple                    |                  |
|                                               |                           | - module-libraries: @jam:module-libraries  |                  |
| - [list]: @modules:library                    |                           | - [list]: @jam:module-library              |                  |
|                                               |                           | - console-app: @jam:console-app            |                  |
|                                               |                           | - app-header: @jam:framework-header        |                  |
|                                               |                           | - target: ${PROJECT_NAME}                  |                  |
| - [list]: @project-info:modules               |                           | - [list]: @cmake:link                      |                  |
|                                               |                           | - help-frames: @jam:help-frames            |                  |
|                                               |                           | - help-header: @jam:framework-header       |                  |
|                                               |                           | - target: ${PROJECT_NAME}_HelpFrames       |                  |
| - [list]: @project-info:modules               |                           | - [list]: @cmake:link                      |                  |
| - [list]: @project-info:help modules          |                           | - [list]: @cmake:link                      |                  |
|                                               |                           | - help-binary: @jam:binary-data            |                  |
|                                               |                           | - target: ${PROJECT_NAME}_HelpDocuments    |                  |
|                                               |                           | - namespace: BinaryData                    |                  |
|                                               |                           | - header: BinaryData.h                     |                  |
| > - [list]: @project-info:help binary         |                           | > - [list]: @cmake:value                   |                  |
| > - [list]: @project-info:help binary         |                           | > - [list]: @cmake:value                   |                  |
|                                               |                           |                                            |                  |
|                                               |                           | - app-binary: @jam:binary-data             |                  |
|                                               |                           | - target: ${PROJECT_NAME}_BinaryData       |                  |
|                                               |                           | - namespace: BinaryData                    |                  |
|                                               |                           | - header: BinaryData.h                     |                  |
| > - [list]: @project-info:app binary          |                           | > - [list]: @cmake:value                   |                  |
| > - [list]: @project-info:app binary          |                           | > - [list]: @cmake:value                   |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @signing:signing:type=entitlement |                           | @code:[xml]entitlements                    | @Entitlements    |
|                                               |                           | > - [list]: @code:entitlement              |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @project-info:project info        |                           | @code:namespace                            | @ProjectInfo     |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: ProjectInfo                        |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @project-info:cmake                 |                           | @installer:distribution                    | @Distribution    |
| - [list]: @project-info:project info          |                           |                                            |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @project-info:project info          |                           | @installer:installer                       | @Installer       |
| - [list]: @project-info:cmake                 |                           |                                            |                  |
| - [list]: @signing:signing                    |                           |                                            |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @project-info:cmake                 |                           | @cmake:gh                                  | @Gh              |
| - [list]: @project-info:project info          |                           | - [list]: @cmake:pack-value                |                  |
| - [list]: @project-info:pack                  |                           |                                            |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @project-info:cmake                 |                           | @cmake:language-bundle                     | @LanguageBundle  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @project-info:cmake                 |                           | @installer:[no-banner]release              | @Release         |
| - [list]: @project-info:release notes         |                           | - [list]: @installer:note                  |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @help:arguments                     | - [list]:                 | @tools:[no-banner]tools                    | @Tools           |
| - [list]: @help:instructions                  | - [list]: @tools:newline  | - [list]: @tools:instruction               |                  |
| - [list]: @help:tools:shape=position          | - [list]: @tools:comma    | - [list]: @tools:position                  |                  |
| - [list]: @help:tools:shape=file              | - [list]: @tools:comma    | - [list]: @tools:file                      |                  |
| - [list]: @help:tools:shape=query             | - [list]: @tools:comma    | - [list]: @tools:query                     |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @identifiers:identifiers            |                           | @code:namespace                            | @Identifiers     |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: Id                                 |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           | - [list]: @code:identifier                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @identifiers:identifiers          |                           | @source:source                             | @GeneratedSource |
|                                               |                           | - file: Generated.h                        |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:namespace                            |                  |
|                                               |                           | - name: Id                                 |                  |
|                                               |                           | > - [list]: @code:identifier-definition    |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @binaryFiles:files                  |                           | @code:namespace                            | @GeneratedSource |
|                                               |                           | - name: files                              |                  |
|                                               |                           | - [list]: @code:identifier-definition      |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @banner:banner                    | - [list]: @code:linebreak | @code:namespace                            | @GeneratedSource |
|                                               |                           | - name: map                                |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:hash-map-definition                  |                  |
|                                               |                           | - name: banner                             |                  |
|                                               |                           | - keyType: @string                         |                  |
|                                               |                           | - valueType: @string                       |                  |
|                                               |                           | > - [list]: @code:utf8-entry               |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @text:diagnostics                 |                           | @code:namespace                            | @Text            |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: text                               |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: Diagnostics                        |                  |
|                                               |                           | > - [list]: @code:char                     |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @text:codeAction                  |                           | @code:namespace                            | @Text            |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: text                               |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: CodeAction                         |                  |
|                                               |                           | > - [list]: @code:char                     |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @text:progress                    |                           | @code:namespace                            | @Text            |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: text                               |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: Progress                           |                  |
|                                               |                           | > - [list]: @code:char                     |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| - [list]: @binaryFiles:files                  |                           | @code:namespace                            | @Files           |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: files                              |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           | - [list]: @code:identifier                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
|                                               | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:hash-map                             |                  |
|                                               |                           | - name: banner                             |                  |
|                                               |                           | - keyType: @string                         |                  |
|                                               |                           | - valueType: @string                       |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @scopes:scopes                    | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: Scopes                             |                  |
|                                               |                           | - keyType: @id                             |                  |
|                                               |                           | - valueType: @id                           |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @parameters:parameters            | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: Parameters                         |                  |
|                                               |                           | - keyType: @id                             |                  |
|                                               |                           | - valueType: @id                           |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:operations                   | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: Operations                         |                  |
|                                               |                           | - keyType: @string                         |                  |
|                                               |                           | - valueType: @id                           |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:languages               | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: Languages                          |                  |
|                                               |                           | - keyType: @string                         |                  |
|                                               |                           | - valueType: @string                       |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:markdownElements        | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: MarkdownElements                   |                  |
|                                               |                           | - keyType: @id                             |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:mermaidElements         | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: MermaidElements                    |                  |
|                                               |                           | - keyType: @id                             |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:jsonElements            | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: JsonElements                       |                  |
|                                               |                           | - keyType: @id                             |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:cssElements             | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: CssElements                        |                  |
|                                               |                           | - keyType: @slot                           |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:xmlElements             | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: XmlElements                        |                  |
|                                               |                           | - keyType: @slot                           |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @language:htmlElements            | - [list]: @code:linebreak | @code:namespace                            | @HashMaps        |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: map                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:shared-hash-map                      |                  |
|                                               |                           | - name: HtmlElements                       |                  |
|                                               |                           | - keyType: @slot                           |                  |
|                                               |                           | - valueType: @roleType                     |                  |
|                                               |                           | > - [list]: @code:map-entry                |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:Method                       |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: Method                             |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:Member                       |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: Member                             |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:MarkupType                   |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: MarkupType                         |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:WorkDoneProgressKind         |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: WorkDoneProgressKind               |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:Message                      |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: Message                            |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:MessageType                  |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: MessageType                        |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:InsertTextFormat             |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: InsertTextFormat                   |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:SymbolType                   |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: SymbolType                         |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:CompletionItemType           |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: CompletionItemType                 |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:InlayHintType                |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: InlayHintType                      |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:DocumentHighlightType        |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: DocumentHighlightType              |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:CodeActionKind               |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: CodeActionKind                     |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:DiagnosticSeverity           |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: DiagnosticSeverity                 |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:TextDocumentSyncType         |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: TextDocumentSyncType               |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:PositionEncodingType         |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: PositionEncodingType               |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > - [list]: @lsp:ErrorCodes                   |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
|                                               |                           |                                            |                  |
|                                               |                           | @code:struct                               |                  |
|                                               |                           | - name: ErrorCodes                         |                  |
|                                               |                           | > - [list]: @code:constant                 |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > > > - [list]: @lsp:SemanticTokenType        |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
| > > - [list]: @lsp:SemanticTokenType          |                           |                                            |                  |
|                                               |                           | @code:bimap                                |                  |
|                                               |                           | - name: SemanticTokenType                  |                  |
|                                               |                           | - [description]: LSP 3.17 token types.     |                  |
|                                               |                           | - base: @bimap                             |                  |
|                                               |                           | - keyType: int                             |                  |
|                                               |                           | - valueType: jam::String                   |                  |
|                                               |                           | > > > - [list]: @code:bimap-entry          |                  |
|                                               |                           | > > - [list]: @code:enum-entry             |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+
| > > > - [list]: @lsp:SemanticTokenModifier    |                           | @code:namespace                            | @Lsp             |
|                                               |                           | - macro: #pragma once                      |                  |
|                                               |                           | - name: lsp                                |                  |
|                                               |                           | - [description]: @headers:brief            |                  |
| > > - [list]: @lsp:SemanticTokenModifier      |                           |                                            |                  |
|                                               |                           | @code:bimap                                |                  |
|                                               |                           | - name: SemanticTokenModifier              |                  |
|                                               |                           | - [description]: LSP 3.17 token modifiers. |                  |
|                                               |                           | - base: @bimap                             |                  |
|                                               |                           | - keyType: int                             |                  |
|                                               |                           | - valueType: jam::String                   |                  |
|                                               |                           | > > > - [list]: @code:bimap-entry          |                  |
|                                               |                           | > > - [list]: @code:enum-entry             |                  |
+-----------------------------------------------+---------------------------+--------------------------------------------+------------------+

## output index

+---------------------------------------+-----------+-------------------------+------------+
| list                                  | separator | structure               | file       |
+=======================================+===========+=========================+============+
| - [list]: @headers:file=ProjectInfo.h |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Identifiers.h |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Text.h        |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Files.h       |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Lsp.h         |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=HashMaps.h    |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
