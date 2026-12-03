#include "forgecc/codegen/cpp_emitter.hpp"
#include "forgecc/lowering/loop_lowerer.hpp"
#include "forgecc/native/native_compiler.hpp"
#include "forgecc/native/native_executor.hpp"

#include <cassert>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {

using forgecc::codegen::CodegenOptions;
using forgecc::codegen::CppEmitter;
using forgecc::codegen::SourceEmitter;
using forgecc::common::DiagnosticEngine;
using forgecc::ir::Graph;
using forgecc::ir::OperationKind;
using forgecc::lowering::Expression;
using forgecc::lowering::ExpressionPtr;
using forgecc::lowering::Index;
using forgecc::lowering::Loop;
using forgecc::lowering::LoopProgram;
using forgecc::semantic::ElementType;
using forgecc::semantic::TensorType;

TensorType matrix() {
    return TensorType(ElementType::F32, {2, 2});
}

void runInputValidationProgram(std::string source, const std::string& name) {
    source += R"(
#include <iostream>
int main() {
    using forgecc_generated::Tensor;
    Tensor valid;
    valid.shape = {2, 2};
    valid.data = {-1.0F, 2.0F, -3.0F, 4.0F};
    Tensor output;
    forgecc_generated::compute(valid, output);
    if (output.data != std::vector<float>{0.0F, 2.0F, 0.0F, 4.0F}) {
        return 1;
    }
    std::cout << "valid input accepted\n";

    Tensor wrongShape;
    wrongShape.shape = {1, 4};
    wrongShape.data.resize(4);
    try {
        forgecc_generated::compute(wrongShape, output);
        std::cout << "wrong shape accepted\n";
    } catch (const std::invalid_argument&) {
        std::cout << "wrong shape rejected\n";
    }

    Tensor wrongDataSize;
    wrongDataSize.shape = {2, 2};
    wrongDataSize.data.resize(3);
    try {
        forgecc_generated::compute(wrongDataSize, output);
        std::cout << "wrong data size accepted\n";
    } catch (const std::invalid_argument&) {
        std::cout << "wrong data size rejected\n";
    }
}
)";

    const auto executable =
        std::filesystem::temp_directory_path() / ("forgecc-input-validation-" + name);
    std::error_code error;
    std::filesystem::remove(executable, error);
    const auto compilation = forgecc::native::NativeCompiler{}.compile(source, executable);
    assert(compilation.success);

    const auto execution = forgecc::native::NativeExecutor{}.execute(executable);
    std::filesystem::remove(executable, error);
    assert(execution.success);
    assert(execution.output ==
           "valid input accepted\nwrong shape rejected\nwrong data size rejected\n");
}

LoopProgram singleTensorProgram(std::vector<std::size_t> dimensions) {
    LoopProgram program;
    program.tensorNames.emplace(0, "out");
    program.tensorTypes.emplace(0, TensorType(ElementType::F32, std::move(dimensions)));
    program.outputValues.push_back(0);
    return program;
}

ExpressionPtr constantExpression(double value) {
    return std::make_unique<Expression>(Expression::constant(value));
}

void testSourceEmitterProducesLinesAndBlankLines() {
    SourceEmitter emitter;
    emitter.emitLine("first");
    emitter.emitBlankLine();
    emitter.emitLine("second");

    assert(emitter.str() == "first\n\nsecond\n");
}

void testSourceEmitterOutputIsDeterministic() {
    SourceEmitter first;
    SourceEmitter second;
    for (SourceEmitter* emitter : {&first, &second}) {
        emitter->emitLine("namespace forgecc_generated {");
        emitter->emitLine("}");
    }

    assert(first.str() == second.str());
}

void testCppEmitterGeneratesDeterministicSkeleton() {
    Graph graph;
    const auto input = graph.addInput("A", matrix());
    const auto node = graph.addNode(OperationKind::Relu, {input}, matrix());
    graph.setValueName(graph.node(node).output, "out");
    graph.addOutput(graph.node(node).output);
    CppEmitter emitter(CodegenOptions{"test_generated"});
    DiagnosticEngine diagnostics;

    const auto source = emitter.generate(graph, diagnostics);
    assert(source.has_value());
    assert(!diagnostics.hasErrors());
    assert(source->find("namespace test_generated {") != std::string::npos);
    assert(source->find("struct Tensor {") != std::string::npos);
    assert(source->find("// input A -> input_0") != std::string::npos);
    assert(source->find("// output out -> output_1") != std::string::npos);
    assert(source->find("void compute(const Tensor& input_0, Tensor& output_1) {") !=
           std::string::npos);
    assert(source->find("value_1.data[index]") != std::string::npos);
    assert(source->find("output_1 = value_1;") != std::string::npos);
    assert(source == emitter.generate(graph, diagnostics));
}

