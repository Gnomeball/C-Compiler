# Changelog

All notable changes to this project will be documented in this file.

### In progress

Chapter 8, eventually

### Stretch Goals

Stretch Goals, listed in order of how achievable I think they might be:

- [x] Proper Error Handling, perhaps not quite to the level of clang, but at the very least something that gives an indication of where, and what, the error(s) might be.

Done! (now I just have to maintain it)

- [x] Literate Commenting, not quite to the extent that Knuth envisioned, but commenting that at least tries to maximise human readability even for those unfamiliar with programming language syntax.

Significantly done; though will always remain work in progress.

- [ ] Stand-alone Tacky output, which would be invoked with a `tacky-out` flag, and would output a `.tacky` file that can also be used as input for the Compiler.  This would then also necessitate a new control flow for the back end of the Compiler, for which the input would skip earlier stages.

Half done; output yes, resuming no.

- [ ] Target `arm64` in addition to `x86_64`.  This would require a change in the back end pipline of the compiler, whereby after the initial Tackify stage the compiler would instead invoke specific copies of the clean-up, compiler, and codegen stages which would target the requested architecture.

Not yet.

#### 2026-12-6

Standalone Tacky output has been added, alongside the necessary CLI flags, and a test suite to confirm I broke nothing.  It's totally useless at the moment though because the compiler doesn't support resuming from this Tacky.. that's next.

#### 2026-12-5

Stretch goals .. really big ones.

Starting very small though; a small bodge in the tacky class that saw me hard coding the $-prefix to variables has been shifted back into the compiler class.  

This is step one in a very long list between where we currently are; a quite heavily bonded compiler that can only take as input sanitised C code, and can only output x86_64 assembly, to one that can also output fully verified and validated tacky code, and also resume compilation from that very same code.  

Previously this was considered as standalone bytecode output, because I know other languages that use bytecode representations rather than abstract syntax trees also have this.  However, as the bytes here aren't really bytes, they're just another intermediate representation labelled as bytes, it no longer makes sense for this to be the cut-off point, and to instead shift this back to the Tacky stage.  Making this output not x86 specific also opens up the option to introduce a different backend (no idea what that looks like yet) which could target alternate architectures.

In my head, these steps are as such;

1. Make the Tacky class not overly specific on x86 syntax
2. Allow the Tacky to be output as an optional end-point for the compiler
3. Allow the compiler to take this Tacky as input and resume compilation from it
4. Modify or create a new backend that allows the targeting of multiple architectures

I think I'll also need to create a secondary testing framework that lives closer to my own codebase to help verify all of this, as the one created for use with the book currently expects x86; it may be possible to fork and modify it, I'm not sure though.  Regardless I will definitely need some automation to test Tacky export and resumption.

### Chapters Six and Seven Complete - 2026-12-5

Another late night session, another chapter finished; if statements, conditional operators, goto, labels, and scopes now have the required tacky support, and we're passing all of the tests;

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 7 --extra-credit --verbose
..........................................................................................................................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 298 tests in 23.362s

OK
```

We can also *technically* compile loops, although they're extremely cursed ...

```c
int main(void) {
    int a = 1;
    runs_five_times:
    if (a == 6) {
        goto structured_programming;
    } else {
        a += 1;
        goto runs_five_times;
    }
    structured_programming: return a;
}
```

... chapter 8 will of course allow this to be done properly.

I may work on stand-alone byte output before I attack that though, so I can finally tick off the third of my stretch goals; I do need to work out how that's going to work though.. currently I envisage a flag that will stop the compiler at a point to output some kind of file (have yet to decide the layout), and then some clever logic on the way in that allows the compiler to detect if it's being fed C, or bytes - it does need some thought though.

#### 2026-12-4

Semantic validation has been updated to support if statements, conditional operators, goto, labels, and scopes.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 7 --stage validate --extra-credit --verbose
..........................................................................................................................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 298 tests in 18.011s

OK

```

