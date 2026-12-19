## index

| alias         | symbol                            |
| ------------- | --------------------------------- |
| @code         | ../../../../jam/cast/code.cast    |
| @project-info | ../project-info.md                |
| @ProjectInfo  | ../Source/generated/ProjectInfo.h |
| @page         | page.cast                         |
| @cmake        | cmake.cast                        |
| @jam          | ../../../../jam/cast/jam.cast     |
| @modules      | ../../../../jam/modules.md        |
| @Source       | ../Source/page.cpp                |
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
| - [list]: @modules:framework           |           | @cmake:cmake                              | @CMakeLists  |
| - [list]: @project-info:modules        |           | - [list]: @jam:module                     |              |
| - [list]: @project-info:modules        |           | - [list]: @jam:module-link                |              |
| - [list]: @modules:source flag         |           | - [list]: @jam:source-flag                |              |
| - [list]: @project-info:macro          |           | - [list]: @cmake:value                    |              |
| - [list]: @project-info:modules        |           | - [list]: @cmake:link                     |              |
| - [list]: @project-info:pack           |           | - [list]: @cmake:pack-value               |              |
|                                        |           | - module-libraries: @jam:module-libraries |              |
| - [list]: @modules:library             |           | - [list]: @jam:module-library             |              |
|                                        |           | - binary-data: @jam:binary-data           |              |
|                                        |           | - target: pageData                        |              |
|                                        |           | - namespace: BinaryData                   |              |
|                                        |           | - header: BinaryData.h                    |              |
| > - [list]: @project-info:binary       |           | > - [list]: @cmake:value                  |              |
| > - [list]: @project-info:binary       |           | > - [list]: @cmake:value                  |              |
|                                        |           | - framework-header: @jam:framework-header |              |
|                                        |           | - target: page                            |              |
| - [list]: @project-info:modules        |           | - [list]: @cmake:link                     |              |
+----------------------------------------+-----------+-------------------------------------------+--------------+
|                                        |           | @page:source                              | @Source      |
+----------------------------------------+-----------+-------------------------------------------+--------------+
| > - [list]: @project-info:project info |           | @code:namespace                           | @ProjectInfo |
|                                        |           | - macro: #pragma once                     |              |
|                                        |           | - name: ProjectInfo                       |              |
|                                        |           | - [description]: @headers:brief           |              |
|                                        |           | > - [list]: @code:constant                |              |
+----------------------------------------+-----------+-------------------------------------------+--------------+
