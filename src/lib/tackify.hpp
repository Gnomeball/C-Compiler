/**
 * \file tackify.hpp
 * \author Gnomeball
 * \brief Lower postfix bytecode into Tacky operations.
 * \version 0.1
 * \date 2025-08-09
 */

#ifndef TACKIFY
#define TACKIFY

#include <list>
#include <string>
#include <vector>

#include "../enums/error-type.hpp"
#include "../types/byte.hpp"
#include "../types/error.hpp"
#include "../types/tacky.hpp"

#ifdef DEBUG_TACKY
    #include <iostream>
#endif

/**
 * \brief Lower a caller-owned Byte list into a flat Tacky list.
 *
 * Postfix expression values are tracked on an operand stack; logical begin
 * markers open nested contexts for short-circuit control flow. See
 * grammar/tacky.md for the resulting operand conventions.
 */
class Tackify {

        // Internally used structures

        /**
         * \brief Struct defining the outline of an operand.
         *
         * Operands contain both a value and a type.
         */
        struct Operand {
            std::string value; //!< The value of the operand
            VariableType type; //!< The type of this operand
        };

        /**
         * \brief Struct defining the context for an if statement.
         */
        struct IfContext {
            std::string end_label; //!< The label to jump to after evaluating the condition
        };

        /**
         * \brief Struct defining the context for a conditional expression.
         */
        struct ConditionalContext {
            std::string false_label; //!< The label to jump to if the condition is false
            std::string end_label;   //!< The label to jump to after evaluating the condition
            std::string result;      //!< Temporary receiving the normalised result
            std::size_t depth;       //!< Operand stack size after evaluating the condition
        };

        /**
         * \brief State retained while lowering the right side of a logical expression.
         *
         * The saved depth is the operand stack size after removing the left side;
         * exactly one right-side value must remain above it at the closing operator.
         */
        struct LogicalContext {
            OpCode begin_op;         //!< Begin marker used to match the closing operator
            std::string result;      //!< Temporary receiving the normalised result
            std::string short_label; //!< Target when either operand short-circuits
            std::string end_label;   //!< Target after assigning the non-short-circuit result
            std::size_t depth;       //!< Operand stack size before the right side
        };

        // Class variables

        /**
         * \brief Non-owning input pointer; successfully processed Bytes are consumed.
         */
        std::list<Byte> *bytes{};

        /**
         * \brief A list of Tacky built by this Tackifier
         */
        std::list<Tacky> tacky;

        /**
         * \brief Counter for generated tmp.N names, including logical results.
         */
        int value_counter = 0;

        /**
         * \brief A counter tracking the number of logical context jumps in the Tacky.
         */
        int label_counter = 0;

        /**
        * \brief Stack of expression values awaiting their postfix operators.
        */
        std::vector<Operand> operands;

        /**
         * \brief Stack of if statement contexts.
         */
        std::vector<IfContext> if_contexts;

        /**
         * \brief Stack of conditional statement contexts.
         */
        std::vector<ConditionalContext> conditional_contexts;

        /**
         * \brief Stack of active logical contexts, innermost last.
         */
        std::vector<LogicalContext> logical_contexts;

        /**
         * \brief Set to true upon finding an error.
         */
        bool found_error = false;

        /**
         * \brief A list of any Errors found
         */
        std::list<Error> errors;

    private:

        /**
         * \brief Consume the front Byte if its opcode matches.
         *
         * \param expected The expected OpCode
         * \param reason Diagnostic reason used if the Byte does not match.
         *
         * A null or empty input, or a mismatch, appends TACKY_ERROR and sets
         * found_error without consuming a Byte.
         */
        void consume_byte(const OpCode expected, const ErrorType reason = ErrorType::ET_TACKY_BYTE_MISMATCH) {
            if (!bytes || bytes->empty() || bytes->front().get_op() != expected) {
                error(reason);
            } else {
                // consume the byte
                this->bytes->pop_front();
            }
        }

        /**
         * \brief Adds a Tacky to the list of found Tacky
         *
         * This function also facilitates debug output for the Tackifier
         *
         * \param tacky The Tacky
         */
        void add_tacky(const Tacky& tacky) {
#ifdef DEBUG_TACKY
            std::cout << "Found : " << tacky_op_string.at(tacky.get_op()) << std::endl;
#endif
            this->tacky.push_back(tacky);
        }

