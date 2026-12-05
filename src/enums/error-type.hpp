/**
* \file error-type.hpp
 * \author Gnomeball
 * \brief A file listing all currently considered error types
 * \version 0.1
 * \date 2026-11-26
 */

#ifndef ERROR_TYPE
#define ERROR_TYPE

#include <map>
#include <string>

/**
 * \brief An enumeration of the diagnostic reasons used by the compiler
 */
enum class ErrorType : int {
    ET_NONE, ///< No diagnostic reason; maps to an empty string.

    // Tokeniser

    ET_UNRECOGNISED_CHARACTER, ///< A character cannot be recognised as a token.

    ET_UNSUPPORTED_NUMERIC_LITERAL, ///< A numeric literal has an unsupported form or value.
    ET_INVALID_OCTAL_LITERAL,       ///< An octal literal contains a digit outside 0-7.

    ET_UNTERMINATED_BLOCK_COMMENT, ///< A block comment reaches EOF without a closing */.

    // Parser

    ET_EXPECTED_IDENTIFIER,     ///< Expected an identifier.
    ET_EXPECTED_INT_KEYWORD,    ///< Expected the int keyword at a function declaration.
    ET_EXPECTED_RETURN_KEYWORD, ///< Expected the return keyword in a function body.
    ET_EXPECTED_GOTO_KEYWORD,   ///< Expected the goto keyword.
    ET_EXPECTED_LABEL,          ///< Expected a label.

    ET_EXPECTED_EXPRESSION, ///< Expected an expression or expression operand.

    ET_EXPECTED_SEMICOLON,         ///< Expected ';' after a return expression.
    ET_EXPECTED_COLON,             ///< Expected ':' during a conditional expression.
    ET_EXPECTED_OPEN_PARENTHESIS,  ///< Expected '(' in a function declaration.
    ET_EXPECTED_CLOSE_PARENTHESIS, ///< Expected ')' after parameters or an expression.
    ET_EXPECTED_OPEN_BRACE,        ///< Expected '{' at the start of a function body.
    ET_EXPECTED_CLOSE_BRACE,       ///< Expected '}' at the end of a function body.

    ET_UNEXPECTED_TOKEN_AFTER_FUNCTION, ///< Unexpected token after function declaration

    // Semantic Analysis

    ET_VARIABLE_ALREADY_DECLARED,        ///< Variable with label <x> already declared.
    ET_VARIABLE_NOT_YET_DECLARED,        ///< Variable with label <x> not yet declared.
    ET_OPERAND_IS_NOT_MODIFIABLE_LVALUE, ///< An assignment or update operand is not a modifiable lvalue.
    ET_LABEL_ALREADY_DECLARED,           ///< Label with value <x> already declared.
    ET_LABEL_NOT_DECLARED,               ///< Label with value <x> has not been declared.

    // Tackifier

    ET_TACKY_EXPECTED_FUNCTION, ///< The Byte stream does not begin with a function.

    ET_TACKY_UNARY_OPERAND_REQUIRED,     ///< A unary operator has no operand.
    ET_TACKY_UNKNOWN_UNARY_OPERATOR,     ///< The tackifier received an unsupported unary operator.
    ET_TACKY_UNEXPECTED_UPDATE_OPERATOR, ///< The tackifier received an unsupported update operator.

    ET_TACKY_BINARY_OPERANDS_REQUIRED,   ///< A binary operator has fewer than two operands.
    ET_TACKY_UNEXPECTED_BINARY_OPERATOR, ///< The tackifier received an unsupported binary operator.

    ET_TACKY_DISCARD_OPERAND_REQUIRED,     ///< A discard operation has no expression result to discard.
    ET_TACKY_ASSIGNMENT_OPERANDS_REQUIRED, ///< An assignment operator has fewer than two operands.
    ET_TACKY_INVALID_ASSIGNMENT_OPERATOR,  ///< The tackifier received an unsupported assignment operator.

