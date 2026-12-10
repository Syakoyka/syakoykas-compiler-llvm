#include "lexer.hpp"
#include "parser.hpp"
#include "codegen.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input.dsl> [output.ll]\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::ifstream file(inputPath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file '" << inputPath << "'\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string sourceCode = buffer.str();

    std::vector<Token> tokens = Lexer::tokenize(sourceCode);

    Parser parser(tokens);
    std::vector<StmtPtr> ast = parser.parse();

    CodeGen codegen;
    codegen.generate(ast);

    if (argc >= 3) {
        if (freopen(argv[2], "w", stdout) == nullptr) {
            std::cerr << "Error: Could not open output file '" << argv[2] << "'\n";
            return 1;
        }
        codegen.dumpIR();
    }
    else {
        codegen.dumpIR();
    }

    return 0;
}