        /**
         * \brief Append a TACKY_ERROR and set the error flag.
         *
         * @param reason The diagnostic reason to add.
         */
        void error(const ErrorType reason) {
            const std::string message = error_type_string(reason);
            auto temp = Byte(OpCode::OP_ERROR, message, reason);
            // If we have an input byte, set the position of the error
            if (this->bytes && !this->bytes->empty()) {
                const Byte b = this->bytes->front();
                temp.set_byte_position(b.get_line(), b.get_position(), b.get_length());
            }
            // And push it back
            this->errors.emplace_back(temp);
            // Then also add the tacky error too
            add_tacky(Tacky(TackyOp::TACKY_ERROR, "empty", VariableType::IMM, message, VariableType::IMM));
            this->found_error = true;
        }

        /**
         * \brief Push the constant as a $-prefixed immediate and consume its Byte.
         *
         * No Tacky instruction is emitted; the value is used by a later operator.
         */
        void tacky_constant() {
            // todo: adding the $ here is such a bodge ..
            this->operands.push_back({"$" + this->bytes->front().get_value(), VariableType::IMM});
            consume_byte(OpCode::OP_CONSTANT);
        }

        /**
         * \brief Lower a unary operator using the top operand and a new temporary.
         *
         * Emits the operation, pushes its temporary result and consumes the Byte.
         * A missing operand records an error without consuming it. An unsupported
         * opcode records an error after removing the operand, then still pushes the
         * temporary and consumes the Byte.
         */
        void tacky_unary() {
            if (this->operands.empty()) {
                error(ErrorType::ET_TACKY_UNARY_OPERAND_REQUIRED);
                return;
            }
            const OpCode op = this->bytes->front().get_op();
            const Operand operand = this->operands.back();
            this->operands.pop_back();
            const std::string dest = "tmp." + std::to_string(this->value_counter++);

            switch (op) {
                case OpCode::OP_COMPLEMENT:
                    add_tacky(Tacky(TackyOp::TACKY_COMPLEMENT,operand.value, operand.type, dest, VariableType::TMP));
                    break;
                case OpCode::OP_NEGATE:
                    add_tacky(Tacky(TackyOp::TACKY_NEGATE,operand.value, operand.type, dest, VariableType::TMP));
                    break;
                case OpCode::OP_NOT:
                    add_tacky(Tacky(TackyOp::TACKY_NOT,operand.value, operand.type, dest, VariableType::TMP));
                    break;
                default:
                    error(ErrorType::ET_TACKY_UNKNOWN_UNARY_OPERATOR);
                    return;
            }
            this->operands.push_back({dest, VariableType::TMP});
            consume_byte(op);
        }

        void tacky_update(OpCode op) {
            if (this->operands.empty()) {
                error(ErrorType::ET_TACKY_UNARY_OPERAND_REQUIRED);
                return;
            }
            switch (op) {
                case OpCode::OP_PREFIX_DECREMENT:
                case OpCode::OP_PREFIX_INCREMENT: {
                    // Pop variable
                    const Operand variable = this->operands.back();
                    this->operands.pop_back();

                    const std::string new_value = "tmp." + std::to_string(this->value_counter++);

                    add_tacky(Tacky(tacky_op_for(op),
                        variable.value, variable.type,
                        "$1", VariableType::IMM,
                        new_value, VariableType::TMP));

                    add_tacky(Tacky(TackyOp::TACKY_COPY,
                        new_value, VariableType::TMP,
                        variable.value, variable.type));

                    // Push back the result of the expression
                    this->operands.push_back({new_value, VariableType::TMP});

                    break;
                }
                case OpCode::OP_POSTFIX_DECREMENT:
                case OpCode::OP_POSTFIX_INCREMENT: {
                    // Pop variable
                    const Operand variable = this->operands.back();
                    this->operands.pop_back();

                    const std::string old_value = "tmp." + std::to_string(this->value_counter++);
                    const std::string new_value = "tmp." + std::to_string(this->value_counter++);

                    add_tacky(Tacky(TackyOp::TACKY_COPY,
                    variable.value, variable.type,
                    old_value, VariableType::TMP));

                    add_tacky(Tacky(tacky_op_for(op),
                    variable.value, variable.type,
                    "$1", VariableType::IMM,
                    new_value, VariableType::TMP));

                    add_tacky(Tacky(TackyOp::TACKY_COPY,
                    new_value, VariableType::TMP,
                    variable.value, variable.type));

                    // Push back the result of the expression
                    this->operands.push_back({old_value, VariableType::TMP});

                    break;
                }
                default:
                    error(ErrorType::ET_TACKY_UNEXPECTED_UPDATE_OPERATOR);
                    return;
            }
            // Consume the byte
            consume_byte(op);
        }