    ET_TACKY_LOGIC_AND_LEFT_OPERAND_REQUIRED,  ///< A logical AND begin marker has no left operand.
    ET_TACKY_LOGIC_OR_LEFT_OPERAND_REQUIRED,   ///< A logical OR begin marker has no left operand.
    ET_TACKY_LOGIC_AND_BEGIN_NOT_FOUND,        ///< A logical AND end marker has no matching begin marker.
    ET_TACKY_LOGIC_OR_BEGIN_NOT_FOUND,         ///< A logical OR end marker has no matching begin marker.
    ET_TACKY_LOGIC_AND_RIGHT_OPERAND_REQUIRED, ///< A logical AND end marker has no right operand.
    ET_TACKY_LOGIC_OR_RIGHT_OPERAND_REQUIRED,  ///< A logical OR end marker has no right operand.

    ET_TACKY_IF_CONDITION_REQUIRED, ///< An if statement is missing its condition.
    ET_TACKY_IF_BEGIN_NOT_FOUND,    ///< The beginning marker for an if statement has no matching end marker.

    ET_TACKY_CONDITIONAL_CONDITION_REQUIRED,      ///< A conditional statement is missing its condition.
    ET_TACKY_CONDITIONAL_BEGIN_NOT_FOUND,         ///< A conditional statement has no matching begin marker.
    ET_TACKY_CONDITIONAL_BRANCH_OPERAND_REQUIRED, ///< A conditional branch has no operand

    ET_TACKY_RETURN_OPERAND_COUNT, ///< A return does not have exactly one operand.

    ET_TACKY_UNEXPECTED_BYTE, ///< The tackifier received a Byte it cannot lower.
    ET_TACKY_BYTE_MISMATCH,   ///< A Byte did not match the opcode expected by the tackifier.
};

/**
 * \brief A map of all ErrorTypes to their diagnostic reasons
 *
 * This is used when printing out error information to stderr
 */
