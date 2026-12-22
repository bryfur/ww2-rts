// SPIR-V to WGSL, by Tint: wgsl IN.spv OUT.h NAME writes the text as a C++ string NAME. Built and run by the build (CMakeLists.txt).
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "src/tint/lang/core/ir/module.h"
#include "tint/tint.h"

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    std::ifstream f(argv[1], std::ios::binary);
    std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    std::vector<uint32_t> words(b.size() / 4);
    memcpy(words.data(), b.data(), words.size() * 4);
    auto ir = tint::spirv::reader::ReadIR(words);
    if (ir != tint::Success) { fprintf(stderr, "%s: %s\n", argv[1], ir.Failure().reason.c_str()); return 1; }
    tint::wgsl::writer::Options o;                          // no optional language features: every browser with WebGPU must read it
    o.allow_non_uniform_derivatives = true;                 // our textures read that way have a single level
    auto out = tint::wgsl::writer::WgslFromIR(ir.Get(), o);
    if (out != tint::Success) { fprintf(stderr, "%s: %s\n", argv[1], out.Failure().reason.c_str()); return 1; }
    const std::string text = out->wgsl;
    std::ofstream h(argv[2]);
    h << "// Made by the build from " << argv[1] << "\nconst char " << argv[3] << "[] =";
    for (size_t i = 0; i < text.size(); i += 8000) h << "\nR\"WGSL(" << text.substr(i, 8000) << ")WGSL\"";       // compilers limit the length of a string's pieces
    h << ";\n";
    if (argc > 4) std::ofstream(argv[4]) << text;
}