        /**
         * \brief Lower a binary operator from the top two operand stack values.
         *
         * Pops right then left, emits the operation into a new temporary, pushes
         * that result and consumes the Byte. Missing operands or an unsupported
         * opcode record an error without consuming the Byte or changing the stack.
         */
        void tacky_binary() {
            if (this->operands.size() < 2) {
                error(ErrorType::ET_TACKY_BINARY_OPERANDS_REQUIRED);
                return;
            }
            const OpCode op = this->bytes->front().get_op();
            TackyOp tacky_op;
            switch (op) {
                case OpCode::OP_ADD:                tacky_op = TackyOp::TACKY_ADD; break;
                case OpCode::OP_SUBTRACT:           tacky_op = TackyOp::TACKY_SUBTRACT; break;
                case OpCode::OP_MULTIPLY:           tacky_op = TackyOp::TACKY_MULTIPLY; break;
                case OpCode::OP_DIVIDE:             tacky_op = TackyOp::TACKY_DIVIDE; break;
                case OpCode::OP_MODULO:             tacky_op = TackyOp::TACKY_MODULO; break;
                case OpCode::OP_BW_AND:             tacky_op = TackyOp::TACKY_BW_AND; break;
                case OpCode::OP_BW_OR:              tacky_op = TackyOp::TACKY_BW_OR; break;
                case OpCode::OP_BW_XOR:             tacky_op = TackyOp::TACKY_BW_XOR; break;
                case OpCode::OP_BW_LEFT_SHIFT:      tacky_op = TackyOp::TACKY_BW_LEFT_SHIFT; break;
                case OpCode::OP_BW_RIGHT_SHIFT:     tacky_op = TackyOp::TACKY_BW_RIGHT_SHIFT; break;
                case OpCode::OP_EQUAL:              tacky_op = TackyOp::TACKY_EQUAL; break;
                case OpCode::OP_NOT_EQUAL:          tacky_op = TackyOp::TACKY_NOT_EQUAL; break;
                case OpCode::OP_LESS_THAN:          tacky_op = TackyOp::TACKY_LESS_THAN; break;
                case OpCode::OP_GREATER_THAN:       tacky_op = TackyOp::TACKY_GREATER_THAN; break;
                case OpCode::OP_LESS_THAN_EQUAL:    tacky_op = TackyOp::TACKY_LESS_THAN_EQUAL; break;
                case OpCode::OP_GREATER_THAN_EQUAL: tacky_op = TackyOp::TACKY_GREATER_THAN_EQUAL; break;
                default: error(ErrorType::ET_TACKY_UNEXPECTED_BINARY_OPERATOR); return;
            }
            const Operand right = this->operands.back();
            this->operands.pop_back();
            const Operand left = this->operands.back();
            this->operands.pop_back();
            const std::string dest = "tmp." + std::to_string(this->value_counter++);
            add_tacky(Tacky(tacky_op, left.value, left.type, right.value, right.type, dest, VariableType::TMP));
            this->operands.push_back({dest, VariableType::TMP});
            consume_byte(op);
        }

        /**
         * \brief Handle a declaration byte
         */
        void tacky_declare() {
            // Just consume it
            consume_byte(OpCode::OP_DECLARE);
        }

        /**
         * \brief Handle a discard byte
         */
        void tacky_discard() {
            if (this->operands.empty()) {
                error(ErrorType::ET_TACKY_DISCARD_OPERAND_REQUIRED);
                return;
            }
            // Pop the result
            this->operands.pop_back();
            // And consume it
            consume_byte(OpCode::OP_DISCARD);
        }

