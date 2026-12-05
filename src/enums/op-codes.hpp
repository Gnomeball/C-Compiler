/**
 * \file op-codes.hpp
 * \author Gnomeball
 * \brief Opcode vocabulary for the Byte representation
 * \version 0.1
 * \date 2024-10-24
 */

#ifndef OP_CODE
#define OP_CODE

#include <map>
#include <string>

/**
 * \brief Operations and markers used in Byte records.
 *
 * Expressions use postfix order: operands precede their operators, with the
 * left operand before the right. Logical begin markers appear between the
 * operands so the tackifier can generate short-circuit control flow. See
 * grammar/byte.md for the full representation and field conventions.
 */
enum class OpCode : int {
    // Unary Operators
    OP_COMPLEMENT, //!< Bitwise complement of the preceding operand.
    OP_NEGATE,     //!< Arithmetic negation of the preceding operand.
    OP_NOT,        //!< Logical negation; produces 1 for zero, otherwise 0.

    OP_PREFIX_DECREMENT, //!< Declared but not emitted by the parser or handled by the tackifier.
    OP_PREFIX_INCREMENT, //!< Declared but not emitted by the parser or handled by the tackifier.

    OP_POSTFIX_DECREMENT, //!< Declared but not emitted by the parser or handled by the tackifier.
    OP_POSTFIX_INCREMENT, //!< Declared but not emitted by the parser or handled by the tackifier.

    // Binary operators
    OP_ADD,      //!< Add the operands.
    OP_SUBTRACT, //!< Subtract the right operand from the left.
    OP_MULTIPLY, //!< Multiply the operands.
    OP_DIVIDE,   //!< Divide the left operand by the right.
    OP_MODULO,   //!< Remainder of the left operand divided by the right.

    OP_BW_AND,         //!< Bitwise AND of the operands.
    OP_BW_OR,          //!< Bitwise OR of the operands.
    OP_BW_XOR,         //!< Bitwise XOR of the operands.
    OP_BW_LEFT_SHIFT,  //!< Shift the left operand left by the number of bits specified by the right operand.
    OP_BW_RIGHT_SHIFT, //!< Shift the left operand right by the number of bits specified by the right operand.

    OP_LOGIC_AND,          //!< Finish a matching AND expression; result is 0 or 1.
    OP_LOGIC_OR,           //!< Finish a matching OR expression; result is 0 or 1.

    OP_EQUAL,              //!< Compare operands for equality; result is 0 or 1.
    OP_NOT_EQUAL,          //!< Compare operands for inequality; result is 0 or 1.
    OP_LESS_THAN,          //!< Test whether left is less than right; result is 0 or 1.
    OP_GREATER_THAN,       //!< Test whether left is greater than right; result is 0 or 1.
    OP_LESS_THAN_EQUAL,    //!< Test whether left is less than or equal to right; result is 0 or 1.
    OP_GREATER_THAN_EQUAL, //!< Test whether left is greater than or equal to right; result is 0 or 1.

    // Conditional Operators
    OP_CONDITIONAL_BEGIN, //!< Begin a conditional ?: operator.
    OP_CONDITIONAL_ELSE,  //!< Begin the else block of a conditional ?: operator.
    OP_CONDITIONAL_END,   //!< Marker for the end of a conditional ?: operator.

    // Assignment Operators
    OP_DECLARE, //!< Declare a variable.
    OP_ASSIGN,  //!< Assign the right operand to the left operand.

    OP_ADD_ASSIGN,      //!< Add the right operand to the left operand and assign the result to the left operand.
    OP_SUBTRACT_ASSIGN, //!< Subtract the right operand from the left operand and assign the result to the left operand.
    OP_MULTIPLY_ASSIGN, //!< Multiply the left operand by the right operand and assign the result to the left operand.
    OP_DIVIDE_ASSIGN,   //!< Divide the left operand by the right operand and assign the result to the left operand.
    OP_MODULO_ASSIGN,   //!< Compute the remainder of the left operand divided by the right operand and assign the result to the left operand.

    OP_BW_AND_ASSIGN,         //!< Perform a bitwise AND operation between the left and right operands and assign the result to the left operand.
    OP_BW_OR_ASSIGN,          //!< Perform a bitwise OR operation between the left and right operands and assign the result to the left operand.
    OP_BW_XOR_ASSIGN,         //!< Perform a bitwise XOR operation between the left and right operands and assign the result to the left operand.
    OP_BW_LEFT_SHIFT_ASSIGN,  //!< Perform a bitwise left shift operation on the left operand by the number of bits specified by the right operand and assign the result to the left operand.
    OP_BW_RIGHT_SHIFT_ASSIGN, //!< Perform a bitwise right shift operation on the left operand by the number of bits specified by the right operand and assign the result to the left operand.

    // Values
    OP_IDENTIFIER, //!< Supply an identifier operand.
    OP_CONSTANT,   //!< Supply an integer operand as a decimal string in value.

    // Keywords
    OP_IF,      //!< Begin an if statement; corresponds to TK_KEYWORD_IF.
    OP_IF_ELSE, //!< Begin an else block of an if statement; corresponds to TK_KEYWORD_ELSE.
    OP_GOTO,    //!< Begin a goto statement; corresponds to TK_KEYWORD_GOTO.
    OP_RETURN,  //!< Return the preceding expression result; corresponds to TK_KEYWORD_RETURN.

    // Function
    OP_FUNCTION, //!< Begin a function; value holds its identifier.

