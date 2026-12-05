/**
 * \file parser.hpp
 * \author Gnomeball
 * \brief Parse tokens into bytecode for the tackification stage.
 * \version 0.1
 * \date 2024-10-24
 */

#ifndef PARSER
#define PARSER

#include <cstdint>
#include <iterator>
#include <list>
#include <string>

#include "../enums/error-type.hpp"
#include "../types/byte.hpp"
#include "../types/error.hpp"
#include "../types/token.hpp"

#ifdef DEBUG_PARSER
    #include <iostream>
#endif

/**
 * \brief Parse a caller-owned token list into a flat Byte stream.
 *
 * Parses one function containing a return expression. Expression operators
 * are emitted in postfix order, with markers for short-circuiting. See
 * grammar/byte.md for the bytecode representation.
 */
class Parser {

        /**
         * \brief Non-owning pointer to the input list, consumed by run().
         */
        std::list<Token> *tokens{};

        /**
         * \brief A list of Bytes built by this Parser
         */
        std::list<Byte> bytes;

        /**
         * \brief Set to true upon finding an error
         */
        bool found_error = false;

        /**
         * \brief A list of any Errors found
         */
         std::list<Error> errors;

    private:
        /**
         * \brief Convert an unsigned literal constant to a signed decimal string.
         *
         * Selects hexadecimal for a 0x or 0X prefix, octal for a leading zero
         * on a multi-character constant, and decimal otherwise. The magnitude
         * must fit in 2147483647, or 2147483648 when negative is true. Invalid
         * digits and overflow fail; callers supply a tokenised literal constant.
         *
         * \param constant The literal constant without a sign.
         * \param negative Whether to negate the magnitude.
         * \param value Receives the decimal string on success; unchanged on failure.
         *
         * \return True on successful conversion, false on invalid digits or overflow.
         */
        static bool convert_integer_literal(const std::string& constant, const bool negative, std::string& value) {
            // Offset used to track if this constant has any kind of prefix
            size_t offset = 0;

            // Base used to track the base of the constant
            int base = 10;

            // Capture the actual base, and potentially update the offset
            if (constant.length() > 1 && constant[0] == '0' &&
                (constant[1] == 'x' || constant[1] == 'X')) {
                // Hexadecimal
                base = 16;
                offset = 2;
            } else if (constant.length() > 1 && constant[0] == '0') {
                // Octal
                base = 8;
            }

            // If the constant is negative, we need to handle the special case of -2147483648
            const std::uint64_t maximum = negative ? 2147483648ULL : 2147483647ULL;

            // Otherwise, we can just capture it as normal
            std::uint64_t magnitude = 0;

            // Iterate over the digits of the constant
            for (size_t index = offset; index < constant.length(); ++index) {
                const char digit = constant[index];
                int digit_value = -1;
                if (digit >= '0' && digit <= '9') {
                    digit_value = digit - '0';
                } else if (digit >= 'a' && digit <= 'f') {
                    digit_value = digit - 'a' + 10;
                } else if (digit >= 'A' && digit <= 'F') {
                    digit_value = digit - 'A' + 10;
                }

                // If at any point we encounter an invalid digit, we immediately return false
                if (digit_value < 0 || digit_value >= base ||
                    magnitude > (maximum - static_cast<std::uint64_t>(digit_value)) /
                        static_cast<std::uint64_t>(base)) {
                    return false;
                }

                // For each digit, we multiply the current magnitude by the base and add the digit value
                magnitude = magnitude * static_cast<std::uint64_t>(base) + static_cast<std::uint64_t>(digit_value);
            }

            if (negative) {
                // Handle the special case of -2147483648
                value = magnitude == 2147483648ULL? "-2147483648"
                    : std::to_string(-static_cast<std::int64_t>(magnitude));
            } else {
                // Otherwise, we just convert the magnitude to a string as-is
                value = std::to_string(magnitude);
            }

            return true;
        }

        /**
         * \brief Copy the front token's line and position to a Byte.
         *
         * \param byte Non-null Byte to update. The token list must be nonempty.
         */
        void set_position_of(Byte *byte) const {
            byte->set_byte_position(
                this->tokens->front().get_line(),
                this->tokens->front().get_position(),
                this->tokens->front().get_length());
        }

