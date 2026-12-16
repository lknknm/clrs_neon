#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <vector>

inline std::string generate_c_corpus(std::size_t target_bytes, std::uint32_t seed = 42) {
    std::mt19937 rng(seed);
    std::string out;
    out.reserve(target_bytes + 256);

    const std::string_view idents[] = {
        "x", "y", "z", "count", "index", "total_sum", "buffer_size_max", "temp_val_1"
    };
    const std::string_view bin_ops[] = {
        "+", "-", "*", "/", "%", "<<", ">>", "<", ">", "<=", ">=", "==", "!=", "&&", "||"
    };
    const std::string_view assign_ops[] = {"=", "<<=", ">>="};

    std::uniform_int_distribution<std::size_t> id_dist(0, std::size(idents) - 1);
    std::uniform_int_distribution<std::size_t> op_dist(0, std::size(bin_ops) - 1);
    std::uniform_int_distribution<std::size_t> as_dist(0, std::size(assign_ops) - 1);
    std::uniform_int_distribution<int> stmt_dist(0, 4);
    std::uniform_int_distribution<int> num_dist(0, 999999);

    int func_id = 0;
    while (out.size() < target_bytes) {
        out += "int compute_";
        out += std::to_string(func_id++);
        out += "(int a, int b) {\n";
        out += "    int acc = 0;\n";

        for (int s = 0; s < 25 && out.size() < target_bytes; ++s) {
            switch (stmt_dist(rng)) {
                case 0: // Assignment with binary op
                    out += "    ";
                    out += idents[id_dist(rng)];
                    out += " ";
                    out += assign_ops[as_dist(rng)];
                    out += " ";
                    out += idents[id_dist(rng)];
                    out += " ";
                    out += bin_ops[op_dist(rng)];
                    out += " ";
                    out += std::to_string(num_dist(rng));
                    out += ";\n";
                    break;
                case 1: // If/else block
                    out += "    if (";
                    out += idents[id_dist(rng)];
                    out += " != ";
                    out += std::to_string(num_dist(rng));
                    out += ") { acc++; } else { acc--; }\n";
                    break;
                case 2: // While loop
                    out += "    while (acc < ";
                    out += std::to_string(num_dist(rng));
                    out += ") { acc = acc + 1; }\n";
                    break;
                case 3: // Dense expression (stresses punctuator maximal-munch)
                    out += "    acc=(a<<=2)+(b>>=1)-(~a*!b);\n";
                    break;
                case 4: // Return statement
                    out += "    return acc;\n";
                    break;
            }
        }
        out += "}\n\n";
    }
    return out;
}
