/**
* \file semantic-analysis.hpp
 * \author Gnomeball
 * \brief Semantically analyse Bytes to resolve variable labels
 * \version 0.1
 * \date 2026-11-28
 */

#ifndef SEMANTIC_ANALYSIS
#define SEMANTIC_ANALYSIS

#include "../enums/error-type.hpp"
#include "../types/byte.hpp"

#include <list>
#include <map>
#include <vector>

#ifdef DEBUG_SEMANTIC_ANALYSIS
    #include <iostream>
#endif

class SemanticAnalysis {

        /**
         * \brief Non-owning pointer to the input list, consumed by run(true).
         */
        std::list<Byte> *bytes_in{};

        /**
         * \brief The list of Bytes after they have been analysed.
         */
        std::list<Byte> bytes_out;

        /**
         * \brief True if any errors were encountered during analysis.
         */
        bool found_error = false;

        /**
         * \brief Counter used to track variable names as they are declared.
         *
         * This counter is incremented each time a new variable is declared, and the
         * resulting name is used as part that variable's unique internal identifier.
         */
        int variable_counter = 0;

        /**
         * \brief Scope struct, containing variable declarations per scope.
         *
         * Declarations are added as the input is traversed, so later identifier
         * uses can be checked against the declarations already seen.
         */
        struct Scope {
            std::map<std::string, std::string> variables;
        };

        /**
         * \brief Scope stack to track variable declarations per scope.
         */
        std::vector<Scope> scopes;

        /**
         * \brief Modifiable-lvalue status for expression operands in the postfix byte stream.
         *
         * Values are pushed and consumed in the order of the parser's postfix byte
         * stream; true marks an identifier as a candidate assignment or update target.
         */
        std::vector<bool> expression_values;

        /**
         * \brief Label declarations.
         */
        std::map<std::string, std::string> labels;

    private:

        /**
         * \brief Remove the first input byte; the input must be nonempty.
         */
        void consume_byte() const {
#ifdef DEBUG_SEMANTIC_ANALYSIS
            std::cout << "Analysed : " << op_code_string.at(bytes_in->front().get_op()) << std::endl;
#endif
            this->bytes_in->pop_front();
        }

        /**
         * \brief Report an error byte to the output stream.
         *
         * Provided with a byte, this function creates a reasoned error byte with
         * the same position data, used for diagnostic printing, pushes it to the
         * output stream, and toggles the error flag to ensure it is printed.
         *
         * @param b The byte we are reporting an error for.
         * @param reason Why the byte is in error.
         */
        void report_error_byte(const Byte &b, const ErrorType reason) {
            auto error = Byte(OpCode::OP_ERROR, error_type_string(reason), reason);
            error.set_byte_position(b.get_line(), b.get_position(), b.get_length());
            this->bytes_out.push_back(error);
            this->found_error = true;
        }

        /**
         * \brief Report an error byte to the output stream, whilst replacing a placeholder label.
         *
         * Provided with a byte, this function creates a reasoned error byte carrying
         * the same label and position data, used for diagnostic printing, pushes it to
         * the output stream, and toggles the error flag to ensure it is printed.
         *
         * @param b The byte we are reporting an error for.
         * @param reason Why the byte is in error.
         * @param name The name to replace the label placeholder with.
         */
        void report_error_byte(const Byte &b, const ErrorType reason, const std::string &name) {
            auto error = Byte(OpCode::OP_ERROR, error_type_string(reason, name), reason);
            error.set_byte_position(b.get_line(), b.get_position(), b.get_length());
            this->bytes_out.push_back(error);
            this->found_error = true;
        }

