## index

+--------------+----------------------------------------------+
| alias        | symbol                                       |
+==============+==============================================+
| @char        | const char* const                            |
| @juce-path   | ${CMAKE_CURRENT_SOURCE_DIR}/../../../../JUCE |
| @user-module | ${CMAKE_CURRENT_SOURCE_DIR}/../../../jam     |
| @source      | ${CMAKE_CURRENT_SOURCE_DIR}/Source           |
| @generated   | ${CMAKE_CURRENT_SOURCE_DIR}/Source/generated |
+--------------+----------------------------------------------+

## project info

```
@brief Project metadata — the ProjectInfo namespace, generated.

Every field is a complete literal; nothing downstream derives, concatenates, or restates a value.
```

+------------------+-------+--------------------------------------------------+-----------+-------------------------------------+
| name             | type  | value                                            | format    | description                         |
+==================+=======+==================================================+===========+=====================================+
| projectName      | @char | ling-tokens                                      | toLiteral | Product name.                       |
| companyName      | @char | JRENG                                            | toLiteral | Company name.                       |
| legalCompanyName | @char | Jubilant Research of Eclectic Novelty Generation | toLiteral | Full legal company name.            |
| versionString    | @char | 0.0.1                                            | toLiteral | Product version string.             |
| versionNumber    | int   | 0x1                                              |           | Product version, JUCE hex encoding. |
| productWebsite   | @char | `https://jrengmusic.com`                         |           | Product website URL.                |
| companyEmail     | @char | info@jrengmusic.com                              | toLiteral | Company contact email.              |
+------------------+-------+--------------------------------------------------+-----------+-------------------------------------+

## toolchain

+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
| argument | command | flag                                                                                                                                 |
+==========+=========+======================================================================================================================================+
|          | cast    | ../../../jam/cast/spell.md                                                                                                           |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
|          | cmake   | -S . -B ../../Builds/language/tokens -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64                      |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
|          | ninja   | -C ../../Builds/language/tokens                                                                                                      |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
| symbols  | cast    | ../../../jam/cast/spell.md                                                                                                           |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
| symbols  | cmake   | -S . -B ../../Builds/language/tokens -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-g -DCMAKE_OSX_ARCHITECTURES=x86_64;arm64 |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+
| symbols  | ninja   | -C ../../Builds/language/tokens                                                                                                      |
+----------+---------+--------------------------------------------------------------------------------------------------------------------------------------+

## pack

+----------+------------------------------+--------------------------------+-----------------------------------+
| name     | mac                          | win                            | description                       |
+==========+==============================+================================+===================================+
| folder   | ../../Source/languages/macOS | ../../Source/languages/Windows | Archive folder                    |
+----------+------------------------------+--------------------------------+-----------------------------------+
| format   | zip                          | zip                            | Archive format                    |
+----------+------------------------------+--------------------------------+-----------------------------------+
| platform | macOS                        | Windows                        | Platform word in the archive name |
+----------+------------------------------+--------------------------------+-----------------------------------+