        TackyOp tacky_op_for(OpCode op) {
            switch (op) {
                case OpCode::OP_PREFIX_DECREMENT:       return TackyOp::TACKY_SUBTRACT;
                case OpCode::OP_PREFIX_INCREMENT:       return TackyOp::TACKY_ADD;
                case OpCode::OP_POSTFIX_DECREMENT:      return TackyOp::TACKY_SUBTRACT;
                case OpCode::OP_POSTFIX_INCREMENT:      return TackyOp::TACKY_ADD;

                case OpCode::OP_ADD_ASSIGN:             return TackyOp::TACKY_ADD;
                case OpCode::OP_SUBTRACT_ASSIGN:        return TackyOp::TACKY_SUBTRACT;
                case OpCode::OP_MULTIPLY_ASSIGN:        return TackyOp::TACKY_MULTIPLY;
                case OpCode::OP_DIVIDE_ASSIGN:          return TackyOp::TACKY_DIVIDE;
                case OpCode::OP_MODULO_ASSIGN:          return TackyOp::TACKY_MODULO;

                case OpCode::OP_BW_AND_ASSIGN:          return TackyOp::TACKY_BW_AND;
                case OpCode::OP_BW_OR_ASSIGN:           return TackyOp::TACKY_BW_OR;
                case OpCode::OP_BW_XOR_ASSIGN:          return TackyOp::TACKY_BW_XOR;
                case OpCode::OP_BW_LEFT_SHIFT_ASSIGN:   return TackyOp::TACKY_BW_LEFT_SHIFT;
                case OpCode::OP_BW_RIGHT_SHIFT_ASSIGN:  return TackyOp::TACKY_BW_RIGHT_SHIFT;

                default: return TackyOp::TACKY_ERROR;
            }
        }

        /**
         * \brief Handle an assignment byte
         *
         * For this we need to pop both the right and left operands, and then
         * push back the result of the expression as a temporary value.
         */
        void tacky_assign(OpCode op) {
            if (this->operands.size() < 2) {
                error(ErrorType::ET_TACKY_ASSIGNMENT_OPERANDS_REQUIRED);
                return;
            }
            // Pop right
            const Operand right = this->operands.back();
            this->operands.pop_back();
            // Pop target
            const Operand target = this->operands.back();
            this->operands.pop_back();
            // If this is a simple assign, we only need to copy the right operand to the target
            if (op == OpCode::OP_ASSIGN) {
                const std::string result = "tmp." + std::to_string(this->value_counter++);
                add_tacky(Tacky(TackyOp::TACKY_COPY, right.value, right.type, target.value, target.type));
                add_tacky(Tacky(TackyOp::TACKY_COPY, target.value, target.type, result, VariableType::TMP));
                // Push back the result of the expression
                this->operands.push_back({result, VariableType::TMP});
            } else {
                // Otherwise, we need to do the operation first
                const TackyOp tacky_op = tacky_op_for(op);
                if (tacky_op == TackyOp::TACKY_ERROR) {
                    error(ErrorType::ET_TACKY_INVALID_ASSIGNMENT_OPERATOR);
                    return;
                }
                // Implicit otherwise
                const std::string result = "tmp." + std::to_string(this->value_counter++);
                add_tacky(Tacky(tacky_op, target.value, target.type, right.value, right.type,result, VariableType::TMP));
                add_tacky(Tacky(TackyOp::TACKY_COPY, result, VariableType::TMP, target.value, target.type));
                // Push back the result of the expression
                this->operands.push_back({result, VariableType::TMP});
            }
            // And consume the opcode
            consume_byte(op);
        }

        /**
         * \brief Handle an identifier byte
         */
        void tacky_identifier() {
            // Push back the identifier as a temporary value
            this->operands.push_back({this->bytes->front().get_value(), VariableType::TMP});
            // And consume it
            consume_byte(OpCode::OP_IDENTIFIER);
        }

