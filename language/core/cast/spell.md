## index

| alias         | symbol                            |
| ------------- | --------------------------------- |
| @code         | ../../../../jam/cast/code.cast    |
| @core         | core.cast                         |
| @cmake        | cmake.cast                        |
| @jam          | ../../../../jam/cast/jam.cast     |
| @modules      | ../../../../jam/modules.md        |
| @project-info | ../project-info.md                |
| @ProjectInfo  | ../Source/generated/ProjectInfo.h |
| @Header       | ../Source/ling_LanguageCore.h     |
| @Source       | ../Source/ling_LanguageCore.cpp   |
| @CMakeLists   | ../CMakeLists.txt                 |

## headers

+---------------+-----------------------------------------------------------------+-------------------------------------------+
| file          | brief                                                           | description                               |
+===============+=================================================================+===========================================+
| ProjectInfo.h | ```                                                             | Product name, version, and source commit. |
|               | @file ProjectInfo.h                                             |                                           |
|               | @brief Project metadata — the ProjectInfo namespace, generated. |                                           |
|               | ```                                                             |                                           |
+---------------+-----------------------------------------------------------------+-------------------------------------------+

## output

+----------------------------------------+-----------+-------------------------------------------+--------------+
| list                                   | separator | structure                                 | file         |
+========================================+===========+===========================================+==============+
|                                        |           | @core:header                              | @Header      |
+----------------------------------------+-----------+-------------------------------------------+--------------+
|                                        |           | @core:source                              | @Source      |
+----------------------------------------+-----------+-------------------------------------------+--------------+
| - [list]: @modules:framework           |           | @cmake:cmake                              | @CMakeLists  |
| - [list]: @project-info:modules        |           | - [list]: @jam:module                     |              |
| - [list]: @project-info:modules        |           | - [list]: @jam:module-link                |              |
| - [list]: @modules:source flag         |           | - [list]: @jam:source-flag                |              |
| - [list]: @project-info:macro          |           | - [list]: @cmake:value                    |              |
| - [list]: @project-info:modules        |           | - [list]: @cmake:link                     |              |
| - [list]: @project-info:pack           |           | - [list]: @cmake:pack-value               |              |
|                                        |           | - module-libraries: @jam:module-libraries |              |
| - [list]: @modules:library             |           | - [list]: @jam:module-library             |              |
|                                        |           | - framework-header: @jam:framework-header |              |
|                                        |           | - target: languageCore                    |              |
| - [list]: @project-info:modules        |           | - [list]: @cmake:link                     |              |
+----------------------------------------+-----------+-------------------------------------------+--------------+
| > - [list]: @project-info:project info |           | @code:namespace                           | @ProjectInfo |
|                                        |           | - macro: #pragma once                     |              |
|                                        |           | - name: ProjectInfo                       |              |
|                                        |           | - [description]: @headers:brief           |              |
|                                        |           | > - [list]: @code:constant                |              |
+----------------------------------------+-----------+-------------------------------------------+--------------+
