#include "correctness_reference.hpp"

#include "forgecc/codegen/cpp_emitter.hpp"
#include "forgecc/codegen/standalone_emitter.hpp"
#include "forgecc/driver/compiler.hpp"
#include "forgecc/ir/graph.hpp"
#include "forgecc/lowering/loop_lowerer.hpp"
#include "forgecc/native/native_compiler.hpp"
#include "forgecc/native/native_executor.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace {

using forgecc::test::TensorReference;

std::filesystem::path outputPath(const std::string& name) {
    return std::filesystem::current_path() / ("forgecc-correctness-" + name);
}

void removeOutput(const std::filesystem::path& path) {
    std::error_code error;
    std::filesystem::remove(path, error);
}

std::vector<float> runProgram(const std::string& name, const std::string& source,
                              const std::vector<float>& expected) {
    const auto output = outputPath(name);
    removeOutput(output);
    forgecc::driver::CompilerDriver compiler({name + ".fcc", source});
    const auto result = compiler.compileAndRun(output);
    if (!result.success) {
        std::cerr << result.diagnostics;
    }
    assert(result.success);
    assert(result.exitCode == 0);

    const auto actual = forgecc::test::parseOutput(result.output);
    assert(actual.has_value());
    const auto comparison = forgecc::test::compare(expected, *actual);
    if (!comparison.passed) {
        std::cerr << comparison.failure << '\n';
    }
    assert(comparison.passed);
    assert(comparison.comparedElements == expected.size());
    removeOutput(output);
    return *actual;
}

void runElementwiseProgram(const std::string& name, forgecc::ir::OperationKind operation,
                           char symbol, const TensorReference& left,
                           const TensorReference& right) {
    forgecc::ir::Graph graph;
    const auto leftValue = graph.addInput(
        "A", forgecc::semantic::TensorType(forgecc::semantic::ElementType::F32, left.shape));
    const auto rightValue = graph.addInput(
        "B", forgecc::semantic::TensorType(forgecc::semantic::ElementType::F32, right.shape));
    const auto node = graph.addNode(
        operation, {leftValue, rightValue},
        forgecc::semantic::TensorType(forgecc::semantic::ElementType::F32, left.shape));
    graph.addOutput(graph.node(node).output);

    forgecc::common::DiagnosticEngine diagnostics;
    forgecc::codegen::CppEmitter emitter;
    auto source = emitter.generate(graph, diagnostics);
    if (!source.has_value()) {
        for (const auto& diagnostic : diagnostics.diagnostics()) {
            std::cerr << diagnostic.message << '\n';
        }
    }
    assert(source.has_value());
    assert(!diagnostics.hasErrors());

    source->append("\n#include <iostream>\nint main() {\n");
    const auto emitTensor = [&source](std::string_view variable,
                                      const TensorReference& tensor) {
        source->append("    forgecc_generated::Tensor ");
        source->append(variable);
        source->append(";\n    ");
        source->append(variable);
        source->append(".shape = {");
        for (std::size_t index = 0; index < tensor.shape.size(); ++index) {
            if (index != 0) {
                source->append(", ");
            }
            source->append(std::to_string(tensor.shape[index]));
        }
        source->append("};\n    ");
        source->append(variable);
        source->append(".data = {");
        for (std::size_t index = 0; index < tensor.data.size(); ++index) {
            if (index != 0) {
                source->append(", ");
            }
            source->append(std::to_string(tensor.data[index]));
            source->append("F");
        }
        source->append("};\n");
    };
    emitTensor("left", left);
    emitTensor("right", right);
    source->append(
        "    forgecc_generated::Tensor output_2;\n"
        "    forgecc_generated::compute(left, right, output_2);\n"
        "    for (const float value : output_2.data) {\n"
        "        std::cout << value << '\\n';\n"
        "    }\n"
        "    return 0;\n"
        "}\n");

    const auto output = outputPath("elementwise-" + name);
    removeOutput(output);
    const auto compilation = forgecc::native::NativeCompiler{}.compile(*source, output);
    if (!compilation.success) {
        std::cerr << compilation.diagnostics;
    }
    assert(compilation.success);

    const auto execution = forgecc::native::NativeExecutor{}.execute(output);
    if (!execution.success) {
        std::cerr << execution.output;
    }
    assert(execution.success);
    const auto actual = forgecc::test::parseOutput(execution.output);
    assert(actual.has_value());
    const auto expected = forgecc::test::elementwise(left, right, symbol);
    const auto comparison = forgecc::test::compare(expected.data, *actual);
    if (!comparison.passed) {
        std::cerr << comparison.failure << '\n';
    }
    assert(comparison.passed);
    assert(comparison.comparedElements == expected.data.size());
    removeOutput(output);
}