        /**
         * \brief Consume the front token if its type matches.
         *
         * \param expected The expected TokenType
         * \param reason Diagnostic reason used on mismatch.
         *
         * Requires a nonempty token list. A mismatch leaves the token in place,
         * appends an error Byte and a positioned Error, and sets found_error.
         */
        void consume_token(const TokenType expected, const ErrorType reason = ErrorType::ET_NONE) {
            if (tokens->front().get_type() != expected) {
                // error
                auto temp = Byte(OpCode::OP_ERROR, error_type_string(reason), reason);
                set_position_of(&temp);
                add_byte(temp);
                this->errors.emplace_back(temp);
                this->found_error = true;
            } else {
                // consume the token
                this->tokens->pop_front();
            }
        }

        /**
         * \brief Adds a Byte to the list of found Bytes
         *
         * This function also facilitates debug output for the Parser
         *
         * \param byte The Byte
         */
        void add_byte(const Byte& byte) {
#ifdef DEBUG_PARSER
            std::cout << "Found : " << op_code_string.at(byte.get_op()) << std::endl;
#endif
            this->bytes.push_back(byte);
        }

        // Helpers

        /**
         * \brief Returns the precedence of an operator Token handled by parse_expression.
         *
         * A higher value binds more tightly. The question mark is handled as a
         * conditional operator by a separate path in parse_expression; assignment
         * operators have the lowest precedence and are parsed right-associatively.
         * Tokens not handled as operators return -1, ending the precedence-climbing
         * loop when its minimum precedence is zero or greater.
         *
         * \param type The TokenType to check
         *
         * \return The precedence of the operator, or -1 if it is not handled here
         */
        static int precedence_of(const TokenType type) {
            switch (type) {
                case TokenType::TK_STAR:
                case TokenType::TK_SLASH:
                case TokenType::TK_PERCENTAGE:
                    return 50;
                case TokenType::TK_PLUS:
                case TokenType::TK_MINUS:
                    return 45;
                case TokenType::TK_LEFT_CHEVRONS:
                case TokenType::TK_RIGHT_CHEVRONS:
                    return 40;
                case TokenType::TK_LESS:
                case TokenType::TK_LESS_EQUAL:
                case TokenType::TK_GREATER:
                case TokenType::TK_GREATER_EQUAL:
                    return 39;
                case TokenType::TK_EQUAL_EQUAL:
                case TokenType::TK_BANG_EQUAL:
                    return 38;
                case TokenType::TK_AMPERSAND:
                    return 35;
                case TokenType::TK_CARET:
                    return 30;
                case TokenType::TK_PIPE:
                    return 25;
                case TokenType::TK_AMPE_AMPE:
                    return 20;
                case TokenType::TK_PIPE_PIPE:
                    return 15;
                case TokenType::TK_QUESTION:
                    return 10;
                case TokenType::TK_EQUAL:
                case TokenType::TK_PLUS_EQUAL:
                case TokenType::TK_MINUS_EQUAL:
                case TokenType::TK_STAR_EQUAL:
                case TokenType::TK_SLASH_EQUAL:
                case TokenType::TK_PERCENTAGE_EQUAL:
                case TokenType::TK_AMPERSAND_EQUAL:
                case TokenType::TK_PIPE_EQUAL:
                case TokenType::TK_CARET_EQUAL:
                case TokenType::TK_LEFT_CHEVRONS_EQUAL:
                case TokenType::TK_RIGHT_CHEVRONS_EQUAL:
                    return 1;
                default:
                    return -1;
            }
        }

