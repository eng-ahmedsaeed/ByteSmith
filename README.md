# ByteSmith — TINY Language Scanner & Recursive-Descent Parser

A header-only C++17 **Scanner** and **Recursive-Descent Parser** for the **TINY** programming language, designed to plug directly into a C++ / Qt desktop GUI.

---

## Architecture & Data Flow

```text
  [Primary Input: Token List]                 [Optional Bonus: Raw TINY Source]
  "read , READ\nx , IDENTIFIER..."            "read n; if 0 < n then ..."
               │                                              │
               ▼                                              ▼
        TokenReader.h                                     Scanner.h
  (validates & splits lines)                         (lexical analyzer)
               │                                              │
    vector<IndexedToken>                               vector<Tokens>
               │                                              │
               └──────────────────────┬───────────────────────┘
                                      ▼
                                  Parser.h
                        (Recursive-Descent EBNF)
                                      │
                                      ▼
                                SyntaxTree.h
                    (ParseResult + TreeNode + text printer)
                                      ▲
                                      │ unified API:
                               ParserEngine.h
                          ┌───────────┼───────────┐
                          ▼           ▼           ▼
                       Qt GUI    parser_cli.cpp  test_parser.cpp
```

---

## Project Structure

| File | Responsibility |
| :--- | :--- |
| `SyntaxTree.h` | Defines `NodeCategory` (`STATEMENT` / `EXPRESSION`), `NodeKind` (8 TINY node types), `TreeNode` (`children` + `sibling`), `ParseResult`, and `serializeToTextTree()`. |
| `TokenReader.h` | Parses and validates `(tokenvalue, tokentype)` text or files into `std::vector<IndexedToken>` with 1-based line numbers and exact case-sensitive token type checking. |
| `Parser.h` | Recursive-descent parser implementing the TINY EBNF grammar with operator precedence, left-associativity, and descriptive syntax error reporting. |
| `ParserEngine.h` | Single header-only entry point exposing `parseTokenText()`, `parseTokenFile()`, and `parseTinySourceFile()`. |
| `Scanner.h` | TINY lexical scanner (`getTokensVector()` and `verbose` flag added for optional direct source parsing). |
| `Tokens/` | `TokenType` enum (`Token.h`), `Tokens` base class (`Tokens.h`), and per-token helper headers. |
| `parser_cli.cpp` | Command-line runner (`parser.exe`) for testing the parser from the terminal. |
| `test_parser.cpp` | Automated test suite (73 assertions covering valid programs, precedence/associativity, syntax errors, and input/file errors). |
| `main.cpp` | Original standalone scanner entry point (`input.txt` → `output.txt`). |

---

## TINY EBNF Grammar

The parser implements the TINY grammar converted to EBNF (eliminating left recursion with `{ ... }` and optional constructs with `[ ... ]`):

```ebnf
program       -> stmt-sequence
stmt-sequence -> statement { ; statement }
statement     -> if-stmt | repeat-stmt | assign-stmt | read-stmt | write-stmt
if-stmt       -> if exp then stmt-sequence [ else stmt-sequence ] end
repeat-stmt   -> repeat stmt-sequence until exp
assign-stmt   -> identifier := exp
read-stmt     -> read identifier
write-stmt    -> write exp
exp           -> simple-exp [ comparison-op simple-exp ]
comparison-op -> < | =
simple-exp    -> term { addop term }
addop         -> + | -
term          -> factor { mulop factor }
mulop         -> * | /
factor        -> ( exp ) | number | identifier
```

### Syntax Tree Node Model

* **Categories & Shapes:**
  * `NodeCategory::STATEMENT` (`shape() == "rect"`): `if`, `repeat`, `assign`, `read`, `write`
  * `NodeCategory::EXPRESSION` (`shape() == "oval"`): `op`, `const`, `id`
* **Edges:**
  * `children` (vertical / downward):
    * `if`: `[test, thenPart]` or `[test, thenPart, elsePart]`
    * `repeat`: `[body, test]`
    * `assign`, `write`: `[exp]`
    * `op`: `[leftOperand, rightOperand]`
    * `read`, `const`, `id`: `[]`
  * `sibling` (horizontal / rightward): links consecutive statements in a `stmt-sequence`.

---

## Input Token Format

Each non-empty line must follow `tokenvalue , tokentype` (whitespace around `,` is trimmed; token types are strictly uppercase):

```text
read , READ
x , IDENTIFIER
; , SEMICOLON
if , IF
0 , NUMBER
< , LESSTHAN
x , IDENTIFIER
then , THEN
write , WRITE
x , IDENTIFIER
end , END
```

**Supported `TokenType` names:**  
`SEMICOLON`, `IF`, `THEN`, `ELSE`, `END`, `REPEAT`, `UNTIL`, `IDENTIFIER`, `ASSIGN`, `READ`, `WRITE`, `LESSTHAN`, `EQUAL`, `PLUS`, `MINUS`, `MULT`, `DIV`, `OPENBRACKET`, `CLOSEDBRACKET`, `NUMBER`.

---

## C++ / Qt GUI Integration

Because the parser is **header-only C++17**, a Qt project only needs to add this folder to its include path and `#include "ParserEngine.h"`:

```cpp
#include "ParserEngine.h"

// Parse from a QPlainTextEdit:
ParseResult res = parseTokenText(ui->tokenInput->toPlainText().toStdString());

// Or parse from a file selected via QFileDialog:
ParseResult res = parseTokenFile(filePath.toStdString());

// Optional bonus mode: scan & parse raw TINY source code:
ParseResult res = parseTinySourceFile(sourceFilePath.toStdString());

if (!res.accepted) {
    // Show res.errorMessage (and highlight res.errorLine if > 0)
} else {
    // Recursively walk res.root.get():
    // - node->category == NodeCategory::STATEMENT -> draw rectangle
    // - node->category == NodeCategory::EXPRESSION -> draw oval
    // - node->displayLabel() -> node text
    // - node->children -> downward edges
    // - node->sibling -> rightward edge
}
```

---

## Building & Running (g++ / C++17)

```powershell
# Run the automated test suite
g++ -std=c++17 -Wall -Wextra test_parser.cpp -o test_parser.exe
.\test_parser.exe

# Build and run the CLI parser
g++ -std=c++17 -Wall -Wextra parser_cli.cpp -o parser.exe
.\parser.exe --file output.txt
.\parser.exe --scan-file input.txt

# Build and run the original standalone scanner
g++ -std=c++17 -Wall -Wextra main.cpp -o main.exe
.\main.exe
```
