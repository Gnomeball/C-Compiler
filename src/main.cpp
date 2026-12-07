/**
 * \file main.cpp
 * \brief Native compiler entry point and pipeline stage wrappers.
 */

#include <iostream>
#include <list>
#include <stdexcept>
#include <string>
#include <filesystem>

#include "debug.hpp"

#include "lib/codegen.hpp"
#include "lib/compiler.hpp"
#include "lib/error-handler.hpp"
#include "lib/parser.hpp"
#include "lib/semantic-analysis.hpp"
#include "lib/tackify.hpp"
#include "lib/tacky-export.hpp"
#include "lib/tokeniser.hpp"

#include "types/tacky.hpp"
#include "types/token.hpp"

/**
 * \brief Print command-line usage to standard error and exit with status 2.
 */
static void usage() {
    std::cerr <<   "Usage: compiler <file> [stage] [--keep-assembly] [--export-tacky | --import-tacky <path>]" << std::endl
              <<   "" << std::endl
              <<   "arguments:" << std::endl
              <<   "  file            Which file you wish to compile; should point to a file with a .c extension." << std::endl
              <<   "" << std::endl
              <<   "optional:" << std::endl
              <<   "  stage           Stop after this stage; omit it to run the full pipeline." << std::endl
              <<   "                  Possible values are --lex, --parse, --validate, --tacky, --assemble, and --codegen." << std::endl
              <<   "" << std::endl
              <<  "  --keep-assembly       Accepted for compatibility; native code generation keeps assembly by default." << std::endl
              <<  "  --export-tacky         Export Tacky to a sibling CSV file (not implemented yet)." << std::endl
              <<  "  --import-tacky <path>  Resume from the specified Tacky file (not implemented yet)." << std::endl
              <<  "  Optional flags may be reordered; the Tacky import path must immediately follow --import-tacky." << std::endl
              <<   "" << std::endl;
    exit(2);
}

/**
 * \brief Parse the stage argument.
 *
 * @param value A string representing the stage
 *
 * @return An integer value representing the stage
 */
static int parse_stage(const std::string& value) {
    if (value == "--lex")       return 1;
    if (value == "--parse")     return 2;
    if (value == "--validate")  return 3;
    if (value == "--tacky")     return 4;
    if (value == "--assemble")  return 5;
    if (value == "--codegen")   return 6;
    throw std::invalid_argument("invalid stage");
}

// >> Begin Forward Reference

int full_pipeline(const std::string &input_file, int stage, bool tacky_export, std::string &tacky_path);
int partial_pipeline(const std::string &tacky_path, int stage);

int tokenise(const std::string &input_file, std::list<Token> &tokens, ErrorHandler &error_handler);
int parse(std::list<Token> &tokens, std::list<Byte> &bytes, ErrorHandler &error_handler);
int validate(std::list<Byte> &bytes, ErrorHandler &error_handler);
int tackify(std::list<Byte> &bytes, std::list<Tacky> &tacky, ErrorHandler &error_handler);
int assemble(std::list<Tacky> &tacky, std::list<Assembly> &assembly);
int generate(std::list<Assembly> &assembly, const std::string &input_file);

// << End Forward Reference

/**
 * \brief Run the compiler pipeline up to the requested stage.
 *
 * The stages are tokenisation, parsing, validation, tackification, assembly
 * lowering and code generation. Supplying a stage selects the last stage to
 * run; omitting it runs the full pipeline. Processing stops immediately on a
 * stage error.
 *
 * \param argc Number of command-line arguments, including the program name
 * \param argv Program name, input path, and optional stage or compiler flags
 *
 * \return 0 on success, 1 on a reported stage error, or 3 for a malformed
 * stage or Tacky option. An incorrect argument count exits with status 2.
 */
int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 7) {
        usage();
    }

    // Attempt to parse the args

    const std::string input_file = argv[1];
    int stage = 6;
    bool stage_provided = false;
    bool keep_assembly = false;
    bool export_tacky = false;
    bool import_tacky = false;
    std::string tacky_path;

    for (int argument_index = 2; argument_index < argc; ++argument_index) {
        const std::string option = argv[argument_index];

        if (option == "--keep-assembly") {
            if (keep_assembly) usage();
            keep_assembly = true;
            continue;
        }

        if (option == "--export-tacky") {
            if (export_tacky || import_tacky) usage();
            export_tacky = true;
            std::filesystem::path output(input_file);
            output.replace_extension(".csv");
            tacky_path = output.string();
            continue;
        }

        if (option == "--import-tacky") {
            if (export_tacky || import_tacky || argument_index + 1 >= argc ||
                argv[argument_index + 1][0] == '\0') {
                usage();
            }
            import_tacky = true;
            tacky_path = argv[++argument_index];
            continue;
        }

        if (stage_provided) usage();
        try {
            stage = parse_stage(option);
        } catch (const std::exception&) {
            std::cerr << "Error: Value of <stage> is malformed" << std::endl;
            return 3;
        }
        stage_provided = true;
    }

    (void) keep_assembly;

    // If stage is too low to reach export, but export is requested

    if (stage < 4 && export_tacky) {
        std::cerr << "Error: Stage is too low to export Tacky" << std::endl;
        return 3;
    }

    // Currently not implemented!

    if (import_tacky) {
        std::cerr << "Tacky resumption is not implemented yet!" << std::endl;
        return 1;
    }

    // If we're exporting tacky, we need to send the flag into the correct function
    // If we're importing tacky, then we need to start the compilation chain at a different starting point
    // Otherwise, we run the pipeline as normal

    if (true == import_tacky) {
        return partial_pipeline(tacky_path, stage);
    } else {
        return full_pipeline(input_file, stage, export_tacky, tacky_path);
    }

}