        /**
         * \brief Open a short-circuit context after evaluating the left operand.
         *
         * Pops the left operand, allocates a result temporary and labels, saves
         * the remaining stack depth, and emits a jump to the short label if the
         * left side is zero for AND or nonzero for OR. Contexts nest on a stack.
         * A missing left operand records an error without consuming the marker.
         *
         * \param op OP_AND_BEGIN or OP_OR_BEGIN.
         * \param short_label Prefix for the short-circuit label.
         */
        void tacky_jump_begin(OpCode op, const std::string& short_label) {
            if (this->operands.empty()) {
                error(op == OpCode::OP_AND_BEGIN
                    ? ErrorType::ET_TACKY_LOGIC_AND_LEFT_OPERAND_REQUIRED
                    : ErrorType::ET_TACKY_LOGIC_OR_LEFT_OPERAND_REQUIRED);
                return;
            }

            // Pop left
            const Operand left = this->operands.back();
            this->operands.pop_back();

            // Create context for this jump
            const int label_id = this->label_counter++;
            const LogicalContext context { op,
                "tmp." + std::to_string(this->value_counter++),
                short_label + std::to_string(label_id),
                "end." + std::to_string(label_id),
                this->operands.size()
            };

            // Add the Tacky
            add_tacky(Tacky(op == OpCode::OP_AND_BEGIN ? TackyOp::TACKY_JUMP_IF_ZERO : TackyOp::TACKY_JUMP_IF_NOT_ZERO,
                left.value, left.type, context.short_label, VariableType::LABEL));

            // Store the context
            this->logical_contexts.push_back(context);

            // And consume the byte
            consume_byte(op);
        }

        /**
         * \brief Complete the innermost short-circuit context.
         *
         * Requires a matching begin marker and exactly one right operand above
         * its saved depth. Emits a conditional jump on that operand, copies 0 or
         * 1 into the result along both paths, and pushes the result temporary.
         * A mismatch or invalid depth records an error without consuming the Byte.
         *
         * \param op OP_LOGIC_AND or OP_LOGIC_OR.
         */
        void tacky_jump(OpCode op) {
            if (this->logical_contexts.empty() ||
                this->logical_contexts.back().begin_op != (op == OpCode::OP_LOGIC_AND ? OpCode::OP_AND_BEGIN : OpCode::OP_OR_BEGIN)) {
                error(op == OpCode::OP_LOGIC_AND
                    ? ErrorType::ET_TACKY_LOGIC_AND_BEGIN_NOT_FOUND
                    : ErrorType::ET_TACKY_LOGIC_OR_BEGIN_NOT_FOUND);
                return;
            }

            // Grab the context
            const LogicalContext context = this->logical_contexts.back();
            if (this->operands.size() != context.depth + 1) {
                error(op == OpCode::OP_LOGIC_AND
                    ? ErrorType::ET_TACKY_LOGIC_AND_RIGHT_OPERAND_REQUIRED
                    : ErrorType::ET_TACKY_LOGIC_OR_RIGHT_OPERAND_REQUIRED);
                return;
            }

            const Operand right = this->operands.back();
            this->operands.pop_back();
            this->logical_contexts.pop_back();

            // Add the Tacky
            add_tacky(Tacky(op == OpCode::OP_LOGIC_AND ? TackyOp::TACKY_JUMP_IF_ZERO : TackyOp::TACKY_JUMP_IF_NOT_ZERO,
                right.value, right.type,context.short_label, VariableType::LABEL));
            add_tacky(Tacky(TackyOp::TACKY_COPY,op == OpCode::OP_LOGIC_AND ? "$1" : "$0", VariableType::IMM,context.result, VariableType::TMP));
            add_tacky(Tacky(TackyOp::TACKY_JUMP,context.end_label, VariableType::LABEL));
            add_tacky(Tacky(TackyOp::TACKY_LABEL,context.short_label, VariableType::LABEL));
            add_tacky(Tacky(TackyOp::TACKY_COPY,op == OpCode::OP_LOGIC_AND ? "$0" : "$1", VariableType::IMM,context.result, VariableType::TMP));
            add_tacky(Tacky(TackyOp::TACKY_LABEL,context.end_label, VariableType::LABEL));

            // Push back the result
            this->operands.push_back({context.result, VariableType::TMP});

            // And consume the byte
            consume_byte(op);

        }

        /**
         * \brief Lowers an OP_IF marker to a conditional jump.
         *
         * Pops the condition, emits a jump to a generated end label when it is
         * zero, and saves that label for the matching OP_IF_END. A missing
         * condition records an error without consuming the marker.
         */
        void tacky_if() {
            if (this->operands.empty()) {
                error(ErrorType::ET_TACKY_IF_CONDITION_REQUIRED);
                return;
            }

            // Pop the condition
            const Operand condition = this->operands.back();
            this->operands.pop_back();

            // Create and push the context
            IfContext context {"if.end." + std::to_string(this->label_counter++)};
            add_tacky(Tacky(TackyOp::TACKY_JUMP_IF_ZERO,
                condition.value, condition.type,
                context.end_label, VariableType::LABEL));
            this->if_contexts.push_back(context);

            // And consume the byte
            consume_byte(OpCode::OP_IF);
        }