        /**
         * \brief Track expression lvalues and validate assignment/update targets.
         *
         * The parser emits expressions in postfix order, so each value-producing
         * byte updates expression_values and each operator consumes its operand
         * status. Unary and binary results, assignments, updates, and conditional
         * expressions are rvalues; assignment and update operators report an error
         * when their target is not a modifiable lvalue. If and conditional markers
         * consume their conditions or branch values, and DISCARD and RETURN remove
         * the completed result.
         */
        void track_expression_value(const Byte& byte) {
            switch (byte.get_op()) {
                case OpCode::OP_CONSTANT:
                    this->expression_values.push_back(false);
                    break;
                case OpCode::OP_IDENTIFIER:
                    // Name resolution reports undeclared identifiers separately.
                    // Treating them as lvalues avoids an additional, misleading
                    // invalid-target error for the same identifier.
                    this->expression_values.push_back(true);
                    break;
                case OpCode::OP_NEGATE:
                case OpCode::OP_COMPLEMENT:
                case OpCode::OP_NOT:
                    if (!this->expression_values.empty()) {
                        this->expression_values.pop_back();
                    }
                    this->expression_values.push_back(false);
                    break;
                case OpCode::OP_PREFIX_INCREMENT:
                case OpCode::OP_PREFIX_DECREMENT:
                case OpCode::OP_POSTFIX_INCREMENT:
                case OpCode::OP_POSTFIX_DECREMENT: {
                    // An update consumes one candidate target and leaves an rvalue.
                    const bool operand_is_lvalue = !this->expression_values.empty() && this->expression_values.back();
                    if (!this->expression_values.empty()) {
                        this->expression_values.pop_back();
                    }
                    if (!operand_is_lvalue) {
                        // The diagnostic inherits the operator's source span so the error points
                        // to the assignment or increment/decrement operator that failed validation.
                        report_error_byte(byte, ErrorType::ET_OPERAND_IS_NOT_MODIFIABLE_LVALUE);
                    }
                    this->expression_values.push_back(false);
                    break;
                }
                case OpCode::OP_ASSIGN:
                case OpCode::OP_ADD_ASSIGN:
                case OpCode::OP_SUBTRACT_ASSIGN:
                case OpCode::OP_MULTIPLY_ASSIGN:
                case OpCode::OP_DIVIDE_ASSIGN:
                case OpCode::OP_MODULO_ASSIGN:
                case OpCode::OP_BW_AND_ASSIGN:
                case OpCode::OP_BW_OR_ASSIGN:
                case OpCode::OP_BW_XOR_ASSIGN:
                case OpCode::OP_BW_LEFT_SHIFT_ASSIGN:
                case OpCode::OP_BW_RIGHT_SHIFT_ASSIGN: {
                    // Assignment bytes follow both operands; the left operand is
                    // therefore the second value from the top of the stack.
                    const bool has_operands = this->expression_values.size() >= 2;
                    const bool target_is_lvalue = has_operands && this->expression_values[this->expression_values.size() - 2];
                    if (has_operands) {
                        this->expression_values.pop_back();
                        this->expression_values.pop_back();
                    }
                    if (!target_is_lvalue) {
                        report_error_byte(byte, ErrorType::ET_OPERAND_IS_NOT_MODIFIABLE_LVALUE);
                    }
                    this->expression_values.push_back(false);
                    break;
                }
                case OpCode::OP_ADD:
                case OpCode::OP_SUBTRACT:
                case OpCode::OP_MULTIPLY:
                case OpCode::OP_DIVIDE:
                case OpCode::OP_MODULO:
                case OpCode::OP_BW_AND:
                case OpCode::OP_BW_OR:
                case OpCode::OP_BW_XOR:
                case OpCode::OP_BW_LEFT_SHIFT:
                case OpCode::OP_BW_RIGHT_SHIFT:
                case OpCode::OP_LOGIC_AND:
                case OpCode::OP_LOGIC_OR:
                case OpCode::OP_EQUAL:
                case OpCode::OP_NOT_EQUAL:
                case OpCode::OP_LESS_THAN:
                case OpCode::OP_GREATER_THAN:
                case OpCode::OP_LESS_THAN_EQUAL:
                case OpCode::OP_GREATER_THAN_EQUAL:
                    // Binary operators consume both inputs and produce an rvalue.
                    if (this->expression_values.size() >= 2) {
                        this->expression_values.pop_back();
                        this->expression_values.pop_back();
                    }
                    this->expression_values.push_back(false);
                    break;
                case OpCode::OP_IF:
                case OpCode::OP_CONDITIONAL_BEGIN:
                case OpCode::OP_CONDITIONAL_ELSE:
                    // IF and CONDITIONAL_BEGIN consume their condition; ELSE
                    // consumes the completed true-branch value.
                    if (!this->expression_values.empty()) {
                        this->expression_values.pop_back();
                    }
                    break;
                case OpCode::OP_CONDITIONAL_END:
                    // Consume the false-branch value, then leave one rvalue for
                    // the completed conditional expression.
                    if (!this->expression_values.empty()) {
                        this->expression_values.pop_back();
                    }
                    this->expression_values.push_back(false);
                    break;
                case OpCode::OP_DISCARD:
                case OpCode::OP_RETURN:
                    // A statement boundary consumes the result, so the next
                    // statement starts with a clean expression stack.
                    if (!this->expression_values.empty()) {
                        this->expression_values.pop_back();
                    }
                    break;
                default:
                    // Declarations, function headers, logical begin markers, and
                    // diagnostic bytes do not represent expression values.
                    break;
            }
        }

