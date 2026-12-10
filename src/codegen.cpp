#include "codegen.hpp"
#include <iostream>

CodeGen::CodeGen() {
    context = std::make_unique<llvm::LLVMContext>();
    module = std::make_unique<llvm::Module>("dsl_module", *context);
    builder = std::make_unique<llvm::IRBuilder<>>(*context);
}

void CodeGen::pushScope() {
    scopeStack.emplace_back();
}

void CodeGen::popScope() {
    if (!scopeStack.empty()) {
        scopeStack.pop_back();
    }
}

llvm::AllocaInst* CodeGen::findVariable(const std::string& name) {
    for (auto it = scopeStack.rbegin(); it != scopeStack.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            return found->second;
        }
    }
    return nullptr;
}

void CodeGen::generate(const std::vector<StmtPtr>& statements) {
    pushScope();
    for (const auto& stmt : statements) {
        if (stmt) {
            stmt->accept(*this);
        }
    }
    popScope();
}

void CodeGen::dumpIR() const {
    module->print(llvm::outs(), nullptr);
}

llvm::AllocaInst* CodeGen::createEntryBlockAlloca(llvm::Function* function, const std::string& varName) {
    llvm::IRBuilder<> tmpBuilder(&function->getEntryBlock(), function->getEntryBlock().begin());
    return tmpBuilder.CreateAlloca(llvm::Type::getInt32Ty(*context), nullptr, varName);
}

void CodeGen::visit(const NumberExpr& expr) {
    int val = std::stoi(expr.value);
    lastValue = llvm::ConstantInt::get(*context, llvm::APInt(32, val, true));
}

void CodeGen::visit(const StringExpr& expr) {
    lastValue = builder->CreateGlobalStringPtr(expr.value);
}

void CodeGen::visit(const IdentExpr& expr) {
    llvm::AllocaInst* alloca = findVariable(expr.name);
    if (!alloca) {
        lastValue = nullptr;
        return;
    }
    lastValue = builder->CreateLoad(alloca->getAllocatedType(), alloca, expr.name.c_str());
}

void CodeGen::visit(const UnaryExpr& expr) {
    expr.operand->accept(*this);
    llvm::Value* operandVal = lastValue;
    if (!operandVal) return;

    if (expr.op.value == "-") {
        lastValue = builder->CreateNeg(operandVal, "negtmp");
    } else if (expr.op.value == "!") {
        lastValue = builder->CreateNot(operandVal, "nottmp");
    }
}

void CodeGen::visit(const BinaryExpr& expr) {
    expr.left->accept(*this);
    llvm::Value* L = lastValue;

    expr.right->accept(*this);
    llvm::Value* R = lastValue;

    if (!L || !R) {
        lastValue = nullptr;
        return;
    }

    if (expr.op.value == "+") {
        lastValue = builder->CreateAdd(L, R, "addtmp");
    } else if (expr.op.value == "-") {
        lastValue = builder->CreateSub(L, R, "subtmp");
    } else if (expr.op.value == "*") {
        lastValue = builder->CreateMul(L, R, "multmp");
    } else if (expr.op.value == "/") {
        lastValue = builder->CreateSDiv(L, R, "divtmp");
    } else if (expr.op.value == "<") {
        lastValue = builder->CreateICmpSLT(L, R, "cmptmp");
    } else if (expr.op.value == ">") {
        lastValue = builder->CreateICmpSGT(L, R, "cmptmp");
    } else if (expr.op.value == "==") {
        lastValue = builder->CreateICmpEQ(L, R, "cmptmp");
    } else if (expr.op.value == "!=") {
        lastValue = builder->CreateICmpNE(L, R, "cmptmp");
    }
}

void CodeGen::visit(const CallExpr& expr) {
    auto* ident = dynamic_cast<IdentExpr*>(expr.callee.get());
    if (!ident) {
        lastValue = nullptr;
        return;
    }

    llvm::Function* calleeFunc = module->getFunction(ident->name);
    if (!calleeFunc) {
        lastValue = nullptr;
        return;
    }

    std::vector<llvm::Value*> argsV;
    for (const auto& arg : expr.args) {
        arg->accept(*this);
        argsV.push_back(lastValue);
    }

    lastValue = builder->CreateCall(calleeFunc, argsV, "calltmp");
}