void testGeneratedComputeValidatesInputShapesAndStorage() {
    Graph graph;
    const auto input = graph.addInput("A", matrix());
    const auto node = graph.addNode(OperationKind::Relu, {input}, matrix());
    graph.addOutput(graph.node(node).output);

    DiagnosticEngine graphDiagnostics;
    CppEmitter graphEmitter;
    const auto graphSource = graphEmitter.generate(graph, graphDiagnostics);
    assert(graphSource.has_value());
    assert(!graphDiagnostics.hasErrors());
    runInputValidationProgram(*graphSource, "graph");

    forgecc::lowering::LoopLowerer lowerer;
    const auto loopProgram = lowerer.lower(graph);
    assert(loopProgram.has_value());
    DiagnosticEngine loopDiagnostics;
    CppEmitter loopEmitter;
    const auto loopSource = loopEmitter.generate(*loopProgram, loopDiagnostics);
    assert(loopSource.has_value());
    assert(!loopDiagnostics.hasErrors());
    runInputValidationProgram(*loopSource, "loop");
}

void testCppEmitterUsesTopologicalOrderForChainedOperations() {
    Graph graph;
    const auto a = graph.addInput("A", TensorType(ElementType::F32, {2, 3}));
    const auto b = graph.addInput("B", TensorType(ElementType::F32, {3, 4}));
    const auto matmul = graph.addNode(OperationKind::Matmul, {a, b},
                                      TensorType(ElementType::F32, {2, 4}));
    const auto relu = graph.addNode(OperationKind::Relu, {graph.node(matmul).output},
                                    TensorType(ElementType::F32, {2, 4}));
    graph.setValueName(graph.node(relu).output, "out");
    graph.addOutput(graph.node(relu).output);
    CppEmitter emitter;
    DiagnosticEngine diagnostics;

    const auto source = emitter.generate(graph, diagnostics);
    assert(source.has_value());
    const std::size_t matmulPosition = source->find("float sum = 0.0F;");
    const std::size_t reluPosition = source->find("value_3.data[index]");
    assert(matmulPosition != std::string::npos);
    assert(reluPosition != std::string::npos);
    assert(matmulPosition < reluPosition);
    assert(source->find("input_0.data[row * 3 + inner]") != std::string::npos);
    assert(source->find("input_1.data[inner * 4 + column]") != std::string::npos);
    assert(source->find("// output out -> output_3") != std::string::npos);
    assert(source->find("output_3 = value_3;") != std::string::npos);
}

void testCppEmitterRejectsIncompatibleMatmulShapes() {
    Graph graph;
    const auto a = graph.addInput("A", TensorType(ElementType::F32, {2, 3}));
    const auto b = graph.addInput("B", TensorType(ElementType::F32, {4, 2}));
    const auto result = graph.addNode(OperationKind::Matmul, {a, b},
                                      TensorType(ElementType::F32, {2, 2}));
    graph.addOutput(graph.node(result).output);
    CppEmitter emitter;
    DiagnosticEngine diagnostics;

    assert(!emitter.generate(graph, diagnostics).has_value());
    assert(diagnostics.hasErrors());
}

void testCppEmitterRejectsInvalidGraphs() {
    Graph graph;
    static_cast<void>(graph.addNode(OperationKind::Relu, {42}, matrix()));
    CppEmitter emitter;
    DiagnosticEngine diagnostics;

    assert(!emitter.generate(graph, diagnostics).has_value());
    assert(diagnostics.hasErrors());
}

void testCppEmitterRejectsInvalidNamespaceNames() {
    Graph graph;
    CppEmitter emitter(CodegenOptions{"bad-namespace"});
    DiagnosticEngine diagnostics;

    assert(!emitter.generate(graph, diagnostics).has_value());
    assert(diagnostics.hasErrors());
}

void testCppEmitterSupportsElementwiseBinaryOperations() {
    Graph graph;
    const auto left = graph.addInput("A", matrix());
    const auto right = graph.addInput("B", matrix());
    const auto node = graph.addNode(OperationKind::Add, {left, right}, matrix());
    graph.addOutput(graph.node(node).output);
    CppEmitter emitter;
    DiagnosticEngine diagnostics;

    const auto source = emitter.generate(graph, diagnostics);
    assert(source.has_value());
    assert(!diagnostics.hasErrors());
    assert(source->find("input_0.data[index] + input_1.data[index]") != std::string::npos);
}