        /**
         * \brief Helper function to map an operator Token to its OpCode
         *
         * \param type The TokenType of the operator
         *
         * \return The matching OpCode, or OP_ERROR for an unsupported token.
         */
        static OpCode op_code_for(const TokenType type) {
            switch (type) {
                case TokenType::TK_PLUS:                    return OpCode::OP_ADD;
                case TokenType::TK_MINUS:                   return OpCode::OP_SUBTRACT;
                case TokenType::TK_STAR:                    return OpCode::OP_MULTIPLY;
                case TokenType::TK_SLASH:                   return OpCode::OP_DIVIDE;

                case TokenType::TK_PERCENTAGE:              return OpCode::OP_MODULO;
                case TokenType::TK_CARET:                   return OpCode::OP_BW_XOR;
                case TokenType::TK_AMPERSAND:               return OpCode::OP_BW_AND;
                case TokenType::TK_PIPE:                    return OpCode::OP_BW_OR;

                case TokenType::TK_EQUAL:                   return OpCode::OP_ASSIGN;
                case TokenType::TK_GREATER:                 return OpCode::OP_GREATER_THAN;
                case TokenType::TK_LESS:                    return OpCode::OP_LESS_THAN;

                case TokenType::TK_AMPE_AMPE:               return OpCode::OP_LOGIC_AND;
                case TokenType::TK_PIPE_PIPE:               return OpCode::OP_LOGIC_OR;

                case TokenType::TK_BANG_EQUAL:              return OpCode::OP_NOT_EQUAL;
                case TokenType::TK_EQUAL_EQUAL:             return OpCode::OP_EQUAL;
                case TokenType::TK_GREATER_EQUAL:           return OpCode::OP_GREATER_THAN_EQUAL;
                case TokenType::TK_LESS_EQUAL:              return OpCode::OP_LESS_THAN_EQUAL;

                case TokenType::TK_PLUS_EQUAL:              return OpCode::OP_ADD_ASSIGN;
                case TokenType::TK_MINUS_EQUAL:             return OpCode::OP_SUBTRACT_ASSIGN;
                case TokenType::TK_STAR_EQUAL:              return OpCode::OP_MULTIPLY_ASSIGN;
                case TokenType::TK_SLASH_EQUAL:             return OpCode::OP_DIVIDE_ASSIGN;

                case TokenType::TK_PERCENTAGE_EQUAL:        return OpCode::OP_MODULO_ASSIGN;
                case TokenType::TK_AMPERSAND_EQUAL:         return OpCode::OP_BW_AND_ASSIGN;
                case TokenType::TK_PIPE_EQUAL:              return OpCode::OP_BW_OR_ASSIGN;
                case TokenType::TK_CARET_EQUAL:             return OpCode::OP_BW_XOR_ASSIGN;

                case TokenType::TK_LEFT_CHEVRONS:           return OpCode::OP_BW_LEFT_SHIFT;
                case TokenType::TK_RIGHT_CHEVRONS:          return OpCode::OP_BW_RIGHT_SHIFT;

                case TokenType::TK_LEFT_CHEVRONS_EQUAL:     return OpCode::OP_BW_LEFT_SHIFT_ASSIGN;
                case TokenType::TK_RIGHT_CHEVRONS_EQUAL:    return OpCode::OP_BW_RIGHT_SHIFT_ASSIGN;

                default:                                    return OpCode::OP_ERROR;
            }
        }

        /**
         * \brief Helper function to determine if a token represents an assignment operator.
         *
         * \param token The token type to check
         *
         * \return true if the token represents an assignment operator, false otherwise.
         */
        static bool is_assignment_op(const TokenType token) {
            switch (op_code_for(token)) {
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
                case OpCode::OP_BW_RIGHT_SHIFT_ASSIGN:
                    return true;
                default:
                    return false;
            }
        }

        // Main Parsing Functions

        /**
         * \brief Emit an OP_FUNCTION Byte for the front token and expect an identifier.
         *
         * fixme: The Byte is emitted before the token type is checked by consume_token().
         */
        void parse_identifier(OpCode op) {
            if (this->tokens->front().get_type() == TokenType::TK_IDENTIFIER) {
                Byte byte(op, this->tokens->front().get_value());
                set_position_of(&byte);
                add_byte(byte);
            }
            consume_token(TokenType::TK_IDENTIFIER, ErrorType::ET_EXPECTED_IDENTIFIER);
        }

