#pragma once

#include "ast.hpp"

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Verifier.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class CodeGen : public ASTVisitor {
public:
    CodeGen();

    void generate(const std::vector<StmtPtr>& statements);
    void dumpIR() const;

    void visit(const NumberExpr& expr) override;
    void visit(const StringExpr& expr) override;
    void visit(const IdentExpr& expr) override;
    void visit(const UnaryExpr& expr) override;
    void visit(const BinaryExpr& expr) override;
    void visit(const CallExpr& expr) override;
    void visit(const AssignExpr& expr) override;

    void visit(const VarDeclStmt& stmt) override;
    void visit(const ReturnStmt& stmt) override;
    void visit(const IfStmt& stmt) override;
    void visit(const BlockStmt& stmt) override;
    void visit(const ExprStmt& stmt) override;
    void visit(const FuncDeclStmt& stmt) override;

private:
    std::unique_ptr<llvm::LLVMContext> context;
    std::unique_ptr<llvm::Module> module;
    std::unique_ptr<llvm::IRBuilder<>> builder;

    std::vector<std::unordered_map<std::string, llvm::AllocaInst*>> scopeStack;
    llvm::Value* lastValue = nullptr;

    void pushScope();
    void popScope();
    llvm::AllocaInst* findVariable(const std::string& name);
    llvm::AllocaInst* createEntryBlockAlloca(llvm::Function* function, const std::string& varName);
};