const std::map<ErrorType, std::string> error_string_values = {
    { ErrorType::ET_NONE, "" },

    // Tokeniser

    { ErrorType::ET_UNRECOGNISED_CHARACTER, "Unrecognised Character" },

    { ErrorType::ET_UNSUPPORTED_NUMERIC_LITERAL, "Unsupported Numeric Literal" },
    { ErrorType::ET_INVALID_OCTAL_LITERAL, "Invalid Octal Literal" },

    { ErrorType::ET_UNTERMINATED_BLOCK_COMMENT, "Unterminated Block Comment" },

    // Parser

    { ErrorType::ET_EXPECTED_IDENTIFIER, "Expected Identifier" },
    { ErrorType::ET_EXPECTED_INT_KEYWORD, "Expected int keyword" },
    { ErrorType::ET_EXPECTED_RETURN_KEYWORD, "Expected return keyword" },
    { ErrorType::ET_EXPECTED_GOTO_KEYWORD, "Expected goto keyword" },
    { ErrorType::ET_EXPECTED_LABEL, "Expected label" },

    { ErrorType::ET_EXPECTED_EXPRESSION, "Expected Expression" },

    { ErrorType::ET_EXPECTED_SEMICOLON, "Expected ';'" },
    { ErrorType::ET_EXPECTED_COLON, "Expected ':'" },
    { ErrorType::ET_EXPECTED_OPEN_PARENTHESIS, "Expected '('" },
    { ErrorType::ET_EXPECTED_CLOSE_PARENTHESIS, "Expected ')'" },
    { ErrorType::ET_EXPECTED_OPEN_BRACE, "Expected '{'" },
    { ErrorType::ET_EXPECTED_CLOSE_BRACE, "Expected '}'" },

    { ErrorType::ET_UNEXPECTED_TOKEN_AFTER_FUNCTION, "Unexpected token after function declaration" },

    // Semantic Analysis

    { ErrorType::ET_VARIABLE_ALREADY_DECLARED, "Variable with label '@label@' already declared" },
    { ErrorType::ET_VARIABLE_NOT_YET_DECLARED, "Variable with label '@label@' not yet declared" },
    { ErrorType::ET_OPERAND_IS_NOT_MODIFIABLE_LVALUE, "Operand is not a modifiable lvalue" },
    { ErrorType::ET_LABEL_ALREADY_DECLARED, "Label with value '@label@' already declared" },
    { ErrorType::ET_LABEL_NOT_DECLARED, "Label with value '@label@' has not been declared" },

    // Tackifier

    { ErrorType::ET_TACKY_EXPECTED_FUNCTION, "Expected function" },

    { ErrorType::ET_TACKY_UNARY_OPERAND_REQUIRED, "Unary operator requires an operand" },
    { ErrorType::ET_TACKY_UNKNOWN_UNARY_OPERATOR, "Unknown operator" },
    { ErrorType::ET_TACKY_UNEXPECTED_UPDATE_OPERATOR, "Unexpected increment/decrement operator" },

    { ErrorType::ET_TACKY_BINARY_OPERANDS_REQUIRED, "Binary operator requires two operands" },
    { ErrorType::ET_TACKY_UNEXPECTED_BINARY_OPERATOR, "Unexpected binary operator" },

    { ErrorType::ET_TACKY_DISCARD_OPERAND_REQUIRED, "Discard requires an operand" },
    { ErrorType::ET_TACKY_ASSIGNMENT_OPERANDS_REQUIRED, "Assignment operator requires two operands" },
    { ErrorType::ET_TACKY_INVALID_ASSIGNMENT_OPERATOR, "Invalid assignment operator" },

    { ErrorType::ET_TACKY_LOGIC_AND_LEFT_OPERAND_REQUIRED, "Logical AND requires a left side operand" },
    { ErrorType::ET_TACKY_LOGIC_OR_LEFT_OPERAND_REQUIRED, "Logical OR requires a left side operand" },
    { ErrorType::ET_TACKY_LOGIC_AND_BEGIN_NOT_FOUND, "Logical AND has no matching begin marker" },
    { ErrorType::ET_TACKY_LOGIC_OR_BEGIN_NOT_FOUND, "Logical OR has no matching begin marker" },
    { ErrorType::ET_TACKY_LOGIC_AND_RIGHT_OPERAND_REQUIRED, "Logical AND requires a right side operand" },
    { ErrorType::ET_TACKY_LOGIC_OR_RIGHT_OPERAND_REQUIRED, "Logical OR requires a right side operand" },

    { ErrorType::ET_TACKY_IF_CONDITION_REQUIRED, "If statement is missing a condition" },
    { ErrorType::ET_TACKY_IF_BEGIN_NOT_FOUND, "If statement is missing a beginning marker" },

    { ErrorType::ET_TACKY_CONDITIONAL_CONDITION_REQUIRED, "Conditional statement is missing its condition" },
    { ErrorType::ET_TACKY_CONDITIONAL_BEGIN_NOT_FOUND, "Conditional statement has no matching begin marker" },
    { ErrorType::ET_TACKY_CONDITIONAL_BRANCH_OPERAND_REQUIRED, "Conditional branch has no operand" },

    { ErrorType::ET_TACKY_RETURN_OPERAND_COUNT, "Return requires exactly one operand" },

    { ErrorType::ET_TACKY_UNEXPECTED_BYTE, "Unexpected byte in expression" },
    { ErrorType::ET_TACKY_BYTE_MISMATCH, "Unexpected byte while lowering operation" },
};

/**
 * \brief Get the diagnostic reason for the given ErrorType
 *
 * \param error_type The diagnostic reason to look up
 *
 * \return A reference to the corresponding string in error_string_values
 *
 * \throws std::out_of_range if the value is not in the map
 */
inline const std::string& error_type_string(const ErrorType error_type) {
    return error_string_values.at(error_type);
}

/**
 * \brief Get the diagnostic reason for the given ErrorType, replacing the placeholder with the given label
 *
 * \param error_type The diagnostic reason to look up
 * \param label The label to replace a placeholder with
 *
 * \return The diagnostic reason with the placeholder replaced by the label
 *
 * \throws std::out_of_range if the value is not in the map
 */
inline std::string error_type_string(const ErrorType error_type, const std::string &label) {
    std::string message = error_type_string(error_type);
    const std::string placeholder = "@label@";
    const auto position = message.find(placeholder);

    if (position != std::string::npos) {
        message.replace(position, placeholder.size(), label);
    }
    return message;
}


#endif // ERROR_TYPE