/**
 * Function to run the full pipeline, beginning with a C source file.
 *
 * @param input_file The input file to be compiled
 * @param stage The stage to stop the pipeline at
 * @param tacky_path The path for the Tacky file to be exported, if set
 *
 * @return 0 on success, 1 on a reported stage error.
 */
int full_pipeline(const std::string &input_file, int stage, bool tacky_export, std::string &tacky_path) {
    auto error_handler = ErrorHandler(input_file);
    int error = 1; // Assume failure for safety

    std::list<Token> tokens;

    // If the value in stage == 1, we will only tokenise
    if (stage >= 1) {
        error = tokenise(input_file, tokens, error_handler);
    }

    if (error != 0) {
        return error;
    }

    std::list<Byte> bytes;

    // If the value in stage == 2, we will tokenise, and parse
    if (stage >= 2) {
        error = parse(tokens, bytes, error_handler);
    }

    if (error != 0) {
        return error;
    }

    // If the value in stage == 3, we will tokenise, parse, and validate
    if (stage >= 3) {
        error = validate(bytes, error_handler);
    }

    if (error != 0) {
        return error;
    }

    std::list<Tacky> tacky;

    // If the value in stage == 4, we will tokenise, parse, validate, and tacky
    if (stage >= 4) {
        error = tackify(bytes, tacky, error_handler);
    }

    if (error != 0) {
        return error;
    }

    // if tacky-export is true, call to export the tacky before we consume it

    if (tacky_export) {
        TackyExport exporter(&tacky, &tacky_path);
        error = exporter.export_tacky();
    }

    if (error != 0) {
        return error;
    }

    std::list<Assembly> assembly;

    // If the value in stage == 5, we will tokenise, parse, validate, tacky, and assemble
    if (stage >= 5) {
        error = assemble(tacky, assembly);
    }

    if (error != 0) {
        return error;
    }

    // If the value in stage == 6, we will tokenise, parse, validate, tacky, assemble, and codegen
    if (stage >= 6) {
        error = generate(assembly, input_file);
    }

    if (error != 0) {
        return error;
    }

    return 0;
}

/**
 * Function to run only a partial pipeline, beginning with imported Tacky.
 *
 * @param tacky_path
 * @param stage
 *
 * @return 0 on success, 1 on a reported stage error.
 */
int partial_pipeline(const std::string &tacky_path, int stage) {
    // auto error_handler = ErrorHandler(input_file); // need different kind of error_handler, or an extension
    int error = 1; // Assume failure for safety

    std::list<Tacky> tacky; // need to read this in, as well as verify it's ok

    std::list<Assembly> assembly;

    // If the value in stage == 5, we will tokenise, parse, validate, tacky, and assemble
    if (stage >= 5) {
        error = assemble(tacky, assembly);
    }

    if (error != 0) {
        return error;
    }

    // If the value in stage == 6, we will tokenise, parse, validate, tacky, assemble, and codegen
    if (stage >= 6) {
        error = generate(assembly, tacky_path);
    }

    if (error != 0) {
        return error;
    }

    return 0;
}

/**
 * \brief Tokenise the input file.
 *
 * Replaces tokens with the scanner's output, including on tokenisation error.
 * If the file cannot be opened, tokens is left unchanged. Scanner errors are
 * added to error_handler and printed; an open failure is printed directly.
 *
 * \param input_file Path to the input file
 * \param tokens Output token list
 * \param error_handler Handler for scanner diagnostics
 *
 * \return 0 on success, 1 on an open or tokenisation error
 */
int tokenise(const std::string &input_file, std::list<Token> &tokens, ErrorHandler &error_handler) {
    // Scan
    Tokeniser tokeniser(input_file);

    if (!tokeniser.opened()) {
        // Something went wrong
        std::cerr << "Error: Could not open input file: " << input_file << std::endl;
        return 1;
    }

    tokens = tokeniser.run();

#ifdef DEBUG_PRINT_TOKENS
    for (Token t: tokens) {
        std::cout << t.to_string() << std::endl;
    }
#endif

    // check for error, return if so
    if (tokeniser.had_error()) {
        error_handler.add_errors(tokeniser.get_errors());
        error_handler.print_errors();
        return 1;
        // for now, we always return,
        // in time we can push ahead to parsing,
        // which may find other errors, before returning
    }

    // All good, return 0 so we can continue
    return 0;
}