        /**
         * \brief Attempts to Parse a Constant
         *
         * Grammar:
         *
         * constant    ::= integer
         * integer     ::= decimal | octal | hexadecimal
         * decimal     ::= digit { digit }
         * octal       ::= "0" octdigit { octdigit }
         * octdigit    ::= "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7"
         * hexadecimal ::= ( "0x" | "0X" ) hexdigit { hexdigit }
         * hexdigit    ::= digit | "a" ... "f" | "A" ... "F"
         *
         * Conversion failure records an error using the token's full span and
         * emits an error Byte; otherwise an OP_CONSTANT carries the decimal value.
         * The constant token is consumed in either case.
         *
         * \param negative Whether a preceding minus is folded into the constant.
         */
        void parse_constant(const bool negative = false) {
            Token& token = this->tokens->front();
            std::string value;
            if (!convert_integer_literal(token.get_value(), negative, value)) {
                constexpr ErrorType reason = ErrorType::ET_UNSUPPORTED_NUMERIC_LITERAL;
                Token error(TokenType::TK_ERROR, token.get_value(), reason, token.get_line(), token.get_position(), token.get_length());
                this->errors.emplace_back(error);
                this->found_error = true;

                Byte error_byte(OpCode::OP_ERROR, error_type_string(reason), reason);
                error_byte.set_byte_position(token.get_line(), token.get_position(), token.get_length());
                add_byte(error_byte);
            } else {
                if (negative && value != "-2147483648" && value[0] != '-') {
                    value.insert(value.begin(), '-');
                }
                // Create a byre, set its position data, and add it
                Byte byte(OpCode::OP_CONSTANT, value);
                set_position_of(&byte);
                add_byte(byte);

            }
            consume_token(TokenType::TK_CONSTANT);
        }

        /**
         * \brief Attempts to parse a primary expression.
         *
         * Grammar:
         *
         * primary ::=
         *     "(" expression ")" | integer | identifier
         */
        void parse_primary() {
            switch (this->tokens->front().get_type()) {
                // "(" expression ")"
                case TokenType::TK_OPEN_PARENTHESIS: {
                    consume_token(TokenType::TK_OPEN_PARENTHESIS);
                    parse_expression();
                    consume_token(TokenType::TK_CLOSE_PARENTHESIS, ErrorType::ET_EXPECTED_CLOSE_PARENTHESIS);
                    break;
                }
                // integer
                case TokenType::TK_CONSTANT: {
                    parse_constant();
                    break;
                }
                // identifier
                case TokenType::TK_IDENTIFIER: {
                    parse_identifier(OpCode::OP_IDENTIFIER);
                    break;
                }
                default: {
                    // Possibly an error, throw expected expression
                    consume_token(TokenType::TK_CONSTANT, ErrorType::ET_EXPECTED_EXPRESSION);
                    break;
                }
            }
        }

        /**
         * \brief Attempts to parse a Postfix Expression.
         *
         * Grammar:
         *
         * postfix ::=
         *    primary { "++" | "--" }
         */
        void parse_postfix() {
            parse_primary();

            while (!this->found_error && !this->tokens->empty()) {
                if (this->tokens->front().get_type() == TokenType::TK_PLUS_PLUS) {
                    Byte operation(OpCode::OP_POSTFIX_INCREMENT);
                    set_position_of(&operation);
                    consume_token(TokenType::TK_PLUS_PLUS);
                    add_byte(operation);
                } else if (this->tokens->front().get_type() == TokenType::TK_MINUS_MINUS) {
                    Byte operation(OpCode::OP_POSTFIX_DECREMENT);
                    set_position_of(&operation);
                    consume_token(TokenType::TK_MINUS_MINUS);
                    add_byte(operation);
                } else {
                    // Exit the loop
                    break;
                }
            }
        }

