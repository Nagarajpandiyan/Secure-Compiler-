// SecurityInstrumentPass.cpp
// Build as an LLVM pass plugin (New PassManager).
// Minimal demo: inserts simple stack-canary init/check calls and CFI checks for indirect calls.

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/PassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/InstrTypes.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Type.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

namespace {

struct SecurityInstrumentPass : public PassInfoMixin<SecurityInstrumentPass> {
  PreservedAnalyses run(Module &M, ModuleAnalysisManager &) {
    LLVMContext &Ctx = M.getContext();
    IntegerType *Int64Ty = IntegerType::getInt64Ty(Ctx);
    PointerType *Int8PtrTy = Type::getInt8PtrTy(Ctx);

    // declare runtime functions:
    // void __set_stack_canary(i64 *slot)
    FunctionCallee setCanary = M.getOrInsertFunction("__set_stack_canary",
                                                      FunctionType::get(Type::getVoidTy(Ctx),
                                                                        {Int64Ty->getPointerTo()},
                                                                        false));
    // void __check_stack_canary(i64 *slot)
    FunctionCallee checkCanary = M.getOrInsertFunction("__check_stack_canary",
                                                        FunctionType::get(Type::getVoidTy(Ctx),
                                                                          {Int64Ty->getPointerTo()},
                                                                          false));
    // void __cfi_check(i8 *target)
    FunctionCallee cfiCheck = M.getOrInsertFunction("__cfi_check",
                                                    FunctionType::get(Type::getVoidTy(Ctx),
                                                                      {Int8PtrTy},
                                                                      false));

    // ensure a module-level global (seed/guard) for demo:
    if (!M.getGlobalVariable("__stack_guard")) {
      GlobalVariable *guard = new GlobalVariable(M, Int64Ty, false,
                                                 GlobalValue::ExternalLinkage,
                                                 ConstantInt::get(Int64Ty, 0),
                                                 "__stack_guard");
      (void)guard;
    }

    // For each function, insert canary init at entry and check before returns.
    for (Function &F : M) {
      if (F.isDeclaration()) continue;
      // skip runtime functions we inserted
      if (F.getName() == "__set_stack_canary" ||
          F.getName() == "__check_stack_canary" ||
          F.getName() == "__cfi_check")
        continue;

      // Insert alloca in entry block
      BasicBlock &Entry = F.getEntryBlock();
      IRBuilder<> B(&Entry, Entry.begin());

      AllocaInst *canarySlot = B.CreateAlloca(Int64Ty, nullptr, "canary_slot");

      // Call __set_stack_canary(&canarySlot)
      B.CreateCall(setCanary, {canarySlot});

      // For all return instructions, insert __check_stack_canary(&canarySlot) before them
      SmallVector<ReturnInst*, 8> returns;
      for (BasicBlock &BB : F) {
        if (ReturnInst *RI = dyn_cast<ReturnInst>(BB.getTerminator()))
          returns.push_back(RI);
      }
      for (ReturnInst *RI : returns) {
        IRBuilder<> RB(RI);
        RB.CreateCall(checkCanary, {canarySlot});
      }

      // Now instrument indirect calls with CFI-checks
      for (BasicBlock &BB : F) {
        for (Instruction &I : BB) {
          if (CallInst *CI = dyn_cast<CallInst>(&I)) {
            if (!CI->isIndirectCall()) continue; // only indirect calls
            Value *called = CI->getCalledOperand()->stripPointerCasts();
            // cast target to i8*
            Value *tgt = nullptr;
            if (called->getType()->isPointerTy()) {
              tgt = IRBuilder<>(CI).CreateBitCast(called, Int8PtrTy);
            } else {
              // unlikely, but skip if not pointer
              continue;
            }
            // Insert call to __cfi_check(tgt) just before the indirect call
            IRBuilder<> CB(CI);
            CB.CreateCall(cfiCheck, {tgt});
          }
        }
      }
    }

    errs() << "SecurityInstrumentPass applied\\n";
    return PreservedAnalyses::all();
  }
};

} // end anonymous

// Register the pass as a plugin
extern "C" ::llvm::PassPluginLibraryInfo LLVM_ATTRIBUTE_WEAK
llvmGetPassPluginInfo() {
  return {
    LLVM_PLUGIN_API_VERSION, "SecurityInstrumentPass", "v0.1",
    [](PassBuilder &PB) {
      PB.registerPipelineParsingCallback(
        [](StringRef Name, ModulePassManager &MPM, ArrayRef<PassBuilder::PipelineElement>) {
          if (Name == "security-instrument") {
            MPM.addPass(SecurityInstrumentPass());
            return true;
          }
          return false;
        }
      );
    }
  };
}
