## index

+--------------+----------------------------------------------+
| alias        | symbol                                       |
+==============+==============================================+
| @char        | const char* const                            |
| @module-path | ${CMAKE_CURRENT_SOURCE_DIR}/../../../jam     |
| @source      | ${CMAKE_CURRENT_SOURCE_DIR}/Source           |
| @generated   | ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated |
+--------------+----------------------------------------------+

## project info

```
@brief Project metadata — the ProjectInfo namespace, generated.

Every field is a complete literal; nothing downstream derives, concatenates, or restates a value.
```

+------------------+-------+--------------------------------------------------+-----------+--------------------------------+
| name             | type  | value                                            | format    | description                    |
+==================+=======+==================================================+===========+================================+
| projectName      | @char | ling-page                                        | toLiteral | Product name.                  |
| companyName      | @char | JRENG                                            | toLiteral | Company name.                  |
| legalCompanyName | @char | Jubilant Research of Eclectic Novelty Generation | toLiteral | Full legal company name.       |
| versionString    | @char | 0.0.1                                            | toLiteral | Product version string.        |
| versionNumber    | int   | 0x1                                              |           | Product version, hex encoding. |
| productWebsite   | @char | `https://jrengmusic.com`                         |           | Product website URL.           |
| companyEmail     | @char | info@jrengmusic.com                              | toLiteral | Company contact email.         |
+------------------+-------+--------------------------------------------------+-----------+--------------------------------+

## modules

+--------------+-----------------------+-----------------------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------+
| root         | name                  | dependencies                                                                                              | description                                                                                      |
+==============+=======================+===========================================================================================================+==================================================================================================+
| @module-path | jam_core              | Threads::Threads                                                                                          | JAM Core                                                                                         |
| @module-path | jam_events            | jam_core                                                                                                  | Clean-room MessageManager, Timer, MessageUpdater, ChangeBroadcaster, and IPC                     |
| @module-path | jam_data_structures   | jam_core jam_events                                                                                       | Properties tree, lock-free Parameters, and the Model over both                                   |
| @module-path | jam_document          | jam_core                                                                                                  | Universal line break and reflow (UAX #14)                                                        |
| @module-path | jam_web               | jam_core                                                                                                  | HTML authored-subset and CSS Syntax Level 3 subset tokenizers and parsers                        |
| @module-path | jam_style             | jam_core                                                                                                  | JAM Style — colour, font, icon and metric ids                                                    |
| @module-path | jam_markdown          | jam_core jam_document jam_web                                                                             | Clean-room native CommonMark + GFM markdown parsing and rendering                                |
| @module-path | jam_graphics          | jam_core jam_data_structures jam_events jam_style                                                         | Graphics utilities, blur, shadows, colours, fonts, mesh                                          |
| @module-path | jam_gui_basics        | jam_core jam_events jam_graphics jam_data_structures jam_style jam_document                               | GUI foundation — Component, Window, widgets and style                                            |
| @module-path | jam_mermaid_diagram   | jam_core jam_document jam_web                                                                             | Clean-room native mermaid diagram parsing over jam::Document producing the semantic Element tree |
| @module-path | jam_syntax_tree       | jam_core                                                                                                  | Programming-language tokenizers and parsers over jam::Document                                   |
| @module-path | jam_terminal          | jam_core jam_events jam_data_structures                                                                   | VT read-side engine, TTY, protocol vocabulary, keyboard encoding                                 |
| @module-path | jam_markdown_graphics | jam_core jam_document jam_graphics jam_gui_basics jam_markdown jam_mermaid_diagram jam_style jam_terminal | Markdown and mermaid materialisation, layout and view component                                  |
| @module-path | jam_tui               | jam_core jam_events jam_graphics jam_style jam_markdown jam_markdown_graphics jam_gui_basics jam_terminal | Terminal user interface components, painted through the terminal graphics context                |
+--------------+-----------------------+-----------------------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------+

## binary

+-------------------------------------------------------------------+-------------------+
| value                                                             | description       |
+===================================================================+===================+
| "${CMAKE_CURRENT_SOURCE_DIR}/../../../jam/jam_tui/page/style.css" | Base style sheet. |
| "${CMAKE_CURRENT_SOURCE_DIR}/page.css"                            | Page style sheet. |
| ${CAST_JAM_SVG}                                                   | JAM SVG icons.    |
+-------------------------------------------------------------------+-------------------+

## macro

+---------------------------------------------------+----------------------------------+
| value                                             | description                      |
+===================================================+==================================+
| `$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>` | Windows header slimming macro.   |
| `$<$<PLATFORM_ID:Windows>:NOMINMAX=1>`            | Suppress Windows min/max macros. |
| `$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>`      | Windows IE target version.       |
| HAVE_FREETYPE                                     | Enable FreeType support.         |
| `$<$<NOT:$<PLATFORM_ID:Windows>>:HAVE_UNISTD_H>`  | POSIX unistd.h availability.     |
| JAM_BUILDING_SHARED_LIB=1                         | Shared library build.            |
| `$<$<CONFIG:Debug>:DEBUG=1;_DEBUG=1>`             | Debug build definitions.         |
| `$<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>`              | Release build definition.        |
+---------------------------------------------------+----------------------------------+

## toolchain

+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| argument | command | flag                                                                                                                                                  |
+==========+=========+=======================================================================================================================================================+
|          | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
|          | cmake   | -S . -B ../../Builds/language/page -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
|          | ninja   | -C ../../Builds/language/page                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | cmake   | -S . -B ../../Builds/language/page -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                           |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | ninja   | -C ../../Builds/language/page                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | cmake   | -S . -B ../../Builds/language/page -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | ninja   | -C ../../Builds/language/page                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | cmake   | -S . -B ../../Builds/language/page -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-g -DCMAKE_CXX_FLAGS=-g -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64 |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | ninja   | -C ../../Builds/language/page                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+

## pack

+--------+------------------------------+--------------------------------+----------------+
| name   | mac                          | win                            | description    |
+========+==============================+================================+================+
| folder | ../../Source/languages/macOS | ../../Source/languages/Windows | Archive folder |
+--------+------------------------------+--------------------------------+----------------+
| format | zip                          | zip                            | Archive format |
+--------+------------------------------+--------------------------------+----------------+