        /**
         * \brief Lowers an OP_IF_ELSE marker and switches to the else branch.
         *
         * Emits a jump over the else branch, places the label used by the
         * condition's false path, and updates the innermost if context with the
         * new end label. A missing context records an error without consuming
         * the marker.
         */
        void tacky_if_else() {
            if (this->if_contexts.empty()) {
                error(ErrorType::ET_TACKY_IF_BEGIN_NOT_FOUND);
                return;
            }

            // Grab the context
            IfContext& context = this->if_contexts.back();

            // Generate the end label and add the jump
            const std::string end_label = "if.end." + std::to_string(this->label_counter++);
            add_tacky(Tacky(TackyOp::TACKY_JUMP, end_label, VariableType::LABEL));

            // Add the label and update the context
            add_tacky(Tacky(TackyOp::TACKY_LABEL, context.end_label, VariableType::LABEL));
            context.end_label = end_label;

            // And consume the byte
            consume_byte(OpCode::OP_IF_ELSE);
        }

        /**
         * \brief Closes the innermost if context at OP_IF_END.
         *
         * Emits the context's end label and consumes the marker. If there is no
         * matching if context, records an error and leaves the marker unconsumed.
         */
        void tacky_if_end() {
            if (this->if_contexts.empty()) {
                error(ErrorType::ET_TACKY_IF_BEGIN_NOT_FOUND);
                return;
            }

            // Grab the context
            const IfContext context = this->if_contexts.back();
            this->if_contexts.pop_back();

            // Add the label
            add_tacky(Tacky(TackyOp::TACKY_LABEL, context.end_label, VariableType::LABEL));

            // And consume the byte
            consume_byte(OpCode::OP_IF_END);
        }

        /**
         * \brief Begins lowering a conditional expression.
         *
         * Pops its condition, creates false and end labels plus a shared result
         * temporary, and records the remaining operand-stack depth. Emits a
         * jump to the false branch when the condition is zero. A missing
         * condition records an error without consuming the marker.
         */
        void tacky_conditional_begin() {
            if (this->operands.empty()) {
                error(ErrorType::ET_TACKY_CONDITIONAL_CONDITION_REQUIRED);
                return;
            }

            // Pop the condition
            const Operand condition = this->operands.back();
            this->operands.pop_back();

            // Create and push the context
            const int label_id = this->label_counter++;
            ConditionalContext context {
                "cond.false." + std::to_string(label_id),
                "cond.end." + std::to_string(label_id),
                "tmp." + std::to_string(this->value_counter++),
                this->operands.size()
            };
            // In C, 0 = False, so we jump if zero
            add_tacky(Tacky(TackyOp::TACKY_JUMP_IF_ZERO,
                condition.value, condition.type,
                context.false_label, VariableType::LABEL));
            this->conditional_contexts.push_back(context);

            // And consume the byte
            consume_byte(OpCode::OP_CONDITIONAL_BEGIN);
        }

        /**
         * \brief Lowers the separator between the true and false branches.
         *
         * Requires exactly one true-branch value above the saved stack depth,
         * copies it to the conditional's result temporary, jumps over the false
         * branch, and emits the false-branch label. Missing context or an invalid
         * stack depth records an error without consuming the marker.
         */
        void tacky_conditional_else() {
            if (this->conditional_contexts.empty()) {
                error(ErrorType::ET_TACKY_CONDITIONAL_BEGIN_NOT_FOUND);
                return;
            }

            // Grab the context
            const ConditionalContext& context = this->conditional_contexts.back();
            if (this->operands.size() != context.depth + 1) {
                error(ErrorType::ET_TACKY_CONDITIONAL_BRANCH_OPERAND_REQUIRED);
                return;
            }

            // Grab the value
            const Operand value = this->operands.back();
            this->operands.pop_back();

            // Copy the value to result, emit a jump to the end byte, and the false label
            add_tacky(Tacky(TackyOp::TACKY_COPY,
                value.value, value.type,
                context.result, VariableType::TMP));
            // Jump over the other branch
            add_tacky(Tacky(TackyOp::TACKY_JUMP, context.end_label, VariableType::LABEL));
            add_tacky(Tacky(TackyOp::TACKY_LABEL, context.false_label, VariableType::LABEL));

            // And consume the byte
            consume_byte(OpCode::OP_CONDITIONAL_ELSE);
        }