        /**
         * \brief Attempts to Parse a Factor.
         *
         * A factor is the operand of a binary expression: a unary operator
         * applied to another factor, a parenthesised expression, or an integer.
         *
         * Grammar:
         *
         * factor ::=
         *     ( "-" | "~" | "!" | "++" | "--" ) factor | postfix
         */
        void parse_factor() {
            switch (this->tokens->front().get_type()) {
                // "-" factor
                case TokenType::TK_MINUS: {
                    consume_token(TokenType::TK_MINUS);
                    if (this->tokens->empty()) {
                        // error, expect expression
                        consume_token(TokenType::TK_CONSTANT, ErrorType::ET_EXPECTED_EXPRESSION);
                        break;
                    }

                    const auto current_token = this->tokens->begin();
                    bool fold_constant = false;

                    // Check what comes after the minus;
                    if (current_token->get_type() == TokenType::TK_CONSTANT) {
                        auto next_token = current_token;
                        ++next_token;
                        // If it's a constant with a postfix operator, we handle that with a special case;
                        const bool has_postfix = next_token != this->tokens->end() &&
                            (next_token->get_type() == TokenType::TK_PLUS_PLUS ||
                             next_token->get_type() == TokenType::TK_MINUS_MINUS);
                        // Don't fold the constant if it has a postfix operator;
                        fold_constant = !has_postfix;
                    }

                    if (fold_constant) {
                        // A '-' immediately followed by an integer is folded into a single negative constant;
                        parse_constant(true);
                    } else {
                        // otherwise it's a special case, and we negate the factor.
                        parse_factor();
                        if (!this->found_error) {
                            add_byte(Byte(OpCode::OP_NEGATE));
                        }
                    }

                    break;
                }
                // "~" factor
                case TokenType::TK_TILDE: {
                    consume_token(TokenType::TK_TILDE);
                    parse_factor();
                    add_byte(Byte(OpCode::OP_COMPLEMENT));
                    break;
                }
                // "!" factor
                case TokenType::TK_BANG: {
                    consume_token(TokenType::TK_BANG);
                    parse_factor();
                    add_byte(Byte(OpCode::OP_NOT));
                    break;
                }
                // "++" factor
                case TokenType::TK_PLUS_PLUS: {
                    Byte operation(OpCode::OP_PREFIX_INCREMENT);
                    set_position_of(&operation);
                    consume_token(TokenType::TK_PLUS_PLUS);
                    parse_factor();
                    if (!this->found_error) {
                        add_byte(operation);
                    }
                    break;
                }
                // "--" factor
                case TokenType::TK_MINUS_MINUS: {
                    Byte operation(OpCode::OP_PREFIX_DECREMENT);
                    set_position_of(&operation);
                    consume_token(TokenType::TK_MINUS_MINUS);
                    parse_factor();
                    if (!this->found_error) {
                        add_byte(operation);
                    }
                    break;
                }
                default: {
                    // Possibly an error, call parse_postfix
                    parse_postfix();
                }
            }
        }

