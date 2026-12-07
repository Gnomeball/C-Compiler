#!/usr/bin/env python3

import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Optional

parser = argparse.ArgumentParser(prog='compiler')

COMPILER_PATH = Path(__file__).resolve().parent / "bin" / "compiler"

def setup_args():
    """Set up the command-line arguments for the compiler.

    Registers and returns the command-line arguments for the compiler.
    """
    parser.add_argument('file', help='The input file')

    parser.add_argument('--lex',      help='Stop after lexing the input file',                 action='store_true')
    parser.add_argument('--parse',    help='Stop after Parsing the input file',                action='store_true')
    parser.add_argument('--validate', help='Stop after Semantically Analysing the input file', action='store_true')
    parser.add_argument('--tacky',    help='Stop after Tackifying the input file',             action='store_true')
    parser.add_argument('--assemble', help='Stop after Assembling the input file',             action='store_true')
    parser.add_argument('--codegen',  help='Stop after Compiling the input file',              action='store_true')

    tacky_mode = parser.add_mutually_exclusive_group()
    tacky_mode.add_argument('--tacky-export', help='Export Tacky to a sibling CSV file', action='store_true')
    tacky_mode.add_argument('--tacky-resume', help='Resume from the specified Tacky file')

    parser.add_argument('--keep-assembly', help='Don\'t delete the assembly file after compilation', action='store_true')

    return parser.parse_args()

def do_preprocess(source_file: Path) -> int:
    """Runs the clang preprocessor against the source file.

    Writes a sibling `.i` file using the same file name, preserving
    comments but dropping line commands, and returns the exit code.

    Args:
        :param source_file: The source file to preprocess.
    """
    flags = [
        "--preprocess",          #? only preprocess the file
        "--no-line-commands",    #? leaving line commands out
        "--comments",            #? but leaving comments in
        "--traditional",         #? whilst not chomping the empty lines
        "-Wno-invalid-pp-token", #? and don't then complain about apostrophes in comments lol
    ]
    preprocessed_file = source_file.with_suffix(".i")
    ret = subprocess.run(["clang", *flags, str(source_file), "-o", str(preprocessed_file)])
    return ret.returncode

def do_compile(source_file: Path, stage: Optional[str] = None,
               tacky_export: bool = False,
               tacky_resume: bool = False, tacky_resume_path: str = "empty") -> int:
    """Runs the compiler against the preprocessed source file.

    Runs the compiler against the preprocessed source file, producing a
    sibling `.asm` file using the same file name, returning the exit code.
    The `.i` file is always removed, regardless of exit code.

    The `.asm` file is only produced if the compiler reaches the code generation stage.

    Args:
        :param source_file: The source file to compile.
        :param stage: The stage to stop after, or None to run the full pipeline.
        :param tacky_export: True if we want to export the tacky file.
        :param tacky_resume: True if we want to resume from a tacky file.
        :param tacky_resume_path: The path to resume from, if provided.

    Returns:
        int: 0 if compilation succeeded, non-zero otherwise.
    """
    preprocessed_file = source_file.with_suffix(".i")
    args = [str(COMPILER_PATH), str(preprocessed_file)]

    if stage is not None:
        args.append(stage)

    # if we are to export the tacky file, ensure to include the arguments
    if tacky_export:
        args.extend(["--export-tacky"])
    # equally, if we are to resume from a tacky file, ensure to include those
    elif tacky_resume:
        args.extend(["--import-tacky", tacky_resume_path])

    try:
        ret = subprocess.run(args)
        return ret.returncode
    finally:
        if preprocessed_file.exists():
            preprocessed_file.unlink()

def do_assemble(source_file: Path, keep_assembly: bool) -> int:
    """Runs the clang assembler against the output file.

    Runs clang against the output file, producing an executable file, which will match
    the source file's path but without any extension, returning clang's exit code. It
    then attempts to clean up the `.asm` file, unless keep_assembly is true.

    Args:
        :param source_file: The source file to assemble.
        :param keep_assembly: Whether to keep the assembly file after assembly.
    """
    assembly_file = source_file.with_suffix(".asm")
    executable_file = source_file.with_suffix("")
    flags = ["-arch", "x86_64"] if sys.platform == "darwin" else []
    ret = subprocess.run(["clang", *flags, "-x", "assembler", str(assembly_file), "-o", str(executable_file)])

    # # Works on Arch / Manjaro Linux, and is kind of cool if you don't want to invoke clang twice
    # # Assemble and Link the file
    # with tempfile.TemporaryDirectory() as tmp:
    #     object_file = Path(tmp) / "output.o"
    #     ret = subprocess.run(["as", "--64", str(assembly_file), "-o", str(object_file)])
    #     if ret.returncode == 0:
    #         lib = Path("/usr/lib")
    #         ret = subprocess.run([
    #             "ld", "-o", str(executable_file),
    #             "-dynamic-linker", "/lib64/ld-linux-x86-64.so.2",
    #             str(lib / "crt1.o"), str(lib / "crti.o"),
    #             str(object_file), "-L" + str(lib), "-lc", str(lib / "crtn.o"),
    #         ])

    # remove the assembly file
    if not keep_assembly and assembly_file.exists():
        assembly_file.unlink()
    return ret.returncode

def main():
    """Main entry point for the compiler.

    Begins by checking if the input file exists, and is a file, and that clang is on the PATH.
    If any of these checks fail, the compiler stops and returns a non-zero exit code.  Otherwise,
    executes the compiler stages as specified. If a stage flag is supplied, compilation stops
    at the earliest selected stage; without one, the full pipeline runs and the result is linked.
    If a stage fails, the compiler stops and returns a non-zero exit code. If all stages succeed,
    the compiler returns 0.
    """

    # setup the arguments
    args = setup_args()

    # ensure the input file actually exists
    source_file = Path(args.file)
    if not source_file.is_file():
        print(f"Input file not found : {args.file}", file=sys.stderr)
        return 1

    # Define stages; the earliest selected stage is the stop point.
    stage_options = ("--lex", "--parse", "--validate", "--tacky", "--assemble", "--codegen")
    stage_flags = (args.lex, args.parse, args.validate, args.tacky, args.assemble, args.codegen)
    stage = next(
        (option for option, enabled in zip(stage_options, stage_flags) if enabled),
        None,
    )
    stage_number = stage_options.index(stage) + 1 if stage is not None else len(stage_options)

    # check if we are trying to export the tacky file, but before we even reach that stage
    if args.tacky_export:
        if stage_number < 4:
            print("Cannot export tacky file before tacky stage", file=sys.stderr)
            return 1

    # check if clang exists and can be used
    if shutil.which("clang") is None:
        print("clang not found, cannot continue", file=sys.stderr)
        return 1

    # pre-process the file before we do anything
    ret = do_preprocess(source_file)
    if ret != 0:
        preprocessed_file = source_file.with_suffix(".i")
        if preprocessed_file.exists():
            preprocessed_file.unlink()
        return ret

    # run the compiler
    ret = do_compile(
        source_file, stage,
        tacky_export=bool(args.tacky_export),
        tacky_resume=bool(args.tacky_resume),
        tacky_resume_path=args.tacky_resume or "empty",
    )

    # If a stage was selected, do not link the generated assembly.
    if stage is not None or ret != 0:
        return ret
    # print(f"Python ret value = {ret}")

    # otherwise, assemble the result
    return do_assemble(source_file, args.keep_assembly)

if __name__ == "__main__":
    raise SystemExit(main())