        /**
         * \brief Completes a conditional expression and leaves its value on the stack.
         *
         * Requires exactly one false-branch value above the saved stack depth,
         * copies it to the shared result temporary, emits the end label, and
         * pushes that temporary as the expression result. It then removes the
         * conditional context and consumes the marker. Missing context or an
         * invalid stack depth records an error without consuming the marker.
         */
        void tacky_conditional_end() {
            if (this->conditional_contexts.empty()) {
                error(ErrorType::ET_TACKY_CONDITIONAL_BEGIN_NOT_FOUND);
                return;
            }

            // Grab the context
            const ConditionalContext context = this->conditional_contexts.back();
            if (this->operands.size() != context.depth + 1) {
                error(ErrorType::ET_TACKY_CONDITIONAL_BRANCH_OPERAND_REQUIRED);
                return;
            }

            // Grab the value
            const Operand value = this->operands.back();
            this->operands.pop_back();

            // Copy the value to result, emit the end label
            add_tacky(Tacky(TackyOp::TACKY_COPY,
                value.value, value.type,
                context.result, VariableType::TMP));
            add_tacky(Tacky(TackyOp::TACKY_LABEL, context.end_label, VariableType::LABEL));

            // Push back the result, and pop the context
            this->operands.push_back({context.result, VariableType::TMP});
            this->conditional_contexts.pop_back();

            // And consume the byte
            consume_byte(OpCode::OP_CONDITIONAL_END);
        }

        /**
         * \brief Emit a return from the sole operand and consume the Byte.
         *
         * If the stack does not contain exactly one operand, records an error
         * without consuming the Byte.
         */
        void tacky_return() {
            if (this->operands.size() != 1) {
                error(ErrorType::ET_TACKY_RETURN_OPERAND_COUNT);
                return;
            }
            const Operand operand = this->operands.back();
            this->operands.pop_back();
            // Return the value
            add_tacky(Tacky(TackyOp::TACKY_RETURN, operand.value, operand.type, "", VariableType::IMM));
            consume_byte(OpCode::OP_RETURN);
        }

        /**
         * \brief Emit a function record using the front Byte's name and consume it.
         */
        void tacky_function() {
            // Get src value of tacky as function name
            const std::string value = this->bytes->front().get_value();
            add_tacky(Tacky(TackyOp::TACKY_FUNCTION, value, VariableType::IMM));
            consume_byte(OpCode::OP_FUNCTION);
        }