void runTiledMatmul(const std::string& name, std::size_t rows, std::size_t shared,
                    std::size_t columns, std::size_t tileSize,
                    const std::vector<float>& expected) {
    forgecc::ir::Graph graph;
    const auto left = graph.addInput("A", forgecc::semantic::TensorType(
                                              forgecc::semantic::ElementType::F32,
                                              {rows, shared}));
    const auto right = graph.addInput("B", forgecc::semantic::TensorType(
                                               forgecc::semantic::ElementType::F32,
                                               {shared, columns}));
    const auto node = graph.addNode(
        forgecc::ir::OperationKind::Matmul, {left, right},
        forgecc::semantic::TensorType(forgecc::semantic::ElementType::F32,
                                      {rows, columns}));
    graph.setValueName(graph.node(node).output, "C");
    graph.addOutput(graph.node(node).output);

    forgecc::lowering::LoopLowerer lowerer({tileSize});
    const auto program = lowerer.lower(graph);
    assert(program.has_value());

    forgecc::common::DiagnosticEngine diagnostics;
    forgecc::codegen::StandaloneEmitter emitter(
        forgecc::codegen::CodegenOptions{"tiled_generated"});
    const auto source = emitter.generate(*program, diagnostics);
    if (!source.has_value()) {
        for (const auto& diagnostic : diagnostics.diagnostics()) {
            std::cerr << diagnostic.message << '\n';
        }
    }
    assert(source.has_value());
    assert(!diagnostics.hasErrors());

    const auto output = outputPath("tiled-" + name + "-" + std::to_string(tileSize));
    removeOutput(output);
    const auto compilation = forgecc::native::NativeCompiler{}.compile(*source, output);
    if (!compilation.success) {
        std::cerr << compilation.diagnostics;
    }
    assert(compilation.success);
    const auto execution = forgecc::native::NativeExecutor{}.execute(output);
    if (!execution.success) {
        std::cerr << execution.output;
    }
    assert(execution.success);
    assert(execution.exitCode == 0);
    const auto actual = forgecc::test::parseOutput(execution.output);
    assert(actual.has_value());
    const auto comparison = forgecc::test::compare(expected, *actual);
    if (!comparison.passed) {
        std::cerr << comparison.failure << '\n';
    }
    assert(comparison.passed);
    removeOutput(output);
}

void testElementwiseOperations() {
    const TensorReference left{{2, 3}, {1.0F, -2.0F, 3.0F, 4.0F, -5.0F, 6.0F}};
    const TensorReference right{{2, 3}, {2.0F, 3.0F, -4.0F, -2.0F, 5.0F, 2.0F}};
    const std::vector<std::tuple<std::string, char, forgecc::ir::OperationKind>> cases = {
        {"add", '+', forgecc::ir::OperationKind::Add},
        {"subtract", '-', forgecc::ir::OperationKind::Subtract},
        {"multiply", '*', forgecc::ir::OperationKind::Multiply},
        {"divide", '/', forgecc::ir::OperationKind::Divide},
    };
    for (const auto& [name, symbol, operation] : cases) {
        runElementwiseProgram(name, operation, symbol, left, right);
    }
}

void testReluWithNegativePositiveAndZeroValues() {
    const TensorReference input = forgecc::test::deterministicTensor({2, 3});
    const auto expected = forgecc::test::relu(input);
    runProgram("relu", "A: f32[2, 3]\nout = relu(A)\n", expected.data);
}