        /**
         * \brief Parses an expression and emits its Byte representation.
         *
         * Uses precedence climbing for binary and assignment operators. Binary
         * operators of equal precedence associate left; assignment operators
         * associate right. The conditional operator is parsed separately so its
         * middle operand can be a full expression and its third operand can nest
         * another conditional. Binary and assignment operator Bytes are emitted
         * after their operands (postfix). Conditional markers follow the condition,
         * separate the true and false branches, and mark the expression's end. For
         * && and ||, an OP_AND_BEGIN or OP_OR_BEGIN marker follows the left operand
         * and precedes the right, allowing the tackifier to generate short-circuit
         * control flow.
         *
         * Grammar:
         *
         * expression     ::= conditional [ assignment_op expression ]
         * assignment_op  ::= "=" | "+=" | "-=" | "*=" | "/=" | "%="
         *                  | "&=" | "|=" | "^=" | "<<=" | ">>="
         * conditional    ::= logical_or [ "?" expression ":" conditional ]
         * logical_or     ::= logical_and { "||" logical_and }
         * logical_and    ::= bitwise_or { "&&" bitwise_or }
         * bitwise_or     ::= bitwise_xor { "|" bitwise_xor }
         * bitwise_xor    ::= bitwise_and { "^" bitwise_and }
         * bitwise_and    ::= equality { "&" equality }
         * equality       ::= relational { ( "==" | "!=" ) relational }
         * relational     ::= shift { ( "<" | ">" | "<=" | ">=" ) shift }
         * shift          ::= additive { ( "<<" | ">>" ) additive }
         * additive       ::= multiplicative { ( "+" | "-" ) multiplicative }
         * multiplicative ::= factor { ( "*" | "/" | "%" ) factor }
         * factor         ::= postfix | ( "-" | "~" | "!" | "++" | "--" ) factor
         * postfix        ::= primary { "++" | "--" }
         * primary        ::= "(" expression ")" | integer | identifier
         *
         * \param min_precedence The minimum operator precedence this call may consume
         */
        void parse_expression(const int min_precedence = 0) {
            // Check for empty list
            if (this->tokens->empty()) {
                this->bytes.emplace_back(OpCode::OP_ERROR,"",ErrorType::ET_EXPECTED_EXPRESSION);
                this->found_error = true;
                return;
            }

            // Left operand
            parse_factor();
            if (this->found_error) return;

            // Recursively parse the rest of the expression
            while (!this->tokens->empty() &&  precedence_of(this->tokens->front().get_type()) >= min_precedence) {
                const TokenType op = this->tokens->front().get_type();
                const int precedence = precedence_of(op);

                // Insert label bytes for conditional logic, if that's what we find
                if (op == TokenType::TK_QUESTION) {
                    consume_token(TokenType::TK_QUESTION);
                    add_byte(Byte(OpCode::OP_CONDITIONAL_BEGIN));

                    parse_expression();  // Middle operand: full expression.
                    if (this->found_error) return;

                    consume_token(TokenType::TK_COLON, ErrorType::ET_EXPECTED_COLON);
                    if (this->found_error) return;
                    add_byte(Byte(OpCode::OP_CONDITIONAL_ELSE));

                    parse_expression(precedence);  // Third operand: allow another ?:
                    if (this->found_error) return;
                    add_byte(Byte(OpCode::OP_CONDITIONAL_END));
                    continue;
                }

                Byte operation(op_code_for(op));
                set_position_of(&operation);

                // Consume the next token
                consume_token(op);

                // Insert label bytes for conditional logic
                if (op == TokenType::TK_AMPE_AMPE) {
                    add_byte(Byte(OpCode::OP_AND_BEGIN));
                } else if (op == TokenType::TK_PIPE_PIPE) {
                    add_byte(Byte(OpCode::OP_OR_BEGIN));
                }


                // Parse the right operand at a higher minimum precedence so that operators
                // of equal precedence are left-associative.  Unless that operator is an
                // assignment operator, in which case we allow it to associate right.
                parse_expression(is_assignment_op(op) ? precedence : precedence + 1);
                if (this->found_error) return;
                // Emit the operator Byte last (postfix).
                add_byte(operation);
            }
        }

        /**
         * \brief Attempts to Parse a Declaration
         *
         * Grammar:
         *
         * declaration ::=
         *     "int" identifier [ "=" expression ] ";"
         */
        void parse_declaration() {
            consume_token(TokenType::TK_KEYWORD_INT, ErrorType::ET_EXPECTED_INT_KEYWORD);
            const std::string value = this->tokens->front().get_value();
            parse_identifier(OpCode::OP_DECLARE);
            if (this->tokens->front().get_type() == TokenType::TK_EQUAL) {
                add_byte(Byte(OpCode::OP_IDENTIFIER, value));
                Byte assignment(OpCode::OP_ASSIGN);
                set_position_of(&assignment);
                consume_token(TokenType::TK_EQUAL);
                parse_expression();
                if (this->found_error) {
                    return;
                }
                add_byte(assignment);
                add_byte(Byte(OpCode::OP_DISCARD));
            }
            consume_token(TokenType::TK_SEMI_COLON, ErrorType::ET_EXPECTED_SEMICOLON);
        };