void testCppEmitterGeneratesTiledMatmul() {
    Graph graph;
    const auto left = graph.addInput("A", TensorType(ElementType::F32, {2, 3}));
    const auto right = graph.addInput("B", TensorType(ElementType::F32, {3, 4}));
    const auto node = graph.addNode(OperationKind::Matmul, {left, right},
                                    TensorType(ElementType::F32, {2, 4}));
    graph.setValueName(graph.node(node).output, "C");
    graph.addOutput(graph.node(node).output);

    forgecc::lowering::LoopLowerer lowerer({2});
    const auto program = lowerer.lower(graph);
    assert(program.has_value());
    CppEmitter emitter(CodegenOptions{"tiled_test"});
    DiagnosticEngine diagnostics;
    const auto source = emitter.generate(*program, diagnostics);
    assert(source.has_value());
    assert(!diagnostics.hasErrors());
    assert(source->find("#include <algorithm>") != std::string::npos);
    assert(source->find("tile_row += static_cast<std::size_t>(2)") !=
           std::string::npos);
    assert(source->find("std::min(tile_row + static_cast<std::size_t>(2)") !=
           std::string::npos);
    assert(source->find("= 0.0F;") != std::string::npos);
    assert(source->find("tile_shared") != std::string::npos);
    assert(source == emitter.generate(*program, diagnostics));
}

void testTiledMatmulRejectsOutputAliasingEitherOperand() {
    const auto makeProgram = [](bool aliasLeft) {
        LoopProgram program;
        program.tensorNames.emplace(0, "B");
        program.tensorNames.emplace(1, "M");
        program.tensorTypes.emplace(0, matrix());
        program.tensorTypes.emplace(1, matrix());
        program.inputValues.push_back(0);
        program.outputValues.push_back(1);
        program.body.instructions.push_back(forgecc::lowering::Instruction::tiledMatmul(
            {aliasLeft ? "M" : "B", aliasLeft ? "B" : "M", "M", 2, 2, 2, 1}));
        return program;
    };

    for (const bool aliasLeft : {true, false}) {
        const LoopProgram program = makeProgram(aliasLeft);
        DiagnosticEngine diagnostics;
        CppEmitter emitter;

        assert(!emitter.generate(program, diagnostics).has_value());
        assert(diagnostics.hasErrors());
        assert(diagnostics.diagnostics().back().message.find("must not alias") !=
               std::string::npos);
    }
}

void testLoopCodegenRejectsOutOfBoundsIterationIndex() {
    LoopProgram program = singleTensorProgram({1});
    auto loop = std::make_unique<Loop>(Loop{"i", 0, 2, 1, {}});
    loop->body.appendStore({"out", {Index::iteration("i")}}, constantExpression(1.0));
    program.body.appendLoop(std::move(loop));

    CppEmitter emitter;
    DiagnosticEngine diagnostics;
    assert(!emitter.generate(program, diagnostics).has_value());
    assert(diagnostics.hasErrors());
    assert(diagnostics.diagnostics().back().message.find("out of bounds") !=
           std::string::npos);
}

void testLoopCodegenRejectsOutOfBoundsConstantIndex() {
    LoopProgram program = singleTensorProgram({1});
    program.body.appendStore({"out", {Index::constantValue(1)}}, constantExpression(1.0));

    CppEmitter emitter;
    DiagnosticEngine diagnostics;
    assert(!emitter.generate(program, diagnostics).has_value());
    assert(diagnostics.hasErrors());
    assert(diagnostics.diagnostics().back().message.find("out of bounds") !=
           std::string::npos);
}

void testLoopCodegenAcceptsInBoundsSteppedRange() {
    LoopProgram program = singleTensorProgram({6});
    auto loop = std::make_unique<Loop>(Loop{"i", 1, 7, 4, {}});
    loop->body.appendStore({"out", {Index::iteration("i")}}, constantExpression(1.0));
    program.body.appendLoop(std::move(loop));

    CppEmitter emitter;
    DiagnosticEngine diagnostics;
    const auto source = emitter.generate(program, diagnostics);
    assert(source.has_value());
    assert(!diagnostics.hasErrors());
}

} // namespace

void runCppEmitterTests() {
    testSourceEmitterProducesLinesAndBlankLines();
    testSourceEmitterOutputIsDeterministic();
    testCppEmitterGeneratesDeterministicSkeleton();
    testGeneratedComputeValidatesInputShapesAndStorage();
    testCppEmitterUsesTopologicalOrderForChainedOperations();
    testCppEmitterRejectsIncompatibleMatmulShapes();
    testCppEmitterRejectsInvalidGraphs();
    testCppEmitterRejectsInvalidNamespaceNames();
    testCppEmitterSupportsElementwiseBinaryOperations();
    testCppEmitterGeneratesTiledMatmul();
    testTiledMatmulRejectsOutputAliasingEitherOperand();
    testLoopCodegenRejectsOutOfBoundsIterationIndex();
    testLoopCodegenRejectsOutOfBoundsConstantIndex();
    testLoopCodegenAcceptsInBoundsSteppedRange();
}