And honestly, it's somehow quite readable; but I guess that's just the power of postfix - everything's a stack!

```c
int main(void) {
    int a = 5;
    goto thing;
    if (a == 5) {
        return 0;
    }
    thing: return 1;
}
```

```asm
Byte [Op: FUNCTION, Identifier: main]
Byte [Op: SCOPE_BEGIN]
Byte [Op: DECLARE, Identifier: var.a.0]
Byte [Op: IDENTIFIER, Value: var.a.0]
Byte [Op: CONSTANT, Value: 5]
Byte [Op: ASSIGN]
Byte [Op: DISCARD]
Byte [Op: GOTO, Value: lbl.thing.1]
Byte [Op: IDENTIFIER, Value: var.a.0]
Byte [Op: CONSTANT, Value: 5]
Byte [Op: EQUAL]
Byte [Op: IF]
Byte [Op: SCOPE_BEGIN]
Byte [Op: CONSTANT, Value: 0]
Byte [Op: RETURN]
Byte [Op: SCOPE_END]
Byte [Op: IF_END]
Byte [Op: LABEL, Value: lbl.thing.1]
Byte [Op: CONSTANT, Value: 1]
Byte [Op: RETURN]
Byte [Op: SCOPE_END]
```

#### 2026-12-2

The grammar has been extended to cover if statements, conditional operators, and everyone's favourite keyword; the parser has also been extended to support these, and as such;

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 7 --stage parse --extra-credit --verbose
..........................................................................................................................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 298 tests in 17.807s

OK
```

.. lots of dots now :p

#### 2026-11-30

Chapter 6 only adding singular statement if statements wasn't really entirely to my liking, especially as you then add compound statements to them in chapter 7, so I've decided I shall be attacking them together.  With that said, and a tokeniser that's already way too overbuilt, grammar rules have been updated to support both chapters 6 and 7.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 7 --stage lex --extra-credit --verbose
..........................................................................................................................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 298 tests in 17.471s

OK
```

Work may or may not continue during this year's AoC, idk yet.

### Chapter Five Complete - 2026-11-30

Chapter Five's full test suite now passes.

Seems the book wasn't lying about not needing too many updates to the Tacky phase in this chapter, most of it was fairly straightforward.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 5 --extra-credit --verbose
...........................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 203 tests in 16.734s

OK

```

Additionally, the error-handler now covers the Tackifier, and all of its possible errors now have defined types and messages - yay, that's a stretch goal done!

... and just in time for this year's Advent of Code!

#### 2026-11-29

We now have semantic analysis, and variable resolution; declarations and assignments are checked, so this now fails;

```c
int main(void) {
    a = 5;
    int a;
    return a;
}
```

```shell
Nymph → ~/D/C/P/C-Compiler $ ./compiler.py ./test/test.c
Byte [Op: FUNCTION, Identifier: main]
Byte [Op: ERROR, Error: Variable with label 'a' not yet declared]
Byte [Op: IDENTIFIER, Value: a]
Byte [Op: CONSTANT, Value: 5]
Byte [Op: ASSIGN]
Byte [Op: DISCARD]
Byte [Op: DECLARE, Identifier: var.a.0]
Byte [Op: IDENTIFIER, Value: var.a.0]
Byte [Op: RETURN]
Error | Variable with label 'a' not yet declared
      |
    2 |     a = 5;
      |     ^
1 errors found.
```

Next up, tacky ... always the scariest phase.

#### 2026-11-28 (again)

Chapter fives extra Credit stuff has been done, even though we can still only parse stuff.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 5 --stage parse --extra-credit --verbose
...........................................................................................................................................................................................................
----------------------------------------------------------------------
Ran 203 tests in 11.866s

OK
```

Not too difficult, though for reasons of sanity I decided to split the increment and decrement operators into both prefix and postfix versions, just to make the parsing a little bit easier to understand.  Both the grammar and parser have again been updated with even more rules and functions to accommodate these.

