## index

| alias         | symbol                              |
| ------------- | ----------------------------------- |
| @code         | ../../../../jam/cast/code.cast      |
| @project-info | ../project-info.md                  |
| @ProjectInfo  | ../Source/generated/ProjectInfo.h   |
| @tokens       | tokens.cast                         |
| @cmake        | cmake.cast                          |
| @syntax_tree  | ../../../../jam/cast/syntax_tree.md |
| @core         | ../../../../jam/cast/core.md        |
| @Library      | ../Source/tokens.cpp                |
| @CMakeLists   | ../CMakeLists.txt                   |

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

+------------------------------------------+-----------+----------------------------------+--------------+
| list                                     | separator | structure                        | file         |
+==========================================+===========+==================================+==============+
|                                          |           | @tokens:head                     | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
| > - [list]: @syntax_tree:SyntaxTokenType |           | @tokens:namespace                | @Library     |
|                                          |           | - name: map::SyntaxTokenType     |              |
|                                          |           | > - [list]: @tokens:key-constant |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > - [list]: @core:Byte                   |           | @tokens:namespace                | @Library     |
|                                          |           | - name: map::Byte                |              |
|                                          |           | > - [list]: @tokens:key-constant |              |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @tokens:shared-tables            | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @tokens:classes-function         | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @tokens:keywords-class           | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
| > > - [list]: @syntax_tree:code          |           | @tokens:classes-table            | @Library     |
|                                          |           | - name: code                     |              |
|                                          |           | > > - [list]: @tokens:entry      |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > > - [list]: @syntax_tree:markup        |           | @tokens:classes-table            | @Library     |
|                                          |           | - name: markup                   |              |
|                                          |           | > > - [list]: @tokens:entry      |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > > - [list]: @core:data                 |           | @tokens:classes-table            | @Library     |
|                                          |           | - name: data                     |              |
|                                          |           | > > - [list]: @tokens:entry      |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > > - [list]: @syntax_tree:plain         |           | @tokens:classes-table            | @Library     |
|                                          |           | - name: plain                    |              |
|                                          |           | > > - [list]: @tokens:entry      |              |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @tokens:entry-functions          | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
| > - [list]: @syntax_tree:languages       |           | @tokens:languages                | @Library     |
|                                          |           | > - [list]: @tokens:language     |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > - [list]: @syntax_tree:languages       |           | @tokens:language-list            | @Library     |
|                                          |           | > - [list]: @tokens:language-row |              |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @tokens:tail                     | @Library     |
+------------------------------------------+-----------+----------------------------------+--------------+
|                                          |           | @cmake:cmake                     | @CMakeLists  |
| - [list]: @project-info:pack             |           | - [list]: @cmake:pack-value      |              |
+------------------------------------------+-----------+----------------------------------+--------------+
| > - [list]: @project-info:project info   |           | @code:namespace                  | @ProjectInfo |
|                                          |           | - macro: #pragma once            |              |
|                                          |           | - name: ProjectInfo              |              |
|                                          |           | - [description]: @headers:brief  |              |
|                                          |           | > - [list]: @code:constant       |              |
+------------------------------------------+-----------+----------------------------------+--------------+
