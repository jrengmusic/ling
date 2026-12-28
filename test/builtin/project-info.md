# Project Info

## index

+-------+-----------------------------+
| alias | symbol                      |
+=======+=============================+
| @root | ${CMAKE_CURRENT_SOURCE_DIR} |
+-------+-----------------------------+

## project info

+---------------+---------+
| name          | value   |
+===============+=========+
| projectName   | builtin |
| versionString | 0.0.1   |
+---------------+---------+

## cmake

+--------------------+-----------------------------+
| key                | value                       |
+====================+=============================+
| targetName         | builtin                     |
| productName        | builtin                     |
| bundleIdentifier   | com.ling.builtin            |
+--------------------+-----------------------------+

## toolchain

+----------+---------+---------------------------------------------------+
| argument | command | flag                                              |
+==========+=========+===================================================+
| builtin  | cmake   | -S . -B Builds/Builtin -DCMAKE_BUILD_TYPE=Release |
+----------+---------+---------------------------------------------------+

## layout glob

+----------+--------------------------------------+------------------------+
| name     | value                                | description            |
+==========+======================================+========================+
| markdown | `${CMAKE_CURRENT_SOURCE_DIR}/*.md`   | Markdown fixture files |
| css      | `${CMAKE_CURRENT_SOURCE_DIR}/*.css`  | CSS fixture files      |
| json     | `${CMAKE_CURRENT_SOURCE_DIR}/*.json` | JSON fixture files     |
| xml      | `${CMAKE_CURRENT_SOURCE_DIR}/*.xml`  | XML fixture files      |
| html     | `${CMAKE_CURRENT_SOURCE_DIR}/*.html` | HTML fixture files     |
| mermaid  | `${CMAKE_CURRENT_SOURCE_DIR}/*.mmd`  | Mermaid fixture files  |
+----------+--------------------------------------+------------------------+