/**
 * \brief Parse tokens into bytecode.
 *
 * Consumes tokens and replaces bytes with the parser's output, which may be
 * partial on failure. Collected parser errors are printed by error_handler.
 *
 * \param tokens Input token list, modified by the parser
 * \param bytes Output bytecode list
 * \param error_handler Handler for parser diagnostics
 *
 * \return 0 on success, 1 on a parser error
 */
int parse(std::list<Token> &tokens, std::list<Byte> &bytes, ErrorHandler &error_handler) {
    // Parse
    Parser parser(&tokens);

    bytes = parser.run();

#ifdef DEBUG_PRINT_BYTES
    for (const Byte& b: bytes) {
        std::cout << b.to_string() << std::endl;
    }
#endif

    // check for error, return if so
    if (parser.had_error()) {
        error_handler.add_errors(parser.get_errors());
        error_handler.print_errors();
        return 1;
    }

    // All good, return 0 so we can continue
    return 0;
}

/**
 * \brief Runs semantical analysis over the parsed bytecode.
 *
 * @param bytes The parsed bytecode to analyse.
 * @param error_handler The error handler to add errors to.
 *
 * @return 0 on success, 1 on a semantic analysis error.
 */
int validate(std::list<Byte> &bytes, ErrorHandler &error_handler) {
    SemanticAnalysis analysis(&bytes);
    analysis.run(true);
    bytes = analysis.get_analysed_bytes();

#ifdef DEBUG_PRINT_ANALYSED_BYTES
    for (const Byte& b: bytes) {
        std::cout << b.to_string() << std::endl;
    }
#endif

    // Check for errors, printing and returning if so
    if (analysis.found_errors()) {
        std::list<Error> errors;
        for (const Byte &byte : bytes) {
            if (byte.get_op() == OpCode::OP_ERROR) {
                errors.emplace_back(byte);
            }
        }
        error_handler.add_errors(errors);
        error_handler.print_errors();

        return 1;
    }
    return 0;
}

/**
 * \brief Lower bytecode into Tacky instructions.
 *
 * Consumes bytes and replaces tacky with the tackifier's output, which may be
 * partial on failure. This wrapper does not print diagnostics for this stage.
 *
 * \param bytes Input bytecode list, consumed by the tackifier
 * \param tacky Output Tacky list
 * \param error_handler Handler for tackifier diagnostics
 *
 * \return 0 on success, 1 on a tackifier error
 */
int tackify(std::list<Byte> &bytes, std::list<Tacky> &tacky, ErrorHandler &error_handler) {
    // Tacky
    Tackify tackify(&bytes);

    tacky = tackify.run();

#ifdef DEBUG_PRINT_TACKY
    for (const Tacky &t: tacky) {
        std::cout << t.to_string() << std::endl;
    }
#endif

    // check for error, return if so
    if (tackify.had_error()) {
        error_handler.add_errors(tackify.get_errors());
        error_handler.print_errors();
        return 1;
    }

    // All good, return 0 so we can continue
    return 0;
}

/**
 * \brief Lower Tacky instructions into assembly instructions.
 *
 * Consumes tacky and replaces assembly with the compiler's output, which may
 * be partial on failure. This wrapper does not print diagnostics for this stage.
 *
 * \param tacky Input Tacky list, consumed by the compiler
 * \param assembly Output assembly instruction list
 *
 * \return 0 on success, 1 on a compiler error
 */
int assemble(std::list<Tacky> &tacky, std::list<Assembly> &assembly) {
    // Assemble
    Compiler assembler(&tacky);

    assembly = assembler.run();

#ifdef DEBUG_PRINT_ASSEMBLY
    for (const Assembly &a: assembly) {
        std::cout << a.to_string() << std::endl;
    }
#endif

    // check for error, return if so
    if (assembler.had_error()) {
        return 1;
    }

    // All good, return 0 so we can continue
    return 0;
}

/**
 * \brief Generate an assembly file from assembly instructions.
 *
 * Copies assembly into the code generator, leaving the input list unchanged.
 * The output path is input_file with the suffix starting at its last dot
 * removed and ".asm" appended (or just ".asm" appended if there is no dot).
 * An unsupported instruction stops generation and may leave a partial file;
 * output stream open and write failures are not checked.
 *
 * \param assembly Input assembly instruction list
 * \param input_file Input path used to derive the output path
 *
 * \return 0 unconditionally, including when generation encounters an error
 */
int generate(std::list<Assembly> &assembly, const std::string &input_file) {
    // Output
    const std::string file_path_no_ext = input_file.substr(0, input_file.find_last_of('.'));

#ifdef DEBUG_PRINT_OUTPUT_PATH
    std::cout << "Output path : " << file_path_no_ext << ".asm" << std::endl;
#endif

    Codegen codegen(&assembly, file_path_no_ext);

    codegen.generate();

    // All good, return 0 so we can continue
    return 0;
}