void testMatrixMultiplicationAtMultipleSizes() {
    for (const auto& [rows, shared, columns] :
         std::vector<std::tuple<std::size_t, std::size_t, std::size_t>>{
             {2, 2, 2}, {2, 3, 2}, {3, 2, 4}, {1, 3, 1}, {4, 3, 5}}) {
        const TensorReference left = forgecc::test::deterministicTensor({rows, shared});
        const TensorReference right = forgecc::test::deterministicTensor({shared, columns});
        const auto expected = forgecc::test::matmul(left, right);
        const std::string name = "matmul-" + std::to_string(rows) + "-" +
                                 std::to_string(shared) + "-" + std::to_string(columns);
        const std::string source = "A: f32[" + std::to_string(rows) + ", " +
                                   std::to_string(shared) + "]\nB: f32[" +
                                   std::to_string(shared) + ", " + std::to_string(columns) +
                                   "]\nout = matmul(A, B)\n";
        runProgram(name, source, expected.data);
    }
}

void testCombinedComputation() {
    const TensorReference left = forgecc::test::deterministicTensor({2, 2});
    const TensorReference right = forgecc::test::deterministicTensor({2, 2});
    const TensorReference bias = forgecc::test::deterministicTensor({2, 2});
    const auto product = forgecc::test::matmul(left, right);
    const auto shifted = forgecc::test::elementwise(product, bias, '+');
    const auto expected = forgecc::test::relu(shifted);
    runProgram("combined", "A: f32[2, 2]\nB: f32[2, 2]\nbias: f32[2, 2]\n"
                          "out = relu(matmul(A, B) + bias)\n",
               expected.data);
}

void testTiledMatrixMultiplicationAtMultipleSizesAndTileSizes() {
    const std::vector<std::tuple<std::size_t, std::size_t, std::size_t>> shapes = {
        {2, 2, 2}, {2, 3, 2}, {3, 2, 4}, {1, 3, 1}, {4, 3, 5}};
    const std::vector<std::size_t> tileSizes = {1, 2, 4, 8};
    for (const auto& [rows, shared, columns] : shapes) {
        const TensorReference left = forgecc::test::deterministicTensor({rows, shared});
        const TensorReference right = forgecc::test::deterministicTensor({shared, columns});
        const auto expected = forgecc::test::matmul(left, right);
        const std::string name = "matmul-" + std::to_string(rows) + "-" +
                                 std::to_string(shared) + "-" + std::to_string(columns);
        for (const std::size_t tileSize : tileSizes) {
            runTiledMatmul(name, rows, shared, columns, tileSize, expected.data);
        }
    }
}

void testInvalidProgramsFailBeforeExecution() {
    const auto output = outputPath("invalid");
    removeOutput(output);
    forgecc::driver::CompilerDriver compiler({
        "invalid.fcc", "A: f32[2, 3]\nB: f32[4, 2]\nout = matmul(A, B)\n"});
    const auto result = compiler.compileAndRun(output);
    assert(!result.success);
    assert(result.diagnostics.find("semantic analysis failed") != std::string::npos);
    assert(!std::filesystem::exists(output));
}

void testNumericalUtilitiesRejectMalformedOrWrongOutput() {
    assert(!forgecc::test::parseOutput("1.0\ninvalid\n").has_value());
    const auto comparison = forgecc::test::compare({1.0F, 2.0F}, {1.0F, 2.1F});
    assert(!comparison.passed);
    assert(comparison.comparedElements == 2);
    assert(comparison.mismatchedElements == 1);
    assert(comparison.maximumAbsoluteError > 0.09F);
}

} // namespace

void runCorrectnessTests() {
    testElementwiseOperations();
    testReluWithNegativePositiveAndZeroValues();
    testMatrixMultiplicationAtMultipleSizes();
    testCombinedComputation();
    testTiledMatrixMultiplicationAtMultipleSizesAndTileSizes();
    testInvalidProgramsFailBeforeExecution();
    testNumericalUtilitiesRejectMalformedOrWrongOutput();
}
