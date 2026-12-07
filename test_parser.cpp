#include <cassert>
#include <iostream>
#include <string>
#include "ParserEngine.h"

namespace {

int gTestsRun = 0;
int gTestsFailed = 0;

void check(bool condition, const std::string& message) {
    ++gTestsRun;
    if (!condition) {
        ++gTestsFailed;
        std::cerr << "[FAIL] " << message << "\n";
    }
}

void testPdfFactorialExample() {
    // Note: includes "1 , NUMBER" after "fact := " so it is a complete valid TINY factorial program.
    const std::string factorialTokens =
        "read,READ\n"
        "x, IDENTIFIER\n"
        ";,SEMICOLON\n"
        "if,IF\n"
        "0,NUMBER\n"
        "<,LESSTHAN\n"
        "x,IDENTIFIER\n"
        "then,THEN\n"
        "fact, IDENTIFIER\n"
        ":=,ASSIGN\n"
        "1,NUMBER\n"
        ";,SEMICOLON\n"
        "repeat,REPEAT\n"
        "fact, IDENTIFIER\n"
        ":=,ASSIGN\n"
        "fact, IDENTIFIER\n"
        "*,MULT\n"
        "x, IDENTIFIER\n"
        ";,SEMICOLON\n"
        "x, IDENTIFIER\n"
        ":=,ASSIGN\n"
        "x, IDENTIFIER\n"
        "-,MINUS\n"
        "1,NUMBER\n"
        "until,UNTIL\n"
        "x, IDENTIFIER\n"
        "=,EQUAL\n"
        "0,NUMBER\n"
        ";,SEMICOLON\n"
        "write,WRITE\n"
        "fact, IDENTIFIER\n"
        "end,END\n";

    ParseResult res = parseTokenText(factorialTokens);
    check(res.accepted, "Factorial program should be accepted: " + res.errorMessage);
    check(res.root != nullptr, "Factorial root should not be null");
    if (!res.root) return;

    // 1. read(x) -> sibling: if
    const TreeNode* readNode = res.root.get();
    check(readNode->kind == NodeKind::READ && readNode->value == "x", "First stmt is read(x)");
    check(readNode->shape() == "rect", "read node shape is rect");
    check(readNode->children.empty(), "read node has 0 children");

    const TreeNode* ifNode = readNode->sibling.get();
    check(ifNode != nullptr && ifNode->kind == NodeKind::IF, "Second stmt is if");
    check(ifNode->sibling == nullptr, "if has no trailing sibling");
    check(ifNode->children.size() == 2, "if has 2 children (no else)");

    // if test: 0 < x
    const TreeNode* ifTest = ifNode->children[0].get();
    check(ifTest->kind == NodeKind::OP && ifTest->value == "<", "if test is op(<)");
    check(ifTest->shape() == "oval", "op node shape is oval");
    check(ifTest->children.size() == 2, "op(<) has 2 children");
    check(ifTest->children[0]->kind == NodeKind::CONST && ifTest->children[0]->value == "0", "left is const(0)");
    check(ifTest->children[1]->kind == NodeKind::ID && ifTest->children[1]->value == "x", "right is id(x)");

    // then-part: assign(fact) -> repeat -> write
    const TreeNode* assignFactInit = ifNode->children[1].get();
    check(assignFactInit->kind == NodeKind::ASSIGN && assignFactInit->value == "fact", "then[0] is assign(fact)");
    check(assignFactInit->children.size() == 1, "assign(fact) has 1 child");
    check(assignFactInit->children[0]->kind == NodeKind::CONST && assignFactInit->children[0]->value == "1", "assign(fact) child is const(1)");

    const TreeNode* repeatNode = assignFactInit->sibling.get();
    check(repeatNode != nullptr && repeatNode->kind == NodeKind::REPEAT, "then[1] is repeat");
    check(repeatNode->children.size() == 2, "repeat has 2 children (body, test)");

    // repeat body: assign(fact) -> assign(x)
    const TreeNode* body1 = repeatNode->children[0].get();
    check(body1->kind == NodeKind::ASSIGN && body1->value == "fact", "repeat body[0] is assign(fact)");
    check(body1->children[0]->kind == NodeKind::OP && body1->children[0]->value == "*", "fact * x");
    const TreeNode* body2 = body1->sibling.get();
    check(body2 != nullptr && body2->kind == NodeKind::ASSIGN && body2->value == "x", "repeat body[1] is assign(x)");
    check(body2->children[0]->kind == NodeKind::OP && body2->children[0]->value == "-", "x - 1");
    check(body2->sibling == nullptr, "repeat body has 2 statements");

    // repeat test: x = 0
    const TreeNode* repTest = repeatNode->children[1].get();
    check(repTest->kind == NodeKind::OP && repTest->value == "=", "repeat test is op(=)");
    check(repTest->children[0]->kind == NodeKind::ID && repTest->children[0]->value == "x", "repTest left is id(x)");
    check(repTest->children[1]->kind == NodeKind::CONST && repTest->children[1]->value == "0", "repTest right is const(0)");

    const TreeNode* writeNode = repeatNode->sibling.get();
    check(writeNode != nullptr && writeNode->kind == NodeKind::WRITE, "then[2] is write");
    check(writeNode->children.size() == 1 && writeNode->children[0]->kind == NodeKind::ID && writeNode->children[0]->value == "fact", "write child is id(fact)");
    check(writeNode->sibling == nullptr, "write has no sibling");
}

void testExistingOutputTxtAndSourceFile() {
    ParseResult fileRes = parseTokenFile("output.txt");
    check(fileRes.accepted, "output.txt should be accepted: " + fileRes.errorMessage);
    check(fileRes.root != nullptr && fileRes.root->kind == NodeKind::READ, "output.txt starts with a read statement");

    ParseResult scanRes = parseTinySourceFile("input.txt");
    check(scanRes.accepted, "input.txt via Scanner should be accepted: " + scanRes.errorMessage);
    check(scanRes.root != nullptr && scanRes.root->kind == NodeKind::READ, "input.txt starts with a read statement");
}

void testIfElseAndNestedIf() {
    const std::string code =
        "if , IF\n"
        "a , IDENTIFIER\n"
        "= , EQUAL\n"
        "1 , NUMBER\n"
        "then , THEN\n"
        "if , IF\n"
        "b , IDENTIFIER\n"
        "< , LESSTHAN\n"
        "2 , NUMBER\n"
        "then , THEN\n"
        "write , WRITE\n"
        "a , IDENTIFIER\n"
        "end , END\n"
        "else , ELSE\n"
        "read , READ\n"
        "b , IDENTIFIER\n"
        "end , END\n";

    ParseResult res = parseTokenText(code);
    check(res.accepted, "Nested if-else should be accepted: " + res.errorMessage);
    check(res.root && res.root->children.size() == 3, "Outer if should have 3 children (test, then, else)");
    if (res.root && res.root->children.size() == 3) {
        const TreeNode* innerIf = res.root->children[1].get();
        check(innerIf->kind == NodeKind::IF && innerIf->children.size() == 2, "Inner if has 2 children");
        const TreeNode* elseNode = res.root->children[2].get();
        check(elseNode->kind == NodeKind::READ && elseNode->value == "b", "Else branch has read(b)");
    }
}

void testPrecedenceAssociativityAndParens() {
    // write 34 - 3 * 42  =>  34 - (3 * 42)
    {
        const std::string tokens =
            "write, WRITE\n"
            "34, NUMBER\n"
            "-, MINUS\n"
            "3, NUMBER\n"
            "*, MULT\n"
            "42, NUMBER\n";
        ParseResult res = parseTokenText(tokens);
        check(res.accepted, "Precedence test should accept");
        const TreeNode* opRoot = res.root->children[0].get();
        check(opRoot->kind == NodeKind::OP && opRoot->value == "-", "Root op is '-'");
        check(opRoot->children[0]->kind == NodeKind::CONST && opRoot->children[0]->value == "34", "Left of '-' is 34");
        check(opRoot->children[1]->kind == NodeKind::OP && opRoot->children[1]->value == "*", "Right of '-' is '*'");
    }

    // write 34 - 3 - 42  =>  (34 - 3) - 42 (left-associative)
    {
        const std::string tokens =
            "write, WRITE\n"
            "34, NUMBER\n"
            "-, MINUS\n"
            "3, NUMBER\n"
            "-, MINUS\n"
            "42, NUMBER\n";
        ParseResult res = parseTokenText(tokens);
        check(res.accepted, "Subtraction left-assoc test should accept");
        const TreeNode* top = res.root->children[0].get();
        check(top->kind == NodeKind::OP && top->value == "-", "Top op is '-'");
        check(top->children[1]->kind == NodeKind::CONST && top->children[1]->value == "42", "Right child is 42");
        check(top->children[0]->kind == NodeKind::OP && top->children[0]->value == "-", "Left child is (34 - 3)");
        check(top->children[0]->children[0]->value == "34" && top->children[0]->children[1]->value == "3", "Inner left-assoc operands 34 and 3");
    }

    // write 20 / 5 / 2  =>  (20 / 5) / 2 (left-associative)
    {
        const std::string tokens =
            "write, WRITE\n"
            "20, NUMBER\n"
            "/, DIV\n"
            "5, NUMBER\n"
            "/, DIV\n"
            "2, NUMBER\n";
        ParseResult res = parseTokenText(tokens);
        check(res.accepted, "Division left-assoc test should accept");
        const TreeNode* top = res.root->children[0].get();
        check(top->kind == NodeKind::OP && top->value == "/", "Top op is '/'");
        check(top->children[1]->value == "2", "Right child is 2");
        check(top->children[0]->kind == NodeKind::OP && top->children[0]->value == "/", "Left child is (20 / 5)");
    }

    // write (34 - 3) * 42
    {
        const std::string tokens =
            "write, WRITE\n"
            "(, OPENBRACKET\n"
            "34, NUMBER\n"
            "-, MINUS\n"
            "3, NUMBER\n"
            "), CLOSEDBRACKET\n"
            "*, MULT\n"
            "42, NUMBER\n";
        ParseResult res = parseTokenText(tokens);
        check(res.accepted, "Parenthesized expression test should accept");
        const TreeNode* top = res.root->children[0].get();
        check(top->kind == NodeKind::OP && top->value == "*", "Top op is '*'");
        check(top->children[0]->kind == NodeKind::OP && top->children[0]->value == "-", "Left child is (34 - 3)");
        check(top->children[1]->kind == NodeKind::CONST && top->children[1]->value == "42", "Right child is 42");
    }
}

void testSyntaxErrors() {
    // Missing end
    {
        ParseResult res = parseTokenText("if,IF\n0,NUMBER\n<,LESSTHAN\n1,NUMBER\nthen,THEN\nread,READ\nx,IDENTIFIER\n");
        check(!res.accepted && res.root == nullptr, "Missing END should be rejected");
    }
    // Missing then
    {
        ParseResult res = parseTokenText("if,IF\n0,NUMBER\nread,READ\nx,IDENTIFIER\nend,END\n");
        check(!res.accepted && res.root == nullptr, "Missing THEN should be rejected");
    }
    // Missing until
    {
        ParseResult res = parseTokenText("repeat,REPEAT\nread,READ\nx,IDENTIFIER\n");
        check(!res.accepted && res.root == nullptr, "Missing UNTIL should be rejected");
    }
    // Missing :=
    {
        ParseResult res = parseTokenText("x,IDENTIFIER\n5,NUMBER\n");
        check(!res.accepted && res.root == nullptr, "Missing ASSIGN should be rejected");
    }
    // Unclosed '('
    {
        ParseResult res = parseTokenText("write,WRITE\n(,OPENBRACKET\n5,NUMBER\n");
        check(!res.accepted && res.root == nullptr, "Unclosed OPENBRACKET should be rejected");
    }
    // Trailing ';'
    {
        ParseResult res = parseTokenText("read,READ\nx,IDENTIFIER\n;,SEMICOLON\n");
        check(!res.accepted && res.root == nullptr, "Trailing SEMICOLON should be rejected");
    }
    // Extra trailing tokens after program
    {
        ParseResult res = parseTokenText("read,READ\nx,IDENTIFIER\n5,NUMBER\n");
        check(!res.accepted && res.root == nullptr, "Extra trailing tokens should be rejected");
    }
}

void testInputAndFileErrors() {
    // Empty file path
    {
        ParseResult res = parseTokenFile("");
        check(!res.accepted && !res.errorMessage.empty(), "Empty file path should fail with message");
    }
    // Non-existent file
    {
        ParseResult res = parseTokenFile("does_not_exist_12345.txt");
        check(!res.accepted && !res.errorMessage.empty(), "Missing file should fail with message");
    }
    // Empty input text
    {
        ParseResult res = parseTokenText("   \n  \r\n ");
        check(!res.accepted && !res.errorMessage.empty(), "Empty token text should fail with message");
    }
    // Malformed line (missing comma)
    {
        ParseResult res = parseTokenText("read READ\n");
        check(!res.accepted && res.errorLine == 1, "Malformed line without comma should fail at line 1");
    }
    // Wrong-case token type
    {
        ParseResult res = parseTokenText("read, read\n");
        check(!res.accepted && res.errorLine == 1, "Lowercase token type should be rejected as case-sensitive error");
    }
    // Unknown token type
    {
        ParseResult res = parseTokenText("foo, BOGUSTYPE\n");
        check(!res.accepted && res.errorLine == 1, "Unknown token type should be rejected");
    }
}

void testTextTreeSerialization() {
    ParseResult valid = parseTokenText("read , READ\nx , IDENTIFIER\n; , SEMICOLON\nwrite , WRITE\nx , IDENTIFIER\n");
    check(valid.root && valid.root->displayLabel() == "read (x)", "displayLabel formats without newline");
    std::string validText = serializeToTextTree(valid);
    check(validText.find("Status: ACCEPTED") != std::string::npos, "Valid text output contains Status: ACCEPTED");
    check(validText.find("[read (x)]") != std::string::npos, "Valid text output contains [read (x)]");
    check(validText.find("(id (x))") != std::string::npos, "Valid text output contains (id (x))");

    ParseResult bad = parseTokenText("read , READ\n");
    std::string badText = serializeToTextTree(bad);
    check(badText.find("Status: REJECTED") != std::string::npos, "Rejected text output contains Status: REJECTED");
    check(badText.find("Error:") != std::string::npos, "Rejected text output contains Error:");
}

} // namespace

int main() {
    testPdfFactorialExample();
    testExistingOutputTxtAndSourceFile();
    testIfElseAndNestedIf();
    testPrecedenceAssociativityAndParens();
    testSyntaxErrors();
    testInputAndFileErrors();
    testTextTreeSerialization();

    std::cout << "Tests run: " << gTestsRun << ", Failures: " << gTestsFailed << "\n";
    return gTestsFailed == 0 ? 0 : 1;
}
