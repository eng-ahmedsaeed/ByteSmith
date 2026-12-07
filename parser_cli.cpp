#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "ParserEngine.h"

namespace {

void printUsage(std::ostream& os) {
    os << "Usage:\n"
       << "  parser.exe --file <token_list_path> [--out <output_path>]\n"
       << "  parser.exe --stdin [--out <output_path>]\n"
       << "  parser.exe --scan-file <tiny_source_path> [--out <output_path>]\n"
       << "  parser.exe <token_list_path> [--out <output_path>]\n";
}

std::string readStdinAll() {
    std::ostringstream oss;
    oss << std::cin.rdbuf();
    return oss.str();
}

int emitError(const std::string& msg, const std::string& outPath) {
    ParseResult errRes;
    errRes.accepted = false;
    errRes.errorMessage = msg;
    errRes.errorLine = -1;

    std::string rendered = serializeToTextTree(errRes);
    if (!outPath.empty()) {
        std::ofstream outfile(outPath);
        if (outfile.is_open()) {
            outfile << rendered;
        }
    }
    std::cout << rendered;
    return 1;
}

} // namespace

int main(int argc, char* argv[]) {
    enum class InputMode { NONE, TOKEN_FILE, STDIN_TEXT, SCAN_FILE };

    InputMode mode = InputMode::NONE;
    std::string inputPath;
    std::string outPath;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--out" && i + 1 < argc) {
            outPath = argv[++i];
        }
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            printUsage(std::cout);
            return 0;
        } else if (arg == "--out") {
            if (i + 1 >= argc) {
                return emitError("Missing value for option '--out'.", outPath);
            }
            ++i;
        } else if (arg == "--file") {
            if (mode != InputMode::NONE) {
                return emitError("Specify only one input mode (--file, --stdin, or --scan-file).", outPath);
            }
            if (i + 1 >= argc) {
                return emitError("No file path provided after --file.", outPath);
            }
            mode = InputMode::TOKEN_FILE;
            inputPath = argv[++i];
        } else if (arg == "--scan-file") {
            if (mode != InputMode::NONE) {
                return emitError("Specify only one input mode (--file, --stdin, or --scan-file).", outPath);
            }
            if (i + 1 >= argc) {
                return emitError("No file path provided after --scan-file.", outPath);
            }
            mode = InputMode::SCAN_FILE;
            inputPath = argv[++i];
        } else if (arg == "--stdin") {
            if (mode != InputMode::NONE) {
                return emitError("Specify only one input mode (--file, --stdin, or --scan-file).", outPath);
            }
            mode = InputMode::STDIN_TEXT;
        } else if (!arg.empty() && arg[0] == '-') {
            return emitError("Unknown option: '" + arg + "'.", outPath);
        } else {
            if (mode != InputMode::NONE) {
                return emitError("Unexpected extra positional argument: '" + arg + "'.", outPath);
            }
            mode = InputMode::TOKEN_FILE;
            inputPath = arg;
        }
    }

    if (mode == InputMode::NONE) {
        return emitError("No input provided. Use --file <path>, --stdin, or --scan-file <path>.", outPath);
    }

    ParseResult result;
    switch (mode) {
    case InputMode::TOKEN_FILE:
        result = parseTokenFile(inputPath);
        break;
    case InputMode::STDIN_TEXT:
        result = parseTokenText(readStdinAll());
        break;
    case InputMode::SCAN_FILE:
        result = parseTinySourceFile(inputPath);
        break;
    case InputMode::NONE:
        break;
    }

    std::string output = serializeToTextTree(result);

    if (!outPath.empty()) {
        std::ofstream outfile(outPath);
        if (!outfile.is_open()) {
            return emitError("Failed to open output file for writing: '" + outPath + "'.", "");
        }
        outfile << output;
    }

    std::cout << output;
    return result.accepted ? 0 : 1;
}