    // Markers
    OP_SCOPE_BEGIN, //!< Begin a scope.
    OP_SCOPE_END,   //!< End a scope.

    OP_AND_BEGIN, //!< After the left operand of &&; skip the right operand if left is zero.
    OP_OR_BEGIN,  //!< After the left operand of ||; skip the right operand if left is nonzero.

    OP_IF_END, //!< Marker for the end of an if statement.
    OP_LABEL,  //!< Label marker; can be used as the target for a goto.

    // Discard
    OP_DISCARD, //!< Discard the preceding expression result; prevents accidental repeated evaluation.

    // Error
    OP_ERROR, //!< Parser error record rather than an executable operation.
};


/**
 * \brief A map of OpCodes to their debug labels.
 *
 * This is used when printing out Byte information to stdout
 */
const std::map<OpCode, std::string> op_code_string = {
    // Unary Operators
    { OpCode::OP_COMPLEMENT, "COMPLEMENT" },
    { OpCode::OP_NEGATE, "NEGATE" },
    { OpCode::OP_NOT, "NOT" },

    { OpCode::OP_PREFIX_DECREMENT, "PREFIX_DECREMENT" },
    { OpCode::OP_PREFIX_INCREMENT, "PREFIX_INCREMENT" },

    { OpCode::OP_POSTFIX_DECREMENT, "POSTFIX_DECREMENT" },
    { OpCode::OP_POSTFIX_INCREMENT, "POSTFIX_INCREMENT" },

    // Binary operators
    { OpCode::OP_ADD, "ADD" },
    { OpCode::OP_SUBTRACT, "SUBTRACT" },
    { OpCode::OP_MULTIPLY, "MULTIPLY" },
    { OpCode::OP_DIVIDE, "DIVIDE" },
    { OpCode::OP_MODULO, "MODULO" },

    { OpCode::OP_BW_AND, "BW_AND" },
    { OpCode::OP_BW_OR, "BW_OR" },
    { OpCode::OP_BW_XOR, "BW_XOR" },
    { OpCode::OP_BW_LEFT_SHIFT, "BW_LEFT_SHIFT" },
    { OpCode::OP_BW_RIGHT_SHIFT, "BW_RIGHT_SHIFT" },

    { OpCode::OP_LOGIC_AND, "LOGIC_AND" },
    { OpCode::OP_LOGIC_OR, "LOGIC_OR" },

    { OpCode::OP_EQUAL, "EQUAL" },
    { OpCode::OP_NOT_EQUAL, "NOT_EQUAL" },
    { OpCode::OP_LESS_THAN, "LESS_THAN" },
    { OpCode::OP_GREATER_THAN, "GREATER_THAN" },
    { OpCode::OP_LESS_THAN_EQUAL, "LESS_THAN_EQUAL" },
    { OpCode::OP_GREATER_THAN_EQUAL, "GREATER_THAN_EQUAL" },

    // Conditional Operators
    { OpCode::OP_CONDITIONAL_BEGIN, "CONDITIONAL_BEGIN" },
    { OpCode::OP_CONDITIONAL_ELSE, "CONDITIONAL_ELSE" },
    { OpCode::OP_CONDITIONAL_END, "CONDITIONAL_END" },

    // Assignment Operators
    { OpCode::OP_DECLARE, "DECLARE" },
    { OpCode::OP_ASSIGN, "ASSIGN" },

    { OpCode::OP_ADD_ASSIGN, "ADD_ASSIGN" },
    { OpCode::OP_SUBTRACT_ASSIGN, "SUBTRACT_ASSIGN" },
    { OpCode::OP_MULTIPLY_ASSIGN, "MULTIPLY_ASSIGN" },
    { OpCode::OP_DIVIDE_ASSIGN, "DIVIDE_ASSIGN" },
    { OpCode::OP_MODULO_ASSIGN, "MODULO_ASSIGN" },

    { OpCode::OP_BW_AND_ASSIGN, "BW_AND_ASSIGN" },
    { OpCode::OP_BW_OR_ASSIGN, "BW_OR_ASSIGN" },
    { OpCode::OP_BW_XOR_ASSIGN, "BW_XOR_ASSIGN" },
    { OpCode::OP_BW_LEFT_SHIFT_ASSIGN, "BW_LEFT_SHIFT_ASSIGN" },
    { OpCode::OP_BW_RIGHT_SHIFT_ASSIGN, "BW_RIGHT_SHIFT_ASSIGN" },

    // Values
    { OpCode::OP_IDENTIFIER, "IDENTIFIER" },
    { OpCode::OP_CONSTANT, "CONSTANT" },

    // Keywords
    { OpCode::OP_IF, "IF" },
    { OpCode::OP_IF_ELSE, "ELSE" },
    { OpCode::OP_GOTO, "GOTO" },
    { OpCode::OP_RETURN, "RETURN" },

    // Function
    { OpCode::OP_FUNCTION, "FUNCTION" },

    // Markers
    { OpCode::OP_SCOPE_BEGIN, "SCOPE_BEGIN" },
    { OpCode::OP_SCOPE_END, "SCOPE_END" },

    { OpCode::OP_AND_BEGIN, "AND_BEGIN" },
    { OpCode::OP_OR_BEGIN, "OR_BEGIN" },

    { OpCode::OP_IF_END, "IF_END" },
    { OpCode::OP_LABEL, "LABEL" },

    // Discard
    { OpCode::OP_DISCARD, "DISCARD" },

    // Error
    { OpCode::OP_ERROR, "ERROR" },
};
#endif // OP_CODE