        /**
         * \brief Parses one statement and emits its Byte representation.
         *
         * Grammar:
         *
         * statement ::=
         *     "return" expression ";" |
         *     expression ";" |
         *     "if" "(" expression ")" statement [ "else" statement ] |
         *     block |
         *     "goto" identifier ";" |
         *     identifier ":" statement |
         *     ";"
         *
         * An if's condition is followed by OP_IF; OP_IF_ELSE separates its
         * branches when present, and OP_IF_END closes it. The then statement and
         * any else statement are parsed recursively, so nested if statements are
         * supported and an else binds to the nearest unmatched if. Expression
         * statements emit OP_DISCARD after their result; empty statements emit
         * no expression Byte. An identifier followed by ':' is parsed as a label;
         * otherwise it begins an expression statement.
         */
        void parse_statement() {
            switch (this->tokens->front().get_type()) {
                case TokenType::TK_SEMI_COLON: {
                    // ";"
                    consume_token(TokenType::TK_SEMI_COLON);
                    break;
                }
                case TokenType::TK_KEYWORD_RETURN: {
                    // "return" expression ";"
                    Byte byte(OpCode::OP_RETURN);
                    set_position_of(&byte);
                    consume_token(TokenType::TK_KEYWORD_RETURN, ErrorType::ET_EXPECTED_RETURN_KEYWORD);
                    if (this->found_error) return;
                    parse_expression();
                    if (this->found_error) return;
                    add_byte(byte);
                    consume_token(TokenType::TK_SEMI_COLON, ErrorType::ET_EXPECTED_SEMICOLON);
                    if (this->found_error) return;
                    break;
                }
                case TokenType::TK_OPEN_BRACE: {
                    // block
                    parse_block();
                    break;
                }
                case TokenType::TK_KEYWORD_IF: {
                    // "if" "(" expression ")" statement [ "else" statement ]
                    Byte if_begin(OpCode::OP_IF);
                    set_position_of(&if_begin);
                    consume_token(TokenType::TK_KEYWORD_IF);

                    consume_token(TokenType::TK_OPEN_PARENTHESIS, ErrorType::ET_EXPECTED_OPEN_PARENTHESIS);
                    if (this->found_error) return;
                    parse_expression();
                    if (this->found_error) return;
                    consume_token(TokenType::TK_CLOSE_PARENTHESIS, ErrorType::ET_EXPECTED_CLOSE_PARENTHESIS);
                    if (this->found_error) return;

                    add_byte(if_begin);

                    parse_statement();
                    if (this->found_error) return;

                    // Check if the next token is an else keyword
                    if (!this->tokens->empty() && this->tokens->front().get_type() == TokenType::TK_KEYWORD_ELSE) {
                        Byte if_else(OpCode::OP_IF_ELSE);
                        set_position_of(&if_else);
                        consume_token(TokenType::TK_KEYWORD_ELSE);
                        add_byte(if_else);
                        parse_statement();
                        if (this->found_error) return;
                    }

                    add_byte(Byte(OpCode::OP_IF_END));
                    break;
                }
                case TokenType::TK_KEYWORD_GOTO: {
                    // "goto" identifier ";"
                    consume_token(TokenType::TK_KEYWORD_GOTO, ErrorType::ET_EXPECTED_GOTO_KEYWORD);
                    if (this->found_error) return;
                    parse_identifier(OpCode::OP_GOTO);
                    consume_token(TokenType::TK_SEMI_COLON, ErrorType::ET_EXPECTED_SEMICOLON);
                    if (this->found_error) return;
                    break;
                }
                case TokenType::TK_IDENTIFIER: {
                    // identifier ":" | expression ";"

                    // Check if the next token is a colon
                    auto next = std::next(this->tokens->begin());

                    if (next != tokens->end() && next->get_type() == TokenType::TK_COLON) {
                        // identifier ":"
                        parse_identifier(OpCode::OP_LABEL);
                        consume_token(TokenType::TK_COLON, ErrorType::ET_EXPECTED_LABEL);
                        if (this->found_error) return;
                        parse_statement();
                    } else {
                        // expression ";"
                        parse_expression();
                        if (this->found_error) {
                            return;
                        }
                        consume_token(TokenType::TK_SEMI_COLON, ErrorType::ET_EXPECTED_SEMICOLON);
                        if (!this->found_error) {
                            add_byte(Byte(OpCode::OP_DISCARD));
                        }
                    }
                    break;
                }
                default:
                    // Assume:
                    // expression ";"
                    parse_expression();
                    if (this->found_error) {
                        return;
                    }
                    consume_token(TokenType::TK_SEMI_COLON, ErrorType::ET_EXPECTED_SEMICOLON);
                    if (!this->found_error) {
                        add_byte(Byte(OpCode::OP_DISCARD));
                    }
            }
        }

        /**
         * \brief Parses one declaration or statement inside a block.
         *
         * Grammar:
         *
         * block_content ::=
         *     declaration | statement
         *
         * In the current grammar, declarations start with "int"; this leading
         * token distinguishes them from statements without consuming it here.
         */
        void parse_block_content() {
            if (this->tokens->front().get_type() == TokenType::TK_KEYWORD_INT) {
                // All declarations currently start with the int keyword (which is so terribly handy)
                parse_declaration();
            } else {
                parse_statement();
            }
        }