        /**
         * \brief Check declaration order and modifiable targets while copying bytes.
         *
         * A declaration makes its name visible to subsequent identifier bytes.
         * Duplicate declarations and uses without a preceding declaration append
         * diagnostics, while traversal continues to report additional errors.
         * Each original byte is preserved in order and also passed through
         * expression-value tracking for assignment and update target validation.
         */
        void resolve_variables() {
            // For each byte
            while (!this->bytes_in->empty()) {
                // Capture the Byte and its name
                Byte b = this->bytes_in->front();
                std::string name = b.get_value();

                // For each byte in the input, check its type, and if there's anything we need to do
                switch (this->bytes_in->front().get_op()) {
                    case OpCode::OP_DECLARE: {
                        if (this->scopes.back().variables.find(name) != this->scopes.back().variables.end()) {
                            // If it already exists, error
                            this->report_error_byte(b, ErrorType::ET_VARIABLE_ALREADY_DECLARED, name);
                        } else {
                            // Generate a unique name
                            std::string unique_name = "var." + name + "." + std::to_string(this->variable_counter++);
                            // Add it to the map
                            this->scopes.back().variables.emplace(name, unique_name);
                            // And set the new name
                            b.set_value(unique_name);
                        }
                        break;
                    }
                    case OpCode::OP_IDENTIFIER: {
                        bool found = false;
                        // Check every scope for a variable with the given name
                        for (auto it = this->scopes.rbegin(); it != this->scopes.rend(); ++it) {
                            const auto variable = it->variables.find(name);
                            if (variable != it->variables.end()) {
                                b.set_value(variable->second);
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            this->report_error_byte(b, ErrorType::ET_VARIABLE_NOT_YET_DECLARED, name);
                        }
                        break;
                    }
                    case OpCode::OP_GOTO: {
                        // We don't check these here because they can be forward references;
                        // instead, we check them after the entire pass.
                        break;
                    }
                    case OpCode::OP_LABEL: {
                        if (this->labels.find(name) != this->labels.end()) {
                            // If it already exists, error
                            this->report_error_byte(b, ErrorType::ET_LABEL_ALREADY_DECLARED, name);
                        } else {
                            // Generate a unique name
                            std::string unique_name = "lbl." + name + "." + std::to_string(this->variable_counter++);
                            // Add it to the map
                            this->labels.emplace(name, unique_name);
                            // And set the new name
                            b.set_value(unique_name);
                        }
                        break;
                    }
                    case OpCode::OP_SCOPE_BEGIN: {
                        this->scopes.emplace_back();
                        break;
                    }
                    case OpCode::OP_SCOPE_END: {
                        this->scopes.pop_back();
                        break;
                    }
                    default: {
                        break;
                    }
                }

                // Track if the value we just evaluated was an lvalue, and
                // determine if an attempt to modify it was made.
                this->track_expression_value(b);

                // Make sure to consume the byte;
                consume_byte();
                // And add it to the output list.
                this->bytes_out.push_back(b);
            }
        }

        /**
         * \brief Resolve all forward references to labels.
         *
         * This must be called after all variables have been resolved.
         */
        void resolve_gotos() {
            // Track any missing labels
            std::vector<Byte> missing;

            for (Byte &b : this->bytes_out) {
                // Skip everything else
                if (b.get_op() != OpCode::OP_GOTO) continue;

                // If no label; add an entry to the list of missing labels.
                const auto label = this->labels.find(b.get_value());
                if (label == this->labels.end()) {
                    missing.push_back(b);
                } else {
                    b.set_value(label->second);
                }
            }

            // Log all of the missing labels
            for (const Byte &b : missing) {
                this->report_error_byte(b, ErrorType::ET_LABEL_NOT_DECLARED, b.get_value());
            }
        }

    public:

        /**
         * \brief Construct without an input list.
         *
         * The input pointer is null; run(true) must not be called until an input
         * list has been supplied through the other constructor.
         */
        SemanticAnalysis() = default; // Default

        /**
         * \brief Construct a semantic-analysis pass over a caller-owned byte list.
         *
         * \param bytes Non-null input list, which must outlive this object
         * and is consumed by run(true).
         */
        SemanticAnalysis(std::list<Byte> *bytes)
        : bytes_in{ bytes } {}

        /**
         * \brief Return whether errors were found during analysis.
         *
         * @return true if errors were found, false otherwise
         */
        bool found_errors() const {
            return this->found_error;
        }

        /**
         * \brief Return a copy of the bytes produced by analysis.
         *
         * @return the original bytes in order, interleaved with any diagnostics
         */
        std::list<Byte> get_analysed_bytes() {
            return this->bytes_out;
        }

        /**
         * \brief Run the analysis on the supplied input list.
         *
         * @param variable_resolution Whether to run variable and lvalue validation.
         *
         * When enabled, consumes the caller-owned input list and stores the
         * original bytes and any generated diagnostic bytes internally. When
         * disabled, this pass does not process the input.
         */
        void run(bool variable_resolution = false) {
            if (variable_resolution) {
                resolve_variables();
                resolve_gotos();
            } // else ... the others
        }

};

#endif // SEMANTIC_ANALYSIS
