#include "lexer.hpp"
#include "parser.hpp"
// #include "codegen.hpp" // Закомментировано: нет LLVM на этом ноутбуке
#include <iostream>

int main() {
    std::string sourceCode = 
        "def main() {\n"
        "    let x = 10;\n"
        "    let y = 20;\n"
        "    if (x < y) {\n"
        "        let sum = x + y;\n"
        "        return sum;\n"
        "    } else {\n"
        "        return 0;\n"
        "    }\n"
        "}\n";

    std::cout << "=== Source Code ===\n" << sourceCode << "\n";

    // 1. Лексический анализ
    std::vector<Token> tokens = Lexer::tokenize(sourceCode);

    // 2. Синтаксический анализ
    Parser parser(tokens);
    std::vector<StmtPtr> ast = parser.parse();

    std::cout << "=== AST Parsed Successfully ===" << std::endl;
    std::cout << "Parsed root statements: " << ast.size() << std::endl;

    // 3. Кодогенерацию вызовем вечером на устройстве с LLVM:
    // CodeGen codegen;
    // codegen.generate(ast);
    // codegen.dumpIR();

    return 0;
}