        /**
         * \brief Parses a compound statement and emits its scope boundaries.
         *
         * Grammar:
         *
         * block ::=
         *     "{" block_content* "}"
         *
         * OP_SCOPE_BEGIN is emitted after the opening brace and OP_SCOPE_END
         * after the closing brace. Contents are parsed until '}', EOF, or an
         * error; EOF before '}' is diagnosed as a missing closing brace.
         */
        void parse_block() {
            consume_token(TokenType::TK_OPEN_BRACE, ErrorType::ET_EXPECTED_OPEN_BRACE);
            if (this->found_error) return;
            add_byte(Byte(OpCode::OP_SCOPE_BEGIN));

            while (!this->found_error && !this->tokens->empty() &&
                   this->tokens->front().get_type() != TokenType::TK_CLOSE_BRACE &&
                   this->tokens->front().get_type() != TokenType::TK_EOF) {
                parse_block_content();
            }

            if (!this->found_error && !this->tokens->empty()) {
                consume_token(TokenType::TK_CLOSE_BRACE, ErrorType::ET_EXPECTED_CLOSE_BRACE);
                if (!this->found_error) {
                    add_byte(Byte(OpCode::OP_SCOPE_END));
                }
            }
        }

        /**
         * \brief Attempts to Parse a Function
         *
         * Grammar:
         *
         * function ::=
         *     "int" identifier "(" [ "void" ] ")" block
         *
         * Note: The void keyword is optional
         */
        void parse_function() {
            consume_token(TokenType::TK_KEYWORD_INT, ErrorType::ET_EXPECTED_INT_KEYWORD);
            parse_identifier(OpCode::OP_FUNCTION);
            consume_token(TokenType::TK_OPEN_PARENTHESIS, ErrorType::ET_EXPECTED_OPEN_PARENTHESIS);
            // void keyword should be optional
            if (this->tokens->front().get_type() == TokenType::TK_KEYWORD_VOID) {
                consume_token(TokenType::TK_KEYWORD_VOID);
            }
            consume_token(TokenType::TK_CLOSE_PARENTHESIS, ErrorType::ET_EXPECTED_CLOSE_PARENTHESIS);
            parse_block();
        }

        /**
         * \brief Attempts to Parse a Program
         *
         * Grammar:
         *
         * program ::=
         *     function
         */
        void parse_program() {
            parse_function();
        }

    public:

        /**
         * \brief Construct without an input list; run() requires a valid list.
         */
        Parser() = default; // Default

        /**
         * \brief Construct a parser over a caller-owned token list.
         *
         * \param tokens Non-null list that must outlive the parser. Parsing
         * consumes matching tokens from its front; it must end with an EOF token.
         */
        explicit Parser(std::list<Token> *tokens)
        : tokens{ tokens } {}

        /**
         * \brief Used to check if an error was found.
         *
         * \return True if parsing detected an error, including trailing tokens.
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
         * \brief Parse one function and return the resulting Byte list.
         *
         * Requires a valid, nonempty token list terminated by EOF. Matching
         * tokens are consumed. Mismatches can leave tokens unconsumed and the
         * returned bytecode may be partial or contain error Bytes. Trailing tokens
         * toggle the error flag and produce a diagnostic byte.
         *
         * \return A copy of the generated Bytes.
         */
        std::list<Byte> run() {

#ifdef DEBUG_PARSER
            std::cout << std::endl;
            std::cout << " === Beginning Parsing === " << std::endl;
            std::cout << std::endl;
#endif

            parse_program();

#ifdef DEBUG_PARSER
            std::cout << std::endl;
            std::cout << " === Finishing Parsing === " << std::endl;
            std::cout << std::endl;
#endif

            // Check we've used up every token
            if (!this->found_error && this->tokens->front().get_type() != TokenType::TK_EOF) {
                consume_token(TokenType::TK_EOF, ErrorType::ET_UNEXPECTED_TOKEN_AFTER_FUNCTION);
            }

            return this->bytes;
        }
};

#endif // PARSER
