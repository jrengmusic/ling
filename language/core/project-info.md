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
| projectName      | @char | ling-core                                        | toLiteral | Product name.                  |
| companyName      | @char | JRENG                                            | toLiteral | Company name.                  |
| legalCompanyName | @char | Jubilant Research of Eclectic Novelty Generation | toLiteral | Full legal company name.       |
| versionString    | @char | 0.0.1                                            | toLiteral | Product version string.        |
| versionNumber    | int   | 0x1                                              |           | Product version, hex encoding. |
| productWebsite   | @char | `https://jrengmusic.com`                         |           | Product website URL.           |
| companyEmail     | @char | info@jrengmusic.com                              | toLiteral | Company contact email.         |
+------------------+-------+--------------------------------------------------+-----------+--------------------------------+

## modules

+--------------+--------------+-------------------------------+--------------+
| root         | name         | dependencies                  | description  |
+==============+==============+===============================+==============+
| @module-path | jam_core     | Threads::Threads              | JAM Core     |
| @module-path | jam_document | jam_core                      | JAM Document |
| @module-path | jam_web      | jam_core                      | JAM Web      |
| @module-path | jam_markdown | jam_core jam_document jam_web | JAM Markdown |
+--------------+--------------+-------------------------------+--------------+

## macro

+---------------------------------------------------+----------------------------------+
| value                                             | description                      |
+===================================================+==================================+
| `$<$<PLATFORM_ID:Windows>:WIN32_LEAN_AND_MEAN=1>` | Windows header slimming macro.   |
| `$<$<PLATFORM_ID:Windows>:NOMINMAX=1>`            | Suppress Windows min/max macros. |
| `$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>`      | Windows IE target version.       |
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
|          | cmake   | -S . -B ../../Builds/language/core -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
|          | ninja   | -C ../../Builds/language/core                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | cmake   | -S . -B ../../Builds/language/core -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                           |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| debug    | ninja   | -C ../../Builds/language/core                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | cmake   | -S . -B ../../Builds/language/core -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| no-sign  | ninja   | -C ../../Builds/language/core                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | cast    | ../../../jam/cast/spell.md                                                                                                                            |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | cmake   | -S . -B ../../Builds/language/core -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-g -DCMAKE_CXX_FLAGS=-g -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64 |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+
| profile  | ninja   | -C ../../Builds/language/core                                                                                                                         |
+----------+---------+-------------------------------------------------------------------------------------------------------------------------------------------------------+

## pack

+--------+------------------------------+--------------------------------+----------------+
| name   | mac                          | win                            | description    |
+========+==============================+================================+================+
| folder | ../../Source/languages/macOS | ../../Source/languages/Windows | Archive folder |
+--------+------------------------------+--------------------------------+----------------+
| format | zip                          | zip                            | Archive format |
+--------+------------------------------+--------------------------------+----------------+