void CodeGen::visit(const AssignExpr& expr) {
    expr.value->accept(*this);
    llvm::Value* val = lastValue;

    llvm::AllocaInst* alloca = findVariable(expr.name);
    if (!alloca) {
        lastValue = nullptr;
        return;
    }

    builder->CreateStore(val, alloca);
    lastValue = val;
}

void CodeGen::visit(const VarDeclStmt& stmt) {
    llvm::Function* func = builder->GetInsertBlock()->getParent();

    llvm::Value* initVal = nullptr;
    if (stmt.initializer) {
        stmt.initializer->accept(*this);
        initVal = lastValue;
    } else {
        initVal = llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true));
    }

    llvm::AllocaInst* alloca = createEntryBlockAlloca(func, stmt.name);
    builder->CreateStore(initVal, alloca);
    if (!scopeStack.empty()) {
        scopeStack.back()[stmt.name] = alloca;
    }
}

void CodeGen::visit(const ReturnStmt& stmt) {
    if (stmt.value) {
        stmt.value->accept(*this);
        builder->CreateRet(lastValue);
    } else {
        builder->CreateRetVoid();
    }
}

void CodeGen::visit(const IfStmt& stmt) {
    stmt.condition->accept(*this);
    llvm::Value* condV = lastValue;

    llvm::Function* func = builder->GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBB = llvm::BasicBlock::Create(*context, "then", func);
    llvm::BasicBlock* elseBB = llvm::BasicBlock::Create(*context, "else");
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(*context, "ifcont");

    builder->CreateCondBr(condV, thenBB, elseBB);

    builder->SetInsertPoint(thenBB);
    stmt.thenBranch->accept(*this);
    if (!builder->GetInsertBlock()->getTerminator()) {
        builder->CreateBr(mergeBB);
    }

    func->insert(func->end(), elseBB);
    builder->SetInsertPoint(elseBB);
    if (stmt.elseBranch) {
        stmt.elseBranch->accept(*this);
    }
    if (!builder->GetInsertBlock()->getTerminator()) {
        builder->CreateBr(mergeBB);
    }

    func->insert(func->end(), mergeBB);
    builder->SetInsertPoint(mergeBB);
}

void CodeGen::visit(const BlockStmt& stmt) {
    pushScope();
    for (const auto& s : stmt.statements) {
        s->accept(*this);
    }
    popScope();
}

void CodeGen::visit(const ExprStmt& stmt) {
    if (stmt.expression) {
        stmt.expression->accept(*this);
    }
}

void CodeGen::visit(const FuncDeclStmt& stmt) {
    std::vector<llvm::Type*> paramTypes(stmt.params.size(), llvm::Type::getInt32Ty(*context));
    llvm::FunctionType* funcType = llvm::FunctionType::get(llvm::Type::getInt32Ty(*context), paramTypes, false);

    llvm::Function* func = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage, stmt.name, module.get());

    llvm::BasicBlock* entry = llvm::BasicBlock::Create(*context, "entry", func);
    builder->SetInsertPoint(entry);

    pushScope();
    unsigned idx = 0;
    for (auto& arg : func->args()) {
        std::string paramName = stmt.params[idx++];
        arg.setName(paramName);

        llvm::AllocaInst* alloca = createEntryBlockAlloca(func, paramName);
        builder->CreateStore(&arg, alloca);
        scopeStack.back()[paramName] = alloca;
    }

    if (stmt.body) {
        stmt.body->accept(*this);
    }

    popScope();

    if (!builder->GetInsertBlock()->getTerminator()) {
        builder->CreateRet(llvm::ConstantInt::get(*context, llvm::APInt(32, 0, true)));
    }

    llvm::verifyFunction(*func);
}