#### 2026-11-28

That wasn't as tricky as I thought it might be; the grammar has been extended, and with it with have new op-codes and a slightly different parser arrangement to align with it - gone is `parse_return` and in its place we have `parse_statement` and `parse_declaration`, etc.  

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 5 --stage parse --verbose
...................................................................................................................................................
----------------------------------------------------------------------
Ran 147 tests in 8.508s

OK
```

Documentation has also been updated to match.

### Chapter Four Complete - 2026-11-28

Technically "tomorrow" I guess, but uhh, extending the error handler to the parser wasn't too bad, and actually quite a small job.  Bytes now carry a length, and can print out their diagnostics nicely.

```c++
// extra_junk.c
int main5(void)
{
    return 2;
}
// A single identifier outside of a declaration isn't a valid top-level construct
foo
```

```shell
Nymph → ~/D/C/P/C-Compiler $ ./compiler.py ./tests/tests/chapter_1/invalid_parse/extra_junk.c
Error | Unexpected token after function declaration
      |
    6 | foo
      | ^~~
1 errors found.
```

There are possibly extra errors that can be found, such as the fact that file doesn't have a `main`, but for the moment this compiler doesn't actually check what the identifier is, merely that it exists.

Not sure what, if anything needs to be done with regard to errors that propagate all the way through to the Tacky phase, because these ought to be caught and handled prior to generation, and I know there's going to be a semantic analysis phase there soon too, which may be able to catch some.  As such, I'll consider the error handling currently the best it can be.

With that said I see no reason not to move onto chapter five, which is where the real fun begins.. because variables is usually the point at which I've fallen over when writing interpreters in the past, and I'd really quite like to get beyond them this time.

#### 2026-11-27 

Documentation, documentation, documentation.

Every source file has been looked at and gone over with several fine tooth combs to dramatically increase the documentation coverage.  Alongside this the previously very rough tacky.md file has been re-written, and now lives alongside respective versions for byte and assembly, each of which now adequately detail their types and give an overview of how they currently work .. the hard part will be remembering to update these as I go.  Alongside these the pipeline and planning documents that first helped me get my head around the logic have been re-written and much better detail the overall scope.

The raku driver has now also been deprecated and removed, as it was never really kept up to date.

Next step will be to continue the error handling expansion to cover the parser .. which I may or may not look at tomorrow (certainly not procrastinating chapter five).

#### 2026-11-26

Error handling! We have some at last!

Firstly, we have a new error-type enum class, which exists mostly as a way to define and document the types, and to reduce duplication across the code base.

Secondly, the Tokeniser class has been significantly updated to handle the new errors, as well as properly print out error locations, including for unterminated block comments (really confused me for a while), as well as the much wider gamut of constants the grammar can now define. 

Some errors only appear when invoking the compiler directly, like the block comment one, because clang's pre-processor catches it first.

```c++
int main (void) {
    return 1foo;
} /*
```

```shell
Nymph → ~/D/C/P/C-Compiler $ ./bin/compiler test/test.c False 5
Error | Unsupported Numeric Literal
      |
    2 |     return 1foo;
      |            ^~~~
Error | Unterminated Block Comment
      |
    3 | } /*
      |   ^~
2 errors found.
```

Everything is still only `int`, but it can now resolve octal, decimal, and hex.  For the moment these are all converted back to decimal in the parser (which seemed the best place to put it (it may also live there for a very long time, as I'm pretty sure I won't be seeing floating point for many hundreds of pages yet, and with the usually glacial pace I make progress on this, that might be 2030, who knows)).

Tests also still pass, which is nice.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 4 --extra-credit --verbose
.........................................................................................................................
----------------------------------------------------------------------
Ran 121 tests in 9.953s

OK
```

#### 2026-11-25

First pass over Chapter Four; all tests, including Extra Credit, pass.

Parsing wasn't too bad, tackifying is where my head started to scramble .. and compiling really threw me for a few hours.

```shell
Nymph → ~/D/C/P/C/tests $ ./test_compiler ../compiler.py --chapter 4 --extra-credit --verbose
.........................................................................................................................
----------------------------------------------------------------------
Ran 121 tests in 10.209s

OK
```

Code is rather messy however, and I will be cleaning it up before I consider Chapter Four actually complete.

May also consider further error handling (if I can work out how that needs to work), as well as shoring up the documentation.

#### 2026-11-24

Fixed a bug in the compiler's assembly output, whereby some mov lines prior to a shist instruction were being duplicated.  I'm not sure yet if my approach here of moving the left value into eax prior to the rest of the logic is smart or silly, but I'm sure I'll find out fairly soon.

### Chapter Three Complete (including Extra Credit) - 2026-11-24

Aside from veritably scrambling my brain over the shift operations, which probably took me over an hour of back and forth between the code and the docs, the extra credit stuff wasn't actually too tricky.

```shell
gnome@Styx tests % ./test_compiler ../compiler.py --chapter 3 --bitwise --verbose
..............................................................................
----------------------------------------------------------------------
Ran 78 tests in 17.878s

OK
```

#### 2026-11-24 (again)

Add, Multiply, Divide, and Modulus operations have been implemented, and Chapter 3 is now technically complete.

```shell
```sh
gnome@Styx tests % ./test_compiler ../compiler.py --chapter 3 --verbose
..................................................................
----------------------------------------------------------------------
Ran 66 tests in 13.969s

OK
```

Next up, Extra Credit - at which point I will consider Chapter 3 actually complete.

#### 2026-11-24

Modified the compiler driver so that I can run it on both my Linux desktop, and my MacBook, now without needing to first change my terminal architecture from arm64 to x86_64.

Additionally, the GitHub workflow now runs the compiler tests.

#### 2026-08-22

Extended the Parser to accept binary tokens, as well as introduced precedence parsing for expressions.

```sh
gnome@Styx tests % ./test_compiler ../compiler.py --chapter 3 --stage parse  --verbose
..................................................................
----------------------------------------------------------------------
Ran 66 tests in 8.548s

OK
```

#### 2026-06-07

Extended the Byte class so they can keep track of their locations, as well as extended error handling to the parser.  Main is also slightly cleaner.

#### 2026-06-06

Further clean up of some stuff, still not ready to attack the next chapter though.

#### 2026-05-02

Pushed some stuff I previously did but forgot to commit, related to error handling, but I can't say exactly what it does.. it's been too long since I looked at this.

#### 2025-12-22

Moved error printing up to the handler class and now the error class now feels a bit like a silly wrapper.. still, it's relatively clean.

#### 2025-12-21 (again)

Error Handling has been moved to a seperate class..

.. I don't think I'm happy with it though, probably the colour directives need to be up in the handler class, and instead of passing the line text in we just print everything there.. but that means more getters.. it's all a bit of a mess.

Really ought to clean up my todos soon

#### 2025-12-21

Started work on some actual error handling (using Clang as my inspiration), so far only for errors caught during Tokenisation, and I think it's a good start, althoulgh I probably want to be moving it into a seperate class so that I can run through Parsing even if I do find Tokenisation errors and report on all of them at the same time.  I'm also thinking of making the optional 'void' keyword a warning, so that I technically have the start of some warning output too, but that can wait until I add error handling to the Parser, probably over the next few days.

.. I really ought to document all of these changes too, I'm slacking.

```c
// File:

int main(@void) {
    // Hello!
    return 1foo;
}

// Output:

Error | Unrecognised Character
      |
    1 | int main(@void) {
      |          ^
Error | Malformed Constant
      |
    3 |    return 1foo;
      |           ^
2 errors found.
```

### Chapter Two Complete - 2025-12-20

- [x] The Everything - not entirely sure the output is memory safe still, but it passes

Last nights wavebrain has been cleaned up and implemented in a slightly better way, and at the same time I have also removed the ast stuff because I just don't want it right now, chapter two tests are also passing, which honestly surprises me as I was expecting at least a few to fail, but uhh .. I guess chapter two is complete?

```sh
Styx → ~/D/C/G/C/tests $ ./test_compiler ../compiler.py --chapter 2 --verbose
...........................................
----------------------------------------------------------------------
Ran 43 tests in 15.254s

OK
```

#### 2025-12-19

Wavebrain has occured, and I now finally have an idea of how to populate register addresses for temporary variables, I just need to work on the 'scratch' register logic for which I'll likely just split out my clean up logic into a new class, and have it as a kind of sub-phase of my Instruction generation (primarily for reasons of keeping stuff seperate, and maintining the 'everything is a list' aproach that I have built upon so far).

Work on the AST Parser is also likely temporarily abandoned at this point, as I return to focus on my primary aims of keeping this as a Bytecode compiler, but I don't know, I may yet introduce it as an option (though I also would not be surprised if I were to extract the logic into a seperate branch).

#### 2025-12-16

Beginnings of an AST Parser have been added, it can correctly parse and generate trees for extremely simple files, but I don't believe it would currently pass the chapter one tests, and it also doesn't compile witnout warnings yet because there is essenially no error checking.  So there's still a lot of work to do, but for now I'm committing what I have, and will clecn it up another time.

#### 2025-12-13

Lots more documentation; to my understanding everything currently present in the code base now has at the very least a doc comment, but we are still lacking a lot of logic comments, and the code is far from literate.

The code generation phase has also been re-factored to be a bit smarter, we now convert the Instructions to a vector, so we can now use index access; this isn't particularly useful at the moment, but I think in time it might be; and the whole thing now opens up into separate functions to add in future additions.  Next up will be a final clean up pass on all the chapter one code, so that I may tick that final box above and finally remove the list.

#### 2025-12-12

Fixed bug in the parser where negative constants were not being correctly parsed, and also added negate and complement operations to the assembly back end, though they do not produce valid output yet (I need to introduce variable / register mapping)

Documentation documentation documentation, not all of it, but a lot more classes and functions are now documented (outstanding are still the Parser, Tackify, and Compiler classes)

### Chapter One Complete - 2025-12-11

Woops I forgot again, but with Advent of Code this year being shortened I've found myself wanting extra stuff to work on, and I remembered this; I have patched up some stuff in the Parser, so we now pass the chapter two parsing tests.

Finally got around to re-adding the codegen stage for at least the Chapter one stuff, so for the first time since October last year this compiler actually does something! (I have also realised that because I am on Apple Silicon I need to do an architecture swap each time I want to run this stage or it's tests)

```sh
Styx → ~/D/C/G/C/tests $ ./test_compiler ../compiler.py --chapter 1 --verbose
........................
----------------------------------------------------------------------
Ran 24 tests in 7.641s

OK
```

#### 2025-08-10

Long overdue relook at this; introduced a Tackify class, which does I think what's needed thus far - still failing tests however, which I'll try to work on tomorrow.

#### 2024-10-25

As a bit of fun I've written a second compiler driver, this time in Raku; it's quite a bit slower than the Python version.

#### 2024-10-24

Parser has been completely re-written.  Much like the Tokeniser it is now a stand-alone class that fully encapsulates its entire functionality - next up I will be focusing on proper error handling, and print-out, for the stages thus far cleaned up.

#### 2024-10-22

Tokeniser has been completely re-written, and is now a stand-alone class that greatly simplifies the wider control flow, and will be the start of my attempt to make this a bit more modular - next up will be the Parser.

#### 2024-10-14

Chapter one 'complete', it does everything it needs to and nothing that it shouldn't, but it's fairly rough around the edges and needs a lot of tidying up.