        /**
         * \brief Lower one function and its postfix expression through return.
         *
         * Requires a function Byte first, then dispatches expression Bytes until
         * a return or error. Missing return, unsupported Bytes and Bytes after a
         * return are errors; output can be partial and input can remain unconsumed.
         */
        void tacky_program() {
            if (!this->bytes || this->bytes->empty() || this->bytes->front().get_op() != OpCode::OP_FUNCTION) {
                error(ErrorType::ET_TACKY_EXPECTED_FUNCTION);
                return;
            }
            while (!this->bytes->empty() && !this->found_error) {
                switch (const OpCode op = this->bytes->front().get_op()) {
                    // Unary

                    case OpCode::OP_COMPLEMENT:
                    case OpCode::OP_NEGATE:
                    case OpCode::OP_NOT: tacky_unary(); break;

                    // Decrement and Increment

                    case OpCode::OP_PREFIX_DECREMENT:
                    case OpCode::OP_PREFIX_INCREMENT:
                    case OpCode::OP_POSTFIX_DECREMENT:
                    case OpCode::OP_POSTFIX_INCREMENT: tacky_update(op); break;

                    // Binary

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

                    case OpCode::OP_EQUAL:
                    case OpCode::OP_NOT_EQUAL:
                    case OpCode::OP_LESS_THAN:
                    case OpCode::OP_GREATER_THAN:
                    case OpCode::OP_LESS_THAN_EQUAL:
                    case OpCode::OP_GREATER_THAN_EQUAL: tacky_binary(); break;

                    // Declaration and Discard

                    case OpCode::OP_DECLARE: tacky_declare(); break;
                    case OpCode::OP_DISCARD: tacky_discard(); break;

                    // Assignments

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
                    case OpCode::OP_BW_RIGHT_SHIFT_ASSIGN: tacky_assign(op); break;

                    case OpCode::OP_IDENTIFIER: tacky_identifier(); break;
                    case OpCode::OP_CONSTANT: tacky_constant(); break;

                    case OpCode::OP_RETURN: tacky_return(); break;

                    case OpCode::OP_FUNCTION: tacky_function(); break;

                    // Jumps
                    case OpCode::OP_LOGIC_AND: tacky_jump(OpCode::OP_LOGIC_AND); break;
                    case OpCode::OP_LOGIC_OR: tacky_jump(OpCode::OP_LOGIC_OR); break;
                    case OpCode::OP_AND_BEGIN: tacky_jump_begin(OpCode::OP_AND_BEGIN, "false."); break;
                    case OpCode::OP_OR_BEGIN: tacky_jump_begin(OpCode::OP_OR_BEGIN, "true."); break;

                    // Conditionals
                    case OpCode::OP_IF: tacky_if(); break;
                    case OpCode::OP_IF_ELSE: tacky_if_else(); break;
                    case OpCode::OP_IF_END: tacky_if_end(); break;

                    case OpCode::OP_CONDITIONAL_BEGIN: tacky_conditional_begin(); break;
                    case OpCode::OP_CONDITIONAL_ELSE: tacky_conditional_else(); break;
                    case OpCode::OP_CONDITIONAL_END: tacky_conditional_end(); break;

                    // Everyone's favourite keyword
                    case OpCode::OP_GOTO: {
                        const std::string label = this->bytes->front().get_value();
                        add_tacky(Tacky(TackyOp::TACKY_JUMP, label, VariableType::LABEL));
                        consume_byte(op);
                        break;
                    }

                    // Labels
                    case OpCode::OP_LABEL: {
                        const std::string label = this->bytes->front().get_value();
                        add_tacky(Tacky(TackyOp::TACKY_LABEL, label, VariableType::LABEL));
                        consume_byte(op);
                        break;
                    }

                    // Scopes
                    case OpCode::OP_SCOPE_BEGIN:
                    case OpCode::OP_SCOPE_END:
                        // Nuffin' to do!
                        consume_byte(op);
                        break;

                    default: error(ErrorType::ET_TACKY_UNEXPECTED_BYTE); break;
                }
            }
            if (!this->found_error) {
                // Missing return in a main function is ok, we simply return 0
                add_tacky(Tacky(TackyOp::TACKY_RETURN, "$0", VariableType::IMM));
            }
        }

    public:

        /**
         * \brief Construct without an input list; run() will report an error.
         */
        Tackify() = default; // Default

        /**
         * \brief Construct a tackifier over a caller-owned Byte list.
         *
         * \param bytes Input list, which must outlive the tackifier and is consumed
         * from the front during processing; null input is reported as an error.
         */
        explicit Tackify(std::list<Byte> *bytes)
        : bytes{ bytes } {}

        /**
         * \brief Used to check if an error was found.
         *
         * \return True if tackification recorded an error, otherwise false.
         */
        bool had_error() const {
            return this->found_error;
        }

        /**
         * \brief Get the list of Errors
         *
         * \return The list of Errors, if any were found
         */
        std::list<Error> get_errors() {
            return this->errors;
        }

        /**
         * \brief Lower the input and return the generated Tacky list.
         *
         * Consumes successfully processed Bytes from the caller's list. Errors
         * set had_error() and append a TACKY_ERROR; output may be partial and
         * input may remain. State is not reset; use a fresh tackifier per pass.
         *
         * \return A copy of the generated Tacky list.
         */
        std::list<Tacky> run() {

#ifdef DEBUG_TACKY
            std::cout << std::endl;
            std::cout << " === Beginning Tackify === " << std::endl;
            std::cout << std::endl;
#endif

            tacky_program();

#ifdef DEBUG_TACKY
            std::cout << std::endl;
            std::cout << " === Finishing Tackify === " << std::endl;
            std::cout << std::endl;
#endif

            return this->tacky;
        }
};

#endif // TACKIFY
