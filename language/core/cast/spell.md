## index

| alias         | symbol                            |
| ------------- | --------------------------------- |
| @code         | ../../../../jam/cast/code.cast    |
| @core         | core.cast                         |
| @cmake        | cmake.cast                        |
| @project-info | ../project-info.md                |
| @ProjectInfo  | ../Source/generated/ProjectInfo.h |
| @Header       | ../Source/ling_LanguageCore.h     |
| @Source       | ../Source/ling_LanguageCore.cpp   |
| @CMakeLists   | ../CMakeLists.txt                 |
| @JuceHeader   | ../Source/JuceHeader.h            |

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

+----------------------------------------+-----------+---------------------------------+--------------+
| list                                   | separator | structure                       | file         |
+========================================+===========+=================================+==============+
|                                        |           | @core:header                    | @Header      |
+----------------------------------------+-----------+---------------------------------+--------------+
|                                        |           | @core:source                    | @Source      |
+----------------------------------------+-----------+---------------------------------+--------------+
|                                        |           | @core:juce-header               | @JuceHeader  |
+----------------------------------------+-----------+---------------------------------+--------------+
|                                        |           | @cmake:cmake                    | @CMakeLists  |
| - [list]: @project-info:pack           |           | - [list]: @cmake:pack-value     |              |
+----------------------------------------+-----------+---------------------------------+--------------+
| > - [list]: @project-info:project info |           | @code:namespace                 | @ProjectInfo |
|                                        |           | - macro: #pragma once           |              |
|                                        |           | - name: ProjectInfo             |              |
|                                        |           | - [description]: @headers:brief |              |
|                                        |           | > - [list]: @code:constant      |              |
+----------------------------------------+-----------+---------------------------------+--------------+
