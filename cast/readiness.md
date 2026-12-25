## readiness

```
@brief The tree whose Id::isIndexed each operation waits for: the file row, the file row with the units that own its dependencies, or the files child.
```

+--------------------------+------------------+
| key                      | value            |
+==========================+==================+
| Id::documentSymbol       | Id::file         |
| Id::hover                | Id::file         |
| Id::inlayHint            | Id::file         |
| Id::switchSourceHeader   | Id::file         |
| Id::diagnostics          | Id::file         |
| Id::publishDiagnostics   | Id::file         |
| Id::goToDefinition       | Id::files        |
| Id::findReferences       | Id::files        |
| Id::workspaceSymbol      | Id::files        |
| Id::completion           | Id::dependencies |
| Id::goToImplementation   | Id::files        |
| Id::prepareCallHierarchy | Id::files        |
| Id::incomingCalls        | Id::files        |
| Id::outgoingCalls        | Id::files        |
| Id::setBuffer            | Id::file         |
| Id::removeBuffer         | Id::file         |
| Id::semanticTokens       | Id::file         |
| Id::semanticTokensRange  | Id::file         |
| Id::selectionRange       | Id::file         |
| Id::textObject           | Id::file         |
| Id::documentHighlight    | Id::file         |
| Id::codeAction           | Id::file         |
| Id::typeDefinition       | Id::files        |
| Id::rename               | Id::files        |
| Id::impact               | Id::files        |
+--------------------------+------------------+
