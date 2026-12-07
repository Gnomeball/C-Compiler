/**
 * \file tacky-export.hpp
 * \author Gnomeball
 * \brief A file outlining the tacky-export class, used to export Tacky to a file
 * \version 0.1
 * \date 2026-12-6
 */

#ifndef TACKY_EXPORT
#define TACKY_EXPORT

#include <array>
#include <fstream>
#include <iostream>
#include <list>
#include <ostream>
#include <string>
#include <stdexcept>

#include "../types/tacky.hpp"

class TackyExport {

    private:

        /**
        * \brief A list of Tacky built by this Tackifier
        */
        std::list<Tacky> *tacky;

        /**
        * \brief Path to export Tacky to, if requested.
        */
        std::string *tacky_path{};

        using CsvRow = std::array<std::string, 7>;

        /**
         * \brief Get the operand role string for a given VariableType
         *
         * @param type A VariableType
         *
         * @return A string representing the operand role
         */
        static std::string operand_role(const VariableType type) {
            switch (type) {
                case VariableType::IMM:   return "CONST";
                case VariableType::TMP:   return "TMP";
                case VariableType::LABEL: return "LABEL";
                default: throw std::invalid_argument("Unsupported operand type");
            }
        }

        /**
         * \brief Return the stable operation spelling used by the CSV format.
         */
        static std::string operation_name(const TackyOp op) {
            switch (op) {
                case TackyOp::TACKY_COMPLEMENT:         return "COMPLEMENT";
                case TackyOp::TACKY_NEGATE:             return "NEG";
                case TackyOp::TACKY_NOT:                return "NOT";
                case TackyOp::TACKY_ADD:                return "ADD";
                case TackyOp::TACKY_SUBTRACT:           return "SUBTRACT";
                case TackyOp::TACKY_MULTIPLY:           return "MULTIPLY";
                case TackyOp::TACKY_DIVIDE:             return "DIVIDE";
                case TackyOp::TACKY_MODULO:             return "MODULO";
                case TackyOp::TACKY_BW_AND:             return "BW_AND";
                case TackyOp::TACKY_BW_OR:              return "BW_OR";
                case TackyOp::TACKY_BW_XOR:             return "BW_XOR";
                case TackyOp::TACKY_BW_LEFT_SHIFT:      return "BW_LEFT_SHIFT";
                case TackyOp::TACKY_BW_RIGHT_SHIFT:     return "BW_RIGHT_SHIFT";
                case TackyOp::TACKY_JUMP_IF_ZERO:       return "JUMP_IF_ZERO";
                case TackyOp::TACKY_JUMP_IF_NOT_ZERO:   return "JUMP_IF_NOT_ZERO";
                case TackyOp::TACKY_JUMP:               return "JUMP";
                case TackyOp::TACKY_LABEL:              return "LABEL";
                case TackyOp::TACKY_COPY:               return "COPY";
                case TackyOp::TACKY_EQUAL:              return "EQUAL";
                case TackyOp::TACKY_NOT_EQUAL:          return "NOT_EQUAL";
                case TackyOp::TACKY_LESS_THAN:          return "LESS_THAN";
                case TackyOp::TACKY_GREATER_THAN:       return "GREATER_THAN";
                case TackyOp::TACKY_LESS_THAN_EQUAL:    return "LESS_THAN_EQUAL";
                case TackyOp::TACKY_GREATER_THAN_EQUAL: return "GREATER_THAN_EQUAL";
                case TackyOp::TACKY_RETURN:             return "RETURN";
                case TackyOp::TACKY_FUNCTION:           return "FUNCTION";
                case TackyOp::TACKY_ERROR:              break;
            }
            throw std::invalid_argument("Unsupported Tacky operation");
        }

        /**
         * \brief Write one seven-field CSV row, escaping every field as required.
         */
        static void write_row(std::ostream& output, const CsvRow& fields) {
            for (std::size_t i = 0; i < fields.size(); ++i) {
                if (i != 0) output << ',';

                const std::string& field = fields[i];
                if (field.find_first_of(",\"\r\n") == std::string::npos) {
                    output << field;
                    continue;
                }

                output << '"';
                for (const char character : field) {
                    if (character == '"') output << '"';
                    output << character;
                }
                output << '"';
            }
            output << '\n';
        }

    public:

        /**
         * Constructor for the TackyExport class.
         *
         * @param tacky The list of Tacky instructions to export
         * @param tacky_path The path to the output file
         */
        TackyExport(std::list<Tacky> *tacky, std::string *tacky_path)
            : tacky{tacky}, tacky_path{tacky_path} {}

        /**
         * Runs the export process.
         *
         * @return 0 on success, 1 if errors are found.
         */
        int export_tacky() const {
            // First, check for errors
            for (Tacky& instruction : *this->tacky) {
                if (instruction.get_op() == TackyOp::TACKY_ERROR) {
                    std::cerr << "Error: Tacky contains errors; could not export" << std::endl;
                    return 1;
                }
            }

            std::ofstream output(*tacky_path);

            // Identify the standalone Tacky CSV format version, then its columns.
            output << "TACKY,1" << std::endl;
            output << "operation,src_a_role,src_a,src_b_role,src_b,dest_role,dest" << std::endl;

            // And now, the Tacky
            for (Tacky& instruction : *this->tacky) {
                switch (const TackyOp op = instruction.get_op()) {
                    case TackyOp::TACKY_COMPLEMENT:
                    case TackyOp::TACKY_NEGATE:
                    case TackyOp::TACKY_NOT:
                    case TackyOp::TACKY_COPY:
                    case TackyOp::TACKY_JUMP_IF_ZERO:
                    case TackyOp::TACKY_JUMP_IF_NOT_ZERO:
                        write_row(output, {operation_name(op),
                                           operand_role(instruction.get_src_a_type()), instruction.get_src_a(),
                                           "", "",
                                           operand_role(instruction.get_dest_type()), instruction.get_dest()});
                        break;

                    case TackyOp::TACKY_ADD:
                    case TackyOp::TACKY_SUBTRACT:
                    case TackyOp::TACKY_MULTIPLY:
                    case TackyOp::TACKY_DIVIDE:
                    case TackyOp::TACKY_MODULO:
                    case TackyOp::TACKY_BW_AND:
                    case TackyOp::TACKY_BW_OR:
                    case TackyOp::TACKY_BW_XOR:
                    case TackyOp::TACKY_BW_LEFT_SHIFT:
                    case TackyOp::TACKY_BW_RIGHT_SHIFT:
                    case TackyOp::TACKY_EQUAL:
                    case TackyOp::TACKY_NOT_EQUAL:
                    case TackyOp::TACKY_LESS_THAN:
                    case TackyOp::TACKY_GREATER_THAN:
                    case TackyOp::TACKY_LESS_THAN_EQUAL:
                    case TackyOp::TACKY_GREATER_THAN_EQUAL:
                        write_row(output, {operation_name(op),
                                           operand_role(instruction.get_src_a_type()), instruction.get_src_a(),
                                           operand_role(instruction.get_src_b_type()), instruction.get_src_b(),
                                           operand_role(instruction.get_dest_type()), instruction.get_dest()});
                        break;

                    case TackyOp::TACKY_JUMP:
                    case TackyOp::TACKY_LABEL:
                    case TackyOp::TACKY_RETURN:
                        write_row(output, {operation_name(op),
                                           operand_role(instruction.get_src_a_type()), instruction.get_src_a(),
                                           "", "", "", ""});
                        break;

                    case TackyOp::TACKY_FUNCTION:
                        write_row(output, {operation_name(op), "FUNCTION", instruction.get_src_a(),
                                           "", "", "", ""});
                        break;

                    case TackyOp::TACKY_ERROR:
                        break; // Rejected before opening the output file.
                }
            }

            return 0;
        }

};

#endif // TACKY_EXPORT
