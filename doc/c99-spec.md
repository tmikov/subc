```
Reference number
ISO/IEC 9899:1999(E)
```
```
©ISO/IEC 1999
```
## INTERNATIONAL

## STANDARD

# ISO/IEC

# 9899

```
Second edition
1999-12-
```
## Programming languages — C

Langages de programmation — C

```
Processed and adopted by ASC the National Committee for
Information Technology Standards (NCITS) and approved by
ANSI as an American National Standard.
Date of ANSI Approval: 5/22/
Published by American National Standards Institute,
11 West 42nd Street, New York, New York 10036
Copyright 2000 by Information Technology Industry Council
(ITI). All rights reserved.
These materials are subject to copyright claims of International
Standardization Organization (ISO), International Electrotechnical
Commission (IEC), American National Standards Institute (ANSI),
and Information Technology Industry Council (ITI). Not for resale.
No part of this publication may be reproduced in any form,
including an electronic retrieval system, without the prior written
permission of ITI. All requests pertaining to this standard should be
submitted to ITI, 1250 Eye Street NW, Washington, DC 20005.
Printed in the United States of America
```

ISO/IEC 9899:1999(E)

```
PDF disclaimer
This PDF file may contain embedded typefaces. In accordance with Adobe's licensing policy, this file may be printed or viewed but shall not
be edited unless the typefaces which are embedded are licensed to and installed on the computer performing the editing. In downloading this
file, parties accept therein the responsibility of not infringing Adobe's licensing policy. The ISO Central Secretariat accepts no liability in this
area.
Adobe is a trademark of Adobe Systems Incorporated.
Details of the software products used to create this PDF file can be found in the General Info relative to the file; the PDF-creation parameters
were optimized for printing. Every care has been taken to ensure that the file is suitable for use by ISO member bodies. In the unlikely event
that a problem relating to it is found, please inform the Central Secretariat at the address given below.
```
© ISO/IEC 1999
All rights reserved. Unless otherwise specified, no part of this publication may be reproduced or utilized in any form or by any means, electronic
or mechanical, including photocopying and microfilm, without permission in writing from either ISO at the address below or ISO's member body
in the country of the requester.
ISO copyright office
Case postale 56·CH-1211 Geneva 20
Tel. + 41 22 749 01 11
Fax + 41 22 734 10 79
E-mail copyright@iso.ch
Web [http://www.iso.ch](http://www.iso.ch)
Printed in Switzerland

ii © ISO/IEC 1999 – All rights reserved


## ©ISO/IEC ISO/IEC 9899:1999 (E)

### Contents

Foreword ............................. xi







   - 1. Scope Introduction ............................xiv
   - 2. Normative references
   - 3. Terms, definitions, and symbols
   - 4. Conformance
   - 5. Environment
      - 5.1 Conceptual models
         - 5.1.1 Translation environment
         - 5.1.2 Execution environments
      - 5.2 Environmental considerations
         - 5.2.1 Character sets
         - 5.2.2 Character display semantics
         - 5.2.3 Signals and interrupts
         - 5.2.4 Environmental limits
- 6. Language
      - 6.1 Notation
      - 6.2 Concepts
         - 6.2.1 Scopes of identifiers
         - 6.2.2 Linkages of identifiers
         - 6.2.3 Name spaces of identifiers
         - 6.2.4 Storage durations of objects
         - 6.2.5 Types
         - 6.2.6 Representations of types
         - 6.2.7 Compatible type and composite type
      - 6.3 Conversions
         - 6.3.1 Arithmetic operands
         - 6.3.2 Other operands
      - 6.4 Lexical elements
         - 6.4.1 Keywords
         - 6.4.2 Identifiers
         - 6.4.3 Universal character names
         - 6.4.4 Constants
         - 6.4.5 String literals
         - 6.4.6 Punctuators
         - 6.4.7 Header names
         - 6.4.8 Preprocessing numbers
         - 6.4.9 Comments
      - 6.5 Expressions
   - 6.5.1 Primary expressions ISO/IEC 9899:1999 (E) ©ISO/IEC
   - 6.5.2 Postfix operators
   - 6.5.3 Unary operators
   - 6.5.4 Cast operators
   - 6.5.5 Multiplicative operators
   - 6.5.6 Additive operators
   - 6.5.7 Bitwise shift operators
   - 6.5.8 Relational operators
   - 6.5.9 Equality operators
   - 6.5.10 BitwiseANDoperator
   - 6.5.11 Bitwise exclusiveORoperator
   - 6.5.12 Bitwise inclusiveORoperator
   - 6.5.13 LogicalANDoperator
   - 6.5.14 LogicalORoperator
   - 6.5.15 Conditional operator
   - 6.5.16 Assignment operators
   - 6.5.17 Comma operator
- 6.6 Constant expressions
- 6.7 Declarations
   - 6.7.1 Storage-class specifiers
   - 6.7.2 Type specifiers
   - 6.7.3 Type qualifiers
   - 6.7.4 Function specifiers
   - 6.7.5 Declarators
   - 6.7.6 Type names
   - 6.7.7 Type definitions
   - 6.7.8 Initialization
- 6.8 Statements and blocks
   - 6.8.1 Labeled statements
   - 6.8.2 Compound statement
   - 6.8.3 Expression and null statements
   - 6.8.4 Selection statements
   - 6.8.5 Iteration statements
   - 6.8.6 Jump statements
- 6.9 External definitions
   - 6.9.1 Function definitions
   - 6.9.2 External object definitions
- 6.10 Preprocessing directives
   - 6.10.1 Conditional inclusion
   - 6.10.2 Source file inclusion
   - 6.10.3 Macro replacement
   - 6.10.4 Line control
   - 6.10.5 Error directive
   - 6.10.6 Pragma directive
      - 6.10.7 Null directive ©ISO/IEC ISO/IEC 9899:1999 (E)
      - 6.10.8 Predefined macro names
      - 6.10.9 Pragma operator
   - 6.11 Future language directions
      - 6.11.1 Floating types
      - 6.11.2 Linkages of identifiers
      - 6.11.3 External names
      - 6.11.4 Character escape sequences
      - 6.11.5 Storage-class specifiers
      - 6.11.6 Function declarators
      - 6.11.7 Function definitions
      - 6.11.8 Pragma directives
      - 6.11.9 Predefined macro names
- 7. Library
   - 7.1 Introduction
      - 7.1.1 Definitions of terms
      - 7.1.2 Standard headers
      - 7.1.3 Reserved identifiers
      - 7.1.4 Use of library functions
   - 7.2 Diagnostics<assert.h>
      - 7.2.1 Program diagnostics
   - 7.3 Complex arithmetic<complex.h>
      - 7.3.1 Introduction
      - 7.3.2 Conventions
      - 7.3.3 Branch cuts
      - 7.3.4 TheCX_LIMITED_RANGEpragma
      - 7.3.5 Trigonometric functions
      - 7.3.6 Hyperbolic functions
      - 7.3.7 Exponential and logarithmic functions
      - 7.3.8 Power and absolute-value functions
      - 7.3.9 Manipulation functions
   - 7.4 Character handling<ctype.h>
      - 7.4.1 Character classification functions
      - 7.4.2 Character case mapping functions
   - 7.5 Errors<errno.h>
   - 7.6 Floating-point environment<fenv.h>
      - 7.6.1 TheFENV_ACCESSpragma
      - 7.6.2 Floating-point exceptions
      - 7.6.3 Rounding
      - 7.6.4 Environment
   - 7.7 Characteristics of floating types<float.h>
   - 7.8 Format conversion of integer types<inttypes.h>
      - 7.8.1 Macros for format specifiers
      - 7.8.2 Functions for greatest-width integer types
- 7.9 Alternative spellings<iso646.h> ISO/IEC 9899:1999 (E) ©ISO/IEC
- 7.10 Sizes of integer types<limits.h>
- 7.11 Localization<locale.h>
   - 7.11.1 Locale control
   - 7.11.2 Numeric formatting convention inquiry
- 7.12 Mathematics<math.h>
   - 7.12.1 Treatment of error conditions
   - 7.12.2 TheFP_CONTRACTpragma
   - 7.12.3 Classification macros
   - 7.12.4 Trigonometric functions
   - 7.12.5 Hyperbolic functions
   - 7.12.6 Exponential and logarithmic functions
   - 7.12.7 Power and absolute-value functions
   - 7.12.8 Error and gamma functions
   - 7.12.9 Nearest integer functions
   - 7.12.10 Remainder functions
   - 7.12.11 Manipulation functions
   - 7.12.12 Maximum, minimum, and positive difference functions
   - 7.12.13 Floating multiply-add
   - 7.12.14 Comparison macros
- 7.13 Nonlocal jumps<setjmp.h>
   - 7.13.1 Save calling environment
   - 7.13.2 Restore calling environment
- 7.14 Signal handling<signal.h>
   - 7.14.1 Specify signal handling
   - 7.14.2 Send signal
- 7.15 Variable arguments<stdarg.h>
   - 7.15.1 Variable argument list access macros
- 7.16 Boolean type and values<stdbool.h>
- 7.17 Common definitions<stddef.h>
- 7.18 Integer types<stdint.h>
   - 7.18.1 Integer types
   - 7.18.2 Limits of specified-width integer types
   - 7.18.3 Limits of other integer types
   - 7.18.4 Macros for integer constants
- 7.19 Input/output<stdio.h>
   - 7.19.1 Introduction
   - 7.19.2 Streams
   - 7.19.3 Files
   - 7.19.4 Operations on files
   - 7.19.5 File access functions
   - 7.19.6 Formatted input/output functions
   - 7.19.7 Character input/output functions
   - 7.19.8 Direct input/output functions
   - 7.19.9 File positioning functions ©ISO/IEC ISO/IEC 9899:1999 (E)
   - 7.19.10 Error-handling functions
- 7.20 General utilities<stdlib.h>
   - 7.20.1 Numeric conversion functions
   - 7.20.2 Pseudo-random sequence generation functions
   - 7.20.3 Memory management functions
   - 7.20.4 Communication with the environment
   - 7.20.5 Searching and sorting utilities
   - 7.20.6 Integer arithmetic functions
   - 7.20.7 Multibyte/wide character conversion functions
   - 7.20.8 Multibyte/wide string conversion functions
- 7.21 String handling<string.h>
   - 7.21.1 String function conventions
   - 7.21.2 Copying functions
   - 7.21.3 Concatenation functions
   - 7.21.4 Comparison functions
   - 7.21.5 Search functions
   - 7.21.6 Miscellaneous functions
- 7.22 Type-generic math<tgmath.h>
- 7.23 Date and time<time.h>
   - 7.23.1 Components of time
   - 7.23.2 Time manipulation functions
   - 7.23.3 Time conversion functions
- 7.24 Extended multibyte and wide character utilities<wchar.h>
   - 7.24.1 Introduction
   - 7.24.2 Formatted wide character input/output functions
   - 7.24.3 Wide character input/output functions
   - 7.24.4 General wide string utilities
   - 7.24.5 Wide character time conversion functions
   - 7.24.6 Extended multibyte/wide character conversion utilities
- 7.25 Wide character classification and mapping utilities<wctype.h>
   - 7.25.1 Introduction
   - 7.25.2 Wide character classification utilities
   - 7.25.3 Wide character case mapping utilities
- 7.26 Future library directions
   - 7.26.1 Complex arithmetic<complex.h>
   - 7.26.2 Character handling<ctype.h>
   - 7.26.3 Errors<errno.h>
   - 7.26.4 Format conversion of integer types<inttypes.h>
   - 7.26.5 Localization<locale.h>
   - 7.26.6 Signal handling<signal.h>
   - 7.26.7 Boolean type and values<stdbool.h>
   - 7.26.8 Integer types<stdint.h>
   - 7.26.9 Input/output<stdio.h>
            - 7.26.10 General utilities<stdlib.h> ISO/IEC 9899:1999 (E) ©ISO/IEC
            - 7.26.11 String handling<string.h>
               - <wchar.h> 7.26.12 Extended multibyte and wide character utilities
               - <wctype.h> 7.26.13 Wide character classification and mapping utilities
   - Annex A (informative) Language syntax summary
         - A.1 Lexical grammar
         - A.2 Phrase structure grammar
         - A.3 Preprocessing directives
   - Annex B (informative) Library summary
         - B.1 Diagnostics<assert.h>
         - B.2 Complex<complex.h>
      - B.3 Character handling<ctype.h>
      - B.4 Errors<errno.h>
      - B.5 Floating-point environment<fenv.h>
      - B.6 Characteristics of floating types<float.h>
      - B.7 Format conversion of integer types<inttypes.h>
      - B.8 Alternative spellings<iso646.h>
      - B.9 Sizes of integer types<limits.h>
      - B.10 Localization<locale.h>
      - B.11 Mathematics<math.h>
      - B.12 Nonlocal jumps<setjmp.h>
      - B.13 Signal handling<signal.h>
      - B.14 Variable arguments<stdarg.h>
      - B.15 Boolean type and values<stdbool.h>
      - B.16 Common definitions<stddef.h>
      - B.17 Integer types<stdint.h>
      - B.18 Input/output<stdio.h>
      - B.19 General utilities<stdlib.h>
      - B.20 String handling<string.h>
      - B.21 Type-generic math<tgmath.h>
      - B.22 Date and time<time.h>
      - B.23 Extended multibyte/wide character utilities<wchar.h>
      - B.24 Wide character classification and mapping utilities<wctype.h>
- Annex C (informative) Sequence points
- Annex D (normative) Universal character names for identifiers
- Annex E (informative) Implementation limits
- Annex F (normative) IEC 60559 floating-point arithmetic
      - F.1 Introduction
      - F.2 Types
      - F.3 Operators and functions
            - F.4 Floating to integer conversion ©ISO/IEC ISO/IEC 9899:1999 (E)
            - F.5 Binary-decimal conversion
            - F.6 Contracted expressions
            - F.7 Floating-point environment
            - F.8 Optimization
            - F.9 Mathematics<math.h>
   - Annex G (informative) IEC 60559-compatible complex arithmetic
            - G.1 Introduction
            - G.2 Types
            - G.3 Conventions
            - G.4 Conversions
            - G.5 Binary operators
            - G.6 Complex arithmetic<complex.h>
            - G.7 Type-generic math<tgmath.h>
   - Annex H (informative) Language independent arithmetic
            - H.1 Introduction
            - H.2 Types
         - H.3 Notification
- Annex I (informative) Common warnings
- Annex J (informative) Portability issues
         - J.1 Unspecified behavior
         - J.2 Undefined behavior
         - J.3 Implementation-defined behavior
         - J.4 Locale-specific behavior
         - J.5 Common extensions
      - Bibliography
      - Index


ISO/IEC 9899:1999 (E) ©ISO/IEC

x Contents


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### Foreword

1 ISO (the International Organization for Standardization) and IEC (the International
Electrotechnical Commission) form the specialized system for worldwide
standardization. National bodies that are member of ISO or IEC participate in the
development of International Standards through technical committees established by the
respective org anization to deal with particular fields of technical activity. ISO and IEC
technical committees collaborate in fields of mutual interest. Other international
organizations, governmental and non-governmental, in liaison with ISO and IEC, also
take part in the work.

2 International Standards are drafted in accordance with the rules given in the ISO/IEC
Directives, Part 3.

3 In the field of information technology, ISO and IEC have established a joint technical
committee, ISO/IEC JTC 1. Draft International Standards adopted by the joint technical
committee are circulated to national bodies for voting. Publication as an International
Standard requires approval by at least 75% of the national bodies casting a vote.

4 International Standard ISO/IEC 9899 was prepared by Joint Technical Committee
ISO/IEC JTC 1,Information technology, Subcommittee SC 22,Programming languages,
their environments and system software interfaces. The Working Group responsible for
this standard (WG 14) maintains a site on the World Wide Web at
[http://www.dkuug.dk/JTC1/SC22/WG14/](http://www.dkuug.dk/JTC1/SC22/WG14/) containing additional information
relevant to this standard such as a Rationale for many of the decisions made during its
preparation and a log of Defect Reports and Responses.

5 This second edition cancels and replaces the first edition, ISO/IEC 9899:1990, as
amended and corrected by ISO/IEC 9899/COR1:1994, ISO/IEC 9899/AMD1:1995, and
ISO/IEC 9899/COR2:1996. Major changes from the previous edition include:
— restricted character set support via digraphs and<iso646.h>(originally specified
in AMD1)
— wide character library support in <wchar.h> and <wctype.h> (originally
specified in AMD1)
— more precise aliasing rules via effective type
— restricted pointers
— variable-length arrays
— flexible array members
— staticand type qualifiers in parameter array declarators
— complex (and imaginary) support in<complex.h>
— type-generic math macros in<tgmath.h>

```
Foreword xi
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— thelong long inttype and library functions

— increased minimum translation limits

— additional floating-point characteristics in<float.h>

— remove implicitint

— reliable integer division

— universal character names (\uand\U)

— extended identifiers

— hexadecimal floating-point constants and %a and %A printf/scanfconversion
specifiers

— compound literals

— designated initializers

— //comments

— extended integer types and library functions in<inttypes.h>and<stdint.h>

— remove implicit function declaration

— preprocessor arithmetic done inintmax_t/uintmax_t

— mixed declarations and code

— new block scopes for selection and iteration statements

— integer constant type rules

— integer promotion rules

— macros with a variable number of arguments

— thevscanffamily of functions in<stdio.h>and<wchar.h>

— additional math library functions in<math.h>

— floating-point environment access in<fenv.h>

— IEC 60559 (also known as IEC 559 or IEEE arithmetic) support

— trailing comma allowed inenumdeclaration

— %lfconversion specifier allowed inprintf

— inline functions

— thesnprintffamily of functions in<stdio.h>

— boolean type in<stdbool.h>

— idempotent type qualifiers

— empty macro arguments

xii Foreword


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— new struct type compatibility rules (tag compatibility)
— additional predefined macro names
— _Pragmapreprocessing operator
— standard pragmas
— __func_ _predefined identifier
— VA_COPYmacro
— additionalstrftimeconversion specifiers
— LIA compatibility annex
— deprecateungetcat the beginning of a binary file
— remove deprecation of aliased array parameters
— conversion of array to pointer not limited to lvalues
— relaxed constraints on aggregate and union initialization
— relaxed restrictions on portable header names
— returnwithout expression not permitted in function that returns a value (and vice
versa)
```
6 Annexes D and F form a normative part of this standard; annexes A, B, C, E, G, H, I, J,
the bibliography, and the index are for information only. In accordance with Part 3 of the
ISO/IEC Directives, this foreword, the introduction, notes, footnotes, and examples are
also for information only.

```
Foreword xiii
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### Introduction

1 With the introduction of new devices and extended character sets, new features may be
added to this International Standard. Subclauses in the language and library clauses warn
implementors and programmers of usages which, though valid in themselves, may
conflict with future additions.

2 Certain features are obsolescent, which means that they may be considered for
withdrawal in future revisions of this International Standard. They are retained because
of their widespread use, but their use in new implementations (for implementation
features) or new programs (for language [6.11] or library features [7.26]) is discouraged.

3 This International Standard is divided into four major subdivisions:

```
— preliminary elements (clauses 1−4);
— the characteristics of environments that translate and execute C programs (clause 5);
— the language syntax, constraints, and semantics (clause 6);
— the library facilities (clause 7).
```
4 Examples are provided to illustrate possible forms of the constructions described.
Footnotes are provided to emphasize consequences of the rules described in that
subclause or elsewhere in this International Standard. References are used to refer to
other related subclauses. Recommendations are provided to give advice or guidance to
implementors. Annexes provide additional information and summarize the information
contained in this International Standard. A bibliography lists documents that were
referred to during the preparation of the standard.

5 The language clause (clause 6) is derived from ‘‘The C Reference Manual’’.

6 The library clause (clause 7) is based on the1984 /usr/group Standard.

```
xiv Introduction
```

```
INTERNATIONAL STANDARD ©ISO/IEC ISO/IEC 9899:1999 (E)
```
### Programming languages — C

### 1. Scope

1 This International Standard specifies the form and establishes the interpretation of
programs written in the C programming language.1) It specifies
— the representation of C programs;
— the syntax and constraints of the C language;
— the semantic rules for interpreting C programs;
— the representation of input data to be processed by C programs;
— the representation of output data produced by C programs;
— the restrictions and limits imposed by a conforming implementation of C.

2 This International Standard does not specify

```
— the mechanism by which C programs are transformed for use by a data-processing
system;
— the mechanism by which C programs are invoked for use by a data-processing
system;
— the mechanism by which input data are transformed for use by a C program;
— the mechanism by which output data are transformed after being produced by a C
program;
```
```
1) This International Standard is designed to promote the portability of C programs among a variety of
data-processing systems. It is intended for use by implementors and programmers.
```
```
§1 General 1
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— the size or complexity of a program and its data that will exceed the capacity of any
specific data-processing system or the capacity of a particular processor;
— all minimal requirements of a data-processing system that is capable of supporting a
conforming implementation.
```
### 2. Normative references

1 The following normative documents contain provisions which, through reference in this
text, constitute provisions of this International Standard. For dated references,
subsequent amendments to, or revisions of, any of these publications do not apply.
However, parties to agreements based on this International Standard are encouraged to
investigate the possibility of applying the most recent editions of the normative
documents indicated below. For undated references, the latest edition of the normative
document referred to applies. Members of ISO and IEC maintain registers of currently
valid International Standards.

2 ISO 31−11:1992,Quantities and units — Part 11: Mathematical signs and symbols for
use in the physical sciences and technology.

3 ISO/IEC 646,Information technology —ISO7-bit coded character set for information
interchange.

4 ISO/IEC 2382−1:1993,Information technology — Vocabulary — Part 1: Fundamental
terms.

5 ISO 4217,Codes for the representation of currencies and funds.

6 ISO 8601, Data elements and interchange formats — Information interchange —
Representation of dates and times.

7 ISO/IEC 10646 (all parts),Information technology — Universal Multiple-Octet Coded
Character Set (UCS).

8 IEC 60559:1989,Binary floating-point arithmetic for microprocessor systems(previously
designated IEC 559:1989).

```
2 General §
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 3. Terms, definitions, and symbols

1 For the purposes of this International Standard, the following definitions apply. Other
terms are defined where they appear in italictype or on the left side of a syntax rule.
Terms explicitly defined in this International Standard are not to be presumed to refer
implicitly to similar terms defined elsewhere. Terms not defined in this International
Standard are to be interpreted according to ISO/IEC 2382−1. Mathematical symbols not
defined in this International Standard are to be interpreted according to ISO 31−11.

##### 3.

1 access
〈execution-time action〉to read or modify the value of an object

2 NOTE 1 Where only one of these two actions is meant, ‘‘read’’ or ‘‘modify’’ is used.

3 NOTE 2 "Modify’’ includes the case where the new value being stored is the same as the previous value.

4 NOTE 3 Expressions that are not evaluated do not access objects.

##### 3.

1 alignment
requirement that objects of a particular type be located on storage boundaries with
addresses that are particular multiples of a byte address

##### 3.

1 argument
actual argument
actual parameter (deprecated)
expression in the comma-separated list bounded by the parentheses in a function call
expression, or a sequence of preprocessing tokens in the comma-separated list bounded
by the parentheses in a function-like macro invocation

##### 3.

1 behavior
external appearance or action

##### 3.4.

1 implementation-defined behavior
unspecified behavior where each implementation documents how the choice is made

2 EXAMPLE An example of implementation-defined behavior is the propagation of the high-order bit
when a signed integer is shifted right.

##### 3.4.

1 locale-specific behavior
behavior that depends on local conventions of nationality, culture, and language that each
implementation documents

```
§3.4.2 General 3
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
2 EXAMPLE An example of locale-specific behavior is whether theislowerfunction returns true for
characters other than the 26 lowercase Latin letters.

##### 3.4.

1 undefined behavior
behavior, upon use of a nonportable or erroneous program construct or of erroneous data,
for which this International Standard imposes no requirements

2 NOTE Possible undefined behavior ranges from ignoring the situation completely with unpredictable
results, to behaving during translation or program execution in a documented manner characteristic of the
environment (with or without the issuance of a diagnostic message), to terminating a translation or
execution (with the issuance of a diagnostic message).

3 EXAMPLE An example of undefined behavior is the behavior on integer overflow.

##### 3.4.

1 unspecified behavior
behavior where this International Standard provides two or more possibilities and
imposes no further requirements on which is chosen in any instance

2 EXAMPLE An example of unspecified behavior is the order in which the arguments to a function are
evaluated.

##### 3.

1 bit
unit of data storage in the execution environment large enough to hold an object that may
have one of two values

2 NOTE It need not be possible to express the address of each individual bit of an object.

##### 3.

1 byte
addressable unit of data storage large enough to hold any member of the basic character
set of the execution environment

2 NOTE 1 It is possible to express the address of each individual byte of an object uniquely.

3 NOTE 2 A byte is composed of a contiguous sequence of bits, the number of which is implementation-
defined. The least significant bit is called thelow-order bit; the most significant bit is called thehigh-order
bit.

##### 3.

1 character
〈abstract〉 member of a set of elements used for the organization, control, or
representation of data

##### 3.7.

1 character
single-byte character
〈C〉bit representation that fits in a byte

```
4 General §3.7.
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 3.7.

1 multibyte character
sequence of one or more bytes representing a member of the extended character set of
either the source or the execution environment

2 NOTE The extended character set is a superset of the basic character set.

##### 3.7.

1 wide character
bit representation that fits in an object of typewchar_t, capable of representing any
character in the current locale

##### 3.

1 constraint
restriction, either syntactic or semantic, by which the exposition of language elements is
to be interpreted

##### 3.

1 correctly rounded result
representation in the result format that is nearest in value, subject to the effective
rounding mode, to what the result would be given unlimited range and precision

##### 3.

1 diagnostic message
message belonging to an implementation-defined subset of the implementation’s message
output

##### 3.

1 forward reference
reference to a later subclause of this International Standard that contains additional
information relevant to this subclause

##### 3.

1 implementation
particular set of software, running in a particular translation environment under particular
control options, that performs translation of programs for, and supports execution of
functions in, a particular execution environment

##### 3.

1 implementation limit
restriction imposed upon programs by the implementation

##### 3.

1 object
region of data storage in the execution environment, the contents of which can represent
values

```
§3.14 General 5
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
2 NOTE When referenced, an object may be interpreted as having a particular type; see 6.3.2.1.

##### 3.

1 parameter
formal parameter
formal argument (deprecated)
object declared as part of a function declaration or definition that acquires a value on
entry to the function, or an identifier from the comma-separated list bounded by the
parentheses immediately following the macro name in a function-like macro definition

##### 3.

1 recommended practice
specification that is strongly recommended as being in keeping with the intent of the
standard, but that may be impractical for some implementations

##### 3.

1 value
precise meaning of the contents of an object when interpreted as having a specific type

##### 3.17.

1 implementation-defined value
unspecified value where each implementation documents how the choice is made

##### 3.17.

1 indeterminate value
either an unspecified value or a trap representation

##### 3.17.

1 unspecified value
valid value of the relevant type where this International Standard imposes no
requirements on which value is chosen in any instance

2 NOTE An unspecified value cannot be a trap representation.

##### 3.

(^1) x
ceiling ofx: the least integer greater than or equal tox
2 EXAMPLE 2. 4is 3,−2. 4is −2.

##### 3.

(^1) x
floor ofx: the greatest integer less than or equal tox
2 EXAMPLE 2. 4is 2,−2. 4is −3.
6 General §3.


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 4. Conformance

1 In this International Standard, ‘‘shall’’ is to be interpreted as a requirement on an
implementation or on a program; conversely, ‘‘shall not’’ is to be interpreted as a
prohibition.

2 If a ‘‘shall’’ or ‘‘shall not’’ requirement that appears outside of a constraint is violated, the
behavior is undefined. Undefined behavior is otherwise indicated in this International
Standard by the words ‘‘undefined behavior’’ or by the omission of any explicit definition
of behavior. There is no difference in emphasis among these three; they all describe
‘‘behavior that is undefined’’.

3 A program that is correct in all other aspects, operating on correct data, containing
unspecified behavior shall be a correct program and act in accordance with 5.1.2.3.

4 The implementation shall not successfully translate a preprocessing translation unit
containing a #error preprocessing directive unless it is part of a group skipped by
conditional inclusion.

5Astrictly conforming programshall use only those features of the language and library
specified in this International Standard.2) It shall not produce output dependent on any
unspecified, undefined, or implementation-defined behavior, and shall not exceed any
minimum implementation limit.

6 The two forms ofconforming implementationare hosted and freestanding. Aconforming
hosted implementation shall accept any strictly conforming program. A conforming
freestanding implementationshall accept any strictly conforming program that does not
use complex types and in which the use of the features specified in the library clause
(clause 7) is confined to the contents of the standard headers <float.h>,
<iso646.h>, <limits.h>, <stdarg.h>, <stdbool.h>, <stddef.h>, and
<stdint.h>. A conforming implementation may have extensions (including additional
library functions), provided they do not alter the behavior of any strictly conforming
program.3)

```
2) A strictly conforming program can use conditional features (such as those in annex F) provided the
use is guarded by a#ifdefdirective with the appropriate macro. For example:
#ifdef __STDC_IEC_559_ _ /* FE_UPWARD defined */
/* ...*/
fesetround(FE_UPWARD);
/* ...*/
#endif
```
```
3) This implies that a conforming implementation reserves no identifiers other than those explicitly
reserved in this International Standard.
```
```
§4 General 7
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
7Aconforming programis one that is acceptable to a conforming implementation.4)

8 An implementation shall be accompanied by a document that defines all implementation-
defined and locale-specific characteristics and all extensions.
Forward references: conditional inclusion (6.10.1), error directive (6.10.5),
characteristics of floating types<float.h>(7.7), alternative spellings<iso646.h>
(7.9), sizes of integer types <limits.h> (7.10), variable arguments<stdarg.h>
(7.15), boolean type and values <stdbool.h> (7.16), common definitions
<stddef.h>(7.17), integer types<stdint.h>(7.18).

```
4) Strictly conforming programs are intended to be maximally portable among conforming
implementations. Conforming programs may depend upon nonportable features of a conforming
implementation.
```
```
8 General §4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 5. Environment

1 An implementation translates C source files and executes C programs in two data-
processing-system environments, which will be called thetranslation environment and
theexecution environmentin this International Standard. Their characteristics define and
constrain the results of executing conforming C programs constructed according to the
syntactic and semantic rules for conforming implementations.
Forward references: In this clause, only a few of many possible forward references
have been noted.

#### 5.1 Conceptual models

##### 5.1.1 Translation environment

```
5.1.1.1 Program structure
```
1 A C program need not all be translated at the same time. The text of the program is kept
in units called source files, (orpreprocessing files) in this International Standard. A
source file together with all the headers and source files included via the preprocessing
directive#includeis known as apreprocessing translation unit. After preprocessing, a
preprocessing translation unit is called atranslation unit. Previously translated translation
units may be preserved individually or in libraries. The separate translation units of a
program communicate by (for example) calls to functions whose identifiers have external
linkage, manipulation of objects whose identifiers have external linkage, or manipulation
of data files. Translation units may be separately translated and then later linked to
produce an executable program.
Forward references: linkages of identifiers (6.2.2), external definitions (6.9),
preprocessing directives (6.10).
5.1.1.2 Translation phases

1 The precedence among the syntax rules of translation is specified by the following
phases.5)

1. Physical source file multibyte characters are mapped, in an implementation-
    defined manner, to the source character set (introducing new-line characters for
    end-of-line indicators) if necessary. Trigraph sequences are replaced by
    corresponding single-character internal representations.
2. Each instance of a backslash character (\) immediately followed by a new-line
    character is deleted, splicing physical source lines to form logical source lines.
    Only the last backslash on any physical source line shall be eligible for being part

```
5) Implementations shall behave as if these separate phases occur, even though many are typically folded
together in practice.
```
```
§5.1.1.2 Environment 9
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

```
of such a splice. A source file that is not empty shall end in a new-line character,
which shall not be immediately preceded by a backslash character before any such
splicing takes place.
```
3. The source file is decomposed into preprocessing tokens6) and sequences of
    white-space characters (including comments). A source file shall not end in a
    partial preprocessing token or in a partial comment. Each comment is replaced by
    one space character. New-line characters are retained. Whether each nonempty
    sequence of white-space characters other than new-line is retained or replaced by
    one space character is implementation-defined.
4. Preprocessing directives are executed, macro invocations are expanded, and
    _Pragmaunary operator expressions are executed. If a character sequence that
    matches the syntax of a universal character name is produced by token
    concatenation (6.10.3.3), the behavior is undefined. A#includepreprocessing
    directive causes the named header or source file to be processed from phase 1
    through phase 4, recursively. All preprocessing directives are then deleted.
5. Each source character set member and escape sequence in character constants and
    string literals is converted to the corresponding member of the execution character
    set; if there is no corresponding member, it is converted to an implementation-
    defined member other than the null (wide) character.7)
6. Adjacent string literal tokens are concatenated.
7. White-space characters separating tokens are no longer significant. Each
    preprocessing token is converted into a token. The resulting tokens are
    syntactically and semantically analyzed and translated as a translation unit.
8. All external object and function references are resolved. Library components are
    linked to satisfy external references to functions and objects not defined in the
    current translation. All such translator output is collected into a program image
    which contains information needed for execution in its execution environment.

Forward references: universal character names (6.4.3), lexical elements (6.4),
preprocessing directives (6.10), trigraph sequences (5.2.1.1), external definitions (6.9).

6) As described in 6.4, the process of dividing a source file’s characters into preprocessing tokens is
context-dependent. For example, see the handling of<within a#includepreprocessing directive.

7) An implementation need not convert all non-corresponding source characters to the same execution
character.

10 Environment §5.1.1.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
5.1.1.3 Diagnostics
```
1 A conforming implementation shall produce at least one diagnostic message (identified in
an implementation-defined manner) if a preprocessing translation unit or translation unit
contains a violation of any syntax rule or constraint, even if the behavior is also explicitly
specified as undefined or implementation-defined. Diagnostic messages need not be
produced in other circumstances.8)

2 EXAMPLE An implementation shall issue a diagnostic for the translation unit:
char i;
int i;
because in those cases where wording in this International Standard describes the behavior for a construct
as being both a constraint error and resulting in undefined behavior, the constraint error shall be diagnosed.

##### 5.1.2 Execution environments

1 Tw o execution environments are defined: freestanding and hosted. In both cases,
program startup occurs when a designated C function is called by the execution
environment. All objects with static storage duration shall be initialized(set to their
initial values) before program startup. The manner and timing of such initialization are
otherwise unspecified. Program termination returns control to the execution
environment.
Forward references: storage durations of objects (6.2.4), initialization (6.7.8).
5.1.2.1 Freestanding environment

1 In a freestanding environment (in which C program execution may take place without any
benefit of an operating system), the name and type of the function called at program
startup are implementation-defined. Any library facilities available to a freestanding
program, other than the minimal set required by clause 4, are implementation-defined.

2 The effect of program termination in a freestanding environment is implementation-
defined.
5.1.2.2 Hosted environment

1 A hosted environment need not be provided, but shall conform to the following
specifications if present.

```
8) The intent is that an implementation should identify the nature of, and where possible localize, each
violation. Of course, an implementation is free to produce any number of diagnostics as long as a
valid program is still correctly translated. It may also successfully translate an invalid program.
```
```
§5.1.2.2 Environment 11
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
5.1.2.2.1 Program startup
```
1 The function called at program startup is namedmain. The implementation declares no
prototype for this function. It shall be defined with a return type ofintand with no
parameters:
int main(void) { /* ... */ }
or with two parameters (referred to here asargcandargv, though any names may be
used, as they are local to the function in which they are declared):
int main(int argc, char *argv[]) { /* ... */ }
or equivalent;9)or in some other implementation-defined manner.

2 If they are declared, the parameters to the mainfunction shall obey the following
constraints:
— The value ofargcshall be nonnegative.
— argv[argc]shall be a null pointer.
— If the value ofargcis greater than zero, the array members argv[0] through
argv[argc-1] inclusive shall contain pointers to strings, which are given
implementation-defined values by the host environment prior to program startup. The
intent is to supply to the program information determined prior to program startup
from elsewhere in the hosted environment. If the host environment is not capable of
supplying strings with letters in both uppercase and lowercase, the implementation
shall ensure that the strings are received in lowercase.
— If the value of argc is greater than zero, the string pointed to by argv[0]
represents the program name; argv[0][0] shall be the null character if the
program name is not available from the host environment. If the value ofargcis
greater than one, the strings pointed to by argv[1] through argv[argc-1]
represent theprogram parameters.
— The parametersargcandargvand the strings pointed to by theargvarray shall
be modifiable by the program, and retain their last-stored values between program
startup and program termination.
5.1.2.2.2 Program execution

1 In a hosted environment, a program may use all the functions, macros, type definitions,
and objects described in the library clause (clause 7).

```
9) Thus,intcan be replaced by a typedef name defined asint, or the type ofargvcan be written as
char ** argv, and so on.
```
```
12 Environment §5.1.2.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
5.1.2.2.3 Program termination
```
1 If the return type of themainfunction is a type compatible withint, a return from the
initial call to themainfunction is equivalent to calling theexitfunction with the value
returned by the mainfunction as its argument;10)reaching the }that terminates the
mainfunction returns a value of 0. If the return type is not compatible withint, the
termination status returned to the host environment is unspecified.
Forward references: definition of terms (7.1.1), theexitfunction (7.20.4.3).
5.1.2.3 Program execution

1 The semantic descriptions in this International Standard describe the behavior of an
abstract machine in which issues of optimization are irrelevant.

2 Accessing a volatile object, modifying an object, modifying a file, or calling a function
that does any of those operations are allside effects,11)which are changes in the state of
the execution environment. Evaluation of an expression may produce side effects. At
certain specified points in the execution sequence calledsequence points, all side effects
of previous evaluations shall be complete and no side effects of subsequent evaluations
shall have taken place. (A summary of the sequence points is given in annex C.)

3 In the abstract machine, all expressions are evaluated as specified by the semantics. An
actual implementation need not evaluate part of an expression if it can deduce that its
value is not used and that no needed side effects are produced (including any caused by
calling a function or accessing a volatile object).

4 When the processing of the abstract machine is interrupted by receipt of a signal, only the
values of objects as of the previous sequence point may be relied on. Objects that may be
modified between the previous sequence point and the next sequence point need not have
received their correct values yet.

5 The least requirements on a conforming implementation are:

```
— At sequence points, volatile objects are stable in the sense that previous accesses are
complete and subsequent accesses have not yet occurred.
```
```
10) In accordance with 6.2.4, the lifetimes of objects with automatic storage duration declared inmain
will have ended in the former case, even where they would not have in the latter.
11) The IEC 60559 standard for binary floating-point arithmetic requires certain user-accessible status
flags and control modes. Floating-point operations implicitly set the status flags; modes affect result
values of floating-point operations. Implementations that support such floating-point state are
required to regard changes to it as side effects — see annex F for details. The floating-point
environment library<fenv.h>provides a programming facility for indicating when these side
effects matter, freeing the implementations in other cases.
```
```
§5.1.2.3 Environment 13
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— At program termination, all data written into files shall be identical to the result that
execution of the program according to the abstract semantics would have produced.
— The input and output dynamics of interactive devices shall take place as specified in
7.19.3. The intent of these requirements is that unbuffered or line-buffered output
appear as soon as possible, to ensure that prompting messages actually appear prior to
a program waiting for input.
```
6 What constitutes an interactive device is implementation-defined.

7 More stringent correspondences between abstract and actual semantics may be defined by
each implementation.

8 EXAMPLE 1 An implementation might define a one-to-one correspondence between abstract and actual
semantics: at every sequence point, the values of the actual objects would agree with those specified by the
abstract semantics. The keywordvolatilewould then be redundant.

9 Alternatively, an implementation might perform various optimizations within each translation unit, such
that the actual semantics would agree with the abstract semantics only when making function calls across
translation unit boundaries. In such an implementation, at the time of each function entry and function
return where the calling function and the called function are in different translation units, the values of all
externally linked objects and of all objects accessible via pointers therein would agree with the abstract
semantics. Furthermore, at the time of each such function entry the values of the parameters of the called
function and of all objects accessible via pointers therein would agree with the abstract semantics. In this
type of implementation, objects referred to by interrupt service routines activated by thesignalfunction
would require explicit specification of volatilestorage, as well as other implementation-defined
restrictions.

10 EXAMPLE 2 In executing the fragment
char c1, c2;
/* ... */
c1 = c1 + c2;
the ‘‘integer promotions’’ require that the abstract machine promote the value of each variable tointsize
and then add the twoints and truncate the sum. Provided the addition of twochars can be done without
overflow, or with overflow wrapping silently to produce the correct result, the actual execution need only
produce the same result, possibly omitting the promotions.

11 EXAMPLE 3 Similarly, in the fragment
float f1, f2;
double d;
/* ... */
f1 = f2 * d;
the multiplication may be executed using single-precision arithmetic if the implementation can ascertain
that the result would be the same as if it were executed using double-precision arithmetic (for example, ifd
were replaced by the constant2.0, which has typedouble).

```
14 Environment §5.1.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
12 EXAMPLE 4 Implementations employing wide registers have to take care to honor appropriate
semantics. Values are independent of whether they are represented in a register or in memory. For
example, an implicitspillingof a register is not permitted to alter the value. Also, an explicitstore and load
is required to round to the precision of the storage type. In particular, casts and assignments are required to
perform their specified conversion. For the fragment
double d1, d2;
float f;
d1 = f = expression;
d2 = (float) expressions;
the values assigned tod1andd2are required to have been converted tofloat.

13 EXAMPLE 5 Rearrangement for floating-point expressions is often restricted because of limitations in
precision as well as range. The implementation cannot generally apply the mathematical associative rules
for addition or multiplication, nor the distributive rule, because of roundoff error, even in the absence of
overflow and underflow. Likewise, implementations cannot generally replace decimal constants in order to
rearrange expressions. In the following fragment, rearrangements suggested by mathematical rules for real
numbers are often not valid (see F.8).
double x, y, z;
/* ... */
x=(x*y)*z; //not equivalent tox*=y*z;
z=(x-y)+y;//not equivalent toz=x;
z=x+x*y; //not equivalent toz=x*(1.0 + y);
y=x/5.0; // not equivalent toy=x*0.2;

14 EXAMPLE 6 To illustrate the grouping behavior of expressions, in the following fragment
int a, b;
/* ... */
a=a+32760 + b + 5;
the expression statement behaves exactly the same as
a = (((a + 32760) + b) + 5);
due to the associativity and precedence of these operators. Thus, the result of the sum(a + 32760)is
next added tob, and that result is then added to 5 which results in the value assigned toa. On a machine in
which overflows produce an explicit trap and in which the range of values representable by anintis
[−32768, +32767], the implementation cannot rewrite this expression as
a = ((a + b) + 32765);
since if the values foraandbwere, respectively, −32754 and −15, the suma+bwould produce a trap
while the original expression would not; nor can the expression be rewritten either as
a = ((a + 32765) + b);
or
a = (a + (b + 32765));
since the values foraandbmight have been, respectively, 4 and −8 or −17 and 12. However, on a machine
in which overflow silently generates some value and where positive and negative overflows cancel, the
above expression statement can be rewritten by the implementation in any of the above ways because the
same result will occur.

```
§5.1.2.3 Environment 15
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
15 EXAMPLE 7 The grouping of an expression does not completely determine its evaluation. In the
following fragment
#include <stdio.h>
int sum;
char *p;
/* ... */
sum = sum * 10 - '0' + (*p++ = getchar());
the expression statement is grouped as if it were written as
sum = (((sum * 10) - '0') + ((*(p++)) = (getchar())));
but the actual increment ofpcan occur at any time between the previous sequence point and the next
sequence point (the;), and the call togetcharcan occur at any point prior to the need of its returned
value.
Forward references: expressions (6.5), type qualifiers (6.7.3), statements (6.8), the
signalfunction (7.14), files (7.19.3).

```
16 Environment §5.1.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### 5.2 Environmental considerations

##### 5.2.1 Character sets

1 Tw o sets of characters and their associated collating sequences shall be defined: the set in
which source files are written (thesource character set), and the set interpreted in the
execution environment (the execution character set). Each set is further divided into a
basic character set, whose contents are given by this subclause, and a set of zero or more
locale-specific members (which are not members of the basic character set) called
extended characters. The combined set is also called theextended character set. The
values of the members of the execution character set are implementation-defined.

2 In a character constant or string literal, members of the execution character set shall be
represented by corresponding members of the source character set or by escape
sequencesconsisting of the backslash\followed by one or more characters. A byte with
all bits set to 0, called thenull character, shall exist in the basic execution character set; it
is used to terminate a character string.

3 Both the basic source and basic execution character sets shall have the following
members: the 26uppercase lettersof the Latin alphabet
ABCDEFGHIJKLM
NOPQRSTUVWXYZ
the 26lowercase lettersof the Latin alphabet
abcdefghijklm
nopqrstuvwxyz
the 10 decimaldigits
0123456789
the following 29 graphic characters
!"#%&'()*+,-./:
;<=>?[\]^_{|}~
the space character, and control characters representing horizontal tab, vertical tab, and
form feed. The representation of each member of the source and execution basic
character sets shall fit in a byte. In both the source and execution basic character sets, the
value of each character after 0 in the above list of decimal digits shall be one greater than
the value of the previous. In source files, there shall be some way of indicating the end of
each line of text; this International Standard treats such an end-of-line indicator as if it
were a single new-line character. In the basic execution character set, there shall be
control characters representing alert, backspace, carriage return, and new line. If any
other characters are encountered in a source file (except in an identifier, a character
constant, a string literal, a header name, a comment, or a preprocessing token that is never

```
§5.2.1 Environment 17
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
converted to a token), the behavior is undefined.
```
4Aletteris an uppercase letter or a lowercase letter as defined above; in this International
Standard the term does not include other characters that are letters in other alphabets.

5 The universal character name construct provides a way to name other characters.

```
Forward references: universal character names (6.4.3), character constants (6.4.4.4),
preprocessing directives (6.10), string literals (6.4.5), comments (6.4.9), string (7.1.1).
5.2.1.1 Trigraph sequences
```
1 All occurrences in a source file of the following sequences of three characters (called
trigraph sequences12)) are replaced with the corresponding single character.
??= #
??( [
??/ \

```
??) ]
??' ^
??< {
```
```
??! |
??> }
??- ~
No other trigraph sequences exist. Each?that does not begin one of the trigraphs listed
above isnot changed.
```
2 EXAMPLE The following source line
printf("Eh???/n");
becomes (after replacement of the trigraph sequence??/)
printf("Eh?\n");
5.2.1.2 Multibyte characters

1 The source character set may contain multibyte characters, used to represent members of
the extended character set. The execution character set may also contain multibyte
characters, which need not have the same encoding as for the source character set. For
both character sets, the following shall hold:
— The basic character set shall be present and each character shall be encoded as a
single byte.
— The presence, meaning, and representation of any additional members is locale-
specific.
— A multibyte character set may have a state-dependent encoding, wherein each
sequence of multibyte characters begins in an initial shift state and enters other
locale-specificshift stateswhen specific multibyte characters are encountered in the
sequence. While in the initial shift state, all single-byte characters retain their usual
interpretation and do not alter the shift state. The interpretation for subsequent bytes

```
12) The trigraph sequences enable the input of characters that are not defined in the Invariant Code Set as
described in ISO/IEC 646, which is a subset of the seven-bit US ASCII code set.
```
```
18 Environment §5.2.1.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
in the sequence is a function of the current shift state.
— A byte with all bits zero shall be interpreted as a null character independent of shift
state.
— A byte with all bits zero shall not occur in the second or subsequent bytes of a
multibyte character.
```
2 For source files, the following shall hold:

```
— An identifier, comment, string literal, character constant, or header name shall begin
and end in the initial shift state.
— An identifier, comment, string literal, character constant, or header name shall consist
of a sequence of valid multibyte characters.
```
##### 5.2.2 Character display semantics

1 Theactive positionis that location on a display device where the next character output by
thefputcfunction would appear. The intent of writing a printing character (as defined
by theisprintfunction) to a display device is to display a graphic representation of
that character at the active position and then advance the active position to the next
position on the current line. The direction of writing is locale-specific. If the active
position is at the final position of a line (if there is one), the behavior of the display device
is unspecified.

2 Alphabetic escape sequences representing nongraphic characters in the execution
character set are intended to produce actions on display devices as follows:
\a (alert) Produces an audible or visible alert without changing the active position.
\b (backspace) Moves the active position to the previous position on the current line. If
the active position is at the initial position of a line, the behavior of the display
device is unspecified.
\f (form feed) Moves the active position to the initial position at the start of the next
logical page.
\n (new line) Moves the active position to the initial position of the next line.
\r (carriage return) Moves the active position to the initial position of the current line.
\t (horizontal tab) Moves the active position to the next horizontal tabulation position
on the current line. If the active position is at or past the last defined horizontal
tabulation position, the behavior of the display device is unspecified.
\v (vertical tab) Moves the active position to the initial position of the next vertical
tabulation position. If the active position is at or past the last defined vertical
tabulation position, the behavior of the display device is unspecified.

```
§5.2.2 Environment 19
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 Each of these escape sequences shall produce a unique implementation-defined value
which can be stored in a singlecharobject. The external representations in a text file
need not be identical to the internal representations, and are outside the scope of this
International Standard.
Forward references: theisprintfunction (7.4.1.8), thefputcfunction (7.19.7.3).

##### 5.2.3 Signals and interrupts

1 Functions shall be implemented such that they may be interrupted at any time by a signal,
or may be called by a signal handler, or both, with no alteration to earlier, but still active,
invocations’ control flow (after the interruption), function return values, or objects with
automatic storage duration. All such objects shall be maintained outside thefunction
image(the instructions that compose the executable representation of a function) on a
per-invocation basis.

##### 5.2.4 Environmental limits

1 Both the translation and execution environments constrain the implementation of
language translators and libraries. The following summarizes the language-related
environmental limits on a conforming implementation; the library-related limits are
discussed in clause 7.
5.2.4.1 Translation limits

1 The implementation shall be able to translate and execute at least one program that
contains at least one instance of every one of the following limits:13)
— 127 nesting levels of blocks
— 63 nesting levels of conditional inclusion
— 12 pointer, array, and function declarators (in any combinations) modifying an
arithmetic, structure, union, or incomplete type in a declaration
— 63 nesting levels of parenthesized declarators within a full declarator
— 63 nesting levels of parenthesized expressions within a full expression
— 63 significant initial characters in an internal identifier or a macro name (each
universal character name or extended source character is considered a single
character)
— 31 significant initial characters in an external identifier (each universal character name
specifying a short identifier of 0000FFFF or less is considered 6 characters, each
universal character name specifying a short identifier of 00010000 or more is
considered 10 characters, and each extended source character is considered the same

```
13) Implementations should avoid imposing fixed translation limits whenever possible.
```
```
20 Environment §5.2.4.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
number of characters as the corresponding universal character name, if any)14)
— 4095 external identifiers in one translation unit
— 511 identifiers with block scope declared in one block
— 4095 macro identifiers simultaneously defined in one preprocessing translation unit
— 127 parameters in one function definition
— 127 arguments in one function call
— 127 parameters in one macro definition
— 127 arguments in one macro invocation
— 4095 characters in a logical source line
— 4095 characters in a character string literal or wide string literal (after concatenation)
— 65535 bytes in an object (in a hosted environment only)
— 15 nesting levels for#included files
— 1023caselabels for aswitchstatement (excluding those for any nestedswitch
statements)
— 1023 members in a single structure or union
— 1023 enumeration constants in a single enumeration
— 63 lev els of nested structure or union definitions in a single struct-declaration-list
5.2.4.2 Numerical limits
```
1 An implementation is required to document all the limits specified in this subclause,
which are specified in the headers<limits.h>and<float.h>. Additional limits are
specified in<stdint.h>.
Forward references: integer types<stdint.h>(7.18).
5.2.4.2.1 Sizes of integer types<limits.h>

1 The values given below shall be replaced by constant expressions suitable for use in#if
preprocessing directives. Moreover, except for CHAR_BIT and MB_LEN_MAX, the
following shall be replaced by expressions that have the same type as would an
expression that is an object of the corresponding type converted according to the integer
promotions. Their implementation-defined values shall be equal or greater in magnitude
(absolute value) to those shown, with the same sign.

```
14) See ‘‘future language directions’’ (6.11.3).
```
```
§5.2.4.2.1 Environment 21
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— number of bits for smallest object that is not a bit-field (byte)
CHAR_BIT 8

— minimum value for an object of typesigned char
SCHAR_MIN -127 // −(2^7 −1)

— maximum value for an object of typesigned char
SCHAR_MAX +127 // 27 − 1

— maximum value for an object of typeunsigned char
UCHAR_MAX 255 // 28 − 1

— minimum value for an object of typechar
CHAR_MIN see below

— maximum value for an object of typechar
CHAR_MAX see below

— maximum number of bytes in a multibyte character, for any supported locale
MB_LEN_MAX 1

— minimum value for an object of typeshort int
SHRT_MIN -32767 // −(2^15 −1)

— maximum value for an object of typeshort int
SHRT_MAX +32767 // 215 − 1

— maximum value for an object of typeunsigned short int
USHRT_MAX 65535 // 216 − 1

— minimum value for an object of typeint
INT_MIN -32767 // −(2^15 −1)

— maximum value for an object of typeint
INT_MAX +32767 // 215 − 1

— maximum value for an object of typeunsigned int
UINT_MAX 65535 // 216 − 1

— minimum value for an object of typelong int
LONG_MIN -2147483647 // −(2^31 −1)

— maximum value for an object of typelong int
LONG_MAX +2147483647 // 231 − 1

— maximum value for an object of typeunsigned long int
ULONG_MAX 4294967295 // 232 − 1

— minimum value for an object of typelong long int
LLONG_MIN -9223372036854775807 // −(2^63 −1)

22 Environment §5.2.4.2.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— maximum value for an object of typelong long int
LLONG_MAX +9223372036854775807 // 263 − 1
— maximum value for an object of typeunsigned long long int
ULLONG_MAX 18446744073709551615 // 264 − 1
```
2 If the value of an object of typecharis treated as a signed integer when used in an
expression, the value ofCHAR_MINshall be the same as that ofSCHAR_MINand the
value ofCHAR_MAXshall be the same as that ofSCHAR_MAX. Otherwise, the value of
CHAR_MIN shall be 0 and the value of CHAR_MAX shall be the same as that of
UCHAR_MAX.15) The valueUCHAR_MAXshall equal 2CHAR_BIT−1.
Forward references: representations of types (6.2.6), conditional inclusion (6.10.1).
5.2.4.2.2 Characteristics of floating types<float.h>

1 The characteristics of floating types are defined in terms of a model that describes a
representation of floating-point numbers and values that provide information about an
implementation’s floating-point arithmetic.16) The following parameters are used to
define the model for each floating-point type:
s sign (±1)
b base or radix of exponent representation (an integer > 1)
e exponent (an integer between a minimumeminand a maximumemax)
p precision (the number of base-bdigits in the significand)
fk nonnegative integers less thanb(the significand digits)

2Afloating-point number(x) is defined by the following model:

```
x=sbe
```
```
p
kΣ= 1
```
```
fkb−k, emin≤e≤emax
```
3 In addition to normalized floating-point numbers (f 1 >0 ifx≠0), floating types may be
able to contain other kinds of floating-point numbers, such as subnormal floating-point
numbers (x≠0, e=emin, f 1 =0) and unnormalized floating-point numbers (x≠0,
e>emin, f 1 =0), and values that are not floating-point numbers, such as infinities and
NaNs. A NaN is an encoding signifying Not-a-Number. A quiet NaN propagates
through almost every arithmetic operation without raising a floating-point exception; a
signaling NaN generally raises a floating-point exception when occurring as an

```
15) See 6.2.5.
16) The floating-point model is intended to clarify the description of each floating-point characteristic and
does not require the floating-point arithmetic of the implementation to be identical.
```
```
§5.2.4.2.2 Environment 23
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
arithmetic operand.17)
```
4 The accuracy of the floating-point operations (+,-,*,/) and of the library functions in
<math.h> and <complex.h> that return floating-point results is implementation-
defined. The implementation may state that the accuracy is unknown.

5 All integer values in the<float.h>header, exceptFLT_ROUNDS, shall be constant
expressions suitable for use in#ifpreprocessing directives; all floating values shall be
constant expressions. All exceptDECIMAL_DIG,FLT_EVAL_METHOD,FLT_RADIX,
andFLT_ROUNDShave separate names for all three floating-point types. The floating-
point model representation is provided for all values exceptFLT_EVAL_METHODand
FLT_ROUNDS.

6 The rounding mode for floating-point addition is characterized by the implementation-
defined value ofFLT_ROUNDS:18)
-1 indeterminable
0 toward zero
1 to nearest
2 toward positive infinity
3 toward negative infinity
All other values for FLT_ROUNDS characterize implementation-defined rounding
behavior.

7 The values of operations with floating operands and values subject to the usual arithmetic
conversions and of floating constants are evaluated to a format whose range and precision
may be greater than required by the type. The use of evaluation formats is characterized
by the implementation-defined value ofFLT_EVAL_METHOD:19)
-1 indeterminable;
0 evaluate all operations and constants just to the range and precision of the
type;

```
17) IEC 60559:1989 specifies quiet and signaling NaNs. For implementations that do not support
IEC 60559:1989, the terms quiet NaN and signaling NaN are intended to apply to encodings with
similar behavior.
18) Evaluation ofFLT_ROUNDScorrectly reflects any execution-time change of rounding mode through
the functionfesetroundin<fenv.h>.
19) The evaluation method determines evaluation formats of expressions involving all floating types, not
just real types. For example, ifFLT_EVAL_METHOD is 1, then the product of two float
_Complexoperands is represented in thedouble _Complexformat, and its parts are evaluated to
double.
```
```
24 Environment §5.2.4.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
1 evaluate operations and constants of type float and double to the
range and precision of the double type, evaluate long double
operations and constants to the range and precision of thelong double
type;
2 evaluate all operations and constants to the range and precision of the
long doubletype.
All other negative values forFLT_EVAL_METHODcharacterize implementation-defined
behavior.
```
8 The values given in the following list shall be replaced by constant expressions with
implementation-defined values that are greater or equal in magnitude (absolute value) to
those shown, with the same sign:
— radix of exponent representation,b
FLT_RADIX 2
— number of base-FLT_RADIXdigits in the floating-point significand,p
FLT_MANT_DIG
DBL_MANT_DIG
LDBL_MANT_DIG
— number of decimal digits, n, such that any floating-point number in the widest
supported floating type with pmaxradixbdigits can be rounded to a floating-point
number withndecimal digits and back again without change to the value,




```
pmaxlog 10 b
^1 +pmaxlog 10 b
```
```
ifbis a power of 10
otherwise
```
```
DECIMAL_DIG 10
— number of decimal digits,q, such that any floating-point number withqdecimal digits
can be rounded into a floating-point number withpradixbdigits and back again
without change to theqdecimal digits,



```
```
plog 10 b
(p−1) log 10 b
```
```
ifbis a power of 10
otherwise
```
```
FLT_DIG 6
DBL_DIG 10
LDBL_DIG 10
```
```
§5.2.4.2.2 Environment 25
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— minimum negative integer such thatFLT_RADIXraised to one less than that power is
a normalized floating-point number,emin
FLT_MIN_EXP
DBL_MIN_EXP
LDBL_MIN_EXP
— minimum negative integer such that 10 raised to that power is in the range of
normalized floating-point numbers,

```
```
log 10 bemin−^1 

FLT_MIN_10_EXP -37
DBL_MIN_10_EXP -37
LDBL_MIN_10_EXP -37
— maximum integer such thatFLT_RADIX raised to one less than that power is a
representable finite floating-point number,emax
FLT_MAX_EXP
DBL_MAX_EXP
LDBL_MAX_EXP
— maximum integer such that 10 raised to that power is in the range of representable
finite floating-point numbers,log 10 ((1−b−p)bemax)
FLT_MAX_10_EXP +37
DBL_MAX_10_EXP +37
LDBL_MAX_10_EXP +37
```
9 The values given in the following list shall be replaced by constant expressions with
implementation-defined values that are greater than or equal to those shown:
— maximum representable finite floating-point number, (1−b−p)bemax
FLT_MAX 1E+37
DBL_MAX 1E+37
LDBL_MAX 1E+37

10 The values given in the following list shall be replaced by constant expressions with
implementation-defined (positive) values that are less than or equal to those shown:
— the difference between 1 and the least value greater than 1 that is representable in the
given floating point type,b^1 −p
FLT_EPSILON 1E-5
DBL_EPSILON 1E-9
LDBL_EPSILON 1E-9

```
26 Environment §5.2.4.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— minimum normalized positive floating-point number,bemin−^1
FLT_MIN 1E-37
DBL_MIN 1E-37
LDBL_MIN 1E-37
Recommended practice
```
11 Conversion from (at least) double to decimal withDECIMAL_DIGdigits and back
should be the identity function.

12 EXAMPLE 1 The following describes an artificial floating-point representation that meets the minimum
requirements of this International Standard, and the appropriate values in a<float.h>header for type
float:

```
x=s 16 e
```
```
6
k= 1
```
Σ fk^16 −k, −^31 ≤e≤+^32

```
FLT_RADIX 16
FLT_MANT_DIG 6
FLT_EPSILON 9.53674316E-07F
FLT_DIG 6
FLT_MIN_EXP -31
FLT_MIN 2.93873588E-39F
FLT_MIN_10_EXP -38
FLT_MAX_EXP +32
FLT_MAX 3.40282347E+38F
FLT_MAX_10_EXP +38
```
13 EXAMPLE 2 The following describes floating-point representations that also meet the requirements for
single-precision and double-precision normalized numbers in IEC 60559,20)and the appropriate values in a
<float.h>header for typesfloatanddouble:

```
xf =s 2 e
```
```
24
k= 1
```
Σ fk^2 −k, −^125 ≤e≤+^128

```
xd=s 2 e
```
```
53
kΣ= 1
```
```
fk 2 −k, − 1021 ≤e≤+ 1024
```
```
FLT_RADIX 2
DECIMAL_DIG 17
FLT_MANT_DIG 24
FLT_EPSILON 1.19209290E-07F // decimal constant
FLT_EPSILON 0X1P-23F // hex constant
FLT_DIG 6
FLT_MIN_EXP -125
FLT_MIN 1.17549435E-38F // decimal constant
FLT_MIN 0X1P-126F // hex constant
```
```
20) The floating-point model in that standard sums powers ofbfrom zero, so the values of the exponent
limits are one less than shown here.
```
```
§5.2.4.2.2 Environment 27
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

```
FLT_MIN_10_EXP -37
FLT_MAX_EXP +128
FLT_MAX 3.40282347E+38F // decimal constant
FLT_MAX 0X1.fffffeP127F // hex constant
FLT_MAX_10_EXP +38
DBL_MANT_DIG 53
DBL_EPSILON 2.2204460492503131E-16 // decimal constant
DBL_EPSILON 0X1P-52 // hex constant
DBL_DIG 15
DBL_MIN_EXP -1021
DBL_MIN 2.2250738585072014E-308 // decimal constant
DBL_MIN 0X1P-1022 // hex constant
DBL_MIN_10_EXP -307
DBL_MAX_EXP +1024
DBL_MAX 1.7976931348623157E+308 // decimal constant
DBL_MAX 0X1.fffffffffffffP1023 // hex constant
DBL_MAX_10_EXP +308
```
If a type wider thandoublewere supported, thenDECIMAL_DIGwould be greater than 17. For
example, if the widest type were to use the minimal-width IEC 60559 double-extended format (64 bits of
precision), thenDECIMAL_DIGwould be 21.

Forward references: conditional inclusion (6.10.1), complex arithmetic
<complex.h> (7.3), floating-point environment <fenv.h> (7.6), mathematics
<math.h>(7.12).

28 Environment §5.2.4.2.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 6. Language

#### 6.1 Notation

1 In the syntax notation used in this clause, syntactic categories (nonterminals) are
indicated byitalic type, and literal words and character set members (terminals) bybold
type. A colon (:) following a nonterminal introduces its definition. Alternative
definitions are listed on separate lines, except when prefaced by the words ‘‘one of’’. An
optional symbol is indicated by the subscript ‘‘opt’’, so that
{ expressionopt }
indicates an optional expression enclosed in braces.

2 When syntactic categories are referred to in the main text, they are not italicized and
words are separated by spaces instead of hyphens.

3 A summary of the language syntax is given in annex A.

#### 6.2 Concepts

##### 6.2.1 Scopes of identifiers

1 An identifier can denote an object; a function; a tag or a member of a structure, union, or
enumeration; a typedef name; a label name; a macro name; or a macro parameter. The
same identifier can denote different entities at different points in the program. A member
of an enumeration is called an enumeration constant. Macro names and macro
parameters are not considered further here, because prior to the semantic phase of
program translation any occurrences of macro names in the source file are replaced by the
preprocessing token sequences that constitute their macro definitions.

2 For each different entity that an identifier designates, the identifier isvisible(i.e., can be
used) only within a region of program text called itsscope. Different entities designated
by the same identifier either have different scopes, or are in different name spaces. There
are four kinds of scopes: function, file, block, and function prototype. (A function
prototypeis a declaration of a function that declares the types of its parameters.)

3 A label name is the only kind of identifier that hasfunction scope. It can be used (in a
gotostatement) anywhere in the function in which it appears, and is declared implicitly
by its syntactic appearance (followed by a:and a statement).

4 Every other identifier has scope determined by the placement of its declaration (in a
declarator or type specifier). If the declarator or type specifier that declares the identifier
appears outside of any block or list of parameters, the identifier hasfile scope, which
terminates at the end of the translation unit. If the declarator or type specifier that
declares the identifier appears inside a block or within the list of parameter declarations in
a function definition, the identifier hasblock scope, which terminates at the end of the
associated block. If the declarator or type specifier that declares the identifier appears

```
§6.2.1 Language 29
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
within the list of parameter declarations in a function prototype (not part of a function
definition), the identifier hasfunction prototype scope, which terminates at the end of the
function declarator. If an identifier designates two different entities in the same name
space, the scopes might overlap. If so, the scope of one entity (theinner scope) will be a
strict subset of the scope of the other entity (theouter scope). Within the inner scope, the
identifier designates the entity declared in the inner scope; the entity declared in the outer
scope ishidden(and not visible) within the inner scope.
```
5 Unless explicitly stated otherwise, where this International Standard uses the term
‘‘identifier’’ to refer to some entity (as opposed to the syntactic construct), it refers to the
entity in the relevant name space whose declaration is visible at the point the identifier
occurs.

6 Tw o identifiers have thesame scopeif and only if their scopes terminate at the same
point.

7 Structure, union, and enumeration tags have scope that begins just after the appearance of
the tag in a type specifier that declares the tag. Each enumeration constant has scope that
begins just after the appearance of its defining enumerator in an enumerator list. Any
other identifier has scope that begins just after the completion of its declarator.
Forward references: declarations (6.7), function calls (6.5.2.2), function definitions
(6.9.1), identifiers (6.4.2), name spaces of identifiers (6.2.3), macro replacement (6.10.3),
source file inclusion (6.10.2), statements (6.8).

##### 6.2.2 Linkages of identifiers

1 An identifier declared in different scopes or in the same scope more than once can be
made to refer to the same object or function by a process calledlinkage.21) There are
three kinds of linkage: external, internal, and none.

2 In the set of translation units and libraries that constitutes an entire program, each
declaration of a particular identifier withexternal linkage denotes the same object or
function. Within one translation unit, each declaration of an identifier with internal
linkagedenotes the same object or function. Each declaration of an identifier withno
linkagedenotes a unique entity.

3 If the declaration of a file scope identifier for an object or a function contains the storage-
class specifierstatic, the identifier has internal linkage.22)

4 For an identifier declared with the storage-class specifierexternin a scope in which a

```
21) There is no linkage between different identifiers.
22) A function declaration can contain the storage-class specifierstaticonly if it is at file scope; see
6.7.1.
```
```
30 Language §6.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
prior declaration of that identifier is visible,23)if the prior declaration specifies internal or
external linkage, the linkage of the identifier at the later declaration is the same as the
linkage specified at the prior declaration. If no prior declaration is visible, or if the prior
declaration specifies no linkage, then the identifier has external linkage.
```
5 If the declaration of an identifier for a function has no storage-class specifier, its linkage
is determined exactly as if it were declared with the storage-class specifierextern.If
the declaration of an identifier for an object has file scope and no storage-class specifier,
its linkage is external.

6 The following identifiers have no linkage: an identifier declared to be anything other than
an object or a function; an identifier declared to be a function parameter; a block scope
identifier for an object declared without the storage-class specifierextern.

7 If, within a translation unit, the same identifier appears with both internal and external
linkage, the behavior is undefined.
Forward references: declarations (6.7), expressions (6.5), external definitions (6.9),
statements (6.8).

##### 6.2.3 Name spaces of identifiers

1 If more than one declaration of a particular identifier is visible at any point in a
translation unit, the syntactic context disambiguates uses that refer to different entities.
Thus, there are separatename spacesfor various categories of identifiers, as follows:
— label names(disambiguated by the syntax of the label declaration and use);
— thetagsof structures, unions, and enumerations (disambiguated by following any24)
of the keywordsstruct,union,orenum);
— themembers of structures or unions; each structure or union has a separate name
space for its members (disambiguated by the type of the expression used to access the
member via the.or->operator);
— all other identifiers, calledordinary identifiers(declared in ordinary declarators or as
enumeration constants).
Forward references: enumeration specifiers (6.7.2.2), labeled statements (6.8.1),
structure and union specifiers (6.7.2.1), structure and union members (6.5.2.3), tags
(6.7.2.3), thegotostatement (6.8.6.1).

```
23) As specified in 6.2.1, the later declaration might hide the prior declaration.
24) There is only one name space for tags even though three are possible.
```
```
§6.2.3 Language 31
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.2.4 Storage durations of objects

1 An object has astorage duration that determines its lifetime. There are three storage
durations: static, automatic, and allocated. Allocated storage is described in 7.20.3.

2 Thelifetimeof an object is the portion of program execution during which storage is
guaranteed to be reserved for it. An object exists, has a constant address,25)and retains
its last-stored value throughout its lifetime.26) If an object is referred to outside of its
lifetime, the behavior is undefined. The value of a pointer becomes indeterminate when
the object it points to reaches the end of its lifetime.

3 An object whose identifier is declared with external or internal linkage, or with the
storage-class specifier static has static storage duration. Its lifetime is the entire
execution of the program and its stored value is initialized only once, prior to program
startup.

4 An object whose identifier is declared with no linkage and without the storage-class
specifierstatichasautomatic storage duration.

5 For such an object that does not have a variable length array type, its lifetime extends
from entry into the block with which it is associated until execution of that block ends in
any way. (Entering an enclosed block or calling a function suspends, but does not end,
execution of the current block.) If the block is entered recursively, a new instance of the
object is created each time. The initial value of the object is indeterminate. If an
initialization is specified for the object, it is performed each time the declaration is
reached in the execution of the block; otherwise, the value becomes indeterminate each
time the declaration is reached.

6 For such an object that does have a variable length array type, its lifetime extends from
the declaration of the object until execution of the program leaves the scope of the
declaration.27) If the scope is entered recursively, a new instance of the object is created
each time. The initial value of the object is indeterminate.
Forward references: statements (6.8), function calls (6.5.2.2), declarators (6.7.5), array
declarators (6.7.5.2), initialization (6.7.8).

```
25) The term ‘‘constant address’’ means that two pointers to the object constructed at possibly different
times will compare equal. The address may be different during two different executions of the same
program.
26) In the case of a volatile object, the last store need not be explicit in the program.
27) Leaving the innermost block containing the declaration, or jumping to a point in that block or an
embedded block prior to the declaration, leaves the scope of the declaration.
```
```
32 Language §6.2.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 6.2.5 Types

1 The meaning of a value stored in an object or returned by a function is determined by the
typeof the expression used to access it. (An identifier declared to be an object is the
simplest such expression; the type is specified in the declaration of the identifier.) Types
are partitioned intoobject types(types that fully describe objects),function types(types
that describe functions), and incomplete types (types that describe objects but lack
information needed to determine their sizes).

2 An object declared as type_Boolis large enough to store the values 0 and 1.

3 An object declared as type char is large enough to store any member of the basic
execution character set. If a member of the basic execution character set is stored in a
charobject, its value is guaranteed to be positive. If any other character is stored in a
charobject, the resulting value is implementation-defined but shall be within the range
of values that can be represented in that type.

4 There are fivestandard signed integer types, designated assigned char, short
int, int, long int, and long long int. (These and other types may be
designated in several additional ways, as described in 6.7.2.) There may also be
implementation-definedextended signed integer types.28) The standard and extended
signed integer types are collectively calledsigned integer types.29)

5 An object declared as typesigned charoccupies the same amount of storage as a
‘‘plain’’ char object. A ‘‘plain’’ intobject has the natural size suggested by the
architecture of the execution environment (large enough to contain any value in the range
INT_MINtoINT_MAXas defined in the header<limits.h>).

6 For each of the signed integer types, there is a corresponding (but different) unsigned
integer type (designated with the keywordunsigned) that uses the same amount of
storage (including sign information) and has the same alignment requirements. The type
_Bool and the unsigned integer types that correspond to the standard signed integer
types are the standard unsigned integer types. The unsigned integer types that
correspond to the extended signed integer types are theextended unsigned integer types.
The standard and extended unsigned integer types are collectively calledunsigned integer
types.30)

```
28) Implementation-defined keywords shall have the form of an identifier reserved for any use as
described in 7.1.3.
29) Therefore, any statement in this Standard about signed integer types also applies to the extended
signed integer types.
30) Therefore, any statement in this Standard about unsigned integer types also applies to the extended
unsigned integer types.
```
```
§6.2.5 Language 33
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
7 The standard signed integer types and standard unsigned integer types are collectively
called the standard integer types, the extended signed integer types and extended
unsigned integer types are collectively called theextended integer types.

8 For any two integer types with the same signedness and different integer conversion rank
(see 6.3.1.1), the range of values of the type with smaller integer conversion rank is a
subrange of the values of the other type.

9 The range of nonnegative values of a signed integer type is a subrange of the
corresponding unsigned integer type, and the representation of the same value in each
type is the same.31) A computation involving unsigned operands can never overflow,
because a result that cannot be represented by the resulting unsigned integer type is
reduced modulo the number that is one greater than the largest value that can be
represented by the resulting type.

10 There are three real floating types, designated as float, double, and long
double.32) The set of values of the typefloatis a subset of the set of values of the
typedouble; the set of values of the typedoubleis a subset of the set of values of the
typelong double.

11 There are three complex types, designated as float _Complex, double
_Complex, andlong double _Complex.33) The real floating and complex types
are collectively called thefloating types.

12 For each floating type there is acorresponding real type, which is always a real floating
type. For real floating types, it is the same type. For complex types, it is the type given
by deleting the keyword_Complexfrom the type name.

13 Each complex type has the same representation and alignment requirements as an array
type containing exactly two elements of the corresponding real type; the first element is
equal to the real part, and the second element to the imaginary part, of the complex
number.

14 The type char, the signed and unsigned integer types, and the floating types are
collectively called thebasic types. Even if the implementation defines two or more basic
types to have the same representation, they are nevertheless different types.34)

```
31) The same representation and alignment requirements are meant to imply interchangeability as
arguments to functions, return values from functions, and members of unions.
32) See ‘‘future language directions’’ (6.11.1).
33) A specification for imaginary types is in informative annex G.
34) An implementation may define new keywords that provide alternative ways to designate a basic (or
any other) type; this does not violate the requirement that all basic types be different.
Implementation-defined keywords shall have the form of an identifier reserved for any use as
described in 7.1.3.
```
```
34 Language §6.2.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
15 The three typeschar,signed char, andunsigned charare collectively called
the character types. The implementation shall definecharto have the same range,
representation, and behavior as eithersigned charorunsigned char.35)

16 An enumeration comprises a set of named integer constant values. Each distinct
enumeration constitutes a differentenumerated type.

17 The type char, the signed and unsigned integer types, and the enumerated types are
collectively calledinteger types. The integer and real floating types are collectively called
real types.

18 Integer and floating types are collectively calledarithmetic types. Each arithmetic type
belongs to onetype domain: thereal type domaincomprises the real types, thecomplex
type domaincomprises the complex types.

19 Thevoidtype comprises an empty set of values; it is an incomplete type that cannot be
completed.

20 Any number of derived types can be constructed from the object, function, and
incomplete types, as follows:
—Anarray typedescribes a contiguously allocated nonempty set of objects with a
particular member object type, called the element type.36) Array types are
characterized by their element type and by the number of elements in the array. An
array type is said to be derived from its element type, and if its element type isT, the
array type is sometimes called ‘‘array ofT’’. The construction of an array type from
an element type is called ‘‘array type derivation’’.
—Astructure typedescribes a sequentially allocated nonempty set of member objects
(and, in certain circumstances, an incomplete array), each of which has an optionally
specified name and possibly distinct type.
—Aunion typedescribes an overlapping nonempty set of member objects, each of
which has an optionally specified name and possibly distinct type.
—Afunction typedescribes a function with specified return type. A function type is
characterized by its return type and the number and types of its parameters. A
function type is said to be derived from its return type, and if its return type isT, the
function type is sometimes called ‘‘function returning T’’. The construction of a
function type from a return type is called ‘‘function type derivation’’.

```
35) CHAR_MIN, defined in<limits.h>, will have one of the values 0 orSCHAR_MIN, and this can be
used to distinguish the two options. Irrespective of the choice made,charis a separate type from the
other two and is not compatible with either.
36) Since object types do not include incomplete types, an array of incomplete type cannot be constructed.
```
```
§6.2.5 Language 35
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
—Apointer typemay be derived from a function type, an object type, or an incomplete
type, called the referenced type. A pointer type describes an object whose value
provides a reference to an entity of the referenced type. A pointer type derived from
the referenced type Tis sometimes called ‘‘pointer to T’’. The construction of a
pointer type from a referenced type is called ‘‘pointer type derivation’’.
These methods of constructing derived types can be applied recursively.
```
21 Arithmetic types and pointer types are collectively called scalar types. Array and
structure types are collectively calledaggregate types.37)

22 An array type of unknown size is an incomplete type. It is completed, for an identifier of
that type, by specifying the size in a later declaration (with internal or external linkage).
A structure or union type of unknown content (as described in 6.7.2.3) is an incomplete
type. It is completed, for all declarations of that type, by declaring the same structure or
union tag with its defining content later in the same scope.

23 Array, function, and pointer types are collectively called derived declarator types.A
declarator type derivationfrom a typeTis the construction of a derived declarator type
fromTby the application of an array-type, a function-type, or a pointer-type derivation to
T.

24 A type is characterized by itstype category, which is either the outermost derivation of a
derived type (as noted above inthe construction of derived types), or the type itself if the
type consists of no derived types.

25 Any type so far mentioned is an unqualified type. Each unqualified type has several
qualified versionsof its type,38)corresponding to the combinations of one, two, or all
three of theconst,volatile, andrestrictqualifiers. The qualified or unqualified
versions of a type are distinct types that belong to the same type category and have the
same representation and alignment requirements.39) A derived type is not qualified by the
qualifiers (if any) of the type from which it is derived.

26 A pointer tovoidshall have the same representation and alignment requirements as a
pointer to a character type.39) Similarly, pointers to qualified or unqualified versions of
compatible types shall have the same representation and alignment requirements. All
pointers to structure types shall have the same representation and alignment requirements
as each other. All pointers to union types shall have the same representation and
alignment requirements as each other. Pointers to other types need not have the same

```
37) Note that aggregate type does not include union type because an object with union type can only
contain one member at a time.
38) See 6.7.3 regarding qualified array and function types.
39) The same representation and alignment requirements are meant to imply interchangeability as
arguments to functions, return values from functions, and members of unions.
```
```
36 Language §6.2.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
representation or alignment requirements.
```
27 EXAMPLE 1 The type designated as ‘‘float *’’ has type ‘‘pointer tofloat’’. Its type category is
pointer, not a floating type. The const-qualified version of this type is designated as ‘‘float * const’’
whereas the type designated as ‘‘const float *’’ is not a qualified type — its type is ‘‘pointer to const-
qualifiedfloat’’ and is a pointer to a qualified type.

28 EXAMPLE 2 The type designated as ‘‘struct tag (*[5])(float)’’ has type ‘‘array of pointer to
function returningstruct tag’’. The array has length five and the function has a single parameter of type
float. Its type category is array.
Forward references: compatible type and composite type (6.2.7), declarations (6.7).

##### 6.2.6 Representations of types

```
6.2.6.1 General
```
1 The representations of all types are unspecified except as stated in this subclause.

2 Except for bit-fields, objects are composed of contiguous sequences of one or more bytes,
the number, order, and encoding of which are either explicitly specified or
implementation-defined.

3 Values stored in unsigned bit-fields and objects of type unsigned char shall be
represented using a pure binary notation.40)

4 Values stored in non-bit-field objects of any other object type consist ofn×CHAR_BIT
bits, wherenis the size of an object of that type, in bytes. The value may be copied into
an object of typeunsigned char [n](e.g., bymemcpy); the resulting set of bytes is
called theobject representationof the value. Values stored in bit-fields consist ofmbits,
wheremis the size specified for the bit-field. The object representation is the set ofm
bits the bit-field comprises in the addressable storage unit holding it. Tw o values (other
than NaNs) with the same object representation compare equal, but values that compare
equal may have different object representations.

5 Certain object representations need not represent a value of the object type. If the stored
value of an object has such a representation and is read by an lvalue expression that does
not have character type, the behavior is undefined. If such a representation is produced
by a side effect that modifies all or any part of the object by an lvalue expression that
does not have character type, the behavior is undefined.41) Such a representation is called
atrap representation.

```
40) A positional representation for integers that uses the binary digits 0 and 1, in which the values
represented by successive bits are additive, begin with 1, and are multiplied by successive integral
powers of 2, except perhaps the bit with the highest position. (Adapted from theAmerican National
Dictionary for Information Processing Systems.) A byte containsCHAR_BITbits, and the values of
typeunsigned charrange from 0 to 2 CHAR_BIT− 1.
41) Thus, an automatic variable can be initialized to a trap representation without causing undefined
behavior, but the value of the variable cannot be used until a proper value is stored in it.
```
```
§6.2.6.1 Language 37
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
6 When a value is stored in an object of structure or union type, including in a member
object, the bytes of the object representation that correspond to any padding bytes take
unspecified values.42) The values of padding bytes shall not affect whether the value of
such an object is a trap representation. Those bits of a structure or union object that are
in the same byte as a bit-field member, but are not part of that member, shall similarly not
affect whether the value of such an object is a trap representation.

7 When a value is stored in a member of an object of union type, the bytes of the object
representation that do not correspond to that member but do correspond to other members
take unspecified values, but the value of the union object shall not thereby become a trap
representation.

8 Where an operator is applied to a value that has more than one object representation,
which object representation is used shall not affect the value of the result.43) Where a
value is stored in an object using a type that has more than one object representation for
that value, it is unspecified which representation is used, but a trap representation shall
not be generated.
Forward references: declarations (6.7), expressions (6.5), lvalues, arrays, and function
designators (6.3.2.1).
6.2.6.2 Integer types

1 For unsigned integer types other than unsigned char, the bits of the object
representation shall be divided into two groups: value bits and padding bits (there need
not be any of the latter). If there areN value bits, each bit shall represent a different
power of 2 between 1 and 2N−^1 , so that objects of that type shall be capable of
representing values from 0 to 2N−1 using a pure binary representation; this shall be
known as the value representation. The values of any padding bits are unspecified.44)

2 For signed integer types, the bits of the object representation shall be divided into three
groups: value bits, padding bits, and the sign bit. There need not be any padding bits;
there shall be exactly one sign bit. Each bit that is a value bit shall have the same value as

```
42) Thus, for example, structure assignment may be implemented element-at-a-time or viamemcpy.
43) It is possible for objectsxandywith the same effective typeTto have the same value when they are
accessed as objects of typeT, but to have different values in other contexts. In particular, if==is
defined for typeT, thenx==ydoes not imply thatmemcmp(&x, &y, sizeof (T)) == 0.
Furthermore,x==ydoes not necessarily imply thatxandyhave the same value; other operations
on values of typeTmay distinguish between them.
44) Some combinations of padding bits might generate trap representations, for example, if one padding
bit is a parity bit. Regardless, no arithmetic operation on valid values can generate a trap
representation other than as part of an exceptional condition such as an overflow, and this cannot occur
with unsigned types. All other combinations of padding bits are alternative object representations of
the value specified by the value bits.
```
```
38 Language §6.2.6.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
the same bit in the object representation of the corresponding unsigned type (if there are
Mvalue bits in the signed type andNin the unsigned type, thenM≤N). If the sign bit
is zero, it shall not affect the resulting value. If the sign bit is one, the value shall be
modified in one of the following ways:
— the corresponding value with sign bit 0 is negated (sign and magnitude);
— the sign bit has the value−(2N)(two’s complement);
— the sign bit has the value−(2N−1) (one’s complement).
Which of these applies is implementation-defined, as is whether the value with sign bit 1
and all value bits zero (for the first two), or with sign bit and all value bits 1 (for one’s
complement), is a trap representation or a normal value. In the case of sign and
magnitude and one’s complement, if this representation is a normal value it is called a
negative zero.
```
3 If the implementation supports negative zeros, they shall be generated only by:

```
— the&,|,^,~,<<, and>>operators with arguments that produce such a value;
— the+,-,*,/, and%operators where one argument is a negative zero and the result is
zero;
— compound assignment operators based on the above cases.
It is unspecified whether these cases actually generate a negative zero or a normal zero,
and whether a negative zero becomes a normal zero when stored in an object.
```
4 If the implementation does not support negative zeros, the behavior of the&,|,^,~,<<,
and>>operators with arguments that would produce such a value is undefined.

5 The values of any padding bits are unspecified.45)A valid (non-trap) object representation
of a signed integer type where the sign bit is zero is a valid object representation of the
corresponding unsigned type, and shall represent the same value.

6 The precision of an integer type is the number of bits it uses to represent values,
excluding any sign and padding bits. The widthof an integer type is the same but
including any sign bit; thus for unsigned integer types the two values are the same, while
for signed integer types the width is one greater than the precision.

```
45) Some combinations of padding bits might generate trap representations, for example, if one padding
bit is a parity bit. Regardless, no arithmetic operation on valid values can generate a trap
representation other than as part of an exceptional condition such as an overflow. All other
combinations of padding bits are alternative object representations of the value specified by the value
bits.
```
```
§6.2.6.2 Language 39
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.2.7 Compatible type and composite type

1 Tw o types have compatible type if their types are the same. Additional rules for
determining whether two types are compatible are described in 6.7.2 for type specifiers,
in 6.7.3 for type qualifiers, and in 6.7.5 for declarators.46) Moreover, two structure,
union, or enumerated types declared in separate translation units are compatible if their
tags and members satisfy the following requirements: If one is declared with a tag, the
other shall be declared with the same tag. If both are complete types, then the following
additional requirements apply: there shall be a one-to-one correspondence between their
members such that each pair of corresponding members are declared with compatible
types, and such that if one member of a corresponding pair is declared with a name, the
other member is declared with the same name. For two structures, corresponding
members shall be declared in the same order. For two structures or unions, corresponding
bit-fields shall have the same widths. For two enumerations, corresponding members
shall have the same values.

2 All declarations that refer to the same object or function shall have compatible type;
otherwise, the behavior is undefined.

3Acomposite typecan be constructed from two types that are compatible; it is a type that
is compatible with both of the two types and satisfies the following conditions:
— If one type is an array of known constant size, the composite type is an array of that
size; otherwise, if one type is a variable length array, the composite type is that type.
— If only one type is a function type with a parameter type list (a function prototype),
the composite type is a function prototype with the parameter type list.
— If both types are function types with parameter type lists, the type of each parameter
in the composite parameter type list is the composite type of the corresponding
parameters.
These rules apply recursively to the types from which the two types are derived.

4 For an identifier with internal or external linkage declared in a scope in which a prior
declaration of that identifier is visible,47) if the prior declaration specifies internal or
external linkage, the type of the identifier at the later declaration becomes the composite
type.

```
46) Tw o types need not be identical to be compatible.
47) As specified in 6.2.1, the later declaration might hide the prior declaration.
```
```
40 Language §6.2.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
5 EXAMPLE Given the following two file scope declarations:
int f(int (*)(), double (*)[3]);
int f(int (*)(char *), double (*)[]);
The resulting composite type for the function is:
int f(int (*)(char *), double (*)[3]);

```
§6.2.7 Language 41
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
#### 6.3 Conversions

1 Several operators convert operand values from one type to another automatically. This
subclause specifies the result required from such animplicit conversion, as well as those
that result from a cast operation (anexplicit conversion). The list in 6.3.1.8 summarizes
the conversions performed by most ordinary operators; it is supplemented as required by
the discussion of each operator in 6.5.

2 Conversion of an operand value to a compatible type causes no change to the value or the
representation.
Forward references: cast operators (6.5.4).

##### 6.3.1 Arithmetic operands

```
6.3.1.1 Boolean, characters, and integers
```
1 Every integer type has aninteger conversion rankdefined as follows:

```
— No two signed integer types shall have the same rank, even if they hav e the same
representation.
— The rank of a signed integer type shall be greater than the rank of any signed integer
type with less precision.
— The rank oflong long intshall be greater than the rank oflong int, which
shall be greater than the rank ofint, which shall be greater than the rank ofshort
int, which shall be greater than the rank ofsigned char.
— The rank of any unsigned integer type shall equal the rank of the corresponding
signed integer type, if any.
— The rank of any standard integer type shall be greater than the rank of any extended
integer type with the same width.
— The rank ofcharshall equal the rank ofsigned charandunsigned char.
— The rank of_Boolshall be less than the rank of all other standard integer types.
— The rank of any enumerated type shall equal the rank of the compatible integer type
(see 6.7.2.2).
— The rank of any extended signed integer type relative to another extended signed
integer type with the same precision is implementation-defined, but still subject to the
other rules for determining the integer conversion rank.
— For all integer typesT1,T2, andT3,ifT1has greater rank thanT2andT2has
greater rank thanT3, thenT1has greater rank thanT3.
```
2 The following may be used in an expression wherever anintorunsigned intmay
be used:

```
42 Language §6.3.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— An object or expression with an integer type whose integer conversion rank is less
than the rank ofintandunsigned int.
— A bit-field of type_Bool,int,signed int,orunsigned int.
If anintcan represent all values of the original type, the value is converted to anint;
otherwise, it is converted to an unsigned int. These are called the integer
promotions.48) All other types are unchanged by the integer promotions.
```
3 The integer promotions preserve value including sign. As discussed earlier, whether a
‘‘plain’’charis treated as signed is implementation-defined.
Forward references: enumeration specifiers (6.7.2.2), structure and union specifiers
(6.7.2.1).
6.3.1.2 Boolean type

1 When any scalar value is converted to_Bool, the result is 0 if the value compares equal
to 0; otherwise, the result is 1.
6.3.1.3 Signed and unsigned integers

1 When a value with integer type is converted to another integer type other than_Bool,if
the value can be represented by the new type, it is unchanged.

2 Otherwise, if the new type is unsigned, the value is converted by repeatedly adding or
subtracting one more than the maximum value that can be represented in the new type
until the value is in the range of the new type.49)

3 Otherwise, the new type is signed and the value cannot be represented in it; either the
result is implementation-defined or an implementation-defined signal is raised.
6.3.1.4 Real floating and integer

1 When a finite value of real floating type is converted to an integer type other than_Bool,
the fractional part is discarded (i.e., the value is truncated toward zero). If the value of
the integral part cannot be represented by the integer type, the behavior is undefined.50)

2 When a value of integer type is converted to a real floating type, if the value being
converted can be represented exactly in the new type, it is unchanged. If the value being
converted is in the range of values that can be represented but cannot be represented

```
48) The integer promotions are applied only: as part of the usual arithmetic conversions, to certain
argument expressions, to the operands of the unary+,-, and~operators, and to both operands of the
shift operators, as specified by their respective subclauses.
49) The rules describe arithmetic on the mathematical value, not the value of a given type of expression.
50) The remaindering operation performed when a value of integer type is converted to unsigned type
need not be performed when a value of real floating type is converted to unsigned type. Thus, the
range of portable real floating values is (−1,Utype_MAX+1).
```
```
§6.3.1.4 Language 43
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
exactly, the result is either the nearest higher or nearest lower representable value, chosen
in an implementation-defined manner. If the value being converted is outside the range of
values that can be represented, the behavior is undefined.
6.3.1.5 Real floating types
```
1 When afloatis promoted todoubleorlong double,oradoubleis promoted
tolong double, its value is unchanged.

2 When adoubleis demoted tofloat,along doubleis demoted todoubleor
float, or a value being represented in greater precision and range than required by its
semantic type (see 6.3.1.8) is explicitly converted to its semantic type, if the value being
converted can be represented exactly in the new type, it is unchanged. If the value being
converted is in the range of values that can be represented but cannot be represented
exactly, the result is either the nearest higher or nearest lower representable value, chosen
in an implementation-defined manner. If the value being converted is outside the range of
values that can be represented, the behavior is undefined.
6.3.1.6 Complex types

1 When a value of complex type is converted to another complex type, both the real and
imaginary parts follow the conversion rules for the corresponding real types.
6.3.1.7 Real and complex

1 When a value of real type is converted to a complex type, the real part of the complex
result value is determined by the rules of conversion to the corresponding real type and
the imaginary part of the complex result value is a positive zero or an unsigned zero.

2 When a value of complex type is converted to a real type, the imaginary part of the
complex value is discarded and the value of the real part is converted according to the
conversion rules for the corresponding real type.
6.3.1.8 Usual arithmetic conversions

1 Many operators that expect operands of arithmetic type cause conversions and yield result
types in a similar way. The purpose is to determine acommon real typefor the operands
and result. For the specified operands, each operand is converted, without change of type
domain, to a type whose corresponding real type is the common real type. Unless
explicitly stated otherwise, the common real type is also the corresponding real type of
the result, whose type domain is the type domain of the operands if they are the same,
and complex otherwise. This pattern is called theusual arithmetic conversions:
First, if the corresponding real type of either operand islong double, the other
operand is converted, without change of type domain, to a type whose
corresponding real type islong double.

```
44 Language §6.3.1.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Otherwise, if the corresponding real type of either operand isdouble, the other
operand is converted, without change of type domain, to a type whose
corresponding real type isdouble.
Otherwise, if the corresponding real type of either operand isfloat, the other
operand is converted, without change of type domain, to a type whose
corresponding real type isfloat.51)
Otherwise, the integer promotions are performed on both operands. Then the
following rules are applied to the promoted operands:
If both operands have the same type, then no further conversion is needed.
Otherwise, if both operands have signed integer types or both have unsigned
integer types, the operand with the type of lesser integer conversion rank is
converted to the type of the operand with greater rank.
Otherwise, if the operand that has unsigned integer type has rank greater or
equal to the rank of the type of the other operand, then the operand with
signed integer type is converted to the type of the operand with unsigned
integer type.
Otherwise, if the type of the operand with signed integer type can represent
all of the values of the type of the operand with unsigned integer type, then
the operand with unsigned integer type is converted to the type of the
operand with signed integer type.
Otherwise, both operands are converted to the unsigned integer type
corresponding to the type of the operand with signed integer type.
```
2 The values of floating operands and of the results of floating expressions may be
represented in greater precision and range than that required by the type; the types are not
changed thereby.52)

```
51) For example, addition of adouble _Complexand afloatentails just the conversion of the
floatoperand todouble(and yields adouble _Complexresult).
52) The cast and assignment operators are still required to perform their specified conversions as
described in 6.3.1.4 and 6.3.1.5.
```
```
§6.3.1.8 Language 45
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.3.2 Other operands

```
6.3.2.1 Lvalues, arrays, and function designators
```
1Anlvalueis an expression with an object type or an incomplete type other thanvoid;53)
if an lvalue does not designate an object when it is evaluated, the behavior is undefined.
When an object is said to have a particular type, the type is specified by the lvalue used to
designate the object. Amodifiable lvalueis an lvalue that does not have array type, does
not have an incomplete type, does not have a const-qualified type, and if it is a structure
or union, does not have any member (including, recursively, any member or element of
all contained aggregates or unions) with a const-qualified type.

2 Except when it is the operand of the sizeofoperator, the unary&operator, the++
operator, the--operator, or the left operand of the.operator or an assignment operator,
an lvalue that does not have array type is converted to the value stored in the designated
object (and is no longer an lvalue). If the lvalue has qualified type, the value has the
unqualified version of the type of the lvalue; otherwise, the value has the type of the
lvalue. If the lvalue has an incomplete type and does not have array type, the behavior is
undefined.

3 Except when it is the operand of thesizeofoperator or the unary&operator, or is a
string literal used to initialize an array, an expression that has type ‘‘array oftype’’ is
converted to an expression with type ‘‘pointer totype’’ that points to the initial element of
the array object and is not an lvalue. If the array object has register storage class, the
behavior is undefined.

4Afunction designatoris an expression that has function type. Except when it is the
operand of thesizeofoperator54)or the unary&operator, a function designator with
type ‘‘function returningtype’’ is converted to an expression that has type ‘‘pointer to
function returningtype’’.
Forward references: address and indirection operators (6.5.3.2), assignment operators
(6.5.16), common definitions <stddef.h> (7.17), initialization (6.7.8), postfix
increment and decrement operators (6.5.2.4), prefix increment and decrement operators
(6.5.3.1), thesizeofoperator (6.5.3.4), structure and union members (6.5.2.3).

```
53) The name ‘‘lvalue’’ comes originally from the assignment expressionE1 = E2, in which the left
operandE1is required to be a (modifiable) lvalue. It is perhaps better considered as representing an
object ‘‘locator value’’. What is sometimes called ‘‘rvalue’’ is in this International Standard described
as the ‘‘value of an expression’’.
An obvious example of an lvalue is an identifier of an object. As a further example, ifEis a unary
expression that is a pointer to an object,*Eis an lvalue that designates the object to whichEpoints.
54) Because this conversion does not occur, the operand of thesizeofoperator remains a function
designator and violates the constraint in 6.5.3.4.
```
```
46 Language §6.3.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.3.2.2 void
```
1 The (nonexistent) value of avoid expression(an expression that has typevoid) shall not
be used in any way, and implicit or explicit conversions (except tovoid) shall not be
applied to such an expression. If an expression of any other type is evaluated as a void
expression, its value or designator is discarded. (A void expression is evaluated for its
side effects.)
6.3.2.3 Pointers

1 A pointer tovoidmay be converted to or from a pointer to any incomplete or object
type. A pointer to any incomplete or object type may be converted to a pointer tovoid
and back again; the result shall compare equal to the original pointer.

2 For any qualifierq, a pointer to a non-q-qualified type may be converted to a pointer to
theq-qualified version of the type; the values stored in the original and converted pointers
shall compare equal.

3 An integer constant expression with the value 0, or such an expression cast to type
void *, is called anull pointer constant.55) If a null pointer constant is converted to a
pointer type, the resulting pointer, called anull pointer, is guaranteed to compare unequal
to a pointer to any object or function.

4 Conversion of a null pointer to another pointer type yields a null pointer of that type.
Any two null pointers shall compare equal.

5 An integer may be converted to any pointer type. Except as previously specified, the
result is implementation-defined, might not be correctly aligned, might not point to an
entity of the referenced type, and might be a trap representation.56)

6 Any pointer type may be converted to an integer type. Except as previously specified, the
result is implementation-defined. If the result cannot be represented in the integer type,
the behavior is undefined. The result need not be in the range of values of any integer
type.

7 A pointer to an object or incomplete type may be converted to a pointer to a different
object or incomplete type. If the resulting pointer is not correctly aligned57)for the
pointed-to type, the behavior is undefined. Otherwise, when converted back again, the
result shall compare equal to the original pointer. When a pointer to an object is

```
55) The macroNULLis defined in<stddef.h>(and other headers) as a null pointer constant; see 7.17.
56) The mapping functions for converting a pointer to an integer or an integer to a pointer are intended to
be consistent with the addressing structure of the execution environment.
57) In general, the concept ‘‘correctly aligned’’ is transitive: if a pointer to type A is correctly aligned for a
pointer to type B, which in turn is correctly aligned for a pointer to type C, then a pointer to type A is
correctly aligned for a pointer to type C.
```
```
§6.3.2.3 Language 47
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
converted to a pointer to a character type, the result points to the lowest addressed byte of
the object. Successive increments of the result, up to the size of the object, yield pointers
to the remaining bytes of the object.
```
8 A pointer to a function of one type may be converted to a pointer to a function of another
type and back again; the result shall compare equal to the original pointer. If a converted
pointer is used to call a function whose type is not compatible with the pointed-to type,
the behavior is undefined.
Forward references: cast operators (6.5.4), equality operators (6.5.9), integer types
capable of holding object pointers (7.18.1.4), simple assignment (6.5.16.1).

```
48 Language §6.3.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### 6.4 Lexical elements

```
Syntax
```
1 token:
keyword
identifier
constant
string-literal
punctuator
preprocessing-token:
header-name
identifier
pp-number
character-constant
string-literal
punctuator
each non-white-space character that cannot be one of the above
Constraints

2 Each preprocessing token that is converted to a token shall have the lexical form of a
keyword, an identifier, a constant, a string literal, or a punctuator.
Semantics

3Atokenis the minimal lexical element of the language in translation phases 7 and 8. The
categories of tokens are: keywords, identifiers, constants, string literals, and punctuators.
A preprocessing token is the minimal lexical element of the language in translation
phases 3 through 6. The categories of preprocessing tokens are: header names,
identifiers, preprocessing numbers, character constants, string literals, punctuators, and
single non-white-space characters that do not lexically match the other preprocessing
token categories.58) If a' or a"character matches the last category, the behavior is
undefined. Preprocessing tokens can be separated by white space; this consists of
comments (described later), orwhite-space characters(space, horizontal tab, new-line,
vertical tab, and form-feed), or both. As described in 6.10, in certain circumstances
during translation phase 4, white space (or the absence thereof) serves as more than
preprocessing token separation. White space may appear within a preprocessing token
only as part of a header name or between the quotation characters in a character constant
or string literal.

```
58) An additional category, placemarkers, is used internally in translation phase 4 (see 6.10.3.3); it cannot
occur in source files.
```
```
§6.4 Language 49
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
4 If the input stream has been parsed into preprocessing tokens up to a given character, the
next preprocessing token is the longest sequence of characters that could constitute a
preprocessing token. There is one exception to this rule: a header name preprocessing
token is only recognized within a#includepreprocessing directive, and within such a
directive, a sequence of characters that could be either a header name or a string literal is
recognized as the former.

5 EXAMPLE 1 The program fragment1Exis parsed as a preprocessing number token (one that is not a
valid floating or integer constant token), even though a parse as the pair of preprocessing tokens 1 andEx
might produce a valid expression (for example, ifExwere a macro defined as+1). Similarly, the program
fragment1E1is parsed as a preprocessing number (one that is a valid floating constant token), whether or
notEis a macro name.

6 EXAMPLE 2 The program fragmentx+++++yis parsed asx+++++y, which violates a constraint on
increment operators, even though the parsex+++++ymight yield a correct expression.
Forward references: character constants (6.4.4.4), comments (6.4.9), expressions (6.5),
floating constants (6.4.4.2), header names (6.4.7), macro replacement (6.10.3), postfix
increment and decrement operators (6.5.2.4), prefix increment and decrement operators
(6.5.3.1), preprocessing directives (6.10), preprocessing numbers (6.4.8), string literals
(6.4.5).

##### 6.4.1 Keywords

```
Syntax
```
1 keyword: one of
auto
break
case
char
const
continue
default
do
double
else

```
enum
extern
float
for
goto
if
inline
int
long
register
```
```
restrict
return
short
signed
sizeof
static
struct
switch
typedef
union
```
```
unsigned
void
volatile
while
_Bool
_Complex
_Imaginary
```
```
Semantics
```
2 The above tokens (case sensitive) are reserved (in translation phases 7 and 8) for use as
keywords, and shall not be used otherwise.

```
50 Language §6.4.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 6.4.2 Identifiers

```
6.4.2.1 General
Syntax
```
1 identifier:
identifier-nondigit
identifier identifier-nondigit
identifier digit
identifier-nondigit:
nondigit
universal-character-name
other implementation-defined characters
nondigit: one of
_abcdefghijklm
nopqrstuvwxyz
ABCDEFGHIJKLM
NOPQRSTUVWXYZ
digit: one of
0123456789
Semantics

2 An identifier is a sequence of nondigit characters (including the underscore _, the
lowercase and uppercase Latin letters, and other characters) and digits, which designates
one or more entities as described in 6.2.1. Lowercase and uppercase letters are distinct.
There is no specific limit on the maximum length of an identifier.

3 Each universal character name in an identifier shall designate a character whose encoding
in ISO/IEC 10646 falls into one of the ranges specified in annex D.59) The initial
character shall not be a universal character name designating a digit. An implementation
may allow multibyte characters that are not part of the basic source character set to
appear in identifiers; which characters and their correspondence to universal character
names is implementation-defined.

4 When preprocessing tokens are converted to tokens during translation phase 7, if a
preprocessing token could be converted to either a keyword or an identifier, it is converted
to a keyword.

```
59) On systems in which linkers cannot accept extended characters, an encoding of the universal character
name may be used in forming valid external identifiers. For example, some otherwise unused
character or sequence of characters may be used to encode the\uin a universal character name.
Extended characters may produce a long external identifier.
```
```
§6.4.2.1 Language 51
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Implementation limits
```
5 As discussed in 5.2.4.1, an implementation may limit the number of significant initial
characters in an identifier; the limit for anexternal name(an identifier that has external
linkage) may be more restrictive than that for aninternal name(a macro name or an
identifier that does not have external linkage). The number of significant characters in an
identifier is implementation-defined.

6 Any identifiers that differ in a significant character are different identifiers. If two
identifiers differ only in nonsignificant characters, the behavior is undefined.
Forward references: universal character names (6.4.3), macro replacement (6.10.3).
6.4.2.2 Predefined identifiers
Semantics

1 The identifier __func_ _ shall be implicitly declared by the translator as if,
immediately following the opening brace of each function definition, the declaration
static const char __func_ _[]="function-name";
appeared, wherefunction-nameis the name of the lexically-enclosing function.60)

2 This name is encoded as if the implicit declaration had been written in the source
character set and then translated into the execution character set as indicated in translation
phase 5.

3 EXAMPLE Consider the code fragment:
#include <stdio.h>
void myfunc(void)
{
printf("%s\n", __func_ _);
/* ... */
}
Each time the function is called, it will print to the standard output stream:
myfunc
Forward references: function definitions (6.9.1).

```
60) Since the name__func_ _is reserved for any use by the implementation (7.1.3), if any other
identifier is explicitly declared using the name__func_ _, the behavior is undefined.
```
```
52 Language §6.4.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 6.4.3 Universal character names

```
Syntax
```
1 universal-character-name:
\u hex-quad
\U hex-quad hex-quad
hex-quad:
hexadecimal-digit hexadecimal-digit
hexadecimal-digit hexadecimal-digit
Constraints

2 A universal character name shall not specify a character whose short identifier is less than
00A0 other than 0024 ($), 0040 (@), or 0060 (‘), nor one in the range D800 through
DFFF inclusive.61)
Description

3 Universal character names may be used in identifiers, character constants, and string
literals to designate characters that are not in the basic character set.
Semantics

4 The universal character name \Unnnnnnnn designates the character whose eight-digit
short identifier (as specified by ISO/IEC 10646) isnnnnnnnn.62) Similarly, the universal
character name\unnnndesignates the character whose four-digit short identifier isnnnn
(and whose eight-digit short identifier is 0000nnnn).

```
61) The disallowed characters are the characters in the basic character set and the code positions reserved
by ISO/IEC 10646 for control characters, the character DELETE, and the S-zone (reserved for use by
UTF−16).
62) Short identifiers for characters were first specified in ISO/IEC 10646−1/AMD9:1997.
```
```
§6.4.3 Language 53
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.4.4 Constants

```
Syntax
```
1 constant:
integer-constant
floating-constant
enumeration-constant
character-constant
Constraints

2 The value of a constant shall be in the range of representable values for its type.

```
Semantics
```
3 Each constant has a type, determined by its form and value, as detailed later.

```
6.4.4.1 Integer constants
Syntax
```
1 integer-constant:
decimal-constant integer-suffixopt
octal-constant integer-suffixopt
hexadecimal-constant integer-suffixopt
decimal-constant:
nonzero-digit
decimal-constant digit
octal-constant:
0
octal-constant octal-digit
hexadecimal-constant:
hexadecimal-prefix hexadecimal-digit
hexadecimal-constant hexadecimal-digit
hexadecimal-prefix: one of
0x 0X
nonzero-digit: one of
123456789
octal-digit: one of
01234567

```
54 Language §6.4.4.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
hexadecimal-digit: one of
0123456789
abcdef
ABCDEF
integer-suffix:
unsigned-suffix long-suffixopt
unsigned-suffix long-long-suffix
long-suffix unsigned-suffixopt
long-long-suffix unsigned-suffixopt
unsigned-suffix: one of
uU
long-suffix: one of
lL
long-long-suffix: one of
ll LL
Description
```
2 An integer constant begins with a digit, but has no period or exponent part. It may have a
prefix that specifies its base and a suffix that specifies its type.

3 A decimal constant begins with a nonzero digit and consists of a sequence of decimal
digits. An octal constant consists of the prefix 0 optionally followed by a sequence of the
digits 0 through 7 only. A hexadecimal constant consists of the prefix0xor0Xfollowed
by a sequence of the decimal digits and the lettersa(orA) throughf(orF) with values
10 through 15 respectively.
Semantics

4 The value of a decimal constant is computed base 10; that of an octal constant, base 8;
that of a hexadecimal constant, base 16. The lexically first digit is the most significant.

5 The type of an integer constant is the first of the corresponding list in which its value can
be represented.

```
§6.4.4.1 Language 55
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

Octal or Hexadecimal
Suffix Decimal Constant Constant

```
int int
long int unsigned int
long int
unsigned long int
long long int
unsigned long long int
```
```
long long int
```
none

```
unsigned int unsigned int
unsigned long int unsigned long int
unsigned long long int unsigned long long int
```
u or U

```
long int long int
unsigned long int
long long int
unsigned long long int
```
```
long long int
```
l or L

Both u or U unsigned long int unsigned long int
and l or L unsigned long long int unsigned long long int

```
long long int
unsigned long long int
```
ll or LL long long int

Both u or U
and ll or LL

```
unsigned long long int unsigned long long int
```
If an integer constant cannot be represented by any type in its list, it may have an
extended integer type, if the extended integer type can represent its value. If all of the
types in the list for the constant are signed, the extended integer type shall be signed. If
all of the types in the list for the constant are unsigned, the extended integer type shall be
unsigned. If the list contains both signed and unsigned types, the extended integer type
may be signed or unsigned.

56 Language §6.4.4.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.4.4.2 Floating constants
Syntax
```
1 floating-constant:
decimal-floating-constant
hexadecimal-floating-constant
decimal-floating-constant:
fractional-constant exponent-partopt floating-suffixopt
digit-sequence exponent-part floating-suffixopt
hexadecimal-floating-constant:
hexadecimal-prefix hexadecimal-fractional-constant
binary-exponent-part floating-suffixopt
hexadecimal-prefix hexadecimal-digit-sequence
binary-exponent-part floating-suffixopt
fractional-constant:
digit-sequenceopt. digit-sequence
digit-sequence.
exponent-part:
e signopt digit-sequence
E signopt digit-sequence
sign: one of
+-
digit-sequence:
digit
digit-sequence digit
hexadecimal-fractional-constant:
hexadecimal-digit-sequenceopt.
hexadecimal-digit-sequence
hexadecimal-digit-sequence.
binary-exponent-part:
p signopt digit-sequence
P signopt digit-sequence
hexadecimal-digit-sequence:
hexadecimal-digit
hexadecimal-digit-sequence hexadecimal-digit
floating-suffix: one of
flFL

```
§6.4.4.2 Language 57
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 A floating constant has asignificand partthat may be followed by anexponent partand a
suffix that specifies its type. The components of the significand part may include a digit
sequence representing the whole-number part, followed by a period (.), followed by a
digit sequence representing the fraction part. The components of the exponent part are an
e,E,p,orPfollowed by an exponent consisting of an optionally signed digit sequence.
Either the whole-number part or the fraction part has to be present; for decimal floating
constants, either the period or the exponent part has to be present.
Semantics

3 The significand part is interpreted as a (decimal or hexadecimal) rational number; the
digit sequence in the exponent part is interpreted as a decimal integer. For decimal
floating constants, the exponent indicates the power of 10 by which the significand part is
to be scaled. For hexadecimal floating constants, the exponent indicates the power of 2
by which the significand part is to be scaled. For decimal floating constants, and also for
hexadecimal floating constants whenFLT_RADIXis not a power of 2, the result is either
the nearest representable value, or the larger or smaller representable value immediately
adjacent to the nearest representable value, chosen in an implementation-defined manner.
For hexadecimal floating constants when FLT_RADIXis a power of 2, the result is
correctly rounded.

4 An unsuffixed floating constant has typedouble. If suffixed by the letterforF,ithas
typefloat. If suffixed by the letterlorL, it has typelong double.

5 Floating constants are converted to internal format as if at translation-time. The
conversion of a floating constant shall not raise an exceptional condition or a floating-
point exception at execution time.
Recommended practice

6 The implementation should produce a diagnostic message if a hexadecimal constant
cannot be represented exactly in its evaluation format; the implementation should then
proceed with the translation of the program.

7 The translation-time conversion of floating constants should match the execution-time
conversion of character strings by library functions, such as strtod, giv en matching
inputs suitable for both conversions, the same result format, and default execution-time
rounding.63)

```
63) The specification for the library functions recommends more accurate conversion than required for
floating constants (see 7.20.1.3).
```
```
58 Language §6.4.4.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.4.4.3 Enumeration constants
Syntax
```
1 enumeration-constant:
identifier
Semantics

2 An identifier declared as an enumeration constant has typeint.

```
Forward references: enumeration specifiers (6.7.2.2).
6.4.4.4 Character constants
Syntax
```
1 character-constant:
' c-char-sequence '
L' c-char-sequence '
c-char-sequence:
c-char
c-char-sequence c-char
c-char:
any member of the source character set except
the single-quote', backslash\, or new-line character
escape-sequence
escape-sequence:
simple-escape-sequence
octal-escape-sequence
hexadecimal-escape-sequence
universal-character-name
simple-escape-sequence: one of
\' \" \? \\
\a \b \f \n \r \t \v
octal-escape-sequence:
\ octal-digit
\ octal-digit octal-digit
\ octal-digit octal-digit octal-digit
hexadecimal-escape-sequence:
\x hexadecimal-digit
hexadecimal-escape-sequence hexadecimal-digit

```
§6.4.4.4 Language 59
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 An integer character constant is a sequence of one or more multibyte characters enclosed
in single-quotes, as in'x'. A wide character constant is the same, except prefixed by the
letter L. With a few exceptions detailed later, the elements of the sequence are any
members of the source character set; they are mapped in an implementation-defined
manner to members of the execution character set.

3 The single-quote ', the double-quote ", the question-mark ?, the backslash \, and
arbitrary integer values are representable according to the following table of escape
sequences:
single quote'\'
double quote"\"
question mark?\?
backslash\\\
octal character \octal digits
hexadecimal character \xhexadecimal digits

4 The double-quote"and question-mark?are representable either by themselves or by the
escape sequences\"and\?, respectively, but the single-quote'and the backslash\
shall be represented, respectively, by the escape sequences\'and\\.

5 The octal digits that follow the backslash in an octal escape sequence are taken to be part
of the construction of a single character for an integer character constant or of a single
wide character for a wide character constant. The numerical value of the octal integer so
formed specifies the value of the desired character or wide character.

6 The hexadecimal digits that follow the backslash and the letterxin a hexadecimal escape
sequence are taken to be part of the construction of a single character for an integer
character constant or of a single wide character for a wide character constant. The
numerical value of the hexadecimal integer so formed specifies the value of the desired
character or wide character.

7 Each octal or hexadecimal escape sequence is the longest sequence of characters that can
constitute the escape sequence.

8 In addition, characters not in the basic character set are representable by universal
character names and certain nongraphic characters are representable by escape sequences
consisting of the backslash\followed by a lowercase letter:\a,\b,\f,\n,\r,\t,
and\v.64)

```
64) The semantics of these characters were discussed in 5.2.2. If any other character follows a backslash,
the result is not a token and a diagnostic is required. See ‘‘future language directions’’ (6.11.4).
```
```
60 Language §6.4.4.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Constraints
```
9 The value of an octal or hexadecimal escape sequence shall be in the range of
representable values for the typeunsigned charfor an integer character constant, or
the unsigned type corresponding towchar_tfor a wide character constant.
Semantics

10 An integer character constant has typeint. The value of an integer character constant
containing a single character that maps to a single-byte execution character is the
numerical value of the representation of the mapped character interpreted as an integer.
The value of an integer character constant containing more than one character (e.g.,
'ab'), or containing a character or escape sequence that does not map to a single-byte
execution character, is implementation-defined. If an integer character constant contains
a single character or escape sequence, its value is the one that results when an object with
typecharwhose value is that of the single character or escape sequence is converted to
typeint.

11 A wide character constant has type wchar_t, an integer type defined in the
<stddef.h> header. The value of a wide character constant containing a single
multibyte character that maps to a member of the extended execution character set is the
wide character corresponding to that multibyte character, as defined by the mbtowc
function, with an implementation-defined current locale. The value of a wide character
constant containing more than one multibyte character, or containing a multibyte
character or escape sequence not represented in the extended execution character set, is
implementation-defined.

12 EXAMPLE 1 The construction'\0'is commonly used to represent the null character.

13 EXAMPLE 2 Consider implementations that use two’s-complement representation for integers and eight
bits for objects that have typechar. In an implementation in which typecharhas the same range of
values assigned char, the integer character constant'\xFF'has the value−1; if typecharhas the
same range of values asunsigned char, the character constant'\xFF'has the value+255.

14 EXAMPLE 3 Even if eight bits are used for objects that have typechar, the construction'\x123'
specifies an integer character constant containing only one character, since a hexadecimal escape sequence
is terminated only by a non-hexadecimal character. To specify an integer character constant containing the
two characters whose values are'\x12'and'3', the construction'\0223'may be used, since an octal
escape sequence is terminated after three octal digits. (The value of this two-character integer character
constant is implementation-defined.)

15 EXAMPLE 4 Even if 12 or more bits are used for objects that have typewchar_t, the construction
L'\1234'specifies the implementation-defined value that results from the combination of the values
0123 and'4'.
Forward references: common definitions<stddef.h>(7.17), thembtowcfunction
(7.20.7.2).

```
§6.4.4.4 Language 61
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.4.5 String literals

```
Syntax
```
1 string-literal:
" s-char-sequenceopt "
L" s-char-sequenceopt "
s-char-sequence:
s-char
s-char-sequence s-char
s-char:
any member of the source character set except
the double-quote", backslash\, or new-line character
escape-sequence
Description

2Acharacter string literalis a sequence of zero or more multibyte characters enclosed in
double-quotes, as in"xyz".Awide string literalis the same, except prefixed by the
letterL.

3 The same considerations apply to each element of the sequence in a character string
literal or a wide string literal as if it were in an integer character constant or a wide
character constant, except that the single-quote'is representable either by itself or by the
escape sequence\', but the double-quote"shall be represented by the escape sequence
\".
Semantics

4 In translation phase 6, the multibyte character sequences specified by any sequence of
adjacent character and wide string literal tokens are concatenated into a single multibyte
character sequence. If any of the tokens are wide string literal tokens, the resulting
multibyte character sequence is treated as a wide string literal; otherwise, it is treated as a
character string literal.

5 In translation phase 7, a byte or code of value zero is appended to each multibyte
character sequence that results from a string literal or literals.65) The multibyte character
sequence is then used to initialize an array of static storage duration and length just
sufficient to contain the sequence. For character string literals, the array elements have
type char, and are initialized with the individual bytes of the multibyte character
sequence; for wide string literals, the array elements have type wchar_t, and are
initialized with the sequence of wide characters corresponding to the multibyte character

```
65) A character string literal need not be a string (see 7.1.1), because a null character may be embedded in
it by a\0escape sequence.
```
```
62 Language §6.4.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
sequence, as defined by thembstowcsfunction with an implementation-defined current
locale. The value of a string literal containing a multibyte character or escape sequence
not represented in the execution character set is implementation-defined.
```
6 It is unspecified whether these arrays are distinct provided their elements have the
appropriate values. If the program attempts to modify such an array, the behavior is
undefined.

7 EXAMPLE This pair of adjacent character string literals
"\x12" "3"
produces a single character string literal containing the two characters whose values are'\x12'and'3',
because escape sequences are converted into single members of the execution character set just prior to
adjacent string literal concatenation.
Forward references: common definitions <stddef.h> (7.17), the mbstowcs
function (7.20.8.1).

##### 6.4.6 Punctuators

```
Syntax
```
1 punctuator: one of
[](){}.->
++ -- & * + - ~!
/%<<>><><=>===!=^|&&||
?:;...
= *= /= %= += -= <<= >>= &= ^= |=
,###
<: :> <% %> %: %:%:
Semantics

2 A punctuator is a symbol that has independent syntactic and semantic significance.
Depending on context, it may specify an operation to be performed (which in turn may
yield a value or a function designator, produce a side effect, or some combination thereof)
in which case it is known as anoperator (other forms of operator also exist in some
contexts). Anoperandis an entity on which an operator acts.

```
§6.4.6 Language 63
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 In all aspects of the language, the six tokens66)

```
<: :> <% %> %: %:%:
behave, respectively, the same as the six tokens
[]{}###
except for their spelling.67)
Forward references: expressions (6.5), declarations (6.7), preprocessing directives
(6.10), statements (6.8).
```
##### 6.4.7 Header names

```
Syntax
```
1 header-name:
< h-char-sequence >
" q-char-sequence "
h-char-sequence:
h-char
h-char-sequence h-char
h-char:
any member of the source character set except
the new-line character and>
q-char-sequence:
q-char
q-char-sequence q-char
q-char:
any member of the source character set except
the new-line character and"
Semantics

2 The sequences in both forms of header names are mapped in an implementation-defined
manner to headers or external source file names as specified in 6.10.2.

3 If the characters',\,",//,or/*occur in the sequence between the<and>delimiters,
the behavior is undefined. Similarly, if the characters ',\, //,or/* occur in the

```
66) These tokens are sometimes called ‘‘digraphs’’.
67) Thus[and<:behave differently when ‘‘stringized’’ (see 6.10.3.2), but can otherwise be freely
interchanged.
```
```
64 Language §6.4.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
sequence between the " delimiters, the behavior is undefined.68) A header name
preprocessing token is recognized only within a#includepreprocessing directive.
```
4 EXAMPLE The following sequence of characters:
0x3<1/a.h>1e2
#include <1/a.h>
#define const.member@$
forms the following sequence of preprocessing tokens (with each individual preprocessing token delimited
by a{on the left and a}on the right).
{0x3}{<}{ 1 }{/}{a}{.}{h}{>}{1e2}
{#}{include}{<1/a.h>}
{#}{define}{const}{.}{member}{@}{$}
Forward references: source file inclusion (6.10.2).

##### 6.4.8 Preprocessing numbers

```
Syntax
```
1 pp-number:
digit

. digit
pp-number digit
pp-number identifier-nondigit
pp-number e sign
pp-number E sign
pp-number p sign
pp-number P sign
pp-number.
Description

2 A preprocessing number begins with a digit optionally preceded by a period (.) and may
be followed by valid identifier characters and the character sequencese+,e-,E+,E-,
p+,p-,P+,orP-.

3 Preprocessing number tokens lexically include all floating and integer constant tokens.

```
Semantics
```
4 A preprocessing number does not have type or a value; it acquires both after a successful
conversion (as part of translation phase 7) to a floating constant token or an integer
constant token.

```
68) Thus, sequences of characters that resemble escape sequences cause undefined behavior.
```
```
§6.4.8 Language 65
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.4.9 Comments

1 Except within a character constant, a string literal, or a comment, the characters /*
introduce a comment. The contents of such a comment are examined only to identify
multibyte characters and to find the characters*/that terminate it.69)

2 Except within a character constant, a string literal, or a comment, the characters //
introduce a comment that includes all multibyte characters up to, but not including, the
next new-line character. The contents of such a comment are examined only to identify
multibyte characters and to find the terminating new-line character.

3 EXAMPLE
"a//b" // four-character string literal
#include "//e" // undefined behavior
// */ // comment, not syntax error
f = g/**//h; // equivalent tof=g/h;
//\
i(); // part of a two-line comment
/\
/ j(); // part of a two-line comment
#define glue(x,y) x##y
glue(/,/) k(); // syntax error, not comment
/*//*/ l(); // equivalent tol();
m = n//**/o
+p; //equivalent tom=n+p;

```
69) Thus,/* ...*/comments do not nest.
```
```
66 Language §6.4.9
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### 6.5 Expressions

1Anexpressionis a sequence of operators and operands that specifies computation of a
value, or that designates an object or a function, or that generates side effects, or that
performs a combination thereof.

2 Between the previous and next sequence point an object shall have its stored value
modified at most once by the evaluation of an expression. Furthermore, the prior value
shall be read only to determine the value to be stored.70)

3 The grouping of operators and operands is indicated by the syntax.71) Except as specified
later (for the function-call(),&&,||,?:, and comma operators), the order of evaluation
of subexpressions and the order in which side effects take place are both unspecified.

4 Some operators (the unary operator~, and the binary operators<<,>>,&,^, and|,
collectively described as bitwise operators) are required to have operands that have
integer type. These operators return values that depend on the internal representations of
integers, and have implementation-defined and undefined aspects for signed types.

5 If anexceptional conditionoccurs during the evaluation of an expression (that is, if the
result is not mathematically defined or not in the range of representable values for its
type), the behavior is undefined.

6 Theeffective typeof an object for an access to its stored value is the declared type of the
object, if any.72) If a value is stored into an object having no declared type through an
lvalue having a type that is not a character type, then the type of the lvalue becomes the
effective type of the object for that access and for subsequent accesses that do not modify

```
70) This paragraph renders undefined statement expressions such as
i = ++i + 1;
a[i++] = i;
while allowing
i=i+1;
a[i] = i;
```
```
71) The syntax specifies the precedence of operators in the evaluation of an expression, which is the same
as the order of the major subclauses of this subclause, highest precedence first. Thus, for example, the
expressions allowed as the operands of the binary+operator (6.5.6) are those expressions defined in
6.5.1 through 6.5.6. The exceptions are cast expressions (6.5.4) as operands of unary operators
(6.5.3), and an operand contained between any of the following pairs of operators: grouping
parentheses()(6.5.1), subscripting brackets[](6.5.2.1), function-call parentheses()(6.5.2.2), and
the conditional operator?:(6.5.15).
Within each major subclause, the operators have the same precedence. Left- or right-associativity is
indicated in each subclause by the syntax for the expressions discussed therein.
72) Allocated objects have no declared type.
```
```
§6.5 Language 67
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
the stored value. If a value is copied into an object having no declared type using
memcpyormemmove, or is copied as an array of character type, then the effective type
of the modified object for that access and for subsequent accesses that do not modify the
value is the effective type of the object from which the value is copied, if it has one. For
all other accesses to an object having no declared type, the effective type of the object is
simply the type of the lvalue used for the access.
```
7 An object shall have its stored value accessed only by an lvalue expression that has one of
the following types:73)
— a type compatible with the effective type of the object,
— a qualified version of a type compatible with the effective type of the object,
— a type that is the signed or unsigned type corresponding to the effective type of the
object,
— a type that is the signed or unsigned type corresponding to a qualified version of the
effective type of the object,
— an aggregate or union type that includes one of the aforementioned types among its
members (including, recursively, a member of a subaggregate or contained union), or
— a character type.

8 A floating expression may becontracted, that is, evaluated as though it were an atomic
operation, thereby omitting rounding errors implied by the source code and the
expression evaluation method.74) TheFP_CONTRACTpragma in<math.h>provides a
way to disallow contracted expressions. Otherwise, whether and how expressions are
contracted is implementation-defined.75)
Forward references: theFP_CONTRACTpragma (7.12.2), copying functions (7.21.2).

```
73) The intent of this list is to specify those circumstances in which an object may or may not be aliased.
74) A contracted expression might also omit the raising of floating-point exceptions.
75) This license is specifically intended to allow implementations to exploit fast machine instructions that
combine multiple C operators. As contractions potentially undermine predictability, and can even
decrease accuracy for containing expressions, their use needs to be well-defined and clearly
documented.
```
```
68 Language §6.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 6.5.1 Primary expressions

```
Syntax
```
1 primary-expression:
identifier
constant
string-literal
( expression )
Semantics

2 An identifier is a primary expression, provided it has been declared as designating an
object (in which case it is an lvalue) or a function (in which case it is a function
designator).76)

3 A constant is a primary expression. Its type depends on its form and value, as detailed in
6.4.4.

4 A string literal is a primary expression. It is an lvalue with type as detailed in 6.4.5.

5 A parenthesized expression is a primary expression. Its type and value are identical to
those of the unparenthesized expression. It is an lvalue, a function designator, or a void
expression if the unparenthesized expression is, respectively, an lvalue, a function
designator, or a void expression.
Forward references: declarations (6.7).

### 6.5.2 Postfix operators

```
Syntax
```
1 postfix-expression:
primary-expression
postfix-expression [ expression ]
postfix-expression ( argument-expression-listopt )
postfix-expression. identifier
postfix-expression -> identifier
postfix-expression ++
postfix-expression --
( type-name ){initializer-list }
( type-name ){initializer-list ,}

```
76) Thus, an undeclared identifier is a violation of the syntax.
```
```
§6.5.2 Language 69
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
argument-expression-list:
assignment-expression
argument-expression-list , assignment-expression
6.5.2.1 Array subscripting
Constraints
```
1 One of the expressions shall have type ‘‘pointer to objecttype’’, the other expression shall
have integer type, and the result has type ‘‘type’’.
Semantics

2 A postfix expression followed by an expression in square brackets[]is a subscripted
designation of an element of an array object. The definition of the subscript operator[]
is thatE1[E2]is identical to(*((E1)+(E2))). Because of the conversion rules that
apply to the binary+operator, ifE1is an array object (equivalently, a pointer to the
initial element of an array object) andE2is an integer,E1[E2]designates theE2-th
element ofE1(counting from zero).

3 Successive subscript operators designate an element of a multidimensional array object.
IfEis ann-dimensional array (n≥2) with dimensions i×j×...×k, thenE(used as
other than an lvalue) is converted to a pointer to an (n−1)-dimensional array with
dimensions j×...×k. If the unary*operator is applied to this pointer explicitly, or
implicitly as a result of subscripting, the result is the pointed-to (n−1)-dimensional array,
which itself is converted into a pointer if used as other than an lvalue. It follows from this
that arrays are stored in row-major order (last subscript varies fastest).

4 EXAMPLE Consider the array object defined by the declaration
int x[3][5];
Herexis a 3×5 array ofints; more precisely,xis an array of three element objects, each of which is an
array of fiveints. In the expressionx[i], which is equivalent to(*((x)+(i))),xis first converted to
a pointer to the initial array of fiveints. Theniis adjusted according to the type ofx, which conceptually
entails multiplyingiby the size of the object to which the pointer points, namely an array of fiveint
objects. The results are added and indirection is applied to yield an array of fiveints. When used in the
expressionx[i][j], that array is in turn converted to a pointer to the first of theints, sox[i][j]
yields anint.
Forward references: additive operators (6.5.6), address and indirection operators
(6.5.3.2), array declarators (6.7.5.2).

```
70 Language §6.5.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.5.2.2 Function calls
Constraints
```
1 The expression that denotes the called function77)shall have type pointer to function
returningvoidor returning an object type other than an array type.

2 If the expression that denotes the called function has a type that includes a prototype, the
number of arguments shall agree with the number of parameters. Each argument shall
have a type such that its value may be assigned to an object with the unqualified version
of the type of its corresponding parameter.
Semantics

3 A postfix expression followed by parentheses()containing a possibly empty, comma-
separated list of expressions is a function call. The postfix expression denotes the called
function. The list of expressions specifies the arguments to the function.

4 An argument may be an expression of any object type. In preparing for the call to a
function, the arguments are evaluated, and each parameter is assigned the value of the
corresponding argument.78)

5 If the expression that denotes the called function has type pointer to function returning an
object type, the function call expression has the same type as that object type, and has the
value determined as specified in 6.8.6.4. Otherwise, the function call has typevoid.If
an attempt is made to modify the result of a function call or to access it after the next
sequence point, the behavior is undefined.

6 If the expression that denotes the called function has a type that does not include a
prototype, the integer promotions are performed on each argument, and arguments that
have type float are promoted to double. These are called the default argument
promotions. If the number of arguments does not equal the number of parameters, the
behavior is undefined. If the function is defined with a type that includes a prototype, and
either the prototype ends with an ellipsis (, ...) or the types of the arguments after
promotion are not compatible with the types of the parameters, the behavior is undefined.
If the function is defined with a type that does not include a prototype, and the types of
the arguments after promotion are not compatible with those of the parameters after
promotion, the behavior is undefined, except for the following cases:

```
77) Most often, this is the result of converting an identifier that is a function designator.
78) A function may change the values of its parameters, but these changes cannot affect the values of the
arguments. On the other hand, it is possible to pass a pointer to an object, and the function may
change the value of the object pointed to. A parameter declared to have array or function type is
adjusted to have a pointer type as described in 6.9.1.
```
```
§6.5.2.2 Language 71
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— one promoted type is a signed integer type, the other promoted type is the
corresponding unsigned integer type, and the value is representable in both types;
— both types are pointers to qualified or unqualified versions of a character type or
void.
```
7 If the expression that denotes the called function has a type that does include a prototype,
the arguments are implicitly converted, as if by assignment, to the types of the
corresponding parameters, taking the type of each parameter to be the unqualified version
of its declared type. The ellipsis notation in a function prototype declarator causes
argument type conversion to stop after the last declared parameter. The default argument
promotions are performed on trailing arguments.

8 No other conversions are performed implicitly; in particular, the number and types of
arguments are not compared with those of the parameters in a function definition that
does not include a function prototype declarator.

9 If the function is defined with a type that is not compatible with the type (of the
expression) pointed to by the expression that denotes the called function, the behavior is
undefined.

10 The order of evaluation of the function designator, the actual arguments, and
subexpressions within the actual arguments is unspecified, but there is a sequence point
before the actual call.

11 Recursive function calls shall be permitted, both directly and indirectly through any chain
of other functions.

12 EXAMPLE In the function call
(*pf[f1()]) (f2(), f3() + f4())
the functionsf1,f2,f3, andf4may be called in any order. All side effects have to be completed before
the function pointed to bypf[f1()]is called.
Forward references: function declarators (including prototypes) (6.7.5.3), function
definitions (6.9.1), thereturnstatement (6.8.6.4), simple assignment (6.5.16.1).
6.5.2.3 Structure and union members
Constraints

1 The first operand of the.operator shall have a qualified or unqualified structure or union
type, and the second operand shall name a member of that type.

2 The first operand of the->operator shall have type ‘‘pointer to qualified or unqualified
structure’’ or ‘‘pointer to qualified or unqualified union’’, and the second operand shall
name a member of the type pointed to.

```
72 Language §6.5.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Semantics
```
3 A postfix expression followed by the.operator and an identifier designates a member of
a structure or union object. The value is that of the named member, and is an lvalue if the
first expression is an lvalue. If the first expression has qualified type, the result has the
so-qualified version of the type of the designated member.

4 A postfix expression followed by the->operator and an identifier designates a member
of a structure or union object. The value is that of the named member of the object to
which the first expression points, and is an lvalue.79) If the first expression is a pointer to
a qualified type, the result has the so-qualified version of the type of the designated
member.

5 One special guarantee is made in order to simplify the use of unions: if a union contains
several structures that share a common initial sequence (see below), and if the union
object currently contains one of these structures, it is permitted to inspect the common
initial part of any of them anywhere that a declaration of the complete type of the union is
visible. Two structures share acommon initial sequenceif corresponding members have
compatible types (and, for bit-fields, the same widths) for a sequence of one or more
initial members.

6 EXAMPLE 1 Iffis a function returning a structure or union, andxis a member of that structure or
union,f().xis a valid postfix expression but is not an lvalue.

7 EXAMPLE 2 In:
struct s { int i; const int ci; };
struct s s;
const struct s cs;
volatile struct s vs;
the various members have the types:
s.i int
s.ci const int
cs.i const int
cs.ci const int
vs.i volatile int
vs.ci volatile const int

```
79) If&Eis a valid pointer expression (where&is the ‘‘address-of ’’ operator, which generates a pointer to
its operand), the expression(&E)->MOSis the same asE.MOS.
```
```
§6.5.2.3 Language 73
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
8 EXAMPLE 3 The following is a valid fragment:
union {
struct {
int alltypes;
}n;
struct {
int type;
int intnode;
} ni;
struct {
int type;
double doublenode;
} nf;
}u;
u.nf.type = 1;
u.nf.doublenode = 3.14;
/* ... */
if (u.n.alltypes == 1)
if (sin(u.nf.doublenode) == 0.0)
/* ... */
The following is not a valid fragment (because the union type is not visible within functionf):
struct t1 { int m; };
struct t2 { int m; };
int f(struct t1 * p1, struct t2 * p2)
{
if (p1->m < 0)
p2->m = -p2->m;
return p1->m;
}
int g()
{
union {
struct t1 s1;
struct t2 s2;
}u;
/* ... */
return f(&u.s1, &u.s2);
}
Forward references: address and indirection operators (6.5.3.2), structure and union
specifiers (6.7.2.1).

```
74 Language §6.5.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.5.2.4 Postfix increment and decrement operators
Constraints
```
1 The operand of the postfix increment or decrement operator shall have qualified or
unqualified real or pointer type and shall be a modifiable lvalue.
Semantics

2 The result of the postfix ++ operator is the value of the operand. After the result is
obtained, the value of the operand is incremented. (That is, the value 1 of the appropriate
type is added to it.) See the discussions of additive operators and compound assignment
for information on constraints, types, and conversions and the effects of operations on
pointers. The side effect of updating the stored value of the operand shall occur between
the previous and the next sequence point.

3 The postfix--operator is analogous to the postfix++operator, except that the value of
the operand is decremented (that is, the value 1 of the appropriate type is subtracted from
it).
Forward references: additive operators (6.5.6), compound assignment (6.5.16.2).
6.5.2.5 Compound literals
Constraints

1 The type name shall specify an object type or an array of unknown size, but not a variable
length array type.

2 No initializer shall attempt to provide a value for an object not contained within the entire
unnamed object specified by the compound literal.

3 If the compound literal occurs outside the body of a function, the initializer list shall
consist of constant expressions.
Semantics

4 A postfix expression that consists of a parenthesized type name followed by a brace-
enclosed list of initializers is acompound literal. It provides an unnamed object whose
value is given by the initializer list.80)

5 If the type name specifies an array of unknown size, the size is determined by the
initializer list as specified in 6.7.8, and the type of the compound literal is that of the
completed array type. Otherwise (when the type name specifies an object type), the type
of the compound literal is that specified by the type name. In either case, the result is an
lvalue.

```
80) Note that this differs from a cast expression. For example, a cast specifies a conversion to scalar types
orvoidonly, and the result of a cast expression is not an lvalue.
```
```
§6.5.2.5 Language 75
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
6 The value of the compound literal is that of an unnamed object initialized by the
initializer list. If the compound literal occurs outside the body of a function, the object
has static storage duration; otherwise, it has automatic storage duration associated with
the enclosing block.

7 All the semantic rules and constraints for initializer lists in 6.7.8 are applicable to
compound literals.81)

8 String literals, and compound literals with const-qualified types, need not designate
distinct objects.82)

9 EXAMPLE 1 The file scope definition
int *p = (int []){2, 4};
initializespto point to the first element of an array of two ints, the first having the value two and the
second, four. The expressions in this compound literal are required to be constant. The unnamed object
has static storage duration.

10 EXAMPLE 2 In contrast, in
void f(void)
{
int *p;
/*...*/
p = (int [2]){*p};
/*...*/
}
pis assigned the address of the first element of an array of two ints, the first having the value previously
pointed to bypand the second, zero. The expressions in this compound literal need not be constant. The
unnamed object has automatic storage duration.

11 EXAMPLE 3 Initializers with designations can be combined with compound literals. Structure objects
created using compound literals can be passed to functions without depending on member order:
drawline((struct point){.x=1, .y=1},
(struct point){.x=3, .y=4});
Or, ifdrawlineinstead expected pointers tostruct point:
drawline(&(struct point){.x=1, .y=1},
&(struct point){.x=3, .y=4});

12 EXAMPLE 4 A read-only compound literal can be specified through constructions like:
(const float []){1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6}

```
81) For example, subobjects without explicit initializers are initialized to zero.
82) This allows implementations to share storage for string literals and constant compound literals with
the same or overlapping representations.
```
```
76 Language §6.5.2.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
13 EXAMPLE 5 The following three expressions have different meanings:
"/tmp/fileXXXXXX"
(char []){"/tmp/fileXXXXXX"}
(const char []){"/tmp/fileXXXXXX"}
The first always has static storage duration and has type array ofchar, but need not be modifiable; the last
two hav e automatic storage duration when they occur within the body of a function, and the first of these
two is modifiable.

14 EXAMPLE 6 Like string literals, const-qualified compound literals can be placed into read-only memory
and can even be shared. For example,
(const char []){"abc"} == "abc"
might yield 1 if the literals’ storage is shared.

15 EXAMPLE 7 Since compound literals are unnamed, a single compound literal cannot specify a circularly
linked object. For example, there is no way to write a self-referential compound literal that could be used
as the function argument in place of the named objectendless_zerosbelow:
struct int_list { int car; struct int_list *cdr; };
struct int_list endless_zeros = {0, &endless_zeros};
eval(endless_zeros);

16 EXAMPLE 8 Each compound literal creates only a single object in a given scope:
struct s { int i; };
int f (void)
{
struct s *p = 0, *q;
int j = 0;
again:
q = p, p = &((struct s){ j++ });
if (j < 2) goto again;
return p == q && q->i == 1;
}
The functionf()always returns the value 1.

17 Note that if an iteration statement were used instead of an explicitgotoand a labeled statement, the
lifetime of the unnamed object would be the body of the loop only, and on entry next time aroundpwould
have an indeterminate value, which would result in undefined behavior.
Forward references: type names (6.7.6), initialization (6.7.8).

```
§6.5.2.5 Language 77
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.5.3 Unary operators

```
Syntax
```
1 unary-expression:
postfix-expression
++ unary-expression
-- unary-expression
unary-operator cast-expression
sizeof unary-expression
sizeof ( type-name )
unary-operator: one of
&*+-~!
6.5.3.1 Prefix increment and decrement operators
Constraints

1 The operand of the prefix increment or decrement operator shall have qualified or
unqualified real or pointer type and shall be a modifiable lvalue.
Semantics

2 The value of the operand of the prefix++operator is incremented. The result is the new
value of the operand after incrementation. The expression++Eis equivalent to(E+=1).
See the discussions of additive operators and compound assignment for information on
constraints, types, side effects, and conversions and the effects of operations on pointers.

3 The prefix--operator is analogous to the prefix++operator, except that the value of the
operand is decremented.
Forward references: additive operators (6.5.6), compound assignment (6.5.16.2).
6.5.3.2 Address and indirection operators
Constraints

1 The operand of the unary&operator shall be either a function designator, the result of a
[]or unary*operator, or an lvalue that designates an object that is not a bit-field and is
not declared with theregisterstorage-class specifier.

2 The operand of the unary*operator shall have pointer type.

```
Semantics
```
3 The unary&operator returns the address of its operand. If the operand has type ‘‘type’’,
the result has type ‘‘pointer totype’’. If the operand is the result of a unary*operator,
neither that operator nor the &operator is evaluated and the result is as if both were
omitted, except that the constraints on the operators still apply and the result is not an
lvalue. Similarly, if the operand is the result of a[]operator, neither the&operator nor

```
78 Language §6.5.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
the unary*that is implied by the[]is evaluated and the result is as if the&operator
were removed and the[]operator were changed to a+operator. Otherwise, the result is
a pointer to the object or function designated by its operand.
```
4 The unary*operator denotes indirection. If the operand points to a function, the result is
a function designator; if it points to an object, the result is an lvalue designating the
object. If the operand has type ‘‘pointer to type’’, the result has type ‘‘type’’. If an
invalid value has been assigned to the pointer, the behavior of the unary*operator is
undefined.83)
Forward references: storage-class specifiers (6.7.1), structure and union specifiers
(6.7.2.1).
6.5.3.3 Unary arithmetic operators
Constraints

1 The operand of the unary+or-operator shall have arithmetic type; of the~operator,
integer type; of the!operator, scalar type.
Semantics

2 The result of the unary+operator is the value of its (promoted) operand. The integer
promotions are performed on the operand, and the result has the promoted type.

3 The result of the unary-operator is the negative of its (promoted) operand. The integer
promotions are performed on the operand, and the result has the promoted type.

4 The result of the~operator is the bitwise complement of its (promoted) operand (that is,
each bit in the result is set if and only if the corresponding bit in the converted operand is
not set). The integer promotions are performed on the operand, and the result has the
promoted type. If the promoted type is an unsigned type, the expression~Eis equivalent
to the maximum value representable in that type minusE.

5 The result of the logical negation operator!is 0 if the value of its operand compares
unequal to 0, 1 if the value of its operand compares equal to 0. The result has typeint.
The expression!Eis equivalent to(0==E).

```
83) Thus,&*Eis equivalent toE(even ifEis a null pointer), and&(E1[E2])to((E1)+(E2)).Itis
always true that ifEis a function designator or an lvalue that is a valid operand of the unary&
operator,*&Eis a function designator or an lvalue equal toE.If*Pis an lvalue andTis the name of
an object pointer type,*(T)Pis an lvalue that has a type compatible with that to whichTpoints.
Among the invalid values for dereferencing a pointer by the unary*operator are a null pointer, an
address inappropriately aligned for the type of object pointed to, and the address of an object after the
end of its lifetime.
```
```
§6.5.3.3 Language 79
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.5.3.4 Thesizeofoperator
Constraints
```
1 Thesizeofoperator shall not be applied to an expression that has function type or an
incomplete type, to the parenthesized name of such a type, or to an expression that
designates a bit-field member.
Semantics

2 The sizeof operator yields the size (in bytes) of its operand, which may be an
expression or the parenthesized name of a type. The size is determined from the type of
the operand. The result is an integer. If the type of the operand is a variable length array
type, the operand is evaluated; otherwise, the operand is not evaluated and the result is an
integer constant.

3 When applied to an operand that has typechar,unsigned char,orsigned char,
(or a qualified version thereof) the result is 1. When applied to an operand that has array
type, the result is the total number of bytes in the array.84) When applied to an operand
that has structure or union type, the result is the total number of bytes in such an object,
including internal and trailing padding.

4 The value of the result is implementation-defined, and its type (an unsigned integer type)
issize_t, defined in<stddef.h>(and other headers).

5 EXAMPLE 1 A principal use of thesizeofoperator is in communication with routines such as storage
allocators and I/O systems. A storage-allocation function might accept a size (in bytes) of an object to
allocate and return a pointer tovoid. For example:
extern void *alloc(size_t);
double *dp = alloc(sizeof *dp);
The implementation of theallocfunction should ensure that its return value is aligned suitably for
conversion to a pointer todouble.

6 EXAMPLE 2 Another use of thesizeofoperator is to compute the number of elements in an array:
sizeof array / sizeof array[0]

7 EXAMPLE 3 In this example, the size of a variable-length array is computed and returned from a
function:
#include <stddef.h>
size_t fsize3(int n)
{
char b[n+3]; // variable length array
return sizeof b; // execution timesizeof
}

```
84) When applied to a parameter declared to have array or function type, thesizeofoperator yields the
size of the adjusted (pointer) type (see 6.9.1).
```
```
80 Language §6.5.3.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
int main()
{
size_t size;
size = fsize3(10); // fsize3returns 13
return 0;
}
Forward references: common definitions <stddef.h> (7.17), declarations (6.7),
structure and union specifiers (6.7.2.1), type names (6.7.6), array declarators (6.7.5.2).
```
### 6.5.4 Cast operators

```
Syntax
```
1 cast-expression:
unary-expression
( type-name ) cast-expression
Constraints

2 Unless the type name specifies a void type, the type name shall specify qualified or
unqualified scalar type and the operand shall have scalar type.

3 Conversions that involve pointers, other than where permitted by the constraints of
6.5.16.1, shall be specified by means of an explicit cast.
Semantics

4 Preceding an expression by a parenthesized type name converts the value of the
expression to the named type. This construction is called acast.85) A cast that specifies
no conversion has no effect on the type or value of an expression.86)
Forward references: equality operators (6.5.9), function declarators (including
prototypes) (6.7.5.3), simple assignment (6.5.16.1), type names (6.7.6).

```
85) A cast does not yield an lvalue. Thus, a cast to a qualified type has the same effect as a cast to the
unqualified version of the type.
86) If the value of the expression is represented with greater precision or range than required by the type
named by the cast (6.3.1.8), then the cast specifies a conversion even if the type of the expression is
the same as the named type.
```
```
§6.5.4 Language 81
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.5.5 Multiplicative operators

```
Syntax
```
1 multiplicative-expression:
cast-expression
multiplicative-expression * cast-expression
multiplicative-expression / cast-expression
multiplicative-expression % cast-expression
Constraints

2 Each of the operands shall have arithmetic type. The operands of the%operator shall
have integer type.
Semantics

3 The usual arithmetic conversions are performed on the operands.

4 The result of the binary*operator is the product of the operands.

5 The result of the/operator is the quotient from the division of the first operand by the
second; the result of the%operator is the remainder. In both operations, if the value of
the second operand is zero, the behavior is undefined.

6 When integers are divided, the result of the/operator is the algebraic quotient with any
fractional part discarded.87) If the quotient a/b is representable, the expression
(a/b)*b + a%bshall equala.

### 6.5.6 Additive operators

```
Syntax
```
1 additive-expression:
multiplicative-expression
additive-expression + multiplicative-expression
additive-expression - multiplicative-expression
Constraints

2 For addition, either both operands shall have arithmetic type, or one operand shall be a
pointer to an object type and the other shall have integer type. (Incrementing is
equivalent to adding 1.)

3 For subtraction, one of the following shall hold:

```
87) This is often called ‘‘truncation toward zero’’.
```
```
82 Language §6.5.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— both operands have arithmetic type;
— both operands are pointers to qualified or unqualified versions of compatible object
types; or
— the left operand is a pointer to an object type and the right operand has integer type.
(Decrementing is equivalent to subtracting 1.)
Semantics
```
4 If both operands have arithmetic type, the usual arithmetic conversions are performed on
them.

5 The result of the binary+operator is the sum of the operands.

6 The result of the binary-operator is the difference resulting from the subtraction of the
second operand from the first.

7 For the purposes of these operators, a pointer to an object that is not an element of an
array behaves the same as a pointer to the first element of an array of length one with the
type of the object as its element type.

8 When an expression that has integer type is added to or subtracted from a pointer, the
result has the type of the pointer operand. If the pointer operand points to an element of
an array object, and the array is large enough, the result points to an element offset from
the original element such that the difference of the subscripts of the resulting and original
array elements equals the integer expression. In other words, if the expressionPpoints to
thei-th element of an array object, the expressions(P)+N(equivalently,N+(P)) and
(P)-N(whereNhas the valuen) point to, respectively, thei+n-th andi−n-th elements of
the array object, provided they exist. Moreover, if the expression Ppoints to the last
element of an array object, the expression(P)+1points one past the last element of the
array object, and if the expressionQpoints one past the last element of an array object,
the expression(Q)-1points to the last element of the array object. If both the pointer
operand and the result point to elements of the same array object, or one past the last
element of the array object, the evaluation shall not produce an overflow; otherwise, the
behavior is undefined. If the result points one past the last element of the array object, it
shall not be used as the operand of a unary*operator that is evaluated.

9 When two pointers are subtracted, both shall point to elements of the same array object,
or one past the last element of the array object; the result is the difference of the
subscripts of the two array elements. The size of the result is implementation-defined,
and its type (a signed integer type) isptrdiff_tdefined in the<stddef.h>header.
If the result is not representable in an object of that type, the behavior is undefined. In
other words, if the expressionsPandQpoint to, respectively, thei-th andj-th elements of
an array object, the expression(P)-(Q)has the valuei−jprovided the value fits in an
object of typeptrdiff_t. Moreover, if the expressionPpoints either to an element of

```
§6.5.6 Language 83
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
an array object or one past the last element of an array object, and the expressionQpoints
to the last element of the same array object, the expression((Q)+1)-(P)has the same
value as ((Q)-(P))+1 and as -((P)-((Q)+1)), and has the value zero if the
expression P points one past the last element of the array object, even though the
expression(Q)+1does not point to an element of the array object.88)
```
10 EXAMPLE Pointer arithmetic is well defined with pointers to variable length array types.
{
int n = 4, m = 3;
int a[n][m];
int (*p)[m] = a; // p == &a[0]
p += 1; // p == &a[1]
(*p)[2] = 99; // a[1][2] == 99
n=p-a; //n==1
}

11 If arrayain the above example were declared to be an array of known constant size, and pointerpwere
declared to be a pointer to an array of the same known constant size (pointing toa), the results would be
the same.
Forward references: array declarators (6.7.5.2), common definitions<stddef.h>
(7.17).

### 6.5.7 Bitwise shift operators

```
Syntax
```
1 shift-expression:
additive-expression
shift-expression << additive-expression
shift-expression >> additive-expression
Constraints

2 Each of the operands shall have integer type.

```
Semantics
```
3 The integer promotions are performed on each of the operands. The type of the result is
that of the promoted left operand. If the value of the right operand is negative or is
greater than or equal to the width of the promoted left operand, the behavior is undefined.

```
88) Another way to approach pointer arithmetic is first to convert the pointer(s) to character pointer(s): In
this scheme the integer expression added to or subtracted from the converted pointer is first multiplied
by the size of the object originally pointed to, and the resulting pointer is converted back to the
original type. For pointer subtraction, the result of the difference between the character pointers is
similarly divided by the size of the object originally pointed to.
When viewed in this way, an implementation need only provide one extra byte (which may overlap
another object in the program) just after the end of the object in order to satisfy the ‘‘one past the last
element’’ requirements.
```
```
84 Language §6.5.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
4 The result ofE1 << E2isE1left-shiftedE2bit positions; vacated bits are filled with
zeros. IfE1has an unsigned type, the value of the result isE1× 2 E2, reduced modulo
one more than the maximum value representable in the result type. IfE1has a signed
type and nonnegative value, andE1× 2 E2is representable in the result type, then that is
the resulting value; otherwise, the behavior is undefined.

5 The result ofE1 >> E2isE1right-shiftedE2bit positions. IfE1has an unsigned type
or ifE1has a signed type and a nonnegative value, the value of the result is the integral
part of the quotient of E1/2E2.IfE1 has a signed type and a negative value, the
resulting value is implementation-defined.

### 6.5.8 Relational operators

```
Syntax
```
1 relational-expression:
shift-expression
relational-expression < shift-expression
relational-expression > shift-expression
relational-expression <= shift-expression
relational-expression >= shift-expression
Constraints

2 One of the following shall hold:

```
— both operands have real type;
— both operands are pointers to qualified or unqualified versions of compatible object
types; or
— both operands are pointers to qualified or unqualified versions of compatible
incomplete types.
Semantics
```
3 If both of the operands have arithmetic type, the usual arithmetic conversions are
performed.

4 For the purposes of these operators, a pointer to an object that is not an element of an
array behaves the same as a pointer to the first element of an array of length one with the
type of the object as its element type.

5 When two pointers are compared, the result depends on the relative locations in the
address space of the objects pointed to. If two pointers to object or incomplete types both
point to the same object, or both point one past the last element of the same array object,
they compare equal. If the objects pointed to are members of the same aggregate object,
pointers to structure members declared later compare greater than pointers to members
declared earlier in the structure, and pointers to array elements with larger subscript

```
§6.5.8 Language 85
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
values compare greater than pointers to elements of the same array with lower subscript
values. All pointers to members of the same union object compare equal. If the
expressionPpoints to an element of an array object and the expressionQpoints to the
last element of the same array object, the pointer expressionQ+1compares greater than
P. In all other cases, the behavior is undefined.
```
6 Each of the operators<(less than),>(greater than),<=(less than or equal to), and>=
(greater than or equal to) shall yield 1 if the specified relation is true and 0 if it is false.89)
The result has typeint.

### 6.5.9 Equality operators

```
Syntax
```
1 equality-expression:
relational-expression
equality-expression == relational-expression
equality-expression != relational-expression
Constraints

2 One of the following shall hold:

```
— both operands have arithmetic type;
— both operands are pointers to qualified or unqualified versions of compatible types;
— one operand is a pointer to an object or incomplete type and the other is a pointer to a
qualified or unqualified version ofvoid;or
— one operand is a pointer and the other is a null pointer constant.
Semantics
```
3 The == (equal to) and != (not equal to) operators are analogous to the relational
operators except for their lower precedence.90) Each of the operators yields 1 if the
specified relation is true and 0 if it is false. The result has typeint. For any pair of
operands, exactly one of the relations is true.

4 If both of the operands have arithmetic type, the usual arithmetic conversions are
performed. Values of complex types are equal if and only if both their real parts are equal
and also their imaginary parts are equal. Any two values of arithmetic types from
different type domains are equal if and only if the results of their conversions to the
(complex) result type determined by the usual arithmetic conversions are equal.

```
89) The expressiona<b<cis not interpreted as in ordinary mathematics. As the syntax indicates, it
means(a<b)<c; in other words, ‘‘ifais less thanb, compare 1 toc; otherwise, compare 0 toc’’.
90) Because of the precedences,a<b == c<dis 1 whenevera<bandc<dhave the same truth-value.
```
```
86 Language §6.5.9
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
5 Otherwise, at least one operand is a pointer. If one operand is a pointer and the other is a
null pointer constant, the null pointer constant is converted to the type of the pointer. If
one operand is a pointer to an object or incomplete type and the other is a pointer to a
qualified or unqualified version ofvoid, the former is converted to the type of the latter.

6 Tw o pointers compare equal if and only if both are null pointers, both are pointers to the
same object (including a pointer to an object and a subobject at its beginning) or function,
both are pointers to one past the last element of the same array object, or one is a pointer
to one past the end of one array object and the other is a pointer to the start of a different
array object that happens to immediately follow the first array object in the address
space.91)

### 6.5.10 BitwiseANDoperator

```
Syntax
```
1 AND-expression:
equality-expression
AND-expression & equality-expression
Constraints

2 Each of the operands shall have integer type.

```
Semantics
```
3 The usual arithmetic conversions are performed on the operands.

4 The result of the binary&operator is the bitwiseANDof the operands (that is, each bit in
the result is set if and only if each of the corresponding bits in the converted operands is
set).

```
91) Tw o objects may be adjacent in memory because they are adjacent elements of a larger array or
adjacent members of a structure with no padding between them, or because the implementation chose
to place them so, even though they are unrelated. If prior invalid pointer operations (such as accesses
outside array bounds) produced undefined behavior, subsequent comparisons also produce undefined
behavior.
```
```
§6.5.10 Language 87
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.5.11 Bitwise exclusiveORoperator

```
Syntax
```
1 exclusive-OR-expression:
AND-expression
exclusive-OR-expression ^ AND-expression
Constraints

2 Each of the operands shall have integer type.

```
Semantics
```
3 The usual arithmetic conversions are performed on the operands.

4 The result of the^operator is the bitwise exclusiveORof the operands (that is, each bit
in the result is set if and only if exactly one of the corresponding bits in the converted
operands is set).

### 6.5.12 Bitwise inclusiveORoperator

```
Syntax
```
1 inclusive-OR-expression:
exclusive-OR-expression
inclusive-OR-expression | exclusive-OR-expression
Constraints

2 Each of the operands shall have integer type.

```
Semantics
```
3 The usual arithmetic conversions are performed on the operands.

4 The result of the|operator is the bitwise inclusiveORof the operands (that is, each bit in
the result is set if and only if at least one of the corresponding bits in the converted
operands is set).

```
88 Language §6.5.12
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.5.13 LogicalANDoperator

```
Syntax
```
1 logical-AND-expression:
inclusive-OR-expression
logical-AND-expression && inclusive-OR-expression
Constraints

2 Each of the operands shall have scalar type.

```
Semantics
```
3 The&&operator shall yield 1 if both of its operands compare unequal to 0; otherwise, it
yields 0. The result has typeint.

4 Unlike the bitwise binary&operator, the&&operator guarantees left-to-right evaluation;
there is a sequence point after the evaluation of the first operand. If the first operand
compares equal to 0, the second operand is not evaluated.

### 6.5.14 LogicalORoperator

```
Syntax
```
1 logical-OR-expression:
logical-AND-expression
logical-OR-expression || logical-AND-expression
Constraints

2 Each of the operands shall have scalar type.

```
Semantics
```
3 The||operator shall yield 1 if either of its operands compare unequal to 0; otherwise, it
yields 0. The result has typeint.

4 Unlike the bitwise|operator, the||operator guarantees left-to-right evaluation; there is
a sequence point after the evaluation of the first operand. If the first operand compares
unequal to 0, the second operand is not evaluated.

```
§6.5.14 Language 89
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.5.15 Conditional operator

```
Syntax
```
1 conditional-expression:
logical-OR-expression
logical-OR-expression? expression : conditional-expression
Constraints

2 The first operand shall have scalar type.

3 One of the following shall hold for the second and third operands:

```
— both operands have arithmetic type;
— both operands have the same structure or union type;
— both operands have void type;
— both operands are pointers to qualified or unqualified versions of compatible types;
— one operand is a pointer and the other is a null pointer constant; or
— one operand is a pointer to an object or incomplete type and the other is a pointer to a
qualified or unqualified version ofvoid.
Semantics
```
4 The first operand is evaluated; there is a sequence point after its evaluation. The second
operand is evaluated only if the first compares unequal to 0; the third operand is evaluated
only if the first compares equal to 0; the result is the value of the second or third operand
(whichever is evaluated), converted to the type described below.92) If an attempt is made
to modify the result of a conditional operator or to access it after the next sequence point,
the behavior is undefined.

5 If both the second and third operands have arithmetic type, the result type that would be
determined by the usual arithmetic conversions, were they applied to those two operands,
is the type of the result. If both the operands have structure or union type, the result has
that type. If both operands have void type, the result has void type.

6 If both the second and third operands are pointers or one is a null pointer constant and the
other is a pointer, the result type is a pointer to a type qualified with all the type qualifiers
of the types pointed-to by both operands. Furthermore, if both operands are pointers to
compatible types or to differently qualified versions of compatible types, the result type is
a pointer to an appropriately qualified version of the composite type; if one operand is a
null pointer constant, the result has the type of the other operand; otherwise, one operand
is a pointer tovoidor a qualified version ofvoid, in which case the result type is a

```
92) A conditional expression does not yield an lvalue.
```
```
90 Language §6.5.15
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
pointer to an appropriately qualified version ofvoid.
```
7 EXAMPLE The common type that results when the second and third operands are pointers is determined
in two independent stages. The appropriate qualifiers, for example, do not depend on whether the two
pointers have compatible types.

8 Given the declarations

```
const void *c_vp;
void *vp;
const int *c_ip;
volatile int *v_ip;
int *ip;
const char *c_cp;
the third column in the following table is the common type that is the result of a conditional expression in
which the first two columns are the second and third operands (in either order):
c_vp c_ip const void *
v_ip 0 volatile int *
c_ip v_ip const volatile int *
vp c_cp const void *
ip c_ip const int *
vp ip void *
```
### 6.5.16 Assignment operators

```
Syntax
```
1 assignment-expression:
conditional-expression
unary-expression assignment-operator assignment-expression
assignment-operator: one of
= *= /= %= += -= <<= >>= &= ^= |=
Constraints
2 An assignment operator shall have a modifiable lvalue as its left operand.
Semantics
3 An assignment operator stores a value in the object designated by the left operand. An
assignment expression has the value of the left operand after the assignment, but is not an
lvalue. The type of an assignment expression is the type of the left operand unless the
left operand has qualified type, in which case it is the unqualified version of the type of
the left operand. The side effect of updating the stored value of the left operand shall
occur between the previous and the next sequence point.
4 The order of evaluation of the operands is unspecified. If an attempt is made to modify
the result of an assignment operator or to access it after the next sequence point, the
behavior is undefined.

```
§6.5.16 Language 91
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.5.16.1 Simple assignment
Constraints
```
1 One of the following shall hold:93)

```
— the left operand has qualified or unqualified arithmetic type and the right has
arithmetic type;
— the left operand has a qualified or unqualified version of a structure or union type
compatible with the type of the right;
— both operands are pointers to qualified or unqualified versions of compatible types,
and the type pointed to by the left has all the qualifiers of the type pointed to by the
right;
— one operand is a pointer to an object or incomplete type and the other is a pointer to a
qualified or unqualified version ofvoid, and the type pointed to by the left has all
the qualifiers of the type pointed to by the right;
— the left operand is a pointer and the right is a null pointer constant; or
— the left operand has type_Booland the right is a pointer.
Semantics
```
2Insimple assignment(=), the value of the right operand is converted to the type of the
assignment expression and replaces the value stored in the object designated by the left
operand.

3 If the value being stored in an object is read from another object that overlaps in any way
the storage of the first object, then the overlap shall be exact and the two objects shall
have qualified or unqualified versions of a compatible type; otherwise, the behavior is
undefined.

4 EXAMPLE 1 In the program fragment
int f(void);
char c;
/* ... */
if ((c = f()) == -1)
/* ... */
theintvalue returned by the function may be truncated when stored in thechar, and then converted back
tointwidth prior to the comparison. In an implementation in which ‘‘plain’’charhas the same range of
values asunsigned char(andcharis narrower thanint), the result of the conversion cannot be
negative, so the operands of the comparison can never compare equal. Therefore, for full portability, the

```
93) The asymmetric appearance of these constraints with respect to type qualifiers is due to the conversion
(specified in 6.3.2.1) that changes lvalues to ‘‘the value of the expression’’ which removes any type
qualifiers from the type category of the expression.
```
```
92 Language §6.5.16.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
variablecshould be declared asint.
```
5 EXAMPLE 2 In the fragment:
char c;
int i;
long l;
l=(c=i);
the value ofiis converted to the type of the assignment expressionc=i, that is,chartype. The value
of the expression enclosed in parentheses is then converted to the type of the outer assignment expression,
that is,long inttype.

6 EXAMPLE 3 Consider the fragment:
const char **cpp;
char *p;
const char c = 'A';
cpp = &p; // constraint violation
*cpp = &c; // valid
*p = 0; // valid
The first assignment is unsafe because it would allow the following valid code to attempt to change the
value of the const objectc.
6.5.16.2 Compound assignment
Constraints

1 For the operators+=and-=only, either the left operand shall be a pointer to an object
type and the right shall have integer type, or the left operand shall have qualified or
unqualified arithmetic type and the right shall have arithmetic type.

2 For the other operators, each operand shall have arithmetic type consistent with those
allowed by the corresponding binary operator.
Semantics

3Acompound assignment of the formE1 op=E2differs from the simple assignment
expressionE1 = E1op(E2)only in that the lvalueE1is evaluated only once.

```
§6.5.16.2 Language 93
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.5.17 Comma operator

```
Syntax
```
1 expression:
assignment-expression
expression , assignment-expression
Semantics

2 The left operand of a comma operator is evaluated as a void expression; there is a
sequence point after its evaluation. Then the right operand is evaluated; the result has its
type and value.94) If an attempt is made to modify the result of a comma operator or to
access it after the next sequence point, the behavior is undefined.

3 EXAMPLE As indicated by the syntax, the comma operator (as described in this subclause) cannot
appear in contexts where a comma is used to separate items in a list (such as arguments to functions or lists
of initializers). On the other hand, it can be used within a parenthesized expression or within the second
expression of a conditional operator in such contexts. In the function call
f(a, (t=3, t+2), c)
the function has three arguments, the second of which has the value 5.
Forward references: initialization (6.7.8).

```
94) A comma operator does not yield an lvalue.
```
```
94 Language §6.5.17
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 6.6 Constant expressions

```
Syntax
```
1 constant-expression:
conditional-expression
Description

2 A constant expression can be evaluated during translation rather than runtime, and
accordingly may be used in any place that a constant may be.
Constraints

3 Constant expressions shall not contain assignment, increment, decrement, function-call,
or comma operators, except when they are contained within a subexpression that is not
evaluated.95)

4 Each constant expression shall evaluate to a constant that is in the range of representable
values for its type.
Semantics

5 An expression that evaluates to a constant is required in several contexts. If a floating
expression is evaluated in the translation environment, the arithmetic precision and range
shall be at least as great as if the expression were being evaluated in the execution
environment.

6Aninteger constant expression96)shall have integer type and shall only have operands
that are integer constants, enumeration constants, character constants, sizeof
expressions whose results are integer constants, and floating constants that are the
immediate operands of casts. Cast operators in an integer constant expression shall only
convert arithmetic types to integer types, except as part of an operand to thesizeof
operator.

7 More latitude is permitted for constant expressions in initializers. Such a constant
expression shall be, or evaluate to, one of the following:
— an arithmetic constant expression,
— a null pointer constant,

```
95) The operand of asizeofoperator is usually not evaluated (6.5.3.4).
96) An integer constant expression is used to specify the size of a bit-field member of a structure, the
value of an enumeration constant, the size of an array, or the value of acaseconstant. Further
constraints that apply to the integer constant expressions used in conditional-inclusion preprocessing
directives are discussed in 6.10.1.
```
```
§6.6 Language 95
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— an address constant, or
— an address constant for an object type plus or minus an integer constant expression.
```
8Anarithmetic constant expression shall have arithmetic type and shall only have
operands that are integer constants, floating constants, enumeration constants, character
constants, andsizeofexpressions. Cast operators in an arithmetic constant expression
shall only convert arithmetic types to arithmetic types, except as part of an operand to a
sizeofoperator whose result is an integer constant.

9Anaddress constantis a null pointer, a pointer to an lvalue designating an object of static
storage duration, or a pointer to a function designator; it shall be created explicitly using
the unary&operator or an integer constant cast to pointer type, or implicitly by the use of
an expression of array or function type. The array-subscript[]and member-access.
and->operators, the address&and indirection*unary operators, and pointer casts may
be used in the creation of an address constant, but the value of an object shall not be
accessed by use of these operators.

10 An implementation may accept other forms of constant expressions.

11 The semantic rules for the evaluation of a constant expression are the same as for
nonconstant expressions.97)
Forward references: array declarators (6.7.5.2), initialization (6.7.8).

```
97) Thus, in the following initialization,
static int i = 2 || 1 / 0;
the expression is a valid integer constant expression with value one.
```
```
96 Language §6.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 6.7 Declarations

```
Syntax
```
1 declaration:
declaration-specifiers init-declarator-listopt ;
declaration-specifiers:
storage-class-specifier declaration-specifiersopt
type-specifier declaration-specifiersopt
type-qualifier declaration-specifiersopt
function-specifier declaration-specifiersopt
init-declarator-list:
init-declarator
init-declarator-list , init-declarator
init-declarator:
declarator
declarator = initializer
Constraints

2 A declaration shall declare at least a declarator (other than the parameters of a function or
the members of a structure or union), a tag, or the members of an enumeration.

3 If an identifier has no linkage, there shall be no more than one declaration of the identifier
(in a declarator or type specifier) with the same scope and in the same name space, except
for tags as specified in 6.7.2.3.

4 All declarations in the same scope that refer to the same object or function shall specify
compatible types.
Semantics

5 A declaration specifies the interpretation and attributes of a set of identifiers. Adefinition
of an identifier is a declaration for that identifier that:
— for an object, causes storage to be reserved for that object;
— for a function, includes the function body;98)
— for an enumeration constant or typedef name, is the (only) declaration of the
identifier.

6 The declaration specifiers consist of a sequence of specifiers that indicate the linkage,
storage duration, and part of the type of the entities that the declarators denote. The init-
declarator-list is a comma-separated sequence of declarators, each of which may have

```
98) Function definitions have a different syntax, described in 6.9.1.
```
```
§6.7 Language 97
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
additional type information, or an initializer, or both. The declarators contain the
identifiers (if any) being declared.
```
7 If an identifier for an object is declared with no linkage, the type for the object shall be
complete by the end of its declarator, or by the end of its init-declarator if it has an
initializer; in the case of function arguments (including in prototypes), it is the adjusted
type (see 6.7.5.3) that is required to be complete.
Forward references: declarators (6.7.5), enumeration specifiers (6.7.2.2), initialization
(6.7.8).

### 6.7.1 Storage-class specifiers

```
Syntax
```
1 storage-class-specifier:
typedef
extern
static
auto
register
Constraints

2 At most, one storage-class specifier may be given in the declaration specifiers in a
declaration.99)
Semantics

3 Thetypedefspecifier is called a ‘‘storage-class specifier’’ for syntactic convenience
only; it is discussed in 6.7.7. The meanings of the various linkages and storage durations
were discussed in 6.2.2 and 6.2.4.

4 A declaration of an identifier for an object with storage-class specifier register
suggests that access to the object be as fast as possible. The extent to which such
suggestions are effective is implementation-defined.100)

5 The declaration of an identifier for a function that has block scope shall have no explicit
storage-class specifier other thanextern.

```
99) See ‘‘future language directions’’ (6.11.5).
100) The implementation may treat anyregisterdeclaration simply as anautodeclaration. However,
whether or not addressable storage is actually used, the address of any part of an object declared with
storage-class specifierregistercannot be computed, either explicitly (by use of the unary&
operator as discussed in 6.5.3.2) or implicitly (by converting an array name to a pointer as discussed in
6.3.2.1). Thus, the only operator that can be applied to an array declared with storage-class specifier
registerissizeof.
```
```
98 Language §6.7.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
6 If an aggregate or union object is declared with a storage-class specifier other than
typedef, the properties resulting from the storage-class specifier, except with respect to
linkage, also apply to the members of the object, and so on recursively for any aggregate
or union member objects.
Forward references: type definitions (6.7.7).

### 6.7.2 Type specifiers

```
Syntax
```
1 type-specifier:
void
char
short
int
long
float
double
signed
unsigned
_Bool
_Complex
_Imaginary
struct-or-union-specifier
enum-specifier
typedef-name
Constraints

2 At least one type specifier shall be given in the declaration specifiers in each declaration,
and in the specifier-qualifier list in each struct declaration and type name. Each list of
type specifiers shall be one of the following sets (delimited by commas, when there is
more than one set on a line); the type specifiers may occur in any order, possibly
intermixed with the other declaration specifiers.
— void
— char
— signed char
— unsigned char
— short,signed short,short int,orsigned short int
— unsigned short,orunsigned short int

```
§6.7.2 Language 99
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— int,signed,orsigned int
— unsigned,orunsigned int
— long,signed long,long int,orsigned long int
— unsigned long,orunsigned long int
— long long,signed long long,long long int,or
signed long long int
— unsigned long long,orunsigned long long int
— float
— double
— long double
— _Bool
— float _Complex
— double _Complex
— long double _Complex
— float _Imaginary
— double _Imaginary
— long double _Imaginary
— struct or union specifier
— enum specifier
— typedef name
```
3 The type specifiers_Complexand_Imaginaryshall not be used if the
implementation does not provide those types.101)
Semantics

4 Specifiers for structures, unions, and enumerations are discussed in 6.7.2.1 through
6.7.2.3. Declarations of typedef names are discussed in 6.7.7. The characteristics of the
other types are discussed in 6.2.5.

5 Each of the comma-separated sets designates the same type, except that for bit-fields, it is
implementation-defined whether the specifierintdesignates the same type assigned
intor the same type asunsigned int.

```
101) Implementations are not required to provide imaginary types. Freestanding implementations are not
required to provide complex types.
```
```
100 Language §6.7.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Forward references: enumeration specifiers (6.7.2.2), structure and union specifiers
(6.7.2.1), tags (6.7.2.3), type definitions (6.7.7).
6.7.2.1 Structure and union specifiers
Syntax
```
1 struct-or-union-specifier:
struct-or-union identifieropt { struct-declaration-list }
struct-or-union identifier
struct-or-union:
struct
union
struct-declaration-list:
struct-declaration
struct-declaration-list struct-declaration
struct-declaration:
specifier-qualifier-list struct-declarator-list ;
specifier-qualifier-list:
type-specifier specifier-qualifier-listopt
type-qualifier specifier-qualifier-listopt
struct-declarator-list:
struct-declarator
struct-declarator-list , struct-declarator
struct-declarator:
declarator
declaratoropt : constant-expression
Constraints

2 A structure or union shall not contain a member with incomplete or function type (hence,
a structure shall not contain an instance of itself, but may contain a pointer to an instance
of itself), except that the last member of a structure with more than one named member
may have incomplete array type; such a structure (and any union containing, possibly
recursively, a member that is such a structure) shall not be a member of a structure or an
element of an array.

3 The expression that specifies the width of a bit-field shall be an integer constant
expression that has nonnegative value that shall not exceed the number of bits in an object
of the type that is specified if the colon and expression are omitted. If the value is zero,
the declaration shall have no declarator.

```
§6.7.2.1 Language 101
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
4 A bit-field shall have a type that is a qualified or unqualified version of_Bool,signed
int,unsigned int, or some other implementation-defined type.
Semantics

5 As discussed in 6.2.5, a structure is a type consisting of a sequence of members, whose
storage is allocated in an ordered sequence, and a union is a type consisting of a sequence
of members whose storage overlap.

6 Structure and union specifiers have the same form.

7 The presence of a struct-declaration-list in a struct-or-union-specifier declares a new type,
within a translation unit. The struct-declaration-list is a sequence of declarations for the
members of the structure or union. If the struct-declaration-list contains no named
members, the behavior is undefined. The type is incomplete until after the } that
terminates the list.

8 A member of a structure or union may have any object type other than a variably
modified type.102) In addition, a member may be declared to consist of a specified
number of bits (including a sign bit, if any). Such a member is called abit-field;103)its
width is preceded by a colon.

9 A bit-field is interpreted as a signed or unsigned integer type consisting of the specified
number of bits.104) If the value 0 or 1 is stored into a nonzero-width bit-field of type
_Bool, the value of the bit-field shall compare equal to the value stored.

10 An implementation may allocate any addressable storage unit large enough to hold a bit-
field. If enough space remains, a bit-field that immediately follows another bit-field in a
structure shall be packed into adjacent bits of the same unit. If insufficient space remains,
whether a bit-field that does not fit is put into the next unit or overlaps adjacent units is
implementation-defined. The order of allocation of bit-fields within a unit (high-order to
low-order or low-order to high-order) is implementation-defined. The alignment of the
addressable storage unit is unspecified.

11 A bit-field declaration with no declarator, but only a colon and a width, indicates an
unnamed bit-field.105) As a special case, a bit-field structure member with a width of 0
indicates that no further bit-field is to be packed into the unit in which the previous bit-

```
102) A structure or union can not contain a member with a variably modified type because member names
are not ordinary identifiers as defined in 6.2.3.
103) The unary&(address-of) operator cannot be applied to a bit-field object; thus, there are no pointers to
or arrays of bit-field objects.
104) As specified in 6.7.2 above, if the actual type specifier used isintor a typedef-name defined asint,
then it is implementation-defined whether the bit-field is signed or unsigned.
105) An unnamed bit-field structure member is useful for padding to conform to externally imposed
layouts.
```
```
102 Language §6.7.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
field, if any, was placed.
```
12 Each non-bit-field member of a structure or union object is aligned in an implementation-
defined manner appropriate to its type.

13 Within a structure object, the non-bit-field members and the units in which bit-fields
reside have addresses that increase in the order in which they are declared. A pointer to a
structure object, suitably converted, points to its initial member (or if that member is a
bit-field, then to the unit in which it resides), and vice versa. There may be unnamed
padding within a structure object, but not at its beginning.

14 The size of a union is sufficient to contain the largest of its members. The value of at
most one of the members can be stored in a union object at any time. A pointer to a
union object, suitably converted, points to each of its members (or if a member is a bit-
field, then to the unit in which it resides), and vice versa.

15 There may be unnamed padding at the end of a structure or union.

16 As a special case, the last element of a structure with more than one named member may
have an incomplete array type; this is called a flexible array member. With two
exceptions, the flexible array member is ignored. First, the size of the structure shall be
equal to the offset of the last element of an otherwise identical structure that replaces the
flexible array member with an array of unspecified length.106) Second, when a.(or->)
operator has a left operand that is (a pointer to) a structure with a flexible array member
and the right operand names that member, it behaves as if that member were replaced
with the longest array (with the same element type) that would not make the structure
larger than the object being accessed; the offset of the array shall remain that of the
flexible array member, even if this would differ from that of the replacement array. If this
array would have no elements, it behaves as if it had one element but the behavior is
undefined if any attempt is made to access that element or to generate a pointer one past
it.

17 EXAMPLE Assuming that all array members are aligned the same, after the declarations:
struct s { int n; double d[]; };
struct ss { int n; double d[1]; };
the three expressions:
sizeof (struct s)
offsetof(struct s, d)
offsetof(struct ss, d)
have the same value. The structurestruct shas a flexible array memberd.

```
106) The length is unspecified to allow for the fact that implementations may give array members different
alignments according to their lengths.
```
```
§6.7.2.1 Language 103
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
18 Ifsizeof (double)is 8, then after the following code is executed:

```
struct s *s1;
struct s *s2;
s1 = malloc(sizeof (struct s) + 64);
s2 = malloc(sizeof (struct s) + 46);
and assuming that the calls tomallocsucceed, the objects pointed to bys1ands2behave as if the
identifiers had been declared as:
struct { int n; double d[8]; } *s1;
struct { int n; double d[5]; } *s2;
```
19 Following the further successful assignments:

```
s1 = malloc(sizeof (struct s) + 10);
s2 = malloc(sizeof (struct s) + 6);
they then behave as if the declarations were:
struct { int n; double d[1]; } *s1, *s2;
and:
double *dp;
dp = &(s1->d[0]); // valid
*dp = 42; // valid
dp = &(s2->d[0]); // valid
*dp = 42; // undefined behavior
```
20 The assignment:

```
*s1 = *s2;
only copies the membernand not any of the array elements. Similarly:
struct s t1 = { 0 }; // valid
struct s t2 = { 2 }; // valid
struct ss tt = { 1, { 4.2 }}; // valid
struct s t3 = { 1, { 4.2 }}; // invalid: there is nothing for the4.2to initialize
t1.n = 4; // valid
t1.d[0] = 4.2; // undefined behavior
Forward references: tags (6.7.2.3).
6.7.2.2 Enumeration specifiers
Syntax
```
1 enum-specifier:
enum identifieropt { enumerator-list }
enum identifieropt { enumerator-list ,}
enum identifier
enumerator-list:
enumerator
enumerator-list , enumerator

```
104 Language §6.7.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
enumerator:
enumeration-constant
enumeration-constant = constant-expression
Constraints
```
2 The expression that defines the value of an enumeration constant shall be an integer
constant expression that has a value representable as anint.
Semantics

3 The identifiers in an enumerator list are declared as constants that have typeintand
may appear wherever such are permitted.107) An enumerator with = defines its
enumeration constant as the value of the constant expression. If the first enumerator has
no=, the value of its enumeration constant is 0. Each subsequent enumerator with no=
defines its enumeration constant as the value of the constant expression obtained by
adding 1 to the value of the previous enumeration constant. (The use of enumerators with
=may produce enumeration constants with values that duplicate other values in the same
enumeration.) The enumerators of an enumeration are also known as its members.

4 Each enumerated type shall be compatible with char, a signed integer type, or an
unsigned integer type. The choice of type is implementation-defined,108) but shall be
capable of representing the values of all the members of the enumeration. The
enumerated type is incomplete until after the }that terminates the list of enumerator
declarations.

5 EXAMPLE The following fragment:
enum hue { chartreuse, burgundy, claret=20, winedark };
enum hue col, *cp;
col = claret;
cp = &col;
if (*cp != burgundy)
/* ... */
makeshuethe tag of an enumeration, and then declarescolas an object that has that type andcpas a
pointer to an object that has that type. The enumerated values are in the set { 0, 1, 20, 21 }.
Forward references: tags (6.7.2.3).

```
107) Thus, the identifiers of enumeration constants declared in the same scope shall all be distinct from
each other and from other identifiers declared in ordinary declarators.
108) An implementation may delay the choice of which integer type until all enumeration constants have
been seen.
```
```
§6.7.2.2 Language 105
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.7.2.3 Tags
Constraints
```
1 A specific type shall have its content defined at most once.

2 A type specifier of the form

```
enum identifier
without an enumerator list shall only appear after the type it specifies is complete.
Semantics
```
3 All declarations of structure, union, or enumerated types that have the same scope and
use the same tag declare the same type. The type is incomplete109)until the closing brace
of the list defining the content, and complete thereafter.

4 Tw o declarations of structure, union, or enumerated types which are in different scopes or
use different tags declare distinct types. Each declaration of a structure, union, or
enumerated type which does not include a tag declares a distinct type.

5 A type specifier of the form

```
struct-or-union identifieropt { struct-declaration-list }
or
enum identifier { enumerator-list }
or
enum identifier { enumerator-list ,}
declares a structure, union, or enumerated type. The list defines thestructure content,
union content,orenumeration content. If an identifier is provided,110)the type specifier
also declares the identifier to be the tag of that type.
```
6 A declaration of the form

```
struct-or-union identifier ;
specifies a structure or union type and declares the identifier as a tag of that type.111)
```
```
109) An incomplete type may only by used when the size of an object of that type is not needed. It is not
needed, for example, when a typedef name is declared to be a specifier for a structure or union, or
when a pointer to or a function returning a structure or union is being declared. (See incomplete types
in 6.2.5.) The specification has to be complete before such a function is called or defined.
110) If there is no identifier, the type can, within the translation unit, only be referred to by the declaration
of which it is a part. Of course, when the declaration is of a typedef name, subsequent declarations
can make use of that typedef name to declare objects having the specified structure, union, or
enumerated type.
111) A similar construction withenumdoes not exist.
```
```
106 Language §6.7.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
7 If a type specifier of the form

```
struct-or-union identifier
occurs other than as part of one of the above forms, and no other declaration of the
identifier as a tag is visible, then it declares an incomplete structure or union type, and
declares the identifier as the tag of that type.111)
```
8 If a type specifier of the form

```
struct-or-union identifier
or
enum identifier
occurs other than as part of one of the above forms, and a declaration of the identifier as a
tag is visible, then it specifies the same type as that other declaration, and does not
redeclare the tag.
```
9 EXAMPLE 1 This mechanism allows declaration of a self-referential structure.
struct tnode {
int count;
struct tnode *left, *right;
};
specifies a structure that contains an integer and two pointers to objects of the same type. Once this
declaration has been given, the declaration
struct tnode s, *sp;
declaressto be an object of the given type andspto be a pointer to an object of the given type. With
these declarations, the expressionsp->leftrefers to the leftstruct tnodepointer of the object to
whichsppoints; the expressions.right->countdesignates thecountmember of the rightstruct
tnodepointed to froms.

10 The following alternative formulation uses thetypedefmechanism:

```
typedef struct tnode TNODE;
struct tnode {
int count;
TNODE *left, *right;
};
TNODE s, *sp;
```
11 EXAMPLE 2 To illustrate the use of prior declaration of a tag to specify a pair of mutually referential
structures, the declarations
struct s1 { struct s2 *s2p; /* ... */ }; // D1
struct s2 { struct s1 *s1p; /* ... */ }; // D2
specify a pair of structures that contain pointers to each other. Note, however, that ifs2were already
declared as a tag in an enclosing scope, the declarationD1would refer toit, not to the tags2declared in
D2. To eliminate this context sensitivity, the declaration
struct s2;
may be inserted ahead ofD1. This declares a new tags2in the inner scope; the declarationD2then
§6.7.2.3 Language 107


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
completes the specification of the new type.
Forward references: declarators (6.7.5), array declarators (6.7.5.2), type definitions
(6.7.7).
```
### 6.7.3 Type qualifiers

```
Syntax
```
1 type-qualifier:
const
restrict
volatile
Constraints

2 Types other than pointer types derived from object or incomplete types shall not be
restrict-qualified.
Semantics

3 The properties associated with qualified types are meaningful only for expressions that
are lvalues.112)

4 If the same qualifier appears more than once in the samespecifier-qualifier-list, either
directly or via one or moretypedefs, the behavior is the same as if it appeared only
once.

5 If an attempt is made to modify an object defined with a const-qualified type through use
of an lvalue with non-const-qualified type, the behavior is undefined. If an attempt is
made to refer to an object defined with a volatile-qualified type through use of an lvalue
with non-volatile-qualified type, the behavior is undefined.113)

6 An object that has volatile-qualified type may be modified in ways unknown to the
implementation or have other unknown side effects. Therefore any expression referring
to such an object shall be evaluated strictly according to the rules of the abstract machine,
as described in 5.1.2.3. Furthermore, at every sequence point the value last stored in the
object shall agree with that prescribed by the abstract machine, except as modified by the

```
112) The implementation may place aconstobject that is notvolatilein a read-only region of
storage. Moreover, the implementation need not allocate storage for such an object if its address is
never used.
113) This applies to those objects that behave as if they were defined with qualified types, even if they are
never actually defined as objects in the program (such as an object at a memory-mapped input/output
address).
```
```
108 Language §6.7.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
unknown factors mentioned previously.114) What constitutes an access to an object that
has volatile-qualified type is implementation-defined.
```
7 An object that is accessed through a restrict-qualified pointer has a special association
with that pointer. This association, defined in 6.7.3.1 below, requires that all accesses to
that object use, directly or indirectly, the value of that particular pointer.115) The intended
use of the restrict qualifier (like the register storage class) is to promote
optimization, and deleting all instances of the qualifier from all preprocessing translation
units composing a conforming program does not change its meaning (i.e., observable
behavior).

8 If the specification of an array type includes any type qualifiers, the element type is so-
qualified, not the array type. If the specification of a function type includes any type
qualifiers, the behavior is undefined.116)

9 For two qualified types to be compatible, both shall have the identically qualified version
of a compatible type; the order of type qualifiers within a list of specifiers or qualifiers
does not affect the specified type.

10 EXAMPLE 1 An object declared
extern const volatile int real_time_clock;
may be modifiable by hardware, but cannot be assigned to, incremented, or decremented.

11 EXAMPLE 2 The following declarations and expressions illustrate the behavior when type qualifiers
modify an aggregate type:
const struct s { int mem; } cs = { 1 };
struct s ncs; // the objectncsis modifiable
typedef int A[2][3];
const A a = {{4, 5, 6}, {7, 8, 9}}; // array of array of const int
int *pi;
const int *pci;
ncs = cs; // valid
cs = ncs; // violates modifiable lvalue constraint for =
pi = &ncs.mem; // valid
pi = &cs.mem; // violates type constraints for =
pci = &cs.mem; // valid
pi = a[0]; // invalid:a[0]has type ‘‘const int *’’

```
114) Avolatiledeclaration may be used to describe an object corresponding to a memory-mapped
input/output port or an object accessed by an asynchronously interrupting function. Actions on
objects so declared shall not be ‘‘optimized out’’ by an implementation or reordered except as
permitted by the rules for evaluating expressions.
115) For example, a statement that assigns a value returned bymallocto a single pointer establishes this
association between the allocated object and the pointer.
116) Both of these can occur through the use oftypedefs.
```
```
§6.7.3 Language 109
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.7.3.1 Formal definition ofrestrict
```
1 LetDbe a declaration of an ordinary identifier that provides a means of designating an
objectPas a restrict-qualified pointer to typeT.

2IfDappears inside a block and does not have storage classextern, letBdenote the
block. IfDappears in the list of parameter declarations of a function definition, letB
denote the associated block. Otherwise, letBdenote the block ofmain(or the block of
whatever function is called at program startup in a freestanding environment).

3 In what follows, a pointer expressionE is said to be basedon objectP if (at some
sequence point in the execution ofBprior to the evaluation ofE) modifyingPto point to
a copy of the array object into which it formerly pointed would change the value ofE.117)
Note that ‘‘based’’ is defined only for expressions with pointer types.

4 During each execution ofB, letLbe any lvalue that has&Lbased onP.IfLis used to
access the value of the objectXthat it designates, andXis also modified (by any means),
then the following requirements apply:Tshall not be const-qualified. Every other lvalue
used to access the value ofXshall also have its address based onP. Every access that
modifiesXshall be considered also to modifyP, for the purposes of this subclause. IfP
is assigned the value of a pointer expressionEthat is based on another restricted pointer
objectP2, associated with blockB2, then either the execution ofB2shall begin before
the execution ofB, or the execution ofB2shall end prior to the assignment. If these
requirements are not met, then the behavior is undefined.

5 Here an execution ofBmeans that portion of the execution of the program that would
correspond to the lifetime of an object with scalar type and automatic storage duration
associated withB.

6 A translator is free to ignore any or all aliasing implications of uses ofrestrict.

7 EXAMPLE 1 The file scope declarations
int * restrict a;
int * restrict b;
extern int c[];
assert that if an object is accessed using one ofa,b,orc, and that object is modified anywhere in the
program, then it is never accessed using either of the other two.

```
117) In other words,Edepends on the value ofPitself rather than on the value of an object referenced
indirectly throughP. For example, if identifierphas type(int **restrict), then the pointer
expressionspandp+1are based on the restricted pointer object designated byp, but the pointer
expressions*pandp[1]are not.
```
```
110 Language §6.7.3.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
8 EXAMPLE 2 The function parameter declarations in the following example
void f(int n, int * restrict p, int * restrict q)
{
while (n-- > 0)
*p++ = *q++;
}
assert that, during each execution of the function, if an object is accessed through one of the pointer
parameters, then it is not also accessed through the other.

9 The benefit of therestrictqualifiers is that they enable a translator to make an effective dependence
analysis of functionfwithout examining any of the calls offin the program. The cost is that the
programmer has to examine all of those calls to ensure that none give undefined behavior. For example, the
second call offinghas undefined behavior because each ofd[1]throughd[49]is accessed through
bothpandq.
void g(void)
{
extern int d[100];
f(50, d + 50, d); // valid
f(50, d + 1, d); // undefined behavior
}

10 EXAMPLE 3 The function parameter declarations
void h(int n, int * restrict p, int * restrict q, int * restrict r)
{
int i;
for (i = 0; i < n; i++)
p[i] = q[i] + r[i];
}
illustrate how an unmodified object can be aliased through two restricted pointers. In particular, ifaandb
are disjoint arrays, a call of the formh(100, a, b, b)has defined behavior, because arraybis not
modified within functionh.

11 EXAMPLE 4 The rule limiting assignments between restricted pointers does not distinguish between a
function call and an equivalent nested block. With one exception, only ‘‘outer-to-inner’’ assignments
between restricted pointers declared in nested blocks have defined behavior.
{
int * restrict p1;
int * restrict q1;
p1 = q1; // undefined behavior
{
int * restrict p2 = p1; // valid
int * restrict q2 = q1; // valid
p1 = q2; // undefined behavior
p2 = q2; // undefined behavior
}
}

```
§6.7.3.1 Language 111
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
12 The one exception allows the value of a restricted pointer to be carried out of the block in which it (or, more
precisely, the ordinary identifier used to designate it) is declared when that block finishes execution. For
example, this permitsnew_vectorto return avector.
typedef struct { int n; float * restrict v; } vector;
vector new_vector(int n)
{
vector t;
t.n = n;
t.v = malloc(n * sizeof (float));
return t;
}

### 6.7.4 Function specifiers

```
Syntax
```
1 function-specifier:
inline
Constraints

2 Function specifiers shall be used only in the declaration of an identifier for a function.

3 An inline definition of a function with external linkage shall not contain a definition of a
modifiable object with static storage duration, and shall not contain a reference to an
identifier with internal linkage.

4 In a hosted environment, theinlinefunction specifier shall not appear in a declaration
ofmain.
Semantics

5 A function declared with an inline function specifier is an inline function. The
function specifier may appear more than once; the behavior is the same as if it appeared
only once. Making a function an inline function suggests that calls to the function be as
fast as possible.118) The extent to which such suggestions are effective is
implementation-defined.119)

6 Any function with internal linkage can be an inline function. For a function with external
linkage, the following restrictions apply: If a function is declared with an inline

```
118) By using, for example, an alternative to the usual function call mechanism, such as ‘‘inline
substitution’’. Inline substitution is not textual substitution, nor does it create a new function.
Therefore, for example, the expansion of a macro used within the body of the function uses the
definition it had at the point the function body appears, and not where the function is called; and
identifiers refer to the declarations in scope where the body occurs. Likewise, the function has a
single address, regardless of the number of inline definitions that occur in addition to the external
definition.
119) For example, an implementation might never perform inline substitution, or might only perform inline
substitutions to calls in the scope of aninlinedeclaration.
```
```
112 Language §6.7.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
function specifier, then it shall also be defined in the same translation unit. If all of the
file scope declarations for a function in a translation unit include theinlinefunction
specifier without extern, then the definition in that translation unit is an inline
definition. An inline definition does not provide an external definition for the function,
and does not forbid an external definition in another translation unit. An inline definition
provides an alternative to an external definition, which a translator may use to implement
any call to the function in the same translation unit. It is unspecified whether a call to the
function uses the inline definition or the external definition.120)
```
7 EXAMPLE The declaration of an inline function with external linkage can result in either an external
definition, or a definition available for use only within the translation unit. A file scope declaration with
externcreates an external definition. The following example shows an entire translation unit.
inline double fahr(double t)
{
return (9.0 * t) / 5.0 + 32.0;
}
inline double cels(double t)
{
return (5.0 * (t - 32.0)) / 9.0;
}
extern double fahr(double); // creates an external definition
double convert(int is_fahr, double temp)
{
/* A translator may perform inline substitutions */
return is_fahr? cels(temp) : fahr(temp);
}

8 Note that the definition offahris an external definition becausefahris also declared withextern,but
the definition ofcelsis an inline definition. Becausecelshas external linkage and is referenced, an
external definition has to appear in another translation unit (see 6.9); the inline definition and the external
definition are distinct and either may be used for the call.
Forward references: function definitions (6.9.1).

```
120) Since an inline definition is distinct from the corresponding external definition and from any other
corresponding inline definitions in other translation units, all corresponding objects with static storage
duration are also distinct in each of the definitions.
```
```
§6.7.4 Language 113
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.7.5 Declarators

```
Syntax
```
1 declarator:
pointeropt direct-declarator
direct-declarator:
identifier
( declarator )
direct-declarator[type-qualifier-listopt assignment-expressionopt]
direct-declarator[ static type-qualifier-listopt assignment-expression]
direct-declarator[type-qualifier-list static assignment-expression]
direct-declarator[type-qualifier-listopt *]
direct-declarator(parameter-type-list)
direct-declarator(identifier-listopt)
pointer:
* type-qualifier-listopt
* type-qualifier-listopt pointer
type-qualifier-list:
type-qualifier
type-qualifier-list type-qualifier
parameter-type-list:
parameter-list
parameter-list , ...
parameter-list:
parameter-declaration
parameter-list , parameter-declaration
parameter-declaration:
declaration-specifiers declarator
declaration-specifiers abstract-declaratoropt
identifier-list:
identifier
identifier-list , identifier
Semantics

2 Each declarator declares one identifier, and asserts that when an operand of the same
form as the declarator appears in an expression, it designates a function or object with the
scope, storage duration, and type indicated by the declaration specifiers.

3Afull declaratoris a declarator that is not part of another declarator. The end of a full
declarator is a sequence point. If the nested sequence of declarators in a full declarator
114 Language §6.7.5


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
contains a variable length array type, the type specified by the full declarator is said to be
variably modified.
```
4 In the following subclauses, consider a declaration

```
TD1
whereTcontains the declaration specifiers that specify a typeT(such asint) andD1is
a declarator that contains an identifierident. The type specified for the identifieridentin
the various forms of declarator is described inductively using this notation.
```
5 If, in the declaration ‘‘TD1’’,D1has the form

```
identifier
then the type specified foridentisT.
```
6 If, in the declaration ‘‘TD1’’,D1has the form

```
(D)
then ident has the type specified by the declaration ‘‘TD’’. Thus, a declarator in
parentheses is identical to the unparenthesized declarator, but the binding of complicated
declarators may be altered by parentheses.
Implementation limits
```
7 As discussed in 5.2.4.1, an implementation may limit the number of pointer, array, and
function declarators that modify an arithmetic, structure, union, or incomplete type, either
directly or via one or moretypedefs.
Forward references: array declarators (6.7.5.2), type definitions (6.7.7).
6.7.5.1 Pointer declarators
Semantics

1 If, in the declaration ‘‘TD1’’,D1has the form

```
* type-qualifier-listopt D
and the type specified foridentin the declaration ‘‘TD’’ is ‘‘derived-declarator-type-list
T’’, then the type specified foridentis ‘‘derived-declarator-type-list type-qualifier-list
pointer toT’’. For each type qualifier in the list,identis a so-qualified pointer.
```
2 For two pointer types to be compatible, both shall be identically qualified and both shall
be pointers to compatible types.

3 EXAMPLE The following pair of declarations demonstrates the difference between a ‘‘variable pointer
to a constant value’’ and a ‘‘constant pointer to a variable value’’.
const int *ptr_to_constant;
int *const constant_ptr;
The contents of any object pointed to byptr_to_constantshall not be modified through that pointer,
§6.7.5.1 Language 115


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
butptr_to_constantitself may be changed to point to another object. Similarly, the contents of the
intpointed to byconstant_ptrmay be modified, butconstant_ptritself shall always point to the
same location.
```
4 The declaration of the constant pointerconstant_ptrmay be clarified by including a definition for the
type ‘‘pointer toint’’.
typedef int *int_ptr;
const int_ptr constant_ptr;
declaresconstant_ptras an object that has type ‘‘const-qualified pointer toint’’.
6.7.5.2 Array declarators
Constraints

1 In addition to optional type qualifiers and the keywordstatic, the[and]may delimit
an expression or*. If they delimit an expression (which specifies the size of an array), the
expression shall have an integer type. If the expression is a constant expression, it shall
have a value greater than zero. The element type shall not be an incomplete or function
type. The optional type qualifiers and the keyword static shall appear only in a
declaration of a function parameter with an array type, and then only in the outermost
array type derivation.

2 Only an ordinary identifier (as defined in 6.2.3) with both block scope or function
prototype scope and no linkage shall have a variably modified type. If an identifier is
declared to be an object with static storage duration, it shall not have a variable length
array type.
Semantics

3 If, in the declaration ‘‘TD1’’,D1has one of the forms:

```
D[type-qualifier-listopt assignment-expressionopt]
D[ static type-qualifier-listopt assignment-expression]
D[type-qualifier-list static assignment-expression]
D[type-qualifier-listopt *]
and the type specified foridentin the declaration ‘‘TD’’ is ‘‘derived-declarator-type-list
T’’, then the type specified foridentis ‘‘derived-declarator-type-listarray ofT’’.121)
(See 6.7.5.3 for the meaning of the optional type qualifiers and the keywordstatic.)
```
4 If the size is not present, the array type is an incomplete type. If the size is*instead of
being an expression, the array type is a variable length array type of unspecified size,
which can only be used in declarations with function prototype scope;122)such arrays are
nonetheless complete types. If the size is an integer constant expression and the element

```
121) When several ‘‘array of’’ specifications are adjacent, a multidimensional array is declared.
122) Thus,*can be used only in function declarations that are not definitions (see 6.7.5.3).
```
```
116 Language §6.7.5.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
type has a known constant size, the array type is not a variable length array type;
otherwise, the array type is a variable length array type.
```
5 If the size is an expression that is not an integer constant expression: if it occurs in a
declaration at function prototype scope, it is treated as if it were replaced by*; otherwise,
each time it is evaluated it shall have a value greater than zero. The size of each instance
of a variable length array type does not change during its lifetime. Where a size
expression is part of the operand of asizeofoperator and changing the value of the
size expression would not affect the result of the operator, it is unspecified whether or not
the size expression is evaluated.

6 For two array types to be compatible, both shall have compatible element types, and if
both size specifiers are present, and are integer constant expressions, then both size
specifiers shall have the same constant value. If the two array types are used in a context
which requires them to be compatible, it is undefined behavior if the two size specifiers
evaluate to unequal values.

7 EXAMPLE 1
float fa[11], *afp[17];
declares an array offloatnumbers and an array of pointers tofloatnumbers.

8 EXAMPLE 2 Note the distinction between the declarations
extern int *x;
extern int y[];
The first declaresxto be a pointer toint; the second declaresyto be an array ofintof unspecified size
(an incomplete type), the storage for which is defined elsewhere.

9 EXAMPLE 3 The following declarations demonstrate the compatibility rules for variably modified types.
extern int n;
extern int m;
void fcompat(void)
{
int a[n][6][m];
int (*p)[4][n+1];
int c[n][n][6][m];
int (*r)[n][n][n+1];
p=a; //invalid: not compatible because4!=6
r=c; //compatible, but defined behavior only if
// n == 6andm==n+1
}

```
§6.7.5.2 Language 117
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
10 EXAMPLE 4 All declarations of variably modified (VM) types have to be at either block scope or
function prototype scope. Array objects declared with thestaticorexternstorage-class specifier
cannot have a variable length array (VLA) type. However, an object declared with thestaticstorage-
class specifier can have a VM type (that is, a pointer to a VLA type). Finally, all identifiers declared with a
VM type have to be ordinary identifiers and cannot, therefore, be members of structures or unions.
extern int n;
int A[n]; // invalid: file scope VLA
extern int (*p2)[n]; // invalid: file scope VM
int B[100]; // valid: file scope but not VM
void fvla(int m, int C[m][m]); // valid: VLA with prototype scope
void fvla(int m, int C[m][m]) // valid: adjusted to auto pointer to VLA
{
typedef int VLA[m][m]; // valid: block scope typedef VLA
struct tag {
int (*y)[n]; // invalid:ynot ordinary identifier
int z[n]; // invalid:znot ordinary identifier
};
int D[m]; // valid: auto VLA
static int E[m]; // invalid: static block scope VLA
extern int F[m]; // invalid:Fhas linkage and is VLA
int (*s)[m]; // valid: auto pointer to VLA
extern int (*r)[m]; // invalid:rhas linkage and points to VLA
static int (*q)[m] = &B; // valid:qis a static block pointer to VLA
}
Forward references: function declarators (6.7.5.3), function definitions (6.9.1),
initialization (6.7.8).
6.7.5.3 Function declarators (including prototypes)
Constraints

1 A function declarator shall not specify a return type that is a function type or an array
type.

2 The only storage-class specifier that shall occur in a parameter declaration isregister.

3 An identifier list in a function declarator that is not part of a definition of that function
shall be empty.

4 After adjustment, the parameters in a parameter type list in a function declarator that is
part of a definition of that function shall not have incomplete type.
Semantics

5 If, in the declaration ‘‘TD1’’,D1has the form

```
D(parameter-type-list)
or
D(identifier-listopt)
```
```
118 Language §6.7.5.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
and the type specified foridentin the declaration ‘‘TD’’ is ‘‘derived-declarator-type-list
T’’, then the type specified foridentis ‘‘derived-declarator-type-listfunction returning
T’’.
```
6 A parameter type list specifies the types of, and may declare identifiers for, the
parameters of the function.

7 A declaration of a parameter as ‘‘array oftype’’ shall be adjusted to ‘‘qualified pointer to
type’’, where the type qualifiers (if any) are those specified within the[and]of the
array type derivation. If the keywordstaticalso appears within the[and]of the
array type derivation, then for each call to the function, the value of the corresponding
actual argument shall provide access to the first element of an array with at least as many
elements as specified by the size expression.

8 A declaration of a parameter as ‘‘function returningtype’’ shall be adjusted to ‘‘pointer to
function returningtype’’, as in 6.3.2.1.

9 If the list terminates with an ellipsis (, ...), no information about the number or types
of the parameters after the comma is supplied.123)

10 The special case of an unnamed parameter of typevoidas the only item in the list
specifies that the function has no parameters.

11 In a parameter declaration, a single typedef name in parentheses is taken to be an abstract
declarator that specifies a function with a single parameter, not as redundant parentheses
around the identifier for a declarator.

12 If the function declarator is not part of a definition of that function, parameters may have
incomplete type and may use the[*]notation in their sequences of declarator specifiers
to specify variable length array types.

13 The storage-class specifier in the declaration specifiers for a parameter declaration, if
present, is ignored unless the declared parameter is one of the members of the parameter
type list for a function definition.

14 An identifier list declares only the identifiers of the parameters of the function. An empty
list in a function declarator that is part of a definition of that function specifies that the
function has no parameters. The empty list in a function declarator that is not part of a
definition of that function specifies that no information about the number or types of the
parameters is supplied.124)

```
123) The macros defined in the <stdarg.h>header (7.15) may be used to access arguments that
correspond to the ellipsis.
124) See ‘‘future language directions’’ (6.11.6).
```
```
§6.7.5.3 Language 119
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
15 For two function types to be compatible, both shall specify compatible return types.125)
Moreover, the parameter type lists, if both are present, shall agree in the number of
parameters and in use of the ellipsis terminator; corresponding parameters shall have
compatible types. If one type has a parameter type list and the other type is specified by a
function declarator that is not part of a function definition and that contains an empty
identifier list, the parameter list shall not have an ellipsis terminator and the type of each
parameter shall be compatible with the type that results from the application of the
default argument promotions. If one type has a parameter type list and the other type is
specified by a function definition that contains a (possibly empty) identifier list, both shall
agree in the number of parameters, and the type of each prototype parameter shall be
compatible with the type that results from the application of the default argument
promotions to the type of the corresponding identifier. (In the determination of type
compatibility and of a composite type, each parameter declared with function or array
type is taken as having the adjusted type and each parameter declared with qualified type
is taken as having the unqualified version of its declared type.)

16 EXAMPLE 1 The declaration
int f(void), *fip(), (*pfi)();
declares a functionfwith no parameters returning anint, a functionfipwith no parameter specification
returning a pointer to anint, and a pointerpfito a function with no parameter specification returning an
int. It is especially useful to compare the last two. The binding of*fip()is*(fip()), so that the
declaration suggests, and the same construction in an expression requires, the calling of a functionfip,
and then using indirection through the pointer result to yield anint. In the declarator(*pfi)(), the
extra parentheses are necessary to indicate that indirection through a pointer to a function yields a function
designator, which is then used to call the function; it returns anint.

17 If the declaration occurs outside of any function, the identifiers have file scope and external linkage. If the
declaration occurs inside a function, the identifiers of the functionsfandfiphave block scope and either
internal or external linkage (depending on what file scope declarations for these identifiers are visible), and
the identifier of the pointerpfihas block scope and no linkage.

18 EXAMPLE 2 The declaration
int (*apfi[3])(int *x, int *y);
declares an arrayapfiof three pointers to functions returningint. Each of these functions has two
parameters that are pointers toint. The identifiersxandyare declared for descriptive purposes only and
go out of scope at the end of the declaration ofapfi.

19 EXAMPLE 3 The declaration
int (*fpfi(int (*)(long), int))(int, ...);
declares a functionfpfithat returns a pointer to a function returning anint. The functionfpfihas two
parameters: a pointer to a function returning anint(with one parameter of typelong int), and anint.
The pointer returned byfpfipoints to a function that has oneintparameter and accepts zero or more
additional arguments of any type.

```
125) If both function types are ‘‘old style’’, parameter types are not compared.
```
```
120 Language §6.7.5.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
20 EXAMPLE 4 The following prototype has a variably modified parameter.
void addscalar(int n, int m,
double a[n][n*m+300], double x);
int main()
{
double b[4][308];
addscalar(4, 2, b, 2.17);
return 0;
}
void addscalar(int n, int m,
double a[n][n*m+300], double x)
{
for (int i = 0; i < n; i++)
for (int j = 0, k = n*m+300; j < k; j++)
// ais a pointer to a VLA withn*m+300elements
a[i][j] += x;
}

21 EXAMPLE 5 The following are all compatible function prototype declarators.
double maximum(int n, int m, double a[n][m]);
double maximum(int n, int m, double a[*][*]);
double maximum(int n, int m, double a[ ][*]);
double maximum(int n, int m, double a[ ][m]);
as are:
void f(double (* restrict a)[5]);
void f(double a[restrict][5]);
void f(double a[restrict 3][5]);
void f(double a[restrict static 3][5]);
(Note that the last declaration also specifies that the argument corresponding toain any call tofmust be a
non-null pointer to the first of at least three arrays of 5 doubles, which the others do not.)
Forward references: function definitions (6.9.1), type names (6.7.6).

```
§6.7.5.3 Language 121
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 6.7.6 Type names

```
Syntax
```
1 type-name:
specifier-qualifier-list abstract-declaratoropt
abstract-declarator:
pointer
pointeropt direct-abstract-declarator
direct-abstract-declarator:
( abstract-declarator )
direct-abstract-declaratoropt [ assignment-expressionopt ]
direct-abstract-declaratoropt [*]
direct-abstract-declaratoropt ( parameter-type-listopt )
Semantics

2 In several contexts, it is necessary to specify a type. This is accomplished using atype
name, which is syntactically a declaration for a function or an object of that type that
omits the identifier.126)

3 EXAMPLE The constructions
(a) int
(b) int *
(c) int *[3]
(d) int (*)[3]
(e) int (*)[*]
(f) int *()
(g) int (*)(void)
(h) int (*const [])(unsigned int, ...)
name respectively the types (a)int, (b) pointer toint, (c) array of three pointers toint, (d) pointer to an
array of threeints, (e) pointer to a variable length array of an unspecified number ofints, (f) function
with no parameter specification returning a pointer toint, (g) pointer to function with no parameters
returning anint, and (h) array of an unspecified number of constant pointers to functions, each with one
parameter that has typeunsigned intand an unspecified number of other parameters, returning an
int.

```
126) As indicated by the syntax, empty parentheses in a type name are interpreted as ‘‘function with no
parameter specification’’, rather than redundant parentheses around the omitted identifier.
```
```
122 Language §6.7.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.7.7 Type definitions

```
Syntax
```
1 typedef-name:
identifier
Constraints

2 If a typedef name specifies a variably modified type then it shall have block scope.

```
Semantics
```
3 In a declaration whose storage-class specifier istypedef, each declarator defines an
identifier to be a typedef name that denotes the type specified for the identifier in the way
described in 6.7.5. Any array size expressions associated with variable length array
declarators are evaluated each time the declaration of the typedef name is reached in the
order of execution. A typedef declaration does not introduce a new type, only a
synonym for the type so specified. That is, in the following declarations:
typedef T type_ident;
type_ident D;
type_identis defined as a typedef name with the type specified by the declaration
specifiers inT(known asT), and the identifier inDhas the type ‘‘derived-declarator-
type-list T’’ where thederived-declarator-type-listis specified by the declarators ofD.A
typedef name shares the same name space as other identifiers declared in ordinary
declarators.

4 EXAMPLE 1 After
typedef int MILES, KLICKSP();
typedef struct { double hi, lo; } range;
the constructions
MILES distance;
extern KLICKSP *metricp;
range x;
range z, *zp;
are all valid declarations. The type ofdistanceisint, that ofmetricpis ‘‘pointer to function with no
parameter specification returningint’’, and that ofxandzis the specified structure;zpis a pointer to
such a structure. The objectdistancehas a type compatible with any otherintobject.

5 EXAMPLE 2 After the declarations
typedef struct s1 { int x; } t1, *tp1;
typedef struct s2 { int x; } t2, *tp2;
typet1and the type pointed to bytp1are compatible. Typet1is also compatible with typestruct
s1, but not compatible with the typesstruct s2,t2, the type pointed to bytp2,orint.

```
§6.7.7 Language 123
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
6 EXAMPLE 3 The following obscure constructions
typedef signed int t;
typedef int plain;
struct tag {
unsigned t:4;
const t:5;
plain r:5;
};
declare a typedef nametwith typesigned int, a typedef nameplainwith typeint, and a structure
with three bit-field members, one namedtthat contains values in the range [0, 15], an unnamed const-
qualified bit-field which (if it could be accessed) would contain values in either the range [−15, +15] or
[−16, +15], and one namedrthat contains values in one of the ranges [0, 31], [−15, +15], or [−16, +15].
(The choice of range is implementation-defined.) The first two bit-field declarations differ in that
unsignedis a type specifier (which forcestto be the name of a structure member), whileconstis a
type qualifier (which modifiestwhich is still visible as a typedef name). If these declarations are followed
in an inner scope by
t f(t (t));
long t;
then a functionfis declared with type ‘‘function returningsigned intwith one unnamed parameter
with type pointer to function returningsigned intwith one unnamed parameter with typesigned
int’’, and an identifiertwith typelong int.

7 EXAMPLE 4 On the other hand, typedef names can be used to improve code readability. All three of the
following declarations of thesignalfunction specify exactly the same type, the first without making use
of any typedef names.
typedef void fv(int), (*pfv)(int);
void (*signal(int, void (*)(int)))(int);
fv *signal(int, fv *);
pfv signal(int, pfv);

8 EXAMPLE 5 If a typedef name denotes a variable length array type, the length of the array is fixed at the
time the typedef name is defined, not each time it is used:
void copyt(int n)
{
typedef int B[n]; // Bisnints,nevaluated now
n+=1;
Ba; //aisnints,nwithout+= 1
int b[n]; // aandbare different sizes
for (int i = 1; i < n; i++)
a[i-1] = b[i];
}

```
124 Language §6.7.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.7.8 Initialization

```
Syntax
```
1 initializer:
assignment-expression
{ initializer-list }
{ initializer-list ,}
initializer-list:
designationopt initializer
initializer-list , designationopt initializer
designation:
designator-list =
designator-list:
designator
designator-list designator
designator:
[ constant-expression ]

. identifier
Constraints

2 No initializer shall attempt to provide a value for an object not contained within the entity
being initialized.

3 The type of the entity to be initialized shall be an array of unknown size or an object type
that is not a variable length array type.

4 All the expressions in an initializer for an object that has static storage duration shall be
constant expressions or string literals.

5 If the declaration of an identifier has block scope, and the identifier has external or
internal linkage, the declaration shall have no initializer for the identifier.

6 If a designator has the form

```
[constant-expression]
then the current object (defined below) shall have array type and the expression shall be
an integer constant expression. If the array is of unknown size, any nonnegative value is
valid.
```
7 If a designator has the form

```
.identifier
then the current object (defined below) shall have structure or union type and the
identifier shall be the name of a member of that type.
§6.7.8 Language 125
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Semantics
```
8 An initializer specifies the initial value stored in an object.

9 Except where explicitly stated otherwise, for the purposes of this subclause unnamed
members of objects of structure and union type do not participate in initialization.
Unnamed members of structure objects have indeterminate value even after initialization.

10 If an object that has automatic storage duration is not initialized explicitly, its value is
indeterminate. If an object that has static storage duration is not initialized explicitly,
then:
— if it has pointer type, it is initialized to a null pointer;
— if it has arithmetic type, it is initialized to (positive or unsigned) zero;
— if it is an aggregate, every member is initialized (recursively) according to these rules;
— if it is a union, the first named member is initialized (recursively) according to these
rules.

11 The initializer for a scalar shall be a single expression, optionally enclosed in braces. The
initial value of the object is that of the expression (after conversion); the same type
constraints and conversions as for simple assignment apply, taking the type of the scalar
to be the unqualified version of its declared type.

12 The rest of this subclause deals with initializers for objects that have aggregate or union
type.

13 The initializer for a structure or union object that has automatic storage duration shall be
either an initializer list as described below, or a single expression that has compatible
structure or union type. In the latter case, the initial value of the object, including
unnamed members, is that of the expression.

14 An array of character type may be initialized by a character string literal, optionally
enclosed in braces. Successive characters of the character string literal (including the
terminating null character if there is room or if the array is of unknown size) initialize the
elements of the array.

15 An array with element type compatible withwchar_t may be initialized by a wide
string literal, optionally enclosed in braces. Successive wide characters of the wide string
literal (including the terminating null wide character if there is room or if the array is of
unknown size) initialize the elements of the array.

16 Otherwise, the initializer for an object that has aggregate or union type shall be a brace-
enclosed list of initializers for the elements or named members.

17 Each brace-enclosed initializer list has an associated current object. When no
designations are present, subobjects of the current object are initialized in order according
to the type of the current object: array elements in increasing subscript order, structure
126 Language §6.7.8


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
members in declaration order, and the first named member of a union.127) In contrast, a
designation causes the following initializer to begin initialization of the subobject
described by the designator. Initialization then continues forward in order, beginning
with the next subobject after that described by the designator.128)
```
18 Each designator list begins its description with the current object associated with the
closest surrounding brace pair. Each item in the designator list (in order) specifies a
particular member of its current object and changes the current object for the next
designator (if any) to be that member.129) The current object that results at the end of the
designator list is the subobject to be initialized by the following initializer.

19 The initialization shall occur in initializer list order, each initializer provided for a
particular subobject overriding any previously listed initializer for the same subobject; all
subobjects that are not initialized explicitly shall be initialized implicitly the same as
objects that have static storage duration.

20 If the aggregate or union contains elements or members that are aggregates or unions,
these rules apply recursively to the subaggregates or contained unions. If the initializer of
a subaggregate or contained union begins with a left brace, the initializers enclosed by
that brace and its matching right brace initialize the elements or members of the
subaggregate or the contained union. Otherwise, only enough initializers from the list are
taken to account for the elements or members of the subaggregate or the first member of
the contained union; any remaining initializers are left to initialize the next element or
member of the aggregate of which the current subaggregate or contained union is a part.

21 If there are fewer initializers in a brace-enclosed list than there are elements or members
of an aggregate, or fewer characters in a string literal used to initialize an array of known
size than there are elements in the array, the remainder of the aggregate shall be
initialized implicitly the same as objects that have static storage duration.

22 If an array of unknown size is initialized, its size is determined by the largest indexed
element with an explicit initializer. At the end of its initializer list, the array no longer
has incomplete type.

```
127) If the initializer list for a subaggregate or contained union does not begin with a left brace, its
subobjects are initialized as usual, but the subaggregate or contained union does not become the
current object: current objects are associated only with brace-enclosed initializer lists.
128) After a union member is initialized, the next object is not the next member of the union; instead, it is
the next subobject of an object containing the union.
129) Thus, a designator can only specify a strict subobject of the aggregate or union that is associated with
the surrounding brace pair. Note, too, that each separate designator list is independent.
```
```
§6.7.8 Language 127
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
23 The order in which any side effects occur among the initialization list expressions is
unspecified.130)

24 EXAMPLE 1 Provided that<complex.h>has been#included, the declarations
int i = 3.5;
complex c = 5 + 3 * I;
define and initializeiwith the value 3 andcwith the value5. 0+i3. 0.

25 EXAMPLE 2 The declaration
int x[] = { 1, 3, 5 };
defines and initializesxas a one-dimensional array object that has three elements, as no size was specified
and there are three initializers.

26 EXAMPLE 3 The declaration
int y[4][3] = {
{1,3,5},
{2,4,6},
{3,5,7},
};
is a definition with a fully bracketed initialization: 1, 3, and 5 initialize the first row ofy(the array object
y[0]), namelyy[0][0],y[0][1], andy[0][2]. Likewise the next two lines initializey[1]and
y[2]. The initializer ends early, soy[3]is initialized with zeros. Precisely the same effect could have
been achieved by
int y[4][3] = {
1, 3, 5, 2, 4, 6, 3, 5, 7
};
The initializer fory[0]does not begin with a left brace, so three items from the list are used. Likewise the
next three are taken successively fory[1]andy[2].

27 EXAMPLE 4 The declaration
int z[4][3] = {
{1},{2},{3},{4}
};
initializes the first column ofzas specified and initializes the rest with zeros.

28 EXAMPLE 5 The declaration
struct { int a[3], b; } w[] = { { 1 }, 2 };
is a definition with an inconsistently bracketed initialization. It defines an array with two element
structures:w[0].a[0]is 1 andw[1].a[0]is 2; all the other elements are zero.

```
130) In particular, the evaluation order need not be the same as the order of subobject initialization.
```
```
128 Language §6.7.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
29 EXAMPLE 6 The declaration
short q[4][3][2] = {
{1},
{2,3},
{4,5,6}
};
contains an incompletely but consistently bracketed initialization. It defines a three-dimensional array
object: q[0][0][0] is 1, q[1][0][0] is 2, q[1][0][1] is 3, and 4, 5, and 6 initialize
q[2][0][0],q[2][0][1], andq[2][1][0], respectively; all the rest are zero. The initializer for
q[0][0]does not begin with a left brace, so up to six items from the current list may be used. There is
only one, so the values for the remaining five elements are initialized with zero. Likewise, the initializers
forq[1][0]andq[2][0]do not begin with a left brace, so each uses up to six items, initializing their
respective two-dimensional subaggregates. If there had been more than six items in any of the lists, a
diagnostic message would have been issued. The same initialization result could have been achieved by:
short q[4][3][2] = {
1, 0, 0, 0, 0, 0,
2, 3, 0, 0, 0, 0,
4, 5, 6
};
or by:
short q[4][3][2] = {
{
{1},
},
{
{2,3},
},
{
{4,5},
{6},
}
};
in a fully bracketed form.

30 Note that the fully bracketed and minimally bracketed forms of initialization are, in general, less likely to
cause confusion.

31 EXAMPLE 7 One form of initialization that completes array types involves typedef names. Given the
declaration
typedef int A[]; // OK - declared with block scope
the declaration
Aa={1,2},b={3,4,5};
is identical to
int a[] = { 1, 2 }, b[] = { 3, 4, 5 };
due to the rules for incomplete types.

```
§6.7.8 Language 129
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
32 EXAMPLE 8 The declaration
char s[] = "abc", t[3] = "abc";
defines ‘‘plain’’chararray objectssandtwhose elements are initialized with character string literals.
This declaration is identical to
char s[] = { 'a', 'b', 'c', '\0' },
t[] = { 'a', 'b', 'c' };
The contents of the arrays are modifiable. On the other hand, the declaration
char *p = "abc";
definespwith type ‘‘pointer tochar’’ and initializes it to point to an object with type ‘‘array ofchar’’
with length 4 whose elements are initialized with a character string literal. If an attempt is made to usepto
modify the contents of the array, the behavior is undefined.

33 EXAMPLE 9 Arrays can be initialized to correspond to the elements of an enumeration by using
designators:
enum { member_one, member_two };
const char *nm[] = {
[member_two] = "member two",
[member_one] = "member one",
};

34 EXAMPLE 10 Structure members can be initialized to nonzero values without depending on their order:
div_t answer = { .quot = 2, .rem = -1 };

35 EXAMPLE 11 Designators can be used to provide explicit initialization when unadorned initializer lists
might be misunderstood:
struct { int a[3], b; } w[] =
{ [0].a = {1}, [1].a[0] = 2 };

36 EXAMPLE 12 Space can be ‘‘allocated’’ from both ends of an array by using a single designator:
int a[MAX] = {
1, 3, 5, 7, 9, [MAX-5] = 8, 6, 4, 2, 0
};

37 In the above, ifMAXis greater than ten, there will be some zero-valued elements in the middle; if it is less
than ten, some of the values provided by the first five initializers will be overridden by the second five.

38 EXAMPLE 13 Any member of a union can be initialized:
union { /* ... */ } u = { .any_member = 42 };
Forward references: common definitions<stddef.h>(7.17).

```
130 Language §6.7.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 6.8 Statements and blocks

```
Syntax
```
1 statement:
labeled-statement
compound-statement
expression-statement
selection-statement
iteration-statement
jump-statement
Semantics

2Astatement specifies an action to be performed. Except as indicated, statements are
executed in sequence.

3Ablockallows a set of declarations and statements to be grouped into one syntactic unit.
The initializers of objects that have automatic storage duration, and the variable length
array declarators of ordinary identifiers with block scope, are evaluated and the values are
stored in the objects (including storing an indeterminate value in objects without an
initializer) each time the declaration is reached in the order of execution, as if it were a
statement, and within each declaration in the order that declarators appear.

4Afull expressionis an expression that is not part of another expression or of a declarator.
Each of the following is a full expression: an initializer; the expression in an expression
statement; the controlling expression of a selection statement (if or switch); the
controlling expression of awhileordostatement; each of the (optional) expressions of
aforstatement; the (optional) expression in areturnstatement. The end of a full
expression is a sequence point.
Forward references: expression and null statements (6.8.3), selection statements
(6.8.4), iteration statements (6.8.5), thereturnstatement (6.8.6.4).

### 6.8.1 Labeled statements

```
Syntax
```
1 labeled-statement:
identifier : statement
case constant-expression : statement
default : statement
Constraints

2Acase or default label shall appear only in a switch statement. Further
constraints on such labels are discussed under theswitchstatement.

```
§6.8.1 Language 131
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 Label names shall be unique within a function.

```
Semantics
```
4 Any statement may be preceded by a prefix that declares an identifier as a label name.
Labels in themselves do not alter the flow of control, which continues unimpeded across
them.
Forward references: thegotostatement (6.8.6.1), theswitchstatement (6.8.4.2).

### 6.8.2 Compound statement

```
Syntax
```
1 compound-statement:
{ block-item-listopt }
block-item-list:
block-item
block-item-list block-item
block-item:
declaration
statement
Semantics

2Acompound statementis a block.

### 6.8.3 Expression and null statements

```
Syntax
```
1 expression-statement:
expressionopt ;
Semantics

2 The expression in an expression statement is evaluated as a void expression for its side
effects.131)

3Anull statement(consisting of just a semicolon) performs no operations.

4 EXAMPLE 1 If a function call is evaluated as an expression statement for its side effects only, the
discarding of its value may be made explicit by converting the expression to a void expression by means of
a cast:
int p(int);
/* ... */
(void)p(0);

```
131) Such as assignments, and function calls which have side effects.
```
```
132 Language §6.8.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
5 EXAMPLE 2 In the program fragment
char *s;
/* ... */
while (*s++ != '\0')
;
a null statement is used to supply an empty loop body to the iteration statement.

6 EXAMPLE 3 A null statement may also be used to carry a label just before the closing}of a compound
statement.
while (loop1) {
/* ... */
while (loop2) {
/* ... */
if (want_out)
goto end_loop1;
/* ... */
}
/* ... */
end_loop1: ;
}
Forward references: iteration statements (6.8.5).

### 6.8.4 Selection statements

```
Syntax
```
1 selection-statement:
if ( expression ) statement
if ( expression ) statement else statement
switch ( expression ) statement
Semantics

2 A selection statement selects among a set of statements depending on the value of a
controlling expression.

3 A selection statement is a block whose scope is a strict subset of the scope of its
enclosing block. Each associated substatement is also a block whose scope is a strict
subset of the scope of the selection statement.
6.8.4.1 Theifstatement
Constraints

1 The controlling expression of anifstatement shall have scalar type.

```
Semantics
```
2 In both forms, the first substatement is executed if the expression compares unequal to 0.
In theelseform, the second substatement is executed if the expression compares equal

```
§6.8.4.1 Language 133
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
to 0. If the first substatement is reached via a label, the second substatement is not
executed.
```
3Anelseis associated with the lexically nearest precedingif that is allowed by the
syntax.
6.8.4.2 Theswitchstatement
Constraints

1 The controlling expression of aswitchstatement shall have integer type.

2 If aswitchstatement has an associatedcaseordefaultlabel within the scope of an
identifier with a variably modified type, the entireswitchstatement shall be within the
scope of that identifier.132)

3 The expression of eachcaselabel shall be an integer constant expression and no two of
thecaseconstant expressions in the sameswitchstatement shall have the same value
after conversion. There may be at most onedefaultlabel in aswitchstatement.
(Any enclosed switch statement may have a default label or case constant
expressions with values that duplicate case constant expressions in the enclosing
switchstatement.)
Semantics

4Aswitchstatement causes control to jump to, into, or past the statement that is the
switch body, depending on the value of a controlling expression, and on the presence of a
defaultlabel and the values of anycaselabels on or in the switch body. Acaseor
defaultlabel is accessible only within the closest enclosingswitchstatement.

5 The integer promotions are performed on the controlling expression. The constant
expression in each case label is converted to the promoted type of the controlling
expression. If a converted value matches that of the promoted controlling expression,
control jumps to the statement following the matchedcaselabel. Otherwise, if there is
adefaultlabel, control jumps to the labeled statement. If no convertedcaseconstant
expression matches and there is no default label, no part of the switch body is
executed.
Implementation limits

6 As discussed in 5.2.4.1, the implementation may limit the number ofcasevalues in a
switchstatement.

```
132) That is, the declaration either precedes the switchstatement, or it follows the last caseor
defaultlabel associated with theswitchthat is in the block containing the declaration.
```
```
134 Language §6.8.4.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
7 EXAMPLE In the artificial program fragment
switch (expr)
{
int i = 4;
f(i);
case 0:
i = 17;
/* falls through intodefaultcode */
default:
printf("%d\n", i);
}
the object whose identifier isiexists with automatic storage duration (within the block) but is never
initialized, and thus if the controlling expression has a nonzero value, the call to theprintffunction will
access an indeterminate value. Similarly, the call to the functionfcannot be reached.

### 6.8.5 Iteration statements

```
Syntax
```
1 iteration-statement:
while ( expression ) statement
do statement while ( expression );
for ( expressionopt ; expressionopt ; expressionopt ) statement
for ( declaration expressionopt ; expressionopt ) statement
Constraints

2 The controlling expression of an iteration statement shall have scalar type.

3 The declaration part of aforstatement shall only declare identifiers for objects having
storage classautoorregister.
Semantics

4 An iteration statement causes a statement called theloop bodyto be executed repeatedly
until the controlling expression compares equal to 0.

5 An iteration statement is a block whose scope is a strict subset of the scope of its
enclosing block. The loop body is also a block whose scope is a strict subset of the scope
of the iteration statement.

```
§6.8.5 Language 135
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.8.5.1 Thewhilestatement
```
1 The evaluation of the controlling expression takes place before each execution of the loop
body.
6.8.5.2 Thedostatement

1 The evaluation of the controlling expression takes place after each execution of the loop
body.
6.8.5.3 Theforstatement

1 The statement

```
for ( clause-1 ; expression-2 ; expression-3 ) statement
behaves as follows: The expressionexpression-2 is the controlling expression that is
evaluated before each execution of the loop body. The expression expression-3 is
evaluated as a void expression after each execution of the loop body. Ifclause-1is a
declaration, the scope of any variables it declares is the remainder of the declaration and
the entire loop, including the other two expressions; it is reached in the order of execution
before the first evaluation of the controlling expression. Ifclause-1is an expression, it is
evaluated as a void expression before the first evaluation of the controlling expression.133)
```
2 Bothclause-1andexpression-3can be omitted. An omittedexpression-2is replaced by a
nonzero constant.

### 6.8.6 Jump statements

```
Syntax
```
1 jump-statement:
goto identifier ;
continue ;
break ;
return expressionopt ;
Semantics

2 A jump statement causes an unconditional jump to another place.

```
133) Thus,clause-1specifies initialization for the loop, possibly declaring one or more variables for use in
the loop; the controlling expression,expression-2, specifies an evaluation made before each iteration,
such that execution of the loop continues until the expression compares equal to 0; andexpression-3
specifies an operation (such as incrementing) that is performed after each iteration.
```
```
136 Language §6.8.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.8.6.1 Thegotostatement
Constraints
```
1 The identifier in agotostatement shall name a label located somewhere in the enclosing
function. Agotostatement shall not jump from outside the scope of an identifier having
a variably modified type to inside the scope of that identifier.
Semantics

2Agotostatement causes an unconditional jump to the statement prefixed by the named
label in the enclosing function.

3 EXAMPLE 1 It is sometimes convenient to jump into the middle of a complicated set of statements. The
following outline presents one possible approach to a problem based on these three assumptions:

1. The general initialization code accesses objects only visible to the current function.
2. The general initialization code is too large to warrant duplication.
3. The code to determine the next operation is at the head of the loop. (To allow it to be reached by
    continuestatements, for example.)
       /* ... */
       goto first_time;
       for (;;) {
          // determine next operation
          /* ... */
          if (need to reinitialize){
             // reinitialize-only code
             /* ... */
          first_time:
             // general initialization code
             /* ... */
             continue;
          }
          // handle other operations
          /* ... */
       }

```
§6.8.6.1 Language 137
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
4 EXAMPLE 2 Agotostatement is not allowed to jump past any declarations of objects with variably
modified types. A jump within the scope, however, is permitted.
goto lab3; // invalid: going INTO scope of VLA.
{
double a[n];
a[j] = 4.4;
lab3:
a[j] = 3.3;
goto lab4; // valid: going WITHIN scope of VLA.
a[j] = 5.5;
lab4:
a[j] = 6.6;
}
goto lab4; // invalid: going INTO scope of VLA.
6.8.6.2 Thecontinuestatement
Constraints

1Acontinuestatement shall appear only in or as a loop body.

```
Semantics
```
2Acontinuestatement causes a jump to the loop-continuation portion of the smallest
enclosing iteration statement; that is, to the end of the loop body. More precisely, in each
of the statements
while (/* ... */) {
/* ... */
continue;
/* ... */
contin: ;
}

```
do {
/* ... */
continue;
/* ... */
contin: ;
} while (/* ... */);
```
```
for (/* ... */) {
/* ... */
continue;
/* ... */
contin: ;
}
unless thecontinuestatement shown is in an enclosed iteration statement (in which
case it is interpreted within that statement), it is equivalent togoto contin;.134)
6.8.6.3 Thebreakstatement
Constraints
```
1Abreakstatement shall appear only in or as a switch body or loop body.

```
Semantics
```
2Abreakstatement terminates execution of the smallest enclosingswitchor iteration
statement.

```
134) Following thecontin:label is a null statement.
```
```
138 Language §6.8.6.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.8.6.4 Thereturnstatement
Constraints
```
1Areturnstatement with an expression shall not appear in a function whose return type
isvoid.Areturnstatement without an expression shall only appear in a function
whose return type isvoid.
Semantics

2Areturnstatement terminates execution of the current function and returns control to
its caller. A function may have any number ofreturnstatements.

3 If a returnstatement with an expression is executed, the value of the expression is
returned to the caller as the value of the function call expression. If the expression has a
type different from the return type of the function in which it appears, the value is
converted as if by assignment to an object having the return type of the function.135)

4 EXAMPLE In:
struct s { double i; } f(void);
union {
struct {
int f1;
struct s f2;
} u1;
struct {
struct s f3;
int f4;
} u2;
}g;
struct s f(void)
{
return g.u1.f2;
}
/* ... */
g.u2.f3 = f();
there is no undefined behavior, although there would be if the assignment were done directly (without using
a function call to fetch the value).

```
135) Thereturnstatement is not an assignment. The overlap restriction of subclause 6.5.16.1 does not
apply to the case of function return.
```
```
§6.8.6.4 Language 139
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 6.9 External definitions

```
Syntax
```
1 translation-unit:
external-declaration
translation-unit external-declaration
external-declaration:
function-definition
declaration
Constraints

2 The storage-class specifiersautoandregistershall not appear in the declaration
specifiers in an external declaration.

3 There shall be no more than one external definition for each identifier declared with
internal linkage in a translation unit. Moreover, if an identifier declared with internal
linkage is used in an expression (other than as a part of the operand of a sizeof
operator whose result is an integer constant), there shall be exactly one external definition
for the identifier in the translation unit.
Semantics

4 As discussed in 5.1.1.1, the unit of program text after preprocessing is a translation unit,
which consists of a sequence of external declarations. These are described as ‘‘external’’
because they appear outside any function (and hence have file scope). As discussed in
6.7, a declaration that also causes storage to be reserved for an object or a function named
by the identifier is a definition.

5Anexternal definition is an external declaration that is also a definition of a function
(other than an inline definition) or an object. If an identifier declared with external
linkage is used in an expression (other than as part of the operand of asizeofoperator
whose result is an integer constant), somewhere in the entire program there shall be
exactly one external definition for the identifier; otherwise, there shall be no more than
one.136)

```
136) Thus, if an identifier declared with external linkage is not used in an expression, there need be no
external definition for it.
```
```
140 Language §6.9
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.9.1 Function definitions

```
Syntax
```
1 function-definition:
declaration-specifiers declarator declaration-listopt compound-statement
declaration-list:
declaration
declaration-list declaration
Constraints

2 The identifier declared in a function definition (which is the name of the function) shall
have a function type, as specified by the declarator portion of the function definition.137)

3 The return type of a function shall bevoidor an object type other than array type.

4 The storage-class specifier, if any, in the declaration specifiers shall be eitherexternor
static.

5 If the declarator includes a parameter type list, the declaration of each parameter shall
include an identifier, except for the special case of a parameter list consisting of a single
parameter of typevoid, in which case there shall not be an identifier. No declaration list
shall follow.

6 If the declarator includes an identifier list, each declaration in the declaration list shall
have at least one declarator, those declarators shall declare only identifiers from the
identifier list, and every identifier in the identifier list shall be declared. An identifier
declared as a typedef name shall not be redeclared as a parameter. The declarations in the
declaration list shall contain no storage-class specifier other than registerand no
initializations.

```
137) The intent is that the type category in a function definition cannot be inherited from a typedef:
typedef int F(void); // typeFis ‘‘function with no parameters
// returningint’’
Ff,g; //fandgboth have type compatible withF
Ff{/*...*/ } // WRONG: syntax/constraint error
F g() { /* ...*/ } // WRONG: declares thatgreturns a function
int f(void) { /* ...*/ } // RIGHT:fhas type compatible withF
int g() { /* ...*/ } // RIGHT:ghas type compatible withF
F *e(void) { /* ...*/ } // ereturns a pointer to a function
F *((e))(void) { /* ...*/ } // same: parentheses irrelevant
int (*fp)(void); // fppoints to a function that has typeF
F *Fp; // Fppoints to a function that has typeF
```
```
§6.9.1 Language 141
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Semantics
```
7 The declarator in a function definition specifies the name of the function being defined
and the identifiers of its parameters. If the declarator includes a parameter type list, the
list also specifies the types of all the parameters; such a declarator also serves as a
function prototype for later calls to the same function in the same translation unit. If the
declarator includes an identifier list,138)the types of the parameters shall be declared in a
following declaration list. In either case, the type of each parameter is adjusted as
described in 6.7.5.3 for a parameter type list; the resulting type shall be an object type.

8 If a function that accepts a variable number of arguments is defined without a parameter
type list that ends with the ellipsis notation, the behavior is undefined.

9 Each parameter has automatic storage duration. Its identifier is an lvalue, which is in
effect declared at the head of the compound statement that constitutes the function body
(and therefore cannot be redeclared in the function body except in an enclosed block).
The layout of the storage for parameters is unspecified.

10 On entry to the function, the size expressions of each variably modified parameter are
evaluated and the value of each argument expression is converted to the type of the
corresponding parameter as if by assignment. (Array expressions and function
designators as arguments were converted to pointers before the call.)

11 After all parameters have been assigned, the compound statement that constitutes the
body of the function definition is executed.

12 If the}that terminates a function is reached, and the value of the function call is used by
the caller, the behavior is undefined.

13 EXAMPLE 1 In the following:
extern int max(int a, int b)
{
return a > b? a : b;
}
externis the storage-class specifier andintis the type specifier;max(int a, int b) is the
function declarator; and
{ return a > b? a : b; }
is the function body. The following similar definition uses the identifier-list form for the parameter
declarations:

```
138) See ‘‘future language directions’’ (6.11.7).
```
```
142 Language §6.9.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
extern int max(a, b)
int a, b;
{
return a > b? a : b;
}
Hereint a, b;is the declaration list for the parameters. The difference between these two definitions is
that the first form acts as a prototype declaration that forces conversion of the arguments of subsequent calls
to the function, whereas the second form does not.
```
14 EXAMPLE 2 To pass one function to another, one might say
int f(void);
/* ... */
g(f);
Then the definition ofgmight read
void g(int (*funcp)(void))
{
/* ... */
(*funcp)() /* or funcp() ... */
}
or, equivalently,
void g(int func(void))
{
/* ... */
func() /* or (*func)() ... */
}

### 6.9.2 External object definitions

```
Semantics
```
1 If the declaration of an identifier for an object has file scope and an initializer, the
declaration is an external definition for the identifier.

2 A declaration of an identifier for an object that has file scope without an initializer, and
without a storage-class specifier or with the storage-class specifierstatic, constitutes a
tentative definition. If a translation unit contains one or more tentative definitions for an
identifier, and the translation unit contains no external definition for that identifier, then
the behavior is exactly as if the translation unit contains a file scope declaration of that
identifier, with the composite type as of the end of the translation unit, with an initializer
equal to 0.

3 If the declaration of an identifier for an object is a tentative definition and has internal
linkage, the declared type shall not be an incomplete type.

```
§6.9.2 Language 143
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
4 EXAMPLE 1
int i1 = 1; //definition, external linkage
static int i2 = 2; //definition, internal linkage
extern int i3 = 3; //definition, external linkage
int i4; //tentative definition, external linkage
static int i5; //tentative definition, internal linkage
int i1; //valid tentative definition, refers to pre vious
int i2; //6.2.2 renders undefined, linkage disagreement
int i3; //valid tentative definition, refers to pre vious
int i4; //valid tentative definition, refers to pre vious
int i5; //6.2.2 renders undefined, linkage disagreement
extern int i1; //refers to pre vious, whose linkage is external
extern int i2; //refers to pre vious, whose linkage is internal
extern int i3; //refers to pre vious, whose linkage is external
extern int i4; //refers to pre vious, whose linkage is external
extern int i5; //refers to pre vious, whose linkage is internal

5 EXAMPLE 2 If at the end of the translation unit containing
int i[];
the arrayistill has incomplete type, the implicit initializer causes it to have one element, which is set to
zero on program startup.

```
144 Language §6.9.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 6.10 Preprocessing directives

```
Syntax
```
1 preprocessing-file:
groupopt
group:
group-part
group group-part
group-part:
if-section
control-line
text-line
# non-directive
if-section:
if-group elif-groupsopt else-groupopt endif-line
if-group:
#if constant-expression new-line groupopt
# ifdef identifier new-line groupopt
# ifndef identifier new-line groupopt
elif-groups:
elif-group
elif-groups elif-group
elif-group:
# elif constant-expression new-line groupopt
else-group:
# else new-line groupopt
endif-line:
# endif new-line

```
§6.10 Language 145
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
control-line:
# include pp-tokens new-line
# define identifier replacement-list new-line
# define identifier lparen identifier-listopt )
replacement-list new-line
# define identifier lparen ... ) replacement-list new-line
# define identifier lparen identifier-list , ... )
replacement-list new-line
# undef identifier new-line
# line pp-tokens new-line
# error pp-tokensopt new-line
# pragma pp-tokensopt new-line
# new-line
text-line:
pp-tokensopt new-line
non-directive:
pp-tokens new-line
lparen:
a ( character not immediately preceded by white-space
replacement-list:
pp-tokensopt
pp-tokens:
preprocessing-token
pp-tokens preprocessing-token
new-line:
the new-line character
Description
```
2 A preprocessing directive consists of a sequence of preprocessing tokens that begins with
a#preprocessing token that (at the start of translation phase 4) is either the first character
in the source file (optionally after white space containing no new-line characters) or that
follows white space containing at least one new-line character, and is ended by the next
new-line character.139) A new-line character ends the preprocessing directive even if it
occurs within what would otherwise be an invocation of a function-like macro.

```
139) Thus, preprocessing directives are commonly called ‘‘lines’’. These ‘‘lines’’ hav e no other syntactic
significance, as all white space is equivalent except in certain situations during preprocessing (see the
#character string literal creation operator in 6.10.3.2, for example).
```
```
146 Language §6.10
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
3 A text line shall not begin with a#preprocessing token. A non-directive shall not begin
with any of the directive names appearing in the syntax.

4 When in a group that is skipped (6.10.1), the directive syntax is relaxed to allow any
sequence of preprocessing tokens to occur between the directive name and the following
new-line character.
Constraints

5 The only white-space characters that shall appear between preprocessing tokens within a
preprocessing directive (from just after the introducing #preprocessing token through
just before the terminating new-line character) are space and horizontal-tab (including
spaces that have replaced comments or possibly other white-space characters in
translation phase 3).
Semantics

6 The implementation can process and skip sections of source files conditionally, include
other source files, and replace macros. These capabilities are called preprocessing,
because conceptually they occur before translation of the resulting translation unit.

7 The preprocessing tokens within a preprocessing directive are not subject to macro
expansion unless otherwise stated.

8 EXAMPLE In:
#define EMPTY
EMPTY # include <file.h>
the sequence of preprocessing tokens on the second line isnota preprocessing directive, because it does not
begin with a#at the start of translation phase 4, even though it will do so after the macroEMPTYhas been
replaced.

### 6.10.1 Conditional inclusion

```
Constraints
```
1 The expression that controls conditional inclusion shall be an integer constant expression
except that: it shall not contain a cast; identifiers (including those lexically identical to
keywords) are interpreted as described below;140) and it may contain unary operator
expressions of the form
defined identifier
or
defined ( identifier )
which evaluate to 1 if the identifier is currently defined as a macro name (that is, if it is

```
140) Because the controlling constant expression is evaluated during translation phase 4, all identifiers
either are or are not macro names — there simply are no keywords, enumeration constants, etc.
```
```
§6.10.1 Language 147
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
predefined or if it has been the subject of a#definepreprocessing directive without an
intervening#undefdirective with the same subject identifier), 0 if it is not.
Semantics
```
2 Preprocessing directives of the forms

```
#if constant-expression new-line groupopt
# elif constant-expression new-line groupopt
check whether the controlling constant expression evaluates to nonzero.
```
3 Prior to evaluation, macro invocations in the list of preprocessing tokens that will become
the controlling constant expression are replaced (except for those macro names modified
by the defined unary operator), just as in normal text. If the tokendefined is
generated as a result of this replacement process or use of thedefinedunary operator
does not match one of the two specified forms prior to macro replacement, the behavior is
undefined. After all replacements due to macro expansion and the defined unary
operator have been performed, all remaining identifiers are replaced with the pp-number
0 , and then each preprocessing token is converted into a token. The resulting tokens
compose the controlling constant expression which is evaluated according to the rules of
6.6, except that all signed integer types and all unsigned integer types act as if they hav e
the same representation as, respectively, the typesintmax_tanduintmax_tdefined
in the header<stdint.h>. This includes interpreting character constants, which may
involve converting escape sequences into execution character set members. Whether the
numeric value for these character constants matches the value obtained when an identical
character constant occurs in an expression (other than within a#ifor#elifdirective)
is implementation-defined.141) Also, whether a single-character character constant may
have a neg ative value is implementation-defined.

4 Preprocessing directives of the forms

```
# ifdef identifier new-line groupopt
# ifndef identifier new-line groupopt
check whether the identifier is or is not currently defined as a macro name. Their
conditions are equivalent to #if defined identifierand #if !definedidentifier
respectively.
```
```
141) Thus, the constant expression in the following#ifdirective andifstatement is not guaranteed to
evaluate to the same value in these two contexts.
#if 'z' - 'a' == 25
if ('z' - 'a' == 25)
```
```
148 Language §6.10.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
5 Each directive’s condition is checked in order. If it evaluates to false (zero), the group
that it controls is skipped: directives are processed only through the name that determines
the directive in order to keep track of the level of nested conditionals; the rest of the
directives’ preprocessing tokens are ignored, as are the other preprocessing tokens in the
group. Only the first group whose control condition evaluates to true (nonzero) is
processed. If none of the conditions evaluates to true, and there is a#elsedirective, the
group controlled by the#elseis processed; lacking a#elsedirective, all the groups
until the#endifare skipped.142)
Forward references: macro replacement (6.10.3), source file inclusion (6.10.2), largest
integer types (7.18.1.5).

### 6.10.2 Source file inclusion

```
Constraints
```
1A#includedirective shall identify a header or source file that can be processed by the
implementation.
Semantics

2 A preprocessing directive of the form

```
# include <h-char-sequence> new-line
searches a sequence of implementation-defined places for a header identified uniquely by
the specified sequence between the<and>delimiters, and causes the replacement of that
directive by the entire contents of the header. How the places are specified or the header
identified is implementation-defined.
```
3 A preprocessing directive of the form

```
# include "q-char-sequence" new-line
causes the replacement of that directive by the entire contents of the source file identified
by the specified sequence between the"delimiters. The named source file is searched
for in an implementation-defined manner. If this search is not supported, or if the search
fails, the directive is reprocessed as if it read
# include <h-char-sequence> new-line
with the identical contained sequence (including>characters, if any) from the original
directive.
```
```
142) As indicated by the syntax, a preprocessing token shall not follow a#elseor#endifdirective
before the terminating new-line character. Howev er, comments may appear anywhere in a source file,
including within a preprocessing directive.
```
```
§6.10.2 Language 149
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
4 A preprocessing directive of the form

```
# include pp-tokens new-line
(that does not match one of the two previous forms) is permitted. The preprocessing
tokens after include in the directive are processed just as in normal text. (Each
identifier currently defined as a macro name is replaced by its replacement list of
preprocessing tokens.) The directive resulting after all replacements shall match one of
the two previous forms.143) The method by which a sequence of preprocessing tokens
between a<and a>preprocessing token pair or a pair of"characters is combined into a
single header name preprocessing token is implementation-defined.
```
5 The implementation shall provide unique mappings for sequences consisting of one or
more letters or digits (as defined in 5.2.1) followed by a period (.) and a single letter.
The first character shall be a letter. The implementation may ignore the distinctions of
alphabetical case and restrict the mapping to eight significant characters before the
period.

6A#includepreprocessing directive may appear in a source file that has been read
because of a #include directive in another file, up to an implementation-defined
nesting limit (see 5.2.4.1).

7 EXAMPLE 1 The most common uses of#includepreprocessing directives are as in the following:
#include <stdio.h>
#include "myprog.h"

8 EXAMPLE 2 This illustrates macro-replaced#includedirectives:
#if VERSION == 1
#define INCFILE "vers1.h"
#elif VERSION == 2
#define INCFILE "vers2.h" // and so on
#else
#define INCFILE "versN.h"
#endif
#include INCFILE
Forward references: macro replacement (6.10.3).

```
143) Note that adjacent string literals are not concatenated into a single string literal (see the translation
phases in 5.1.1.2); thus, an expansion that results in two string literals is an invalid directive.
```
```
150 Language §6.10.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.10.3 Macro replacement

```
Constraints
```
1 Tw o replacement lists are identical if and only if the preprocessing tokens in both have
the same number, ordering, spelling, and white-space separation, where all white-space
separations are considered identical.

2 An identifier currently defined as an object-like macro shall not be redefined by another
#define preprocessing directive unless the second definition is an object-like macro
definition and the two replacement lists are identical. Likewise, an identifier currently
defined as a function-like macro shall not be redefined by another #define
preprocessing directive unless the second definition is a function-like macro definition
that has the same number and spelling of parameters, and the two replacement lists are
identical.

3 There shall be white-space between the identifier and the replacement list in the definition
of an object-like macro.

4 If the identifier-list in the macro definition does not end with an ellipsis, the number of
arguments (including those arguments consisting of no preprocessing tokens) in an
invocation of a function-like macro shall equal the number of parameters in the macro
definition. Otherwise, there shall be more arguments in the invocation than there are
parameters in the macro definition (excluding the ...). There shall exist a )
preprocessing token that terminates the invocation.

5 The identifier__VA_ARGS_ _shall occur only in the replacement-list of a function-like
macro that uses the ellipsis notation in the arguments.

6 A parameter identifier in a function-like macro shall be uniquely declared within its
scope.
Semantics

7 The identifier immediately following thedefineis called themacro name. There is one
name space for macro names. Any white-space characters preceding or following the
replacement list of preprocessing tokens are not considered part of the replacement list
for either form of macro.

8 If a#preprocessing token, followed by an identifier, occurs lexically at the point at which
a preprocessing directive could begin, the identifier is not subject to macro replacement.

9 A preprocessing directive of the form

```
# define identifier replacement-list new-line
```
```
§6.10.3 Language 151
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
defines anobject-like macrothat causes each subsequent instance of the macro name144)
to be replaced by the replacement list of preprocessing tokens that constitute the
remainder of the directive.
```
10 A preprocessing directive of the form

```
# define identifier lparen identifier-listopt ) replacement-list new-line
# define identifier lparen ... ) replacement-list new-line
# define identifier lparen identifier-list , ... ) replacement-list new-line
defines afunction-like macrowith arguments, similar syntactically to a function call. The
parameters are specified by the optional list of identifiers, whose scope extends from their
declaration in the identifier list until the new-line character that terminates the#define
preprocessing directive. Each subsequent instance of the function-like macro name
followed by a(as the next preprocessing token introduces the sequence of preprocessing
tokens that is replaced by the replacement list in the definition (an invocation of the
macro). The replaced sequence of preprocessing tokens is terminated by the matching)
preprocessing token, skipping intervening matched pairs of left and right parenthesis
preprocessing tokens. Within the sequence of preprocessing tokens making up an
invocation of a function-like macro, new-line is considered a normal white-space
character.
```
11 The sequence of preprocessing tokens bounded by the outside-most matching parentheses
forms the list of arguments for the function-like macro. The individual arguments within
the list are separated by comma preprocessing tokens, but comma preprocessing tokens
between matching inner parentheses do not separate arguments. If there are sequences of
preprocessing tokens within the list of arguments that would otherwise act as
preprocessing directives, the behavior is undefined.

12 If there is a...in the identifier-list in the macro definition, then the trailing arguments,
including any separating comma preprocessing tokens, are merged to form a single item:
thevariable arguments. The number of arguments so combined is such that, following
merger, the number of arguments is one more than the number of parameters in the macro
definition (excluding the...).

```
144) Since, by macro-replacement time, all character constants and string literals are preprocessing tokens,
not sequences possibly containing identifier-like subsequences (see 5.1.1.2, translation phases), they
are never scanned for macro names or parameters.
```
```
152 Language §6.10.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.10.3.1 Argument substitution
```
1 After the arguments for the invocation of a function-like macro have been identified,
argument substitution takes place. A parameter in the replacement list, unless preceded
by a#or##preprocessing token or followed by a##preprocessing token (see below), is
replaced by the corresponding argument after all macros contained therein have been
expanded. Before being substituted, each argument’s preprocessing tokens are
completely macro replaced as if they formed the rest of the preprocessing file; no other
preprocessing tokens are available.

2 An identifier__VA_ARGS_ _that occurs in the replacement list shall be treated as if it
were a parameter, and the variable arguments shall form the preprocessing tokens used to
replace it.
6.10.3.2 The#operator
Constraints

1 Each# preprocessing token in the replacement list for a function-like macro shall be
followed by a parameter as the next preprocessing token in the replacement list.
Semantics

2 If, in the replacement list, a parameter is immediately preceded by a #preprocessing
token, both are replaced by a single character string literal preprocessing token that
contains the spelling of the preprocessing token sequence for the corresponding
argument. Each occurrence of white space between the argument’s preprocessing tokens
becomes a single space character in the character string literal. White space before the
first preprocessing token and after the last preprocessing token composing the argument
is deleted. Otherwise, the original spelling of each preprocessing token in the argument
is retained in the character string literal, except for special handling for producing the
spelling of string literals and character constants: a\character is inserted before each"
and \ character of a character constant or string literal (including the delimiting "
characters), except that it is implementation-defined whether a \character is inserted
before the\ character beginning a universal character name. If the replacement that
results is not a valid character string literal, the behavior is undefined. The character
string literal corresponding to an empty argument is"". The order of evaluation of#and
##operators is unspecified.

```
§6.10.3.2 Language 153
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
6.10.3.3 The##operator
Constraints
```
1A##preprocessing token shall not occur at the beginning or at the end of a replacement
list for either form of macro definition.
Semantics

2 If, in the replacement list of a function-like macro, a parameter is immediately preceded
or followed by a##preprocessing token, the parameter is replaced by the corresponding
argument’s preprocessing token sequence; however, if an argument consists of no
preprocessing tokens, the parameter is replaced by aplacemarkerpreprocessing token
instead.145)

3 For both object-like and function-like macro invocations, before the replacement list is
reexamined for more macro names to replace, each instance of a##preprocessing token
in the replacement list (not from an argument) is deleted and the preceding preprocessing
token is concatenated with the following preprocessing token. Placemarker
preprocessing tokens are handled specially: concatenation of two placemarkers results in
a single placemarker preprocessing token, and concatenation of a placemarker with a
non-placemarker preprocessing token results in the non-placemarker preprocessing token.
If the result is not a valid preprocessing token, the behavior is undefined. The resulting
token is available for further macro replacement. The order of evaluation of##operators
is unspecified.

4 EXAMPLE In the following fragment:
#define hash_hash # ## #
#define mkstr(a) # a
#define in_between(a) mkstr(a)
#define join(c, d) in_between(c hash_hash d)
char p[] = join(x, y); // equivalent to
// char p[] = "x ## y";
The expansion produces, at various stages:
join(x, y)
in_between(x hash_hash y)
in_between(x ## y)
mkstr(x ## y)
"x ## y"
In other words, expandinghash_hashproduces a new token, consisting of two adjacent sharp signs, but
this new token is not the##operator.

```
145) Placemarker preprocessing tokens do not appear in the syntax because they are temporary entities that
exist only within translation phase 4.
```
```
154 Language §6.10.3.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
6.10.3.4 Rescanning and further replacement
```
1 After all parameters in the replacement list have been substituted and # and ##
processing has taken place, all placemarker preprocessing tokens are removed. Then, the
resulting preprocessing token sequence is rescanned, along with all subsequent
preprocessing tokens of the source file, for more macro names to replace.

2 If the name of the macro being replaced is found during this scan of the replacement list
(not including the rest of the source file’s preprocessing tokens), it is not replaced.
Furthermore, if any nested replacements encounter the name of the macro being replaced,
it is not replaced. These nonreplaced macro name preprocessing tokens are no longer
available for further replacement even if they are later (re)examined in contexts in which
that macro name preprocessing token would otherwise have been replaced.

3 The resulting completely macro-replaced preprocessing token sequence is not processed
as a preprocessing directive even if it resembles one, but all pragma unary operator
expressions within it are then processed as specified in 6.10.9 below.
6.10.3.5 Scope of macro definitions

1 A macro definition lasts (independent of block structure) until a corresponding#undef
directive is encountered or (if none is encountered) until the end of the preprocessing
translation unit. Macro definitions have no significance after translation phase 4.

2 A preprocessing directive of the form

```
# undef identifier new-line
causes the specified identifier no longer to be defined as a macro name. It is ignored if
the specified identifier is not currently defined as a macro name.
```
3 EXAMPLE 1 The simplest use of this facility is to define a ‘‘manifest constant’’, as in
#define TABSIZE 100
int table[TABSIZE];

4 EXAMPLE 2 The following defines a function-like macro whose value is the maximum of its arguments.
It has the advantages of working for any compatible types of the arguments and of generating in-line code
without the overhead of function calling. It has the disadvantages of evaluating one or the other of its
arguments a second time (including side effects) and generating more code than a function if invoked
several times. It also cannot have its address taken, as it has none.
#define max(a, b) ((a) > (b)? (a) : (b))
The parentheses ensure that the arguments and the resulting expression are bound properly.

```
§6.10.3.5 Language 155
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
5 EXAMPLE 3 To illustrate the rules for redefinition and reexamination, the sequence
#define x 3
#define f(a) f(x * (a))
#undef x
#define x 2
#define g f
#define z z[0]
#define h g(~
#define m(a) a(w)
#define w 0,1
#define t(a) a
#define p() int
#define q(x) x
#define r(x,y) x ## y
#define str(x) # x
f(y+1) + f(f(z)) % t(t(g)(0) + t)(1);
g(x+(3,4)-w) | h 5) & m
(f)^m(m);
p() i[q()] = { q(1), r(2,3), r(4,), r(,5), r(,) };
char c[2][6] = { str(hello), str() };
results in
f(2 * (y+1)) + f(2 * (f(2 * (z[0])))) % f(2 * (0)) + t(1);
f(2 * (2+(3,4)-0,1)) | f(2 * (~ 5)) & f(2 * (0,1))^m(0,1);
int i[] = { 1, 23, 4, 5, };
char c[2][6] = { "hello", "" };

6 EXAMPLE 4 To illustrate the rules for creating character string literals and concatenating tokens, the
sequence
#define str(s) # s
#define xstr(s) str(s)
#define debug(s, t) printf("x" # s "= %d, x" # t "= %s", \
x##s,x##t)
#define INCFILE(n) vers ## n
#define glue(a, b) a ## b
#define xglue(a, b) glue(a, b)
#define HIGHLOW "hello"
#define LOW LOW ", world"
debug(1, 2);
fputs(str(strncmp("abc\0d", "abc", '\4') // this goes away
== 0) str(: @\n), s);
#include xstr(INCFILE(2).h)
glue(HIGH, LOW);
xglue(HIGH, LOW)
results in

```
156 Language §6.10.3.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
printf("x" "1" "= %d, x" "2" "= %s", x1, x2);
fputs(
"strncmp(\"abc\\0d\", \"abc\", '\\4') == 0" ": @\n",
s);
#include "vers2.h" (after macro replacement, before file access)
"hello";
"hello" ", world"
or, after concatenation of the character string literals,
printf("x1= %d, x2= %s", x1, x2);
fputs(
"strncmp(\"abc\\0d\", \"abc\", '\\4') == 0: @\n",
s);
#include "vers2.h" (after macro replacement, before file access)
"hello";
"hello, world"
Space around the#and##tokens in the macro definition is optional.
```
7 EXAMPLE 5 To illustrate the rules for placemarker preprocessing tokens, the sequence
#define t(x,y,z) x ## y ## z
int j[] = { t(1,2,3), t(,4,5), t(6,,7), t(8,9,),
t(10,,), t(,11,), t(,,12), t(,,) };
results in
int j[] = { 123, 45, 67, 89,
10, 11, 12, };

8 EXAMPLE 6 To demonstrate the redefinition rules, the following sequence is valid.
#define OBJ_LIKE (1-1)
#define OBJ_LIKE /* white space */ (1-1) /* other */
#define FUNC_LIKE(a) ( a )
#define FUNC_LIKE( a )( /* note the white space */ \
a/*other stuff on this line
*/ )
But the following redefinitions are invalid:
#define OBJ_LIKE (0) // different token sequence
#define OBJ_LIKE (1 - 1) // different white space
#define FUNC_LIKE(b) ( a ) // different parameter usage
#define FUNC_LIKE(b) ( b ) // different parameter spelling

9 EXAMPLE 7 Finally, to show the variable argument list macro facilities:
#define debug(...) fprintf(stderr, __VA_ARGS_ _)
#define showlist(...) puts(#_ _VA_ARGS_ _)
#define report(test, ...) ((test)?puts(#test):\
printf(_ _VA_ARGS_ _))
debug("Flag");
debug("X = %d\n", x);
showlist(The first, second, and third items.);
report(x>y, "x is %d but y is %d", x, y);

```
§6.10.3.5 Language 157
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
results in
fprintf(stderr, "Flag" );
fprintf(stderr, "X = %d\n", x );
puts( "The first, second, and third items." );
((x>y)?puts("x>y"):
printf("x is %d but y is %d", x, y));
```
### 6.10.4 Line control

```
Constraints
```
1 The string literal of a#linedirective, if present, shall be a character string literal.

```
Semantics
```
2 Theline number of the current source line is one greater than the number of new-line
characters read or introduced in translation phase 1 (5.1.1.2) while processing the source
file to the current token.

3 A preprocessing directive of the form

```
# line digit-sequence new-line
causes the implementation to behave as if the following sequence of source lines begins
with a source line that has a line number as specified by the digit sequence (interpreted as
a decimal integer). The digit sequence shall not specify zero, nor a number greater than
2147483647.
```
4 A preprocessing directive of the form

```
# line digit-sequence "s-char-sequenceopt" new-line
sets the presumed line number similarly and changes the presumed name of the source
file to be the contents of the character string literal.
```
5 A preprocessing directive of the form

```
# line pp-tokens new-line
(that does not match one of the two previous forms) is permitted. The preprocessing
tokens afterlineon the directive are processed just as in normal text (each identifier
currently defined as a macro name is replaced by its replacement list of preprocessing
tokens). The directive resulting after all replacements shall match one of the two
previous forms and is then processed as appropriate.
```
```
158 Language §6.10.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.10.5 Error directive

```
Semantics
```
1 A preprocessing directive of the form

```
# error pp-tokensopt new-line
causes the implementation to produce a diagnostic message that includes the specified
sequence of preprocessing tokens.
```
### 6.10.6 Pragma directive

```
Semantics
```
1 A preprocessing directive of the form

```
# pragma pp-tokensopt new-line
where the preprocessing token STDC does not immediately follow pragma in the
directive (prior to any macro replacement)146)causes the implementation to behave in an
implementation-defined manner. The behavior might cause translation to fail or cause the
translator or the resulting program to behave in a non-conforming manner. Any such
pragmathat is not recognized by the implementation is ignored.
```
2 If the preprocessing tokenSTDCdoes immediately followpragmain the directive (prior
to any macro replacement), then no macro replacement is performed on the directive, and
the directive shall have one of the following forms147) whose meanings are described
elsewhere:
#pragma STDC FP_CONTRACT on-off-switch
#pragma STDC FENV_ACCESS on-off-switch
#pragma STDC CX_LIMITED_RANGE on-off-switch
on-off-switch: one of
ON OFF DEFAULT
Forward references: theFP_CONTRACTpragma (7.12.2), theFENV_ACCESSpragma
(7.6.1), theCX_LIMITED_RANGEpragma (7.3.4).

```
146) An implementation is not required to perform macro replacement in pragmas, but it is permitted
except for in standard pragmas (whereSTDCimmediately followspragma). If the result of macro
replacement in a non-standard pragma has the same form as a standard pragma, the behavior is still
implementation-defined; an implementation is permitted to behave as if it were the standard pragma,
but is not required to.
147) See ‘‘future language directions’’ (6.11.8).
```
```
§6.10.6 Language 159
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### 6.10.7 Null directive

```
Semantics
```
1 A preprocessing directive of the form

```
# new-line
has no effect.
```
#### 6.10.8 Predefined macro names

1 The following macro names148)shall be defined by the implementation:

```
__DATE_ _ The date of translation of the preprocessing translation unit: a character
string literal of the form "Mmm dd yyyy", where the names of the
months are the same as those generated by theasctimefunction, and the
first character ofddis a space character if the value is less than 10. If the
date of translation is not available, an implementation-defined valid date
shall be supplied.
__FILE_ _ The presumed name of the current source file (a character string literal).149)
__LINE_ _ The presumed line number (within the current source file) of the current
source line (an integer constant).149)
__STDC_ _ The integer constant 1 , intended to indicate a conforming implementation.
__STDC_HOSTED_ _The integer constant 1 if the implementation is a hosted
implementation or the integer constant 0 if it is not.
__STDC_VERSION_ _The integer constant199901L.150)
__TIME_ _ The time of translation of the preprocessing translation unit: a character
string literal of the form"hh:mm:ss"as in the time generated by the
asctime function. If the time of translation is not available, an
implementation-defined valid time shall be supplied.
```
2 The following macro names are conditionally defined by the implementation:

```
__STDC_IEC_559_ _The integer constant 1 , intended to indicate conformance to the
specifications in annex F (IEC 60559 floating-point arithmetic).
```
```
148) See ‘‘future language directions’’ (6.11.9).
149) The presumed source file name and line number can be changed by the#linedirective.
150) This macro was not specified in ISO/IEC 9899:1990 and was specified as 199409L in
ISO/IEC 9899/AMD1:1995. The intention is that this will remain an integer constant of typelong
intthat is increased with each revision of this International Standard.
```
```
160 Language §6.10.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
__STDC_IEC_559_COMPLEX_ _The integer constant 1 , intended to indicate
adherence to the specifications in informative annex G (IEC 60559
compatible complex arithmetic).
__STDC_ISO_10646_ _An integer constant of the form yyyymmL (for example,
199712L), intended to indicate that values of typewchar_t are the
coded representations of the characters defined by ISO/IEC 10646, along
with all amendments and technical corrigenda as of the specified year and
month.
```
3 The values of the predefined macros (except for__FILE_ _and__LINE_ _) remain
constant throughout the translation unit.

4 None of these macro names, nor the identifier defined, shall be the subject of a
#defineor a#undefpreprocessing directive. Any other predefined macro names
shall begin with a leading underscore followed by an uppercase letter or a second
underscore.

5 The implementation shall not predefine the macro__cplusplus, nor shall it define it
in any standard header.
Forward references: theasctimefunction (7.23.3.1), standard headers (7.1.2).

#### 6.10.9 Pragma operator

```
Semantics
```
1 A unary operator expression of the form:

```
_Pragma ( string-literal )
is processed as follows: The string literal is destringizedby deleting the L prefix, if
present, deleting the leading and trailing double-quotes, replacing each escape sequence
\"by a double-quote, and replacing each escape sequence\\by a single backslash. The
resulting sequence of characters is processed through translation phase 3 to produce
preprocessing tokens that are executed as if they were the pp-tokens in a pragma
directive. The original four preprocessing tokens in the unary operator expression are
removed.
```
2 EXAMPLE A directive of the form:
#pragma listing on "..\listing.dir"
can also be expressed as:
_Pragma ( "listing on \"..\\listing.dir\"" )
The latter form is processed in the same way whether it appears literally as shown, or results from macro
replacement, as in:

```
§6.10.9 Language 161
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

```
#define LISTING(x) PRAGMA(listing on #x)
#define PRAGMA(x) _Pragma(#x)
LISTING ( ..\listing.dir )
```
162 Language §6.10.9


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 6.11 Future language directions

#### 6.11.1 Floating types

1 Future standardization may include additional floating-point types, including those with
greater range, precision, or both thanlong double.

#### 6.11.2 Linkages of identifiers

1 Declaring an identifier with internal linkage at file scope without thestaticstorage-
class specifier is an obsolescent feature.

#### 6.11.3 External names

1 Restriction of the significance of an external name to fewer than 255 characters
(considering each universal character name or extended source character as a single
character) is an obsolescent feature that is a concession to existing implementations.

#### 6.11.4 Character escape sequences

1 Lowercase letters as escape sequences are reserved for future standardization. Other
characters may be used in extensions.

#### 6.11.5 Storage-class specifiers

1 The placement of a storage-class specifier other than at the beginning of the declaration
specifiers in a declaration is an obsolescent feature.

#### 6.11.6 Function declarators

1 The use of function declarators with empty parentheses (not prototype-format parameter
type declarators) is an obsolescent feature.

#### 6.11.7 Function definitions

1 The use of function definitions with separate parameter identifier and declaration lists
(not prototype-format parameter type and identifier declarators) is an obsolescent feature.

#### 6.11.8 Pragma directives

1 Pragmas whose first preprocessing token isSTDCare reserved for future standardization.

#### 6.11.9 Predefined macro names

1 Macro names beginning with__STDC_are reserved for future standardization.

```
§6.11.9 Language 163
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7. Library

### 7.1 Introduction

#### 7.1.1 Definitions of terms

1Astringis a contiguous sequence of characters terminated by and including the first null
character. The term multibyte string is sometimes used instead to emphasize special
processing given to multibyte characters contained in the string or to avoid confusion
with a wide string. Apointer to a stringis a pointer to its initial (lowest addressed)
character. Thelength of a stringis the number of bytes preceding the null character and
thevalue of a stringis the sequence of the values of the contained characters, in order.

2 Thedecimal-point characteris the character used by functions that convert floating-point
numbers to or from character sequences to denote the beginning of the fractional part of
such character sequences.151) It is represented in the text and examples by a period, but
may be changed by thesetlocalefunction.

3Anull wide characteris a wide character with code value zero.

4Awide stringis a contiguous sequence of wide characters terminated by and including
the first null wide character. Apointer to a wide stringis a pointer to its initial (lowest
addressed) wide character. Thelength of a wide stringis the number of wide characters
preceding the null wide character and thevalue of a wide stringis the sequence of code
values of the contained wide characters, in order.

5Ashift sequence is a contiguous sequence of bytes within a multibyte string that
(potentially) causes a change in shift state (see 5.2.1.2). A shift sequence shall not have a
corresponding wide character; it is instead taken to be an adjunct to an adjacent multibyte
character.152)
Forward references: character handling (7.4), thesetlocalefunction (7.11.1.1).

```
151) The functions that make use of the decimal-point character are the numeric conversion functions
(7.20.1, 7.24.4.1) and the formatted input/output functions (7.19.6, 7.24.2).
152) For state-dependent encodings, the values forMB_CUR_MAXandMB_LEN_MAXshall thus be large
enough to count all the bytes in any complete multibyte character plus at least one adjacent shift
sequence of maximum length. Whether these counts provide for more than one shift sequence is the
implementation’s choice.
```
```
164 Library §7.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### 7.1.2 Standard headers

1 Each library function is declared, with a type that includes a prototype, in aheader,153)
whose contents are made available by the #includepreprocessing directive. The
header declares a set of related functions, plus any necessary types and additional macros
needed to facilitate their use. Declarations of types described in this clause shall not
include type qualifiers, unless explicitly stated otherwise.

2 The standard headers are

```
<assert.h>
<complex.h>
<ctype.h>
<errno.h>
<fenv.h>
<float.h>
```
```
<inttypes.h>
<iso646.h>
<limits.h>
<locale.h>
<math.h>
<setjmp.h>
```
```
<signal.h>
<stdarg.h>
<stdbool.h>
<stddef.h>
<stdint.h>
<stdio.h>
```
```
<stdlib.h>
<string.h>
<tgmath.h>
<time.h>
<wchar.h>
<wctype.h>
```
3 If a file with the same name as one of the above < and >delimited sequences, not
provided as part of the implementation, is placed in any of the standard places that are
searched for included source files, the behavior is undefined.

4 Standard headers may be included in any order; each may be included more than once in
a giv en scope, with no effect different from being included only once, except that the
effect of including <assert.h>depends on the definition ofNDEBUG(see 7.2). If
used, a header shall be included outside of any external declaration or definition, and it
shall first be included before the first reference to any of the functions or objects it
declares, or to any of the types or macros it defines. However, if an identifier is declared
or defined in more than one header, the second and subsequent associated headers may be
included after the initial reference to the identifier. The program shall not have any
macros with names lexically identical to keywords currently defined prior to the
inclusion.

5 Any definition of an object-like macro described in this clause shall expand to code that is
fully protected by parentheses where necessary, so that it groups in an arbitrary
expression as if it were a single identifier.

6 Any declaration of a library function shall have external linkage.

7 A summary of the contents of the standard headers is given in annex B.

```
Forward references: diagnostics (7.2).
```
```
153) A header is not necessarily a source file, nor are the<and>delimited sequences in header names
necessarily valid source file names.
```
```
§7.1.2 Library 165
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
#### 7.1.3 Reserved identifiers

1 Each header declares or defines all identifiers listed in its associated subclause, and
optionally declares or defines identifiers listed in its associated future library directions
subclause and identifiers which are always reserved either for any use or for use as file
scope identifiers.
— All identifiers that begin with an underscore and either an uppercase letter or another
underscore are always reserved for any use.
— All identifiers that begin with an underscore are always reserved for use as identifiers
with file scope in both the ordinary and tag name spaces.
— Each macro name in any of the following subclauses (including the future library
directions) is reserved for use as specified if any of its associated headers is included;
unless explicitly stated otherwise (see 7.1.4).
— All identifiers with external linkage in any of the following subclauses (including the
future library directions) are always reserved for use as identifiers with external
linkage.154)
— Each identifier with file scope listed in any of the following subclauses (including the
future library directions) is reserved for use as a macro name and as an identifier with
file scope in the same name space if any of its associated headers is included.

2 No other identifiers are reserved. If the program declares or defines an identifier in a
context in which it is reserved (other than as allowed by 7.1.4), or defines a reserved
identifier as a macro name, the behavior is undefined.

3 If the program removes (with#undef) any macro definition of an identifier in the first
group listed above, the behavior is undefined.

#### 7.1.4 Use of library functions

1 Each of the following statements applies unless explicitly stated otherwise in the detailed
descriptions that follow: If an argument to a function has an invalid value (such as a value
outside the domain of the function, or a pointer outside the address space of the program,
or a null pointer, or a pointer to non-modifiable storage when the corresponding
parameter is not const-qualified) or a type (after promotion) not expected by a function
with variable number of arguments, the behavior is undefined. If a function argument is
described as being an array, the pointer actually passed to the function shall have a value
such that all address computations and accesses to objects (that would be valid if the
pointer did point to the first element of such an array) are in fact valid. Any function
declared in a header may be additionally implemented as a function-like macro defined in

```
154) The list of reserved identifiers with external linkage includes errno,math_errhandling,
setjmp, andva_end.
```
```
166 Library §7.1.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
the header, so if a library function is declared explicitly when its header is included, one
of the techniques shown below can be used to ensure the declaration is not affected by
such a macro. Any macro definition of a function can be suppressed locally by enclosing
the name of the function in parentheses, because the name is then not followed by the left
parenthesis that indicates expansion of a macro function name. For the same syntactic
reason, it is permitted to take the address of a library function even if it is also defined as
a macro.155) The use of#undefto remove any macro definition will also ensure that an
actual function is referred to. Any inv ocation of a library function that is implemented as
a macro shall expand to code that evaluates each of its arguments exactly once, fully
protected by parentheses where necessary, so it is generally safe to use arbitrary
expressions as arguments.156) Likewise, those function-like macros described in the
following subclauses may be invoked in an expression anywhere a function with a
compatible return type could be called.157) All object-like macros listed as expanding to
integer constant expressions shall additionally be suitable for use in#ifpreprocessing
directives.
```
2 Provided that a library function can be declared without reference to any type defined in a
header, it is also permissible to declare the function and use it without including its
associated header.

3 There is a sequence point immediately before a library function returns.

4 The functions in the standard library are not guaranteed to be reentrant and may modify
objects with static storage duration.158)

```
155) This means that an implementation shall provide an actual function for each library function, even if it
also provides a macro for that function.
156) Such macros might not contain the sequence points that the corresponding function calls do.
157) Because external identifiers and some macro names beginning with an underscore are reserved,
implementations may provide special semantics for such names. For example, the identifier
_BUILTIN_abscould be used to indicate generation of in-line code for theabsfunction. Thus, the
appropriate header could specify
#define abs(x) _BUILTIN_abs(x)
for a compiler whose code generator will accept it.
In this manner, a user desiring to guarantee that a given library function such asabswill be a genuine
function may write
#undef abs
whether the implementation’s header provides a macro implementation of abs or a built-in
implementation. The prototype for the function, which precedes and is hidden by any macro
definition, is thereby revealed also.
158) Thus, a signal handler cannot, in general, call standard library functions.
```
```
§7.1.4 Library 167
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
5 EXAMPLE The functionatoimay be used in any of sev eral ways:
— by use of its associated header (possibly generating a macro expansion)
#include <stdlib.h>
const char *str;
/* ... */
i = atoi(str);
— by use of its associated header (assuredly generating a true function reference)
#include <stdlib.h>
#undef atoi
const char *str;
/* ... */
i = atoi(str);
or
#include <stdlib.h>
const char *str;
/* ... */
i = (atoi)(str);
— by explicit declaration
extern int atoi(const char *);
const char *str;
/* ... */
i = atoi(str);

```
168 Library §7.1.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.2 Diagnostics<assert.h>

1 The header<assert.h>defines theassertmacro and refers to another macro,

```
NDEBUG
which isnotdefined by<assert.h>.IfNDEBUGis defined as a macro name at the
point in the source file where<assert.h>is included, theassertmacro is defined
simply as
#define assert(ignore) ((void)0)
Theassertmacro is redefined according to the current state ofNDEBUGeach time that
<assert.h>is included.
```
2 Theassertmacro shall be implemented as a macro, not as an actual function. If the
macro definition is suppressed in order to access an actual function, the behavior is
undefined.

#### 7.2.1 Program diagnostics

```
7.2.1.1 Theassertmacro
Synopsis
```
1 #include <assert.h>
void assert(scalar expression);
Description

2 Theassertmacro puts diagnostic tests into programs; it expands to a void expression.
When it is executed, ifexpression(which shall have a scalar type) is false (that is,
compares equal to 0), theassertmacro writes information about the particular call that
failed (including the text of the argument, the name of the source file, the source line
number, and the name of the enclosing function — the latter are respectively the values of
the preprocessing macros __FILE_ _ and __LINE_ _ and of the identifier
__func_ _) on the standard error stream in an implementation-defined format.159) It
then calls theabortfunction.
Returns

3 Theassertmacro returns no value.

```
Forward references: theabortfunction (7.20.4.1).
```
```
159) The message written might be of the form:
Assertion failed: expression, function abc, file xyz, line nnn.
```
```
§7.2.1.1 Library 169
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.3 Complex arithmetic<complex.h>

#### 7.3.1 Introduction

1 The header<complex.h>defines macros and declares functions that support complex
arithmetic.160) Each synopsis specifies a family of functions consisting of a principal
function with one or moredouble complexparameters and adouble complexor
doublereturn value; and other functions with the same name but withfandlsuffixes
which are corresponding functions with floatand long doubleparameters and
return values.

2 The macro

```
complex
expands to_Complex; the macro
_Complex_I
expands to a constant expression of typeconst float _Complex, with the value of
the imaginary unit.161)
```
3 The macros

```
imaginary
and
_Imaginary_I
are defined if and only if the implementation supports imaginary types;162) if defined,
they expand to _Imaginary and a constant expression of type const float
_Imaginarywith the value of the imaginary unit.
```
4 The macro

```
I
expands to either _Imaginary_I or _Complex_I.If_Imaginary_I is not
defined,Ishall expand to_Complex_I.
```
5 Notwithstanding the provisions of 7.1.3, a program may undefine and perhaps then
redefine the macroscomplex,imaginary, andI.
Forward references: IEC 60559-compatible complex arithmetic (annex G).

```
160) See ‘‘future library directions’’ (7.26.1).
161)The imaginary unit is a numberisuch thati^2 =− 1.
162) A specification for imaginary types is in informative annex G.
```
```
170 Library §7.3.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### 7.3.2 Conventions

1 Values are interpreted as radians, not degrees. An implementation may seterrnobut is
not required to.

#### 7.3.3 Branch cuts

1 Some of the functions below hav e branch cuts, across which the function is
discontinuous. For implementations with a signed zero (including all IEC 60559
implementations) that follow the specifications of annex G, the sign of zero distinguishes
one side of a cut from another so the function is continuous (except for format
limitations) as the cut is approached from either side. For example, for the square root
function, which has a branch cut along the negative real axis, the top of the cut, with
imaginary part +0, maps to the positive imaginary axis, and the bottom of the cut, with
imaginary part −0, maps to the negative imaginary axis.

2 Implementations that do not support a signed zero (see annex F) cannot distinguish the
sides of branch cuts. These implementations shall map a cut so the function is continuous
as the cut is approached coming around the finite endpoint of the cut in a counter
clockwise direction. (Branch cuts for the functions specified here have just one finite
endpoint.) For example, for the square root function, coming counter clockwise around
the finite endpoint of the cut along the negative real axis approaches the cut from above,
so the cut maps to the positive imaginary axis.

#### 7.3.4 TheCX_LIMITED_RANGEpragma

```
Synopsis
```
1 #include <complex.h>
#pragma STDC CX_LIMITED_RANGE on-off-switch
Description

2 The usual mathematical formulas for complex multiply, divide, and absolute value are
problematic because of their treatment of infinities and because of undue overflow and
underflow. The CX_LIMITED_RANGE pragma can be used to inform the
implementation that (where the state is ‘‘on’’) the usual mathematical formulas are
acceptable.163) The pragma can occur either outside external declarations or preceding all
explicit declarations and statements inside a compound statement. When outside external

```
163) The purpose of the pragma is to allow the implementation to use the formulas:
(x+iy)×(u+iv)=(xu−yv)+i(yu+xv)
(x+iy)/(u+iv)=[(xu+yv)+i(yu−xv)]/(u^2 +v^2 )
|x+iy|= √x^2 +y^2
where the programmer can determine they are safe.
```
```
§7.3.4 Library 171
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
declarations, the pragma takes effect from its occurrence until another
CX_LIMITED_RANGEpragma is encountered, or until the end of the translation unit.
When inside a compound statement, the pragma takes effect from its occurrence until
another CX_LIMITED_RANGE pragma is encountered (including within a nested
compound statement), or until the end of the compound statement; at the end of a
compound statement the state for the pragma is restored to its condition just before the
compound statement. If this pragma is used in any other context, the behavior is
undefined. The default state for the pragma is ‘‘off’’.
```
#### 7.3.5 Trigonometric functions

```
7.3.5.1 Thecacosfunctions
Synopsis
```
1 #include <complex.h>
double complex cacos(double complex z);
float complex cacosf(float complex z);
long double complex cacosl(long double complex z);
Description

2 Thecacosfunctions compute the complex arc cosine ofz, with branch cuts outside the
interval [−1,+1] along the real axis.
Returns

3 The cacos functions return the complex arc cosine value, in the range of a strip
mathematically unbounded along the imaginary axis and in the interval [0,π] along the
real axis.
7.3.5.2 Thecasinfunctions
Synopsis

1 #include <complex.h>
double complex casin(double complex z);
float complex casinf(float complex z);
long double complex casinl(long double complex z);
Description

2 Thecasinfunctions compute the complex arc sine ofz, with branch cuts outside the
interval [−1,+1] along the real axis.
Returns

3 The casin functions return the complex arc sine value, in the range of a strip
mathematically unbounded along the imaginary axis and in the interval [−π/2,+π/2]
along the real axis.

```
172 Library §7.3.5.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.3.5.3 Thecatanfunctions
Synopsis
```
1 #include <complex.h>
double complex catan(double complex z);
float complex catanf(float complex z);
long double complex catanl(long double complex z);
Description

2 Thecatanfunctions compute the complex arc tangent ofz, with branch cuts outside the
interval [−i,+i] along the imaginary axis.
Returns

3 The catan functions return the complex arc tangent value, in the range of a strip
mathematically unbounded along the imaginary axis and in the interval [−π/2,+π/2]
along the real axis.
7.3.5.4 Theccosfunctions
Synopsis

1 #include <complex.h>
double complex ccos(double complex z);
float complex ccosf(float complex z);
long double complex ccosl(long double complex z);
Description

2 Theccosfunctions compute the complex cosine ofz.

```
Returns
```
3 Theccosfunctions return the complex cosine value.

```
7.3.5.5 Thecsinfunctions
Synopsis
```
1 #include <complex.h>
double complex csin(double complex z);
float complex csinf(float complex z);
long double complex csinl(long double complex z);
Description

2 Thecsinfunctions compute the complex sine ofz.

```
Returns
```
3 Thecsinfunctions return the complex sine value.

```
§7.3.5.5 Library 173
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.3.5.6 Thectanfunctions
Synopsis
```
1 #include <complex.h>
double complex ctan(double complex z);
float complex ctanf(float complex z);
long double complex ctanl(long double complex z);
Description

2 Thectanfunctions compute the complex tangent ofz.

```
Returns
```
3 Thectanfunctions return the complex tangent value.

#### 7.3.6 Hyperbolic functions

```
7.3.6.1 Thecacoshfunctions
Synopsis
```
1 #include <complex.h>
double complex cacosh(double complex z);
float complex cacoshf(float complex z);
long double complex cacoshl(long double complex z);
Description

2 Thecacoshfunctions compute the complex arc hyperbolic cosine ofz, with a branch
cut at values less than 1 along the real axis.
Returns

3 Thecacoshfunctions return the complex arc hyperbolic cosine value, in the range of a
half-strip of non-negative values along the real axis and in the interval [−iπ,+iπ] along
the imaginary axis.
7.3.6.2 Thecasinhfunctions
Synopsis

1 #include <complex.h>
double complex casinh(double complex z);
float complex casinhf(float complex z);
long double complex casinhl(long double complex z);
Description

2 Thecasinhfunctions compute the complex arc hyperbolic sine ofz, with branch cuts
outside the interval [−i,+i] along the imaginary axis.

```
174 Library §7.3.6.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Thecasinhfunctions return the complex arc hyperbolic sine value, in the range of a
strip mathematically unbounded along the real axis and in the interval [−iπ/2,+iπ/2]
along the imaginary axis.
7.3.6.3 Thecatanhfunctions
Synopsis

1 #include <complex.h>
double complex catanh(double complex z);
float complex catanhf(float complex z);
long double complex catanhl(long double complex z);
Description

2 Thecatanhfunctions compute the complex arc hyperbolic tangent ofz, with branch
cuts outside the interval [−1,+1] along the real axis.
Returns

3 Thecatanhfunctions return the complex arc hyperbolic tangent value, in the range of a
strip mathematically unbounded along the real axis and in the interval [−iπ/2,+iπ/2]
along the imaginary axis.
7.3.6.4 Theccoshfunctions
Synopsis

1 #include <complex.h>
double complex ccosh(double complex z);
float complex ccoshf(float complex z);
long double complex ccoshl(long double complex z);
Description

2 Theccoshfunctions compute the complex hyperbolic cosine ofz.

```
Returns
```
3 Theccoshfunctions return the complex hyperbolic cosine value.

```
7.3.6.5 Thecsinhfunctions
Synopsis
```
1 #include <complex.h>
double complex csinh(double complex z);
float complex csinhf(float complex z);
long double complex csinhl(long double complex z);

```
§7.3.6.5 Library 175
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thecsinhfunctions compute the complex hyperbolic sine ofz.

```
Returns
```
3 Thecsinhfunctions return the complex hyperbolic sine value.

```
7.3.6.6 Thectanhfunctions
Synopsis
```
1 #include <complex.h>
double complex ctanh(double complex z);
float complex ctanhf(float complex z);
long double complex ctanhl(long double complex z);
Description

2 Thectanhfunctions compute the complex hyperbolic tangent ofz.

```
Returns
```
3 Thectanhfunctions return the complex hyperbolic tangent value.

#### 7.3.7 Exponential and logarithmic functions

```
7.3.7.1 Thecexpfunctions
Synopsis
```
1 #include <complex.h>
double complex cexp(double complex z);
float complex cexpf(float complex z);
long double complex cexpl(long double complex z);
Description

2 Thecexpfunctions compute the complex base-eexponential ofz.

```
Returns
```
3 Thecexpfunctions return the complex base-eexponential value.

```
7.3.7.2 Theclogfunctions
Synopsis
```
1 #include <complex.h>
double complex clog(double complex z);
float complex clogf(float complex z);
long double complex clogl(long double complex z);

```
176 Library §7.3.7.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Theclogfunctions compute the complex natural (base-e) logarithm ofz, with a branch
cut along the negative real axis.
Returns

3 Theclogfunctions return the complex natural logarithm value, in the range of a strip
mathematically unbounded along the real axis and in the interval [−iπ,+iπ] along the
imaginary axis.

#### 7.3.8 Power and absolute-value functions

```
7.3.8.1 Thecabsfunctions
Synopsis
```
1 #include <complex.h>
double cabs(double complex z);
float cabsf(float complex z);
long double cabsl(long double complex z);
Description

2 Thecabsfunctions compute the complex absolute value (also called norm, modulus, or
magnitude) ofz.
Returns

3 Thecabsfunctions return the complex absolute value.

```
7.3.8.2 Thecpowfunctions
Synopsis
```
1 #include <complex.h>
double complex cpow(double complex x, double complex y);
float complex cpowf(float complex x, float complex y);
long double complex cpowl(long double complex x,
long double complex y);
Description

2 Thecpowfunctions compute the complex power functionxy, with a branch cut for the
first parameter along the negative real axis.
Returns

3 Thecpowfunctions return the complex power function value.

```
§7.3.8.2 Library 177
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.3.8.3 Thecsqrtfunctions
Synopsis
```
1 #include <complex.h>
double complex csqrt(double complex z);
float complex csqrtf(float complex z);
long double complex csqrtl(long double complex z);
Description

2 Thecsqrtfunctions compute the complex square root ofz, with a branch cut along the
negative real axis.
Returns

3 Thecsqrtfunctions return the complex square root value, in the range of the right half-
plane (including the imaginary axis).

#### 7.3.9 Manipulation functions

```
7.3.9.1 Thecargfunctions
Synopsis
```
1 #include <complex.h>
double carg(double complex z);
float cargf(float complex z);
long double cargl(long double complex z);
Description

2 Thecargfunctions compute the argument (also called phase angle) ofz, with a branch
cut along the negative real axis.
Returns

3 Thecargfunctions return the value of the argument in the interval [−π,+π].

```
7.3.9.2 Thecimagfunctions
Synopsis
```
1 #include <complex.h>
double cimag(double complex z);
float cimagf(float complex z);
long double cimagl(long double complex z);

```
178 Library §7.3.9.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Thecimagfunctions compute the imaginary part ofz.164)

```
Returns
```
3 Thecimagfunctions return the imaginary part value (as a real).

```
7.3.9.3 Theconjfunctions
Synopsis
```
1 #include <complex.h>
double complex conj(double complex z);
float complex conjf(float complex z);
long double complex conjl(long double complex z);
Description

2 Theconjfunctions compute the complex conjugate ofz, by rev ersing the sign of its
imaginary part.
Returns

3 Theconjfunctions return the complex conjugate value.

```
7.3.9.4 Thecprojfunctions
Synopsis
```
1 #include <complex.h>
double complex cproj(double complex z);
float complex cprojf(float complex z);
long double complex cprojl(long double complex z);
Description

2 Thecprojfunctions compute a projection ofzonto the Riemann sphere:zprojects to
zexcept that all complex infinities (even those with one infinite part and one NaN part)
project to positive infinity on the real axis. Ifzhas an infinite part, thencproj(z)is
equivalent to
INFINITY + I * copysign(0.0, cimag(z))
Returns

3 Thecprojfunctions return the value of the projection onto the Riemann sphere.

```
164) For a variablezof complex type,z == creal(z) + cimag(z)*I.
```
```
§7.3.9.4 Library 179
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.3.9.5 Thecrealfunctions
Synopsis
```
1 #include <complex.h>
double creal(double complex z);
float crealf(float complex z);
long double creall(long double complex z);
Description

2 Thecrealfunctions compute the real part ofz.165)

```
Returns
```
3 Thecrealfunctions return the real part value.

```
165) For a variablezof complex type,z == creal(z) + cimag(z)*I.
```
```
180 Library §7.3.9.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.4 Character handling<ctype.h>

1 The header<ctype.h>declares several functions useful for classifying and mapping
characters.166) In all cases the argument is an int, the value of which shall be
representable as anunsigned charor shall equal the value of the macroEOF.Ifthe
argument has any other value, the behavior is undefined.

2 The behavior of these functions is affected by the current locale. Those functions that
have locale-specific aspects only when not in the"C"locale are noted below.

3 The termprinting characterrefers to a member of a locale-specific set of characters, each
of which occupies one printing position on a display device; the termcontrol character
refers to a member of a locale-specific set of characters that are not printing
characters.167) All letters and digits are printing characters.
Forward references: EOF(7.19.1), localization (7.11).

#### 7.4.1 Character classification functions

1 The functions in this subclause return nonzero (true) if and only if the value of the
argumentcconforms to that in the description of the function.
7.4.1.1 Theisalnumfunction
Synopsis

1 #include <ctype.h>
int isalnum(int c);
Description

2 Theisalnumfunction tests for any character for whichisalphaorisdigitis true.

```
7.4.1.2 Theisalphafunction
Synopsis
```
1 #include <ctype.h>
int isalpha(int c);
Description

2 Theisalphafunction tests for any character for whichisupperorisloweris true,
or any character that is one of a locale-specific set of alphabetic characters for which

```
166) See ‘‘future library directions’’ (7.26.2).
167) In an implementation that uses the seven-bit US ASCII character set, the printing characters are those
whose values lie from 0x20 (space) through 0x7E (tilde); the control characters are those whose
values lie from 0 (NUL) through 0x1F (US), and the character 0x7F (DEL).
```
```
§7.4.1.2 Library 181
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
none ofiscntrl,isdigit,ispunct,orisspaceis true.168) In the"C"locale,
isalphareturns true only for the characters for whichisupperorisloweris true.
7.4.1.3 Theisblankfunction
Synopsis
```
1 #include <ctype.h>
int isblank(int c);
Description

2 Theisblankfunction tests for any character that is a standard blank character or is one
of a locale-specific set of characters for which isspace is true and that is used to
separate words within a line of text. The standard blank characters are the following:
space (''), and horizontal tab ('\t'). In the"C"locale,isblankreturns true only
for the standard blank characters.
7.4.1.4 Theiscntrlfunction
Synopsis

1 #include <ctype.h>
int iscntrl(int c);
Description

2 Theiscntrlfunction tests for any control character.

```
7.4.1.5 Theisdigitfunction
Synopsis
```
1 #include <ctype.h>
int isdigit(int c);
Description

2 Theisdigitfunction tests for any decimal-digit character (as defined in 5.2.1).

```
7.4.1.6 Theisgraphfunction
Synopsis
```
1 #include <ctype.h>
int isgraph(int c);

```
168) The functionsislowerandisuppertest true or false separately for each of these additional
characters; all four combinations are possible.
```
```
182 Library §7.4.1.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Theisgraphfunction tests for any printing character except space ('').

```
7.4.1.7 Theislowerfunction
Synopsis
```
1 #include <ctype.h>
int islower(int c);
Description

2 Theislowerfunction tests for any character that is a lowercase letter or is one of a
locale-specific set of characters for which none ofiscntrl,isdigit,ispunct,or
isspace is true. In the "C"locale,islower returns true only for the lowercase
letters (as defined in 5.2.1).
7.4.1.8 Theisprintfunction
Synopsis

1 #include <ctype.h>
int isprint(int c);
Description

2 Theisprintfunction tests for any printing character including space ('').

```
7.4.1.9 Theispunctfunction
Synopsis
```
1 #include <ctype.h>
int ispunct(int c);
Description

2 Theispunctfunction tests for any printing character that is one of a locale-specific set
of punctuation characters for which neitherisspacenorisalnumis true. In the"C"
locale,ispunctreturns true for every printing character for which neitherisspace
norisalnumis true.
7.4.1.10 Theisspacefunction
Synopsis

1 #include <ctype.h>
int isspace(int c);
Description

2 Theisspacefunction tests for any character that is a standard white-space character or
is one of a locale-specific set of characters for whichisalnumis false. The standard

```
§7.4.1.10 Library 183
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
white-space characters are the following: space (''), form feed ('\f'), new-line
('\n'), carriage return ('\r'), horizontal tab ('\t'), and vertical tab ('\v'). In the
"C"locale,isspacereturns true only for the standard white-space characters.
7.4.1.11 Theisupperfunction
Synopsis
```
1 #include <ctype.h>
int isupper(int c);
Description

2 Theisupperfunction tests for any character that is an uppercase letter or is one of a
locale-specific set of characters for which none ofiscntrl,isdigit,ispunct,or
isspace is true. In the"C"locale,isupper returns true only for the uppercase
letters (as defined in 5.2.1).
7.4.1.12 Theisxdigitfunction
Synopsis

1 #include <ctype.h>
int isxdigit(int c);
Description

2 Theisxdigitfunction tests for any hexadecimal-digit character (as defined in 6.4.4.2).

#### 7.4.2 Character case mapping functions

```
7.4.2.1 Thetolowerfunction
Synopsis
```
1 #include <ctype.h>
int tolower(int c);
Description

2 Thetolowerfunction converts an uppercase letter to a corresponding lowercase letter.

```
Returns
```
3 If the argument is a character for whichisupperis true and there are one or more
corresponding characters, as specified by the current locale, for whichisloweris true,
thetolowerfunction returns one of the corresponding characters (always the same one
for any giv en locale); otherwise, the argument is returned unchanged.

```
184 Library §7.4.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.4.2.2 Thetoupperfunction
Synopsis
```
1 #include <ctype.h>
int toupper(int c);
Description

2 Thetoupperfunction converts a lowercase letter to a corresponding uppercase letter.

```
Returns
```
3 If the argument is a character for whichisloweris true and there are one or more
corresponding characters, as specified by the current locale, for whichisupperis true,
thetoupperfunction returns one of the corresponding characters (always the same one
for any giv en locale); otherwise, the argument is returned unchanged.

```
§7.4.2.2 Library 185
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.5 Errors<errno.h>

1 The header<errno.h>defines several macros, all relating to the reporting of error
conditions.

2 The macros are

```
EDOM
EILSEQ
ERANGE
which expand to integer constant expressions with typeint, distinct positive values, and
which are suitable for use in#ifpreprocessing directives; and
errno
which expands to a modifiable lvalue169)that has typeint, the value of which is set to a
positive error number by several library functions. It is unspecified whethererrnois a
macro or an identifier declared with external linkage. If a macro definition is suppressed
in order to access an actual object, or a program defines an identifier with the name
errno, the behavior is undefined.
```
3 The value oferrnois zero at program startup, but is never set to zero by any library
function.170) The value of errnomay be set to nonzero by a library function call
whether or not there is an error, provided the use oferrnois not documented in the
description of the function in this International Standard.

4 Additional macro definitions, beginning with E and a digit or E and an uppercase
letter,171)may also be specified by the implementation.

```
169) The macroerrnoneed not be the identifier of an object. It might expand to a modifiable lvalue
resulting from a function call (for example,*errno()).
170) Thus, a program that useserrnofor error checking should set it to zero before a library function call,
then inspect it before a subsequent library function call. Of course, a library function can save the
value oferrnoon entry and then set it to zero, as long as the original value is restored iferrno’s
value is still zero just before the return.
171) See ‘‘future library directions’’ (7.26.3).
```
```
186 Library §7.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.6 Floating-point environment<fenv.h>

1 The header<fenv.h>declares two types and several macros and functions to provide
access to the floating-point environment. The floating-point environmentrefers
collectively to any floating-point status flags and control modes supported by the
implementation.172) Afloating-point status flagis a system variable whose value is set
(but never cleared) when afloating-point exceptionis raised, which occurs as a side effect
of exceptional floating-point arithmetic to provide auxiliary information. Afloating-point
control mode is a system variable whose value may be set by the user to affect the
subsequent behavior of floating-point arithmetic.

2 Certain programming conventions support the intended model of use for the floating-
point environment:173)
— a function call does not alter its caller’s floating-point control modes, clear its caller’s
floating-point status flags, nor depend on the state of its caller’s floating-point status
flags unless the function is so documented;
— a function call is assumed to require default floating-point control modes, unless its
documentation promises otherwise;
— a function call is assumed to have the potential for raising floating-point exceptions,
unless its documentation promises otherwise.

3 The type

```
fenv_t
represents the entire floating-point environment.
```
4 The type

```
fexcept_t
represents the floating-point status flags collectively, including any status the
implementation associates with the flags.
```
```
172) This header is designed to support the floating-point exception status flags and directed-rounding
control modes required by IEC 60559, and other similar floating-point state information. Also it is
designed to facilitate code portability among all systems.
173) With these conventions, a programmer can safely assume default floating-point control modes (or be
unaware of them). The responsibilities associated with accessing the floating-point environment fall
on the programmer or program that does so explicitly.
```
```
§7.6 Library 187
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
5 Each of the macros

```
FE_DIVBYZERO
FE_INEXACT
FE_INVALID
FE_OVERFLOW
FE_UNDERFLOW
is defined if and only if the implementation supports the floating-point exception by
means of the functions in 7.6.2. Additional implementation-defined floating-point
exceptions, with macro definitions beginning withFE_and an uppercase letter, may also
be specified by the implementation. The defined macros expand to integer constant
expressions with values such that bitwiseORs of all combinations of the macros result in
distinct values.
```
6 The macro

```
FE_ALL_EXCEPT
is simply the bitwise OR of all floating-point exception macros defined by the
implementation.
```
7 Each of the macros

```
FE_DOWNWARD
FE_TONEAREST
FE_TOWARDZERO
FE_UPWARD
is defined if and only if the implementation supports getting and setting the represented
rounding direction by means of the fegetround and fesetround functions.
Additional implementation-defined rounding directions, with macro definitions beginning
with FE_and an uppercase letter, may also be specified by the implementation. The
defined macros expand to integer constant expressions whose values are distinct
nonnegative values.174)
```
8 The macro

```
FE_DFL_ENV
represents the default floating-point environment — the one installed at program startup
— and has type ‘‘pointer to const-qualifiedfenv_t’’. It can be used as an argument to
<fenv.h>functions that manage the floating-point environment.
```
```
174) Even though the rounding direction macros may expand to constants corresponding to the values of
FLT_ROUNDS, they are not required to do so.
```
```
188 Library §7.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
9 Additional implementation-defined environments, with macro definitions beginning with
FE_and an uppercase letter, and having type ‘‘pointer to const-qualifiedfenv_t’’, may
also be specified by the implementation.

#### 7.6.1 TheFENV_ACCESSpragma

```
Synopsis
```
1 #include <fenv.h>
#pragma STDC FENV_ACCESS on-off-switch
Description

2 TheFENV_ACCESS pragma provides a means to inform the implementation when a
program might access the floating-point environment to test floating-point status flags or
run under non-default floating-point control modes.175) The pragma shall occur either
outside external declarations or preceding all explicit declarations and statements inside a
compound statement. When outside external declarations, the pragma takes effect from
its occurrence until anotherFENV_ACCESSpragma is encountered, or until the end of
the translation unit. When inside a compound statement, the pragma takes effect from its
occurrence until another FENV_ACCESS pragma is encountered (including within a
nested compound statement), or until the end of the compound statement; at the end of a
compound statement the state for the pragma is restored to its condition just before the
compound statement. If this pragma is used in any other context, the behavior is
undefined. If part of a program tests floating-point status flags, sets floating-point control
modes, or runs under non-default mode settings, but was translated with the state for the
FENV_ACCESS pragma ‘‘off’’, the behavior is undefined. The default state (‘‘on’’ or
‘‘off’’) for the pragma is implementation-defined. (When execution passes from a part of
the program translated with FENV_ACCESS ‘‘off’’ to a part translated with
FENV_ACCESS‘‘on’’, the state of the floating-point status flags is unspecified and the
floating-point control modes have their default settings.)

```
175) The purpose of theFENV_ACCESSpragma is to allow certain optimizations that could subvert flag
tests and mode changes (e.g., global common subexpression elimination, code motion, and constant
folding). In general, if the state ofFENV_ACCESSis ‘‘off’’, the translator can assume that default
modes are in effect and the flags are not tested.
```
```
§7.6.1 Library 189
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 EXAMPLE
#include <fenv.h>
void f(double x)
{
#pragma STDC FENV_ACCESS ON
void g(double);
void h(double);
/* ... */
g(x + 1);
h(x + 1);
/* ... */
}

4 If the functiongmight depend on status flags set as a side effect of the firstx+1, or if the second
x+1might depend on control modes set as a side effect of the call to functiong, then the program shall
contain an appropriately placed invocation of#pragma STDC FENV_ACCESS ON.176)

#### 7.6.2 Floating-point exceptions

1 The following functions provide access to the floating-point status flags.177) Theint
input argument for the functions represents a subset of floating-point exceptions, and can
be zero or the bitwiseORof one or more floating-point exception macros, for example
FE_OVERFLOW | FE_INEXACT. For other argument values the behavior of these
functions is undefined.
7.6.2.1 Thefeclearexceptfunction
Synopsis

1 #include <fenv.h>
void feclearexcept(int excepts);
Description

2 The feclearexcept function clears the supported floating-point exceptions
represented by its argument.

```
176) The side effects impose a temporal ordering that requires two evaluations ofx+1. On the other
hand, without the#pragma STDC FENV_ACCESS ONpragma, and assuming the default state is
‘‘off’’, just one evaluation ofx+1would suffice.
177) The functions fetestexcept, feraiseexcept, and feclearexcept support the basic
abstraction of flags that are either set or clear. An implementation may endow floating-point status
flags with more information — for example, the address of the code which first raised the floating-
point exception; the functionsfegetexceptflagandfesetexceptflagdeal with the full
content of flags.
```
```
190 Library §7.6.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.6.2.2 Thefegetexceptflagfunction
Synopsis
```
1 #include <fenv.h>
void fegetexceptflag(fexcept_t *flagp,
int excepts);
Description

2 Thefegetexceptflagfunction stores an implementation-defined representation of
the states of the floating-point status flags indicated by the argumentexceptsin the
object pointed to by the argumentflagp.
7.6.2.3 Theferaiseexceptfunction
Synopsis

1 #include <fenv.h>
void feraiseexcept(int excepts);
Description

2 The feraiseexcept function raises the supported floating-point exceptions
represented by its argument.178) The order in which these floating-point exceptions are
raised is unspecified, except as stated in F.7.6. Whether theferaiseexceptfunction
additionally raises the ‘‘inexact’’ floating-point exception whenever it raises the
‘‘overflow’’ or ‘‘underflow’’ floating-point exception is implementation-defined.
7.6.2.4 Thefesetexceptflagfunction
Synopsis

1 #include <fenv.h>
void fesetexceptflag(const fexcept_t *flagp,
int excepts);
Description

2 Thefesetexceptflagfunction sets the floating-point status flags indicated by the
argumentexceptsto the states stored in the object pointed to byflagp. The value of
*flagpshall have been set by a previous call tofegetexceptflagwhose second
argument represented at least those floating-point exceptions represented by the argument
excepts. This function does not raise floating-point exceptions, but only sets the state
of the flags.

```
178) The effect is intended to be similar to that of floating-point exceptions raised by arithmetic operations.
Hence, enabled traps for floating-point exceptions raised by this function are taken. The specification
in F.7.6 is in the same spirit.
```
```
§7.6.2.4 Library 191
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.6.2.5 Thefetestexceptfunction
Synopsis
```
1 #include <fenv.h>
int fetestexcept(int excepts);
Description

2 Thefetestexceptfunction determines which of a specified subset of the floating-
point exception flags are currently set. Theexceptsargument specifies the floating-
point status flags to be queried.179)
Returns

3 Thefetestexceptfunction returns the value of the bitwiseORof the floating-point
exception macros corresponding to the currently set floating-point exceptions included in
excepts.

4 EXAMPLE Callfif ‘‘invalid’’ is set, thengif ‘‘overflow’’ is set:
#include <fenv.h>
/* ... */
{
#pragma STDC FENV_ACCESS ON
int set_excepts;
feclearexcept(FE_INVALID | FE_OVERFLOW);
// maybe raise exceptions
set_excepts = fetestexcept(FE_INVALID | FE_OVERFLOW);
if (set_excepts & FE_INVALID) f();
if (set_excepts & FE_OVERFLOW) g();
/* ... */
}

#### 7.6.3 Rounding

1 Thefegetroundandfesetroundfunctions provide control of rounding direction
modes.
7.6.3.1 Thefegetroundfunction
Synopsis

1 #include <fenv.h>
int fegetround(void);
Description

2 Thefegetroundfunction gets the current rounding direction.

```
179) This mechanism allows testing several floating-point exceptions with just one function call.
```
```
192 Library §7.6.3.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 The fegetround function returns the value of the rounding direction macro
representing the current rounding direction or a negative value if there is no such
rounding direction macro or the current rounding direction is not determinable.
7.6.3.2 Thefesetroundfunction
Synopsis

1 #include <fenv.h>
int fesetround(int round);
Description

2 The fesetround function establishes the rounding direction represented by its
argumentround. If the argument is not equal to the value of a rounding direction macro,
the rounding direction is not changed.
Returns

3 Thefesetroundfunction returns a zero value if and only if the argument is equal to a
rounding direction macro (that is, if and only if the requested rounding direction was
established).

4 EXAMPLE Save, set, and restore the rounding direction. Report an error and abort if setting the
rounding direction fails.
#include <fenv.h>
#include <assert.h>
void f(int round_dir)
{
#pragma STDC FENV_ACCESS ON
int save_round;
int setround_ok;
save_round = fegetround();
setround_ok = fesetround(round_dir);
assert(setround_ok == 0);
/* ... */
fesetround(save_round);
/* ... */
}

```
§7.6.3.2 Library 193
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
#### 7.6.4 Environment

1 The functions in this section manage the floating-point environment — status flags and
control modes — as one entity.
7.6.4.1 Thefegetenvfunction
Synopsis

1 #include <fenv.h>
void fegetenv(fenv_t *envp);
Description

2 The fegetenv function stores the current floating-point environment in the object
pointed to byenvp.
7.6.4.2 Thefeholdexceptfunction
Synopsis

1 #include <fenv.h>
int feholdexcept(fenv_t *envp);
Description

2 Thefeholdexceptfunction saves the current floating-point environment in the object
pointed to byenvp, clears the floating-point status flags, and then installs anon-stop
(continue on floating-point exceptions) mode, if available, for all floating-point
exceptions.180)
Returns

3 The feholdexcept function returns zero if and only if non-stop floating-point
exception handling was successfully installed.
7.6.4.3 Thefesetenvfunction
Synopsis

1 #include <fenv.h>
void fesetenv(const fenv_t *envp);
Description

2 Thefesetenvfunction establishes the floating-point environment represented by the
object pointed to byenvp. The argumentenvpshall point to an object set by a call to

```
180) IEC 60559 systems have a default non-stop mode, and typically at least one other mode for trap
handling or aborting; if the system provides only the non-stop mode then installing it is trivial. For
such systems, thefeholdexceptfunction can be used in conjunction with thefeupdateenv
function to write routines that hide spurious floating-point exceptions from their callers.
```
```
194 Library §7.6.4.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
fegetenvorfeholdexcept, or equal a floating-point environment macro. Note that
fesetenvmerely installs the state of the floating-point status flags represented through
its argument, and does not raise these floating-point exceptions.
7.6.4.4 Thefeupdateenvfunction
Synopsis
```
1 #include <fenv.h>
void feupdateenv(const fenv_t *envp);
Description

2 Thefeupdateenvfunction saves the currently raised floating-point exceptions in its
automatic storage, installs the floating-point environment represented by the object
pointed to byenvp, and then raises the saved floating-point exceptions. The argument
envpshall point to an object set by a call tofeholdexceptorfegetenv, or equal a
floating-point environment macro.

3 EXAMPLE Hide spurious underflow floating-point exceptions:
#include <fenv.h>
double f(double x)
{
#pragma STDC FENV_ACCESS ON
double result;
fenv_t save_env;
feholdexcept(&save_env);
// compute result
if (/* test spurious underflow */)
feclearexcept(FE_UNDERFLOW);
feupdateenv(&save_env);
return result;
}

```
§7.6.4.4 Library 195
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.7 Characteristics of floating types<float.h>

1 The header <float.h> defines several macros that expand to various limits and
parameters of the standard floating-point types.

2 The macros, their meanings, and the constraints (or restrictions) on their values are listed
in 5.2.4.2.2.

```
196 Library §7.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.8 Format conversion of integer types<inttypes.h>

1 The header <inttypes.h> includes the header<stdint.h>and extends it with
additional facilities provided by hosted implementations.

2 It declares functions for manipulating greatest-width integers and converting numeric
character strings to greatest-width integers, and it declares the type
imaxdiv_t
which is a structure type that is the type of the value returned by theimaxdivfunction.
For each type declared in<stdint.h>, it defines corresponding macros for conversion
specifiers for use with the formatted input/output functions.181)
Forward references: integer types <stdint.h> (7.18), formatted input/output
functions (7.19.6), formatted wide character input/output functions (7.24.2).

#### 7.8.1 Macros for format specifiers

1 Each of the following object-like macros182) expands to a character string literal
containing a conversion specifier, possibly modified by a length modifier, suitable for use
within the format argument of a formatted input/output function when converting the
corresponding integer type. These macro names have the general form ofPRI(character
string literals for thefprintfandfwprintffamily) orSCN(character string literals
for the fscanf and fwscanf family),183) followed by the conversion specifier,
followed by a name corresponding to a similar type name in 7.18.1. In these names,N
represents the width of the type as described in 7.18.1. For example,PRIdFAST32can
be used in a format string to print the value of an integer of typeint_fast32_t.

2 Thefprintfmacros for signed integers are:

```
PRIdN PRIdLEASTN PRIdFASTN PRIdMAX PRIdPTR
PRIiN PRIiLEASTN PRIiFASTN PRIiMAX PRIiPTR
```
```
181) See ‘‘future library directions’’ (7.26.4).
182) C++ implementations should define these macros only when__STDC_FORMAT_MACROSis defined
before<inttypes.h>is included.
183) Separate macros are given for use withfprintfandfscanffunctions because, in the general case,
different format specifiers may be required forfprintfandfscanf, even when the type is the
same.
```
```
§7.8.1 Library 197
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 Thefprintfmacros for unsigned integers are:

```
PRIoN PRIoLEASTN PRIoFASTN PRIoMAX PRIoPTR
PRIuN PRIuLEASTN PRIuFASTN PRIuMAX PRIuPTR
PRIxN PRIxLEASTN PRIxFASTN PRIxMAX PRIxPTR
PRIXN PRIXLEASTN PRIXFASTN PRIXMAX PRIXPTR
```
4 Thefscanfmacros for signed integers are:

```
SCNdN SCNdLEASTN SCNdFASTN SCNdMAX SCNdPTR
SCNiN SCNiLEASTN SCNiFASTN SCNiMAX SCNiPTR
```
5 Thefscanfmacros for unsigned integers are:

```
SCNoN SCNoLEASTN SCNoFASTN SCNoMAX SCNoPTR
SCNuN SCNuLEASTN SCNuFASTN SCNuMAX SCNuPTR
SCNxN SCNxLEASTN SCNxFASTN SCNxMAX SCNxPTR
```
6 For each type that the implementation provides in <stdint.h>, the corresponding
fprintf macros shall be defined and the corresponding fscanf macros shall be
defined unless the implementation does not have a suitablefscanflength modifier for
the type.

7 EXAMPLE
#include <inttypes.h>
#include <wchar.h>
int main(void)
{
uintmax_t i = UINTMAX_MAX; // this type always exists
wprintf(L"The largest integer value is %020"
PRIxMAX "\n", i);
return 0;
}

#### 7.8.2 Functions for greatest-width integer types

```
7.8.2.1 Theimaxabsfunction
Synopsis
```
1 #include <inttypes.h>
intmax_t imaxabs(intmax_t j);
Description

2 Theimaxabsfunction computes the absolute value of an integerj. If the result cannot
be represented, the behavior is undefined.184)

```
184) The absolute value of the most negative number cannot be represented in two’s complement.
```
```
198 Library §7.8.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Theimaxabsfunction returns the absolute value.

```
7.8.2.2 Theimaxdivfunction
Synopsis
```
1 #include <inttypes.h>
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom);
Description

2 Theimaxdivfunction computesnumer / denomandnumer % denomin a single
operation.
Returns

3 Theimaxdiv function returns a structure of typeimaxdiv_tcomprising both the
quotient and the remainder. The structure shall contain (in either order) the members
quot(the quotient) andrem(the remainder), each of which has typeintmax_t.If
either part of the result cannot be represented, the behavior is undefined.
7.8.2.3 Thestrtoimaxandstrtoumaxfunctions
Synopsis

1 #include <inttypes.h>
intmax_t strtoimax(const char * restrict nptr,
char ** restrict endptr, int base);
uintmax_t strtoumax(const char * restrict nptr,
char ** restrict endptr, int base);
Description

2 Thestrtoimaxandstrtoumaxfunctions are equivalent to thestrtol,strtoll,
strtoul, and strtoullfunctions, except that the initial portion of the string is
converted tointmax_tanduintmax_trepresentation, respectively.
Returns

3 Thestrtoimaxandstrtoumaxfunctions return the converted value, if any. If no
conversion could be performed, zero is returned. If the correct value is outside the range
of representable values,INTMAX_MAX,INTMAX_MIN,orUINTMAX_MAXis returned
(according to the return type and sign of the value, if any), and the value of the macro
ERANGEis stored inerrno.
Forward references: thestrtol,strtoll,strtoul, andstrtoullfunctions
(7.20.1.4).

```
§7.8.2.3 Library 199
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.8.2.4 Thewcstoimaxandwcstoumaxfunctions
Synopsis
```
1 #include <stddef.h> // for wchar_t
#include <inttypes.h>
intmax_t wcstoimax(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
uintmax_t wcstoumax(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
Description

2 Thewcstoimaxandwcstoumaxfunctions are equivalent to thewcstol,wcstoll,
wcstoul, andwcstoullfunctions except that the initial portion of the wide string is
converted tointmax_tanduintmax_trepresentation, respectively.
Returns

3 Thewcstoimaxfunction returns the converted value, if any. If no conversion could be
performed, zero is returned. If the correct value is outside the range of representable
values,INTMAX_MAX,INTMAX_MIN,orUINTMAX_MAXis returned (according to the
return type and sign of the value, if any), and the value of the macroERANGEis stored in
errno.
Forward references: thewcstol,wcstoll,wcstoul, andwcstoullfunctions
(7.24.4.1.2).

```
200 Library §7.8.2.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### 7.9 Alternative spellings<iso646.h>

1 The header<iso646.h>defines the following eleven macros (on the left) that expand
to the corresponding tokens (on the right):
and &&
and_eq &=
bitand &
bitor |
compl ~
not!
not_eq !=
or ||
or_eq |=
xor ^
xor_eq ^=

```
§7.9 Library 201
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.10 Sizes of integer types<limits.h>

1 The header <limits.h> defines several macros that expand to various limits and
parameters of the standard integer types.

2 The macros, their meanings, and the constraints (or restrictions) on their values are listed
in 5.2.4.2.1.

```
202 Library §7.10
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.11 Localization<locale.h>

1 The header<locale.h>declares two functions, one type, and defines several macros.

2 The type is

```
struct lconv
which contains members related to the formatting of numeric values. The structure shall
contain at least the following members, in any order. The semantics of the members and
their normal ranges are explained in 7.11.2.1. In the"C"locale, the members shall have
the values specified in the comments.
char *decimal_point; // "."
char *thousands_sep; // ""
char *grouping; // ""
char *mon_decimal_point; // ""
char *mon_thousands_sep; // ""
char *mon_grouping; // ""
char *positive_sign; // ""
char *negative_sign; // ""
char *currency_symbol; // ""
char frac_digits; // CHAR_MAX
char p_cs_precedes; // CHAR_MAX
char n_cs_precedes; // CHAR_MAX
char p_sep_by_space; // CHAR_MAX
char n_sep_by_space; // CHAR_MAX
char p_sign_posn; // CHAR_MAX
char n_sign_posn; // CHAR_MAX
char *int_curr_symbol; // ""
char int_frac_digits; // CHAR_MAX
char int_p_cs_precedes; // CHAR_MAX
char int_n_cs_precedes; // CHAR_MAX
char int_p_sep_by_space; // CHAR_MAX
char int_n_sep_by_space; // CHAR_MAX
char int_p_sign_posn; // CHAR_MAX
char int_n_sign_posn; // CHAR_MAX
```
```
§7.11 Library 203
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 The macros defined areNULL(described in 7.17); and

```
LC_ALL
LC_COLLATE
LC_CTYPE
LC_MONETARY
LC_NUMERIC
LC_TIME
which expand to integer constant expressions with distinct values, suitable for use as the
first argument to thesetlocalefunction.185)Additional macro definitions, beginning
with the characters LC_ and an uppercase letter,186) may also be specified by the
implementation.
```
### 7.11.1 Locale control

```
7.11.1.1 Thesetlocalefunction
Synopsis
```
1 #include <locale.h>
char *setlocale(int category, const char *locale);
Description

2 The setlocalefunction selects the appropriate portion of the program’s locale as
specified by thecategoryandlocalearguments. Thesetlocalefunction may be
used to change or query the program’s entire current locale or portions thereof. The value
LC_ALL for category names the program’s entire locale; the other values for
categoryname only a portion of the program’s locale. LC_COLLATE affects the
behavior of thestrcollandstrxfrmfunctions. LC_CTYPEaffects the behavior of
the character handling functions187) and the multibyte and wide character functions.
LC_MONETARY affects the monetary formatting information returned by the
localeconv function. LC_NUMERIC affects the decimal-point character for the
formatted input/output functions and the string conversion functions, as well as the
nonmonetary formatting information returned by thelocaleconvfunction. LC_TIME
affects the behavior of thestrftimeandwcsftimefunctions.

3 A value of"C"forlocalespecifies the minimal environment for C translation; a value
of "" for locale specifies the locale-specific native environment. Other
implementation-defined strings may be passed as the second argument tosetlocale.

```
185) ISO/IEC 9945−2 specifies locale and charmap formats that may be used to specify locales for C.
186) See ‘‘future library directions’’ (7.26.5).
187) The only functions in 7.4 whose behavior is not affected by the current locale areisdigitand
isxdigit.
```
```
204 Library §7.11.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
4 At program startup, the equivalent of

```
setlocale(LC_ALL, "C");
is executed.
```
5 The implementation shall behave as if no library function calls thesetlocalefunction.

```
Returns
```
6 If a pointer to a string is given for localeand the selection can be honored, the
setlocale function returns a pointer to the string associated with the specified
categoryfor the new locale. If the selection cannot be honored, the setlocale
function returns a null pointer and the program’s locale is not changed.

7 A null pointer forlocalecauses thesetlocalefunction to return a pointer to the
string associated with thecategoryfor the program’s current locale; the program’s
locale is not changed.188)

8 The pointer to string returned by thesetlocalefunction is such that a subsequent call
with that string value and its associated category will restore that part of the program’s
locale. The string pointed to shall not be modified by the program, but may be
overwritten by a subsequent call to thesetlocalefunction.
Forward references: formatted input/output functions (7.19.6), multibyte/wide
character conversion functions (7.20.7), multibyte/wide string conversion functions
(7.20.8), numeric conversion functions (7.20.1), the strcollfunction (7.21.4.3), the
strftimefunction (7.23.3.5), thestrxfrmfunction (7.21.4.5).

### 7.11.2 Numeric formatting convention inquiry

```
7.11.2.1 Thelocaleconvfunction
Synopsis
```
1 #include <locale.h>
struct lconv *localeconv(void);
Description

2 Thelocaleconvfunction sets the components of an object with typestruct lconv
with values appropriate for the formatting of numeric quantities (monetary and otherwise)
according to the rules of the current locale.

3 The members of the structure with typechar *are pointers to strings, any of which
(exceptdecimal_point) can point to"", to indicate that the value is not available in
the current locale or is of zero length. Apart fromgroupingandmon_grouping, the

```
188) The implementation shall arrange to encode in a string the various categories due to a heterogeneous
locale whencategoryhas the valueLC_ALL.
```
```
§7.11.2.1 Library 205
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

strings shall start and end in the initial shift state. The members with typecharare
nonnegative numbers, any of which can beCHAR_MAXto indicate that the value is not
available in the current locale. The members include the following:

char *decimal_point
The decimal-point character used to format nonmonetary quantities.

char *thousands_sep
The character used to separate groups of digits before the decimal-point
character in formatted nonmonetary quantities.

char *grouping
A string whose elements indicate the size of each group of digits in
formatted nonmonetary quantities.

char *mon_decimal_point
The decimal-point used to format monetary quantities.

char *mon_thousands_sep
The separator for groups of digits before the decimal-point in formatted
monetary quantities.

char *mon_grouping
A string whose elements indicate the size of each group of digits in
formatted monetary quantities.

char *positive_sign
The string used to indicate a nonnegative-valued formatted monetary
quantity.

char *negative_sign
The string used to indicate a negative-valued formatted monetary quantity.

char *currency_symbol
The local currency symbol applicable to the current locale.

char frac_digits
The number of fractional digits (those after the decimal-point) to be
displayed in a locally formatted monetary quantity.

char p_cs_precedes
Set to 1 or 0 if the currency_symbol respectively precedes or
succeeds the value for a nonnegative locally formatted monetary quantity.

char n_cs_precedes
Set to 1 or 0 if the currency_symbol respectively precedes or
succeeds the value for a negative locally formatted monetary quantity.

206 Library §7.11.2.1


©ISO/IEC ISO/IEC 9899:1999 (E)

char p_sep_by_space
Set to a value indicating the separation of thecurrency_symbol, the
sign string, and the value for a nonnegative locally formatted monetary
quantity.

char n_sep_by_space
Set to a value indicating the separation of thecurrency_symbol, the
sign string, and the value for a negative locally formatted monetary
quantity.

char p_sign_posn
Set to a value indicating the positioning of thepositive_signfor a
nonnegative locally formatted monetary quantity.

char n_sign_posn
Set to a value indicating the positioning of thenegative_signfor a
negative locally formatted monetary quantity.

char *int_curr_symbol
The international currency symbol applicable to the current locale. The
first three characters contain the alphabetic international currency symbol
in accordance with those specified in ISO 4217. The fourth character
(immediately preceding the null character) is the character used to separate
the international currency symbol from the monetary quantity.

char int_frac_digits
The number of fractional digits (those after the decimal-point) to be
displayed in an internationally formatted monetary quantity.

char int_p_cs_precedes
Set to 1 or 0 if theint_currency_symbolrespectively precedes or
succeeds the value for a nonnegative internationally formatted monetary
quantity.

char int_n_cs_precedes
Set to 1 or 0 if theint_currency_symbolrespectively precedes or
succeeds the value for a negative internationally formatted monetary
quantity.

char int_p_sep_by_space
Set to a value indicating the separation of theint_currency_symbol,
the sign string, and the value for a nonnegative internationally formatted
monetary quantity.

§7.11.2.1 Library 207


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
char int_n_sep_by_space
Set to a value indicating the separation of theint_currency_symbol,
the sign string, and the value for a negative internationally formatted
monetary quantity.
char int_p_sign_posn
Set to a value indicating the positioning of thepositive_signfor a
nonnegative internationally formatted monetary quantity.
char int_n_sign_posn
Set to a value indicating the positioning of thenegative_signfor a
negative internationally formatted monetary quantity.
```
4 The elements of grouping and mon_grouping are interpreted according to the
following:
CHAR_MAX No further grouping is to be performed.
0 The previous element is to be repeatedly used for the remainder of the
digits.
other The integer value is the number of digits that compose the current group.
The next element is examined to determine the size of the next group of
digits before the current group.

5 The values of p_sep_by_space, n_sep_by_space, int_p_sep_by_space,
andint_n_sep_by_spaceare interpreted according to the following:
0 No space separates the currency symbol and value.
1 If the currency symbol and sign string are adjacent, a space separates them from the
value; otherwise, a space separates the currency symbol from the value.
2 If the currency symbol and sign string are adjacent, a space separates them;
otherwise, a space separates the sign string from the value.

6 The values of p_sign_posn, n_sign_posn, int_p_sign_posn, and
int_n_sign_posnare interpreted according to the following:
0 Parentheses surround the quantity and currency symbol.
1 The sign string precedes the quantity and currency symbol.
2 The sign string succeeds the quantity and currency symbol.
3 The sign string immediately precedes the currency symbol.
4 The sign string immediately succeeds the currency symbol.

7 The implementation shall behave as if no library function calls the localeconv
function.

```
208 Library §7.11.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
8 The localeconv function returns a pointer to the filled-in object. The structure
pointed to by the return value shall not be modified by the program, but may be
overwritten by a subsequent call to thelocaleconvfunction. In addition, calls to the
setlocalefunction with categoriesLC_ALL,LC_MONETARY,orLC_NUMERICmay
overwrite the contents of the structure.

9 EXAMPLE 1 The following table illustrates the rules which may well be used by four countries to format
monetary quantities.
Local format International format

```
Country Positive Neg ative Positive Neg ative
```
```
Finland 1.234,56 mk -1.234,56 mk FIM 1.234,56 FIM -1.234,56
Italy L.1.234 -L.1.234 ITL 1.234 -ITL 1.234
Netherlands ƒ 1.234,56 ƒ -1.234,56 NLG 1.234,56 NLG -1.234,56
Switzerland SFrs.1,234.56 SFrs.1,234.56C CHF 1,234.56 CHF 1,234.56C
```
10 For these four countries, the respective values for the monetary members of the structure returned by
localeconvare:
Finland Italy Netherlands Switzerland

```
mon_decimal_point "," "" "," "."
mon_thousands_sep "." "." "." ","
mon_grouping "\3" "\3" "\3" "\3"
positive_sign "" "" "" ""
negative_sign "-" "-" "-" "C"
currency_symbol "mk" "L." "\u0192" "SFrs."
frac_digits 2 0 2 2
p_cs_precedes 0 1 1 1
n_cs_precedes 0 1 1 1
p_sep_by_space 1 0 1 0
n_sep_by_space 1 0 1 0
p_sign_posn 1 1 1 1
n_sign_posn 1 1 4 2
int_curr_symbol "FIM " "ITL " "NLG " "CHF "
int_frac_digits 2 0 2 2
int_p_cs_precedes 1 1 1 1
int_n_cs_precedes 1 1 1 1
int_p_sep_by_space 0 0 0 0
int_n_sep_by_space 0 0 0 0
int_p_sign_posn 1 1 1 1
int_n_sign_posn 4 1 4 2
```
```
§7.11.2.1 Library 209
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
11 EXAMPLE 2 The following table illustrates how the cs_precedes, sep_by_space, and sign_posn members
affect the formatted value.
p_sep_by_space

```
p_cs_precedes p_sign_posn 0 1 2
```
```
0 0 (1.25$) (1.25 $) (1.25$)
1 +1.25$ +1.25 $ + 1.25$
2 1.25$+ 1.25 $+ 1.25$ +
3 1.25+$ 1.25 +$ 1.25+ $
4 1.25$+ 1.25 $+ 1.25$ +
```
```
1 0 ($1.25) ($ 1.25) ($1.25)
1 +$1.25 +$ 1.25 + $1.25
2 $1.25+ $ 1.25+ $1.25 +
3 +$1.25 +$ 1.25 + $1.25
4 $+1.25 $+ 1.25 $ +1.25
```
```
210 Library §7.11.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.12 Mathematics<math.h>

1 The header<math.h>declares two types and many mathematical functions and defines
several macros. Most synopses specify a family of functions consisting of a principal
function with one or more doubleparameters, adoublereturn value, or both; and
other functions with the same name but withfandlsuffixes, which are corresponding
functions with float and long double parameters, return values, or both.189)
Integer arithmetic functions and conversion functions are discussed later.

2 The types

```
float_t
double_t
are floating types at least as wide asfloatanddouble, respectively, and such that
double_t is at least as wide as float_t.IfFLT_EVAL_METHOD equals 0,
float_t and double_t are float and double, respectively; if
FLT_EVAL_METHODequals 1, they are bothdouble;ifFLT_EVAL_METHODequals
2, they are bothlong double; and for other values ofFLT_EVAL_METHOD, they are
otherwise implementation-defined.190)
```
3 The macro

```
HUGE_VAL
expands to a positive doubleconstant expression, not necessarily representable as a
float. The macros
HUGE_VALF
HUGE_VALL
are respectivelyfloatandlong doubleanalogs ofHUGE_VAL.191)
```
4 The macro

```
INFINITY
expands to a constant expression of type float representing positive or unsigned
infinity, if available; else to a positive constant of type float that overflows at
```
```
189) Particularly on systems with wide expression evaluation, a<math.h>function might pass arguments
and return values in wider format than the synopsis prototype indicates.
190) The typesfloat_tanddouble_tare intended to be the implementation’s most efficient types at
least as wide asfloatanddouble, respectively. ForFLT_EVAL_METHODequal 0, 1, or 2, the
typefloat_tis the narrowest type used by the implementation to evaluate floating expressions.
191)HUGE_VAL,HUGE_VALF, andHUGE_VALLcan be positive infinities in an implementation that
supports infinities.
```
```
§7.12 Library 211
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
translation time.192)
```
5 The macro

```
NAN
is defined if and only if the implementation supports quiet NaNs for thefloattype. It
expands to a constant expression of typefloatrepresenting a quiet NaN.
```
6 The macros

```
FP_INFINITE
FP_NAN
FP_NORMAL
FP_SUBNORMAL
FP_ZERO
are for number classification. They represent the mutually exclusive kinds of floating-
point values. They expand to integer constant expressions with distinct values.
Additional implementation-defined floating-point classifications, with macro definitions
beginning with FP_ and an uppercase letter, may also be specified by the
implementation.
```
7 The macro

```
FP_FAST_FMA
is optionally defined. If defined, it indicates that the fmafunction generally executes
about as fast as, or faster than, a multiply and an add of doubleoperands.193) The
macros
FP_FAST_FMAF
FP_FAST_FMAL
are, respectively,floatandlong doubleanalogs ofFP_FAST_FMA.
```
8 The macros

```
FP_ILOGB0
FP_ILOGBNAN
expand to integer constant expressions whose values are returned byilogb(x)ifxis
zero or NaN, respectively. The value of FP_ILOGB0 shall be either INT_MIN or
-INT_MAX. The value ofFP_ILOGBNANshall be eitherINT_MAXorINT_MIN.
```
```
192) In this case, usingINFINITYwill violate the constraint in 6.4.4 and thus require a diagnostic.
193) Typically, theFP_FAST_FMAmacro is defined if and only if thefmafunction is implemented
directly with a hardware multiply-add instruction. Software implementations are expected to be
substantially slower.
```
```
212 Library §7.12
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
9 The macros

```
MATH_ERRNO
MATH_ERREXCEPT
expand to the integer constants 1 and 2 , respectively; the macro
math_errhandling
expands to an expression that has type int and the value MATH_ERRNO,
MATH_ERREXCEPT, or the bitwiseORof both. The value ofmath_errhandlingis
constant for the duration of the program. It is unspecified whether
math_errhandling is a macro or an identifier with external linkage. If a macro
definition is suppressed or a program defines an identifier with the name
math_errhandling, the behavior is undefined. If the expression
math_errhandling & MATH_ERREXCEPT can be nonzero, the implementation
shall define the macros FE_DIVBYZERO, FE_INVALID, and FE_OVERFLOW in
<fenv.h>.
```
### 7.12.1 Treatment of error conditions

1 The behavior of each of the functions in<math.h>is specified for all representable
values of its input arguments, except where stated otherwise. Each function shall execute
as if it were a single operation without generating any externally visible exceptional
conditions.

2 For all functions, adomain erroroccurs if an input argument is outside the domain over
which the mathematical function is defined. The description of each function lists any
required domain errors; an implementation may define additional domain errors, provided
that such errors are consistent with the mathematical definition of the function.194) On a
domain error, the function returns an implementation-defined value; if the integer
expressionmath_errhandling & MATH_ERRNOis nonzero, the integer expression
errno acquires the valueEDOM; if the integer expressionmath_errhandling &
MATH_ERREXCEPTis nonzero, the ‘‘invalid’’ floating-point exception is raised.

3 Similarly, a range error occurs if the mathematical result of the function cannot be
represented in an object of the specified type, due to extreme magnitude.

4 A floating result overflows if the magnitude of the mathematical result is finite but so
large that the mathematical result cannot be represented without extraordinary roundoff
error in an object of the specified type. If a floating result overflows and default rounding
is in effect, or if the mathematical result is an exact infinity (for examplelog(0.0)),
then the function returns the value of the macro HUGE_VAL, HUGE_VALF,or

```
194) In an implementation that supports infinities, this allows an infinity as an argument to be a domain
error if the mathematical domain of the function does not include the infinity.
```
```
§7.12.1 Library 213
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
HUGE_VALLaccording to the return type, with the same sign as the correct value of the
function; if the integer expressionmath_errhandling & MATH_ERRNOis nonzero,
the integer expression errno acquires the valueERANGE; if the integer expression
math_errhandling & MATH_ERREXCEPT is nonzero, the ‘‘divide-by-zero’’
floating-point exception is raised if the mathematical result is an exact infinity and the
‘‘overflow’’ floating-point exception is raised otherwise.
```
5 The result underflows if the magnitude of the mathematical result is so small that the
mathematical result cannot be represented, without extraordinary roundoff error, in an
object of the specified type.195) If the result underflows, the function returns an
implementation-defined value whose magnitude is no greater than the smallest
normalized positive number in the specified type; if the integer expression
math_errhandling & MATH_ERRNO is nonzero, whether errno acquires the
value ERANGE is implementation-defined; if the integer expression
math_errhandling & MATH_ERREXCEPTis nonzero, whether the ‘‘underflow’’
floating-point exception is raised is implementation-defined.

### 7.12.2 TheFP_CONTRACTpragma

```
Synopsis
```
1 #include <math.h>
#pragma STDC FP_CONTRACT on-off-switch
Description

2 TheFP_CONTRACTpragma can be used to allow (if the state is ‘‘on’’) or disallow (if the
state is ‘‘off’’) the implementation to contract expressions (6.5). Each pragma can occur
either outside external declarations or preceding all explicit declarations and statements
inside a compound statement. When outside external declarations, the pragma takes
effect from its occurrence until anotherFP_CONTRACTpragma is encountered, or until
the end of the translation unit. When inside a compound statement, the pragma takes
effect from its occurrence until another FP_CONTRACT pragma is encountered
(including within a nested compound statement), or until the end of the compound
statement; at the end of a compound statement the state for the pragma is restored to its
condition just before the compound statement. If this pragma is used in any other
context, the behavior is undefined. The default state (‘‘on’’ or ‘‘off’’) for the pragma is
implementation-defined.

```
195) The term underflow here is intended to encompass both ‘‘gradual underflow’’ as in IEC 60559 and
also ‘‘flush-to-zero’’ underflow.
```
```
214 Library §7.12.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.12.3 Classification macros

1 In the synopses in this subclause,real-floatingindicates that the argument shall be an
expression of real floating type.
7.12.3.1 Thefpclassifymacro
Synopsis

1 #include <math.h>
int fpclassify(real-floating x);
Description

2 The fpclassify macro classifies its argument value as NaN, infinite, normal,
subnormal, zero, or into another implementation-defined category. First, an argument
represented in a format wider than its semantic type is converted to its semantic type.
Then classification is based on the type of the argument.196)
Returns

3 The fpclassify macro returns the value of the number classification macro
appropriate to the value of its argument.

4 EXAMPLE Thefpclassifymacro might be implemented in terms of ordinary functions as
#define fpclassify(x) \
((sizeof (x) == sizeof (float))? __fpclassifyf(x) : \
(sizeof (x) == sizeof (double))? __fpclassifyd(x) : \
__fpclassifyl(x))
7.12.3.2 Theisfinitemacro
Synopsis

1 #include <math.h>
int isfinite(real-floating x);
Description

2 The isfinite macro determines whether its argument has a finite value (zero,
subnormal, or normal, and not infinite or NaN). First, an argument represented in a
format wider than its semantic type is converted to its semantic type. Then determination
is based on the type of the argument.

```
196) Since an expression can be evaluated with more range and precision than its type has, it is important to
know the type that classification is based on. For example, a normallong doublevalue might
become subnormal when converted todouble, and zero when converted tofloat.
```
```
§7.12.3.2 Library 215
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Theisfinitemacro returns a nonzero value if and only if its argument has a finite
value.
7.12.3.3 Theisinfmacro
Synopsis

1 #include <math.h>
int isinf(real-floating x);
Description

2 The isinfmacro determines whether its argument value is an infinity (positive or
negative). First, an argument represented in a format wider than its semantic type is
converted to its semantic type. Then determination is based on the type of the argument.
Returns

3 Theisinfmacro returns a nonzero value if and only if its argument has an infinite
value.
7.12.3.4 Theisnanmacro
Synopsis

1 #include <math.h>
int isnan(real-floating x);
Description

2 Theisnanmacro determines whether its argument value is a NaN. First, an argument
represented in a format wider than its semantic type is converted to its semantic type.
Then determination is based on the type of the argument.197)
Returns

3 Theisnanmacro returns a nonzero value if and only if its argument has a NaN value.

```
7.12.3.5 Theisnormalmacro
Synopsis
```
1 #include <math.h>
int isnormal(real-floating x);

```
197) For theisnanmacro, the type for determination does not matter unless the implementation supports
NaNs in the evaluation type but not in the semantic type.
```
```
216 Library §7.12.3.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Theisnormalmacro determines whether its argument value is normal (neither zero,
subnormal, infinite, nor NaN). First, an argument represented in a format wider than its
semantic type is converted to its semantic type. Then determination is based on the type
of the argument.
Returns

3 Theisnormalmacro returns a nonzero value if and only if its argument has a normal
value.
7.12.3.6 Thesignbitmacro
Synopsis

1 #include <math.h>
int signbit(real-floating x);
Description

2 Thesignbitmacro determines whether the sign of its argument value is negative.198)

```
Returns
```
3 Thesignbitmacro returns a nonzero value if and only if the sign of its argument value
is negative.

### 7.12.4 Trigonometric functions

```
7.12.4.1 Theacosfunctions
Synopsis
```
1 #include <math.h>
double acos(double x);
float acosf(float x);
long double acosl(long double x);
Description

2 Theacosfunctions compute the principal value of the arc cosine ofx. A domain error
occurs for arguments not in the interval [−1,+1].
Returns

3 Theacosfunctions return arccosxin the interval [0,π] radians.

```
198) Thesignbitmacro reports the sign of all values, including infinities, zeros, and NaNs. If zero is
unsigned, it is treated as positive.
```
```
§7.12.4.1 Library 217
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.12.4.2 Theasinfunctions
Synopsis
```
1 #include <math.h>
double asin(double x);
float asinf(float x);
long double asinl(long double x);
Description

2 Theasinfunctions compute the principal value of the arc sine ofx. A domain error
occurs for arguments not in the interval [−1,+1].
Returns

3 Theasinfunctions return arcsinxin the interval [−π/2,+π/2] radians.

```
7.12.4.3 Theatanfunctions
Synopsis
```
1 #include <math.h>
double atan(double x);
float atanf(float x);
long double atanl(long double x);
Description

2 Theatanfunctions compute the principal value of the arc tangent ofx.

```
Returns
```
3 Theatanfunctions return arctanxin the interval [−π/2,+π/2] radians.

```
7.12.4.4 Theatan2functions
Synopsis
```
1 #include <math.h>
double atan2(double y, double x);
float atan2f(float y, float x);
long double atan2l(long double y, long double x);
Description

2 Theatan2functions compute the value of the arc tangent ofy/x, using the signs of both
arguments to determine the quadrant of the return value. A domain error may occur if
both arguments are zero.
Returns

3 Theatan2functions return arctany/xin the interval [−π,+π] radians.

```
218 Library §7.12.4.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.4.5 Thecosfunctions
Synopsis
```
1 #include <math.h>
double cos(double x);
float cosf(float x);
long double cosl(long double x);
Description

2 Thecosfunctions compute the cosine ofx(measured in radians).

```
Returns
```
3 Thecosfunctions return cosx.

```
7.12.4.6 Thesinfunctions
Synopsis
```
1 #include <math.h>
double sin(double x);
float sinf(float x);
long double sinl(long double x);
Description

2 Thesinfunctions compute the sine ofx(measured in radians).

```
Returns
```
3 Thesinfunctions return sinx.

```
7.12.4.7 Thetanfunctions
Synopsis
```
1 #include <math.h>
double tan(double x);
float tanf(float x);
long double tanl(long double x);
Description

2 Thetanfunctions return the tangent ofx(measured in radians).

```
Returns
```
3 Thetanfunctions return tanx.

```
§7.12.4.7 Library 219
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.12.5 Hyperbolic functions

```
7.12.5.1 Theacoshfunctions
Synopsis
```
1 #include <math.h>
double acosh(double x);
float acoshf(float x);
long double acoshl(long double x);
Description

2 Theacoshfunctions compute the (nonnegative) arc hyperbolic cosine ofx. A domain
error occurs for arguments less than 1.
Returns

### 3 Theacoshfunctions return arcoshxin the interval [0,+∞].

```
7.12.5.2 Theasinhfunctions
Synopsis
```
1 #include <math.h>
double asinh(double x);
float asinhf(float x);
long double asinhl(long double x);
Description

2 Theasinhfunctions compute the arc hyperbolic sine ofx.

```
Returns
```
3 Theasinhfunctions return arsinhx.

```
7.12.5.3 Theatanhfunctions
Synopsis
```
1 #include <math.h>
double atanh(double x);
float atanhf(float x);
long double atanhl(long double x);
Description

2 Theatanhfunctions compute the arc hyperbolic tangent ofx. A domain error occurs
for arguments not in the interval [−1,+1]. A range error may occur if the argument
equals −1 or +1.

```
220 Library §7.12.5.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Theatanhfunctions return artanhx.

```
7.12.5.4 Thecoshfunctions
Synopsis
```
1 #include <math.h>
double cosh(double x);
float coshf(float x);
long double coshl(long double x);
Description

2 Thecoshfunctions compute the hyperbolic cosine ofx. A range error occurs if the
magnitude ofxis too large.
Returns

3 Thecoshfunctions return coshx.

```
7.12.5.5 Thesinhfunctions
Synopsis
```
1 #include <math.h>
double sinh(double x);
float sinhf(float x);
long double sinhl(long double x);
Description

2 The sinh functions compute the hyperbolic sine of x. A range error occurs if the
magnitude ofxis too large.
Returns

3 Thesinhfunctions return sinhx.

```
7.12.5.6 Thetanhfunctions
Synopsis
```
1 #include <math.h>
double tanh(double x);
float tanhf(float x);
long double tanhl(long double x);
Description

2 Thetanhfunctions compute the hyperbolic tangent ofx.

```
§7.12.5.6 Library 221
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Thetanhfunctions return tanhx.

### 7.12.6 Exponential and logarithmic functions

```
7.12.6.1 Theexpfunctions
Synopsis
```
1 #include <math.h>
double exp(double x);
float expf(float x);
long double expl(long double x);
Description

2 Theexpfunctions compute the base-eexponential ofx. A range error occurs if the
magnitude ofxis too large.
Returns

3 Theexpfunctions returnex.

```
7.12.6.2 Theexp2functions
Synopsis
```
1 #include <math.h>
double exp2(double x);
float exp2f(float x);
long double exp2l(long double x);
Description

2 Theexp2functions compute the base-2 exponential ofx. A range error occurs if the
magnitude ofxis too large.
Returns

3 Theexp2functions return 2x.

```
7.12.6.3 Theexpm1functions
Synopsis
```
1 #include <math.h>
double expm1(double x);
float expm1f(float x);
long double expm1l(long double x);

```
222 Library §7.12.6.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Theexpm1functions compute the base-eexponential of the argument, minus 1. A range
error occurs ifxis too large.199)
Returns

3 Theexpm1functions returnex−1.

```
7.12.6.4 Thefrexpfunctions
Synopsis
```
1 #include <math.h>
double frexp(double value, int *exp);
float frexpf(float value, int *exp);
long double frexpl(long double value, int *exp);
Description

2 Thefrexpfunctions break a floating-point number into a normalized fraction and an
integral power of 2. They store the integer in theintobject pointed to byexp.
Returns

3Ifvalue is not a floating-point number, the results are unspecified. Otherwise, the
frexpfunctions return the valuex, such thatxhas a magnitude in the interval [1/2, 1) or
zero, andvalueequalsx× 2 *exp.Ifvalueis zero, both parts of the result are zero.
7.12.6.5 Theilogbfunctions
Synopsis

1 #include <math.h>
int ilogb(double x);
int ilogbf(float x);
int ilogbl(long double x);
Description

2 Theilogbfunctions extract the exponent ofxas a signedintvalue. Ifxis zero they
compute the valueFP_ILOGB0;ifxis infinite they compute the valueINT_MAX;ifxis
a NaN they compute the valueFP_ILOGBNAN; otherwise, they are equivalent to calling
the correspondinglogbfunction and casting the returned value to typeint. A range
error may occur ifxis 0.

```
199) For small magnitudex,expm1(x)is expected to be more accurate thanexp(x) - 1.
```
```
§7.12.6.5 Library 223
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Theilogbfunctions return the exponent ofxas a signedintvalue.

```
Forward references: thelogbfunctions (7.12.6.11).
7.12.6.6 Theldexpfunctions
Synopsis
```
1 #include <math.h>
double ldexp(double x, int exp);
float ldexpf(float x, int exp);
long double ldexpl(long double x, int exp);
Description

2 Theldexpfunctions multiply a floating-point number by an integral power of 2. A
range error may occur.
Returns

3 Theldexpfunctions returnx× 2 exp.

```
7.12.6.7 Thelogfunctions
Synopsis
```
1 #include <math.h>
double log(double x);
float logf(float x);
long double logl(long double x);
Description

2 Thelogfunctions compute the base-e(natural) logarithm ofx. A domain error occurs if
the argument is negative. A range error may occur if the argument is zero.
Returns

3 Thelogfunctions return logex.

```
7.12.6.8 Thelog10functions
Synopsis
```
1 #include <math.h>
double log10(double x);
float log10f(float x);
long double log10l(long double x);

```
224 Library §7.12.6.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Thelog10functions compute the base-10 (common) logarithm ofx. A domain error
occurs if the argument is negative. A range error may occur if the argument is zero.
Returns

3 Thelog10functions return log 10 x.

```
7.12.6.9 Thelog1pfunctions
Synopsis
```
1 #include <math.h>
double log1p(double x);
float log1pf(float x);
long double log1pl(long double x);
Description

2 Thelog1pfunctions compute the base-e(natural) logarithm of 1 plus the argument.200)
A domain error occurs if the argument is less than −1. A range error may occur if the
argument equals −1.
Returns

3 Thelog1pfunctions return loge(1+x).

```
7.12.6.10 Thelog2functions
Synopsis
```
1 #include <math.h>
double log2(double x);
float log2f(float x);
long double log2l(long double x);
Description

2 Thelog2functions compute the base-2 logarithm ofx. A domain error occurs if the
argument is less than zero. A range error may occur if the argument is zero.
Returns

3 Thelog2functions return log 2 x.

```
200) For small magnitudex,log1p(x)is expected to be more accurate thanlog(1 + x).
```
```
§7.12.6.10 Library 225
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.12.6.11 Thelogbfunctions
Synopsis
```
1 #include <math.h>
double logb(double x);
float logbf(float x);
long double logbl(long double x);
Description

2 Thelogbfunctions extract the exponent ofx, as a signed integer value in floating-point
format. Ifxis subnormal it is treated as though it were normalized; thus, for positive
finitex,
1 ≤x×FLT_RADIX−logb(x)<FLT_RADIX
A domain error may occur if the argument is zero.
Returns

3 Thelogbfunctions return the signed exponent ofx.

```
7.12.6.12 Themodffunctions
Synopsis
```
1 #include <math.h>
double modf(double value, double *iptr);
float modff(float value, float *iptr);
long double modfl(long double value, long double *iptr);
Description

2 Themodffunctions break the argumentvalueinto integral and fractional parts, each of
which has the same type and sign as the argument. They store the integral part (in
floating-point format) in the object pointed to byiptr.
Returns

3 Themodffunctions return the signed fractional part ofvalue.

```
226 Library §7.12.6.12
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.6.13 Thescalbnandscalblnfunctions
Synopsis
```
1 #include <math.h>
double scalbn(double x, int n);
float scalbnf(float x, int n);
long double scalbnl(long double x, int n);
double scalbln(double x, long int n);
float scalblnf(float x, long int n);
long double scalblnl(long double x, long int n);
Description

2 The scalbn and scalbln functions compute x×FLT_RADIXn efficiently, not
normally by computingFLT_RADIXnexplicitly. A range error may occur.
Returns

3 Thescalbnandscalblnfunctions returnx×FLT_RADIXn.

### 7.12.7 Power and absolute-value functions

```
7.12.7.1 Thecbrtfunctions
Synopsis
```
1 #include <math.h>
double cbrt(double x);
float cbrtf(float x);
long double cbrtl(long double x);
Description

2 Thecbrtfunctions compute the real cube root ofx.

```
Returns
```
3 Thecbrtfunctions returnx1/3.

```
7.12.7.2 Thefabsfunctions
Synopsis
```
1 #include <math.h>
double fabs(double x);
float fabsf(float x);
long double fabsl(long double x);
Description

2 Thefabsfunctions compute the absolute value of a floating-point numberx.

```
§7.12.7.2 Library 227
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Thefabsfunctions return |x|.

```
7.12.7.3 Thehypotfunctions
Synopsis
```
1 #include <math.h>
double hypot(double x, double y);
float hypotf(float x, float y);
long double hypotl(long double x, long double y);
Description

2 Thehypotfunctions compute the square root of the sum of the squares ofxandy,
without undue overflow or underflow. A range error may occur.

3 Returns

(^4) Thehypotfunctions return√ x^2 +y^2.
7.12.7.4 Thepowfunctions
Synopsis
1 #include <math.h>
double pow(double x, double y);
float powf(float x, float y);
long double powl(long double x, long double y);
Description
2 Thepowfunctions computexraised to the powery. A domain error occurs ifxis finite
and negative andyis finite and not an integer value. A domain error may occur ifxis
zero andyis less than or equal to zero. A range error may occur.
Returns
3 Thepowfunctions returnxy.
7.12.7.5 Thesqrtfunctions
Synopsis
1 #include <math.h>
double sqrt(double x);
float sqrtf(float x);
long double sqrtl(long double x);
Description
2 Thesqrtfunctions compute the nonnegative square root ofx. A domain error occurs if
the argument is less than zero.
228 Library §7.12.7.5


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Thesqrtfunctions return√ x.

### 7.12.8 Error and gamma functions

```
7.12.8.1 Theerffunctions
Synopsis
```
1 #include <math.h>
double erf(double x);
float erff(float x);
long double erfl(long double x);
Description

2 Theerffunctions compute the error function ofx.

```
Returns
```
(^3) Theerffunctions return erfx=^2
√π ∫
x
0
e−t
2
dt.
7.12.8.2 Theerfcfunctions
Synopsis
1 #include <math.h>
double erfc(double x);
float erfcf(float x);
long double erfcl(long double x);
Description
2 The erfcfunctions compute the complementary error function of x. A range error
occurs ifxis too large.
Returns
(^3) Theerfcfunctions return erfcx= 1 −erfx=^2
√ π ∫
∞
x e
−t^2 dt.
7.12.8.3 Thelgammafunctions
Synopsis
1 #include <math.h>
double lgamma(double x);
float lgammaf(float x);
long double lgammal(long double x);
§7.12.8.3 Library 229


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thelgammafunctions compute the natural logarithm of the absolute value of gamma of
x. A range error occurs ifxis too large. A range error may occur ifxis a negative
integer or zero.
Returns

3 Thelgammafunctions return loge|Γ(x)|.

```
7.12.8.4 Thetgammafunctions
Synopsis
```
1 #include <math.h>
double tgamma(double x);
float tgammaf(float x);
long double tgammal(long double x);
Description

2 Thetgammafunctions compute the gamma function ofx. A domain error occurs ifxis
a neg ative integer or if the result cannot be represented whenxis zero. A range error
may occur if the magnitude ofxis too large or too small.
Returns

3 Thetgammafunctions returnΓ(x).

### 7.12.9 Nearest integer functions

```
7.12.9.1 Theceilfunctions
Synopsis
```
1 #include <math.h>
double ceil(double x);
float ceilf(float x);
long double ceill(long double x);
Description

2 Theceilfunctions compute the smallest integer value not less thanx.

```
Returns
```
3 Theceilfunctions returnx, expressed as a floating-point number.

```
230 Library §7.12.9.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.9.2 Thefloorfunctions
Synopsis
```
1 #include <math.h>
double floor(double x);
float floorf(float x);
long double floorl(long double x);
Description

2 Thefloorfunctions compute the largest integer value not greater thanx.

```
Returns
```
3 Thefloorfunctions returnx, expressed as a floating-point number.

```
7.12.9.3 Thenearbyintfunctions
Synopsis
```
1 #include <math.h>
double nearbyint(double x);
float nearbyintf(float x);
long double nearbyintl(long double x);
Description

2 Thenearbyintfunctions round their argument to an integer value in floating-point
format, using the current rounding direction and without raising the ‘‘inexact’’ floating-
point exception.
Returns

3 Thenearbyintfunctions return the rounded integer value.

```
7.12.9.4 Therintfunctions
Synopsis
```
1 #include <math.h>
double rint(double x);
float rintf(float x);
long double rintl(long double x);
Description

2 Therintfunctions differ from thenearbyintfunctions (7.12.9.3) only in that the
rintfunctions may raise the ‘‘inexact’’ floating-point exception if the result differs in
value from the argument.

```
§7.12.9.4 Library 231
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Therintfunctions return the rounded integer value.

```
7.12.9.5 Thelrintandllrintfunctions
Synopsis
```
1 #include <math.h>
long int lrint(double x);
long int lrintf(float x);
long int lrintl(long double x);
long long int llrint(double x);
long long int llrintf(float x);
long long int llrintl(long double x);
Description

2 Thelrintandllrintfunctions round their argument to the nearest integer value,
rounding according to the current rounding direction. If the rounded value is outside the
range of the return type, the numeric result is unspecified. A range error may occur if the
magnitude ofxis too large.
Returns

3 Thelrintandllrintfunctions return the rounded integer value.

```
7.12.9.6 Theroundfunctions
Synopsis
```
1 #include <math.h>
double round(double x);
float roundf(float x);
long double roundl(long double x);
Description

2 Theroundfunctions round their argument to the nearest integer value in floating-point
format, rounding halfway cases away from zero, regardless of the current rounding
direction.
Returns

3 Theroundfunctions return the rounded integer value.

```
232 Library §7.12.9.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.9.7 Thelroundandllroundfunctions
Synopsis
```
1 #include <math.h>
long int lround(double x);
long int lroundf(float x);
long int lroundl(long double x);
long long int llround(double x);
long long int llroundf(float x);
long long int llroundl(long double x);
Description

2 Thelroundandllroundfunctions round their argument to the nearest integer value,
rounding halfway cases away from zero, regardless of the current rounding direction. If
the rounded value is outside the range of the return type, the numeric result is unspecified.
A range error may occur if the magnitude ofxis too large.
Returns

3 Thelroundandllroundfunctions return the rounded integer value.

```
7.12.9.8 Thetruncfunctions
Synopsis
```
1 #include <math.h>
double trunc(double x);
float truncf(float x);
long double truncl(long double x);
Description

2 The trunc functions round their argument to the integer value, in floating format,
nearest to but no larger in magnitude than the argument.
Returns

3 Thetruncfunctions return the truncated integer value.

```
§7.12.9.8 Library 233
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.12.10 Remainder functions

```
7.12.10.1 Thefmodfunctions
Synopsis
```
1 #include <math.h>
double fmod(double x, double y);
float fmodf(float x, float y);
long double fmodl(long double x, long double y);
Description

2 Thefmodfunctions compute the floating-point remainder ofx/y.

```
Returns
```
3 Thefmodfunctions return the valuex−ny, for some integernsuch that, ifyis nonzero,
the result has the same sign asxand magnitude less than the magnitude ofy.Ifyis zero,
whether a domain error occurs or thefmodfunctions return zero is implementation-
defined.
7.12.10.2 Theremainderfunctions
Synopsis

1 #include <math.h>
double remainder(double x, double y);
float remainderf(float x, float y);
long double remainderl(long double x, long double y);
Description

2 Theremainderfunctions compute the remainderxREMyrequired by IEC 60559.201)

```
Returns
```
3 Theremainderfunctions returnxREMy.

```
201) ‘‘When y≠0, the remainderr=x REMy is defined regardless of the rounding mode by the
mathematical relationr=x−ny, wherenis the integer nearest the exact value of x/y; whenever
|n−x/y|=1/2, thennis even. Thus, the remainder is always exact. Ifr=0, its sign shall be that of
x.’’ This definition is applicable for all implementations.
```
```
234 Library §7.12.10.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.10.3 Theremquofunctions
Synopsis
```
1 #include <math.h>
double remquo(double x, double y, int *quo);
float remquof(float x, float y, int *quo);
long double remquol(long double x, long double y,
int *quo);
Description

2 Theremquofunctions compute the same remainder as theremainderfunctions. In
the object pointed to byquothey store a value whose sign is the sign ofx/yand whose
magnitude is congruent modulo 2nto the magnitude of the integral quotient ofx/y, where
nis an implementation-defined integer greater than or equal to 3.
Returns

3 Theremquofunctions returnxREMy.

### 7.12.11 Manipulation functions

```
7.12.11.1 Thecopysignfunctions
Synopsis
```
1 #include <math.h>
double copysign(double x, double y);
float copysignf(float x, float y);
long double copysignl(long double x, long double y);
Description

2 Thecopysignfunctions produce a value with the magnitude ofxand the sign ofy.
They produce a NaN (with the sign of y)ifx is a NaN. On implementations that
represent a signed zero but do not treat negative zero consistently in arithmetic
operations, thecopysignfunctions regard the sign of zero as positive.
Returns

3 Thecopysignfunctions return a value with the magnitude ofxand the sign ofy.

```
§7.12.11.1 Library 235
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.12.11.2 Thenanfunctions
Synopsis
```
1 #include <math.h>
double nan(const char *tagp);
float nanf(const char *tagp);
long double nanl(const char *tagp);
Description

2 The call nan("n-char-sequence") is equivalent to strtod("NAN(n-char-
sequence)", (char**) NULL); the call nan("") is equivalent to
strtod("NAN()", (char**) NULL).Iftagp does not point to an n-char
sequence or an empty string, the call is equivalent tostrtod("NAN", (char**)
NULL). Calls tonanfandnanlare equivalent to the corresponding calls tostrtof
andstrtold.
Returns

3 Thenanfunctions return a quiet NaN, if available, with content indicated throughtagp.
If the implementation does not support quiet NaNs, the functions return zero.
Forward references: thestrtod,strtof, andstrtoldfunctions (7.20.1.3).
7.12.11.3 Thenextafterfunctions
Synopsis

1 #include <math.h>
double nextafter(double x, double y);
float nextafterf(float x, float y);
long double nextafterl(long double x, long double y);
Description

2 Thenextafterfunctions determine the next representable value, in the type of the
function, afterxin the direction ofy, wherexandyare first converted to the type of the
function.202) Thenextafterfunctions returnyifxequalsy. A range error may occur
if the magnitude of x is the largest finite value representable in the type and the result is
infinite or not representable in the type.
Returns

3 Thenextafterfunctions return the next representable value in the specified format
afterxin the direction ofy.

```
202) The argument values are converted to the type of the function, even by a macro implementation of the
function.
```
```
236 Library §7.12.11.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.12.11.4 Thenexttowardfunctions
Synopsis
```
1 #include <math.h>
double nexttoward(double x, long double y);
float nexttowardf(float x, long double y);
long double nexttowardl(long double x, long double y);
Description

2 Thenexttowardfunctions are equivalent to thenextafterfunctions except that the
second parameter has typelong doubleand the functions returnyconverted to the
type of the function ifxequalsy.203)

### 7.12.12 Maximum, minimum, and positive difference functions

```
7.12.12.1 Thefdimfunctions
Synopsis
```
1 #include <math.h>
double fdim(double x, double y);
float fdimf(float x, float y);
long double fdiml(long double x, long double y);
Description

2 Thefdimfunctions determine thepositive differencebetween their arguments:

```



```
```
x−y
+ 0
```
```
ifx>y
ifx≤y
```
```
A range error may occur.
Returns
```
3 Thefdimfunctions return the positive difference value.

```
7.12.12.2 Thefmaxfunctions
Synopsis
```
1 #include <math.h>
double fmax(double x, double y);
float fmaxf(float x, float y);
long double fmaxl(long double x, long double y);

```
203) The result of thenexttowardfunctions is determined in the type of the function, without loss of
range or precision in a floating second argument.
```
```
§7.12.12.2 Library 237
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thefmaxfunctions determine the maximum numeric value of their arguments.204)

```
Returns
```
3 Thefmaxfunctions return the maximum numeric value of their arguments.

```
7.12.12.3 Thefminfunctions
Synopsis
```
1 #include <math.h>
double fmin(double x, double y);
float fminf(float x, float y);
long double fminl(long double x, long double y);
Description

2 Thefminfunctions determine the minimum numeric value of their arguments.205)

```
Returns
```
3 Thefminfunctions return the minimum numeric value of their arguments.

### 7.12.13 Floating multiply-add

```
7.12.13.1 Thefmafunctions
Synopsis
```
1 #include <math.h>
double fma(double x, double y, double z);
float fmaf(float x, float y, float z);
long double fmal(long double x, long double y,
long double z);
Description

2 Thefmafunctions compute (x×y)+z, rounded as one ternary operation: they compute
the value (as if) to infinite precision and round once to the result format, according to the
rounding mode characterized by the value ofFLT_ROUNDS.
Returns

3 Thefmafunctions return (x×y)+z, rounded as one ternary operation.

```
204) NaN arguments are treated as missing data: if one argument is a NaN and the other numeric, then the
fmaxfunctions choose the numeric value. See F.9.9.2.
205) Thefminfunctions are analogous to thefmaxfunctions in their treatment of NaNs.
```
```
238 Library §7.12.13.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.12.14 Comparison macros

1 The relational and equality operators support the usual mathematical relationships
between numeric values. For any ordered pair of numeric values exactly one of the
relationships —less,greater, andequal— is true. Relational operators may raise the
‘‘invalid’’ floating-point exception when argument values are NaNs. For a NaN and a
numeric value, or for two NaNs, just theunorderedrelationship is true.206) The following
subclauses provide macros that arequiet(non floating-point exception raising) versions
of the relational operators, and other comparison macros that facilitate writing efficient
code that accounts for NaNs without suffering the ‘‘invalid’’ floating-point exception. In
the synopses in this subclause, real-floating indicates that the argument shall be an
expression of real floating type.
7.12.14.1 Theisgreatermacro
Synopsis

1 #include <math.h>
int isgreater(real-floating x, real-floating y);
Description

2 Theisgreatermacro determines whether its first argument is greater than its second
argument. The value ofisgreater(x, y)is always equal to(x) > (y); howev er,
unlike(x) > (y),isgreater(x, y)does not raise the ‘‘invalid’’ floating-point
exception whenxandyare unordered.
Returns

3 Theisgreatermacro returns the value of(x) > (y).

```
7.12.14.2 Theisgreaterequalmacro
Synopsis
```
1 #include <math.h>
int isgreaterequal(real-floating x, real-floating y);
Description

2 Theisgreaterequalmacro determines whether its first argument is greater than or
equal to its second argument. The value ofisgreaterequal(x, y)is always equal
to(x) >= (y); howev er, unlike(x) >= (y),isgreaterequal(x, y)does
not raise the ‘‘invalid’’ floating-point exception whenxandyare unordered.

```
206) IEC 60559 requires that the built-in relational operators raise the ‘‘invalid’’ floating-point exception if
the operands compare unordered, as an error indicator for programs written without consideration of
NaNs; the result in these cases is false.
```
```
§7.12.14.2 Library 239
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Theisgreaterequalmacro returns the value of(x) >= (y).

```
7.12.14.3 Theislessmacro
Synopsis
```
1 #include <math.h>
int isless(real-floating x, real-floating y);
Description

2 The isless macro determines whether its first argument is less than its second
argument. The value of isless(x, y)is always equal to (x) < (y); howev er,
unlike (x) < (y), isless(x, y) does not raise the ‘‘invalid’’ floating-point
exception whenxandyare unordered.
Returns

3 Theislessmacro returns the value of(x) < (y).

```
7.12.14.4 Theislessequalmacro
Synopsis
```
1 #include <math.h>
int islessequal(real-floating x, real-floating y);
Description

2 Theislessequalmacro determines whether its first argument is less than or equal to
its second argument. The value of islessequal(x, y) is always equal to
(x) <= (y); howev er, unlike(x) <= (y),islessequal(x, y)does not raise
the ‘‘invalid’’ floating-point exception whenxandyare unordered.
Returns

3 Theislessequalmacro returns the value of(x) <= (y).

```
7.12.14.5 Theislessgreatermacro
Synopsis
```
1 #include <math.h>
int islessgreater(real-floating x, real-floating y);
Description

2 The islessgreater macro determines whether its first argument is less than or
greater than its second argument. Theislessgreater(x, y)macro is similar to
(x) < (y) || (x) > (y); howev er, islessgreater(x, y)does not raise
the ‘‘invalid’’ floating-point exception whenxandyare unordered (nor does it evaluatex
andytwice).
240 Library §7.12.14.5


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Theislessgreatermacro returns the value of(x) < (y) || (x) > (y).

```
7.12.14.6 Theisunorderedmacro
Synopsis
```
1 #include <math.h>
int isunordered(real-floating x, real-floating y);
Description

2 Theisunorderedmacro determines whether its arguments are unordered.

```
Returns
```
3 Theisunorderedmacro returns 1 if its arguments are unordered and 0 otherwise.

```
§7.12.14.6 Library 241
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.13 Nonlocal jumps<setjmp.h>

1 The header <setjmp.h>defines the macrosetjmp, and declares one function and
one type, for bypassing the normal function call and return discipline.207)

2 The type declared is

```
jmp_buf
which is an array type suitable for holding the information needed to restore a calling
environment. The environment of a call to thesetjmpmacro consists of information
sufficient for a call to thelongjmpfunction to return execution to the correct block and
invocation of that block, were it called recursively. It does not include the state of the
floating-point status flags, of open files, or of any other component of the abstract
machine.
```
3 It is unspecified whether setjmp is a macro or an identifier declared with external
linkage. If a macro definition is suppressed in order to access an actual function, or a
program defines an external identifier with the namesetjmp, the behavior is undefined.

### 7.13.1 Save calling environment

```
7.13.1.1 Thesetjmpmacro
Synopsis
```
1 #include <setjmp.h>
int setjmp(jmp_buf env);
Description

2 Thesetjmpmacro saves its calling environment in itsjmp_bufargument for later use
by thelongjmpfunction.
Returns

3 If the return is from a direct invocation, thesetjmpmacro returns the value zero. If the
return is from a call to thelongjmp function, thesetjmpmacro returns a nonzero
value.
Environmental limits

4 An invocation of thesetjmpmacro shall appear only in one of the following contexts:

```
— the entire controlling expression of a selection or iteration statement;
```
```
207) These functions are useful for dealing with unusual conditions encountered in a low-level function of
a program.
```
```
242 Library §7.13.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— one operand of a relational or equality operator with the other operand an integer
constant expression, with the resulting expression being the entire controlling
expression of a selection or iteration statement;
— the operand of a unary !operator with the resulting expression being the entire
controlling expression of a selection or iteration statement; or
— the entire expression of an expression statement (possibly cast tovoid).
```
5 If the invocation appears in any other context, the behavior is undefined.

### 7.13.2 Restore calling environment

```
7.13.2.1 Thelongjmpfunction
Synopsis
```
1 #include <setjmp.h>
void longjmp(jmp_buf env, int val);
Description

2 Thelongjmpfunction restores the environment saved by the most recent invocation of
the setjmp macro in the same invocation of the program with the corresponding
jmp_bufargument. If there has been no such invocation, or if the function containing
the invocation of thesetjmpmacro has terminated execution208)in the interim, or if the
invocation of the setjmpmacro was within the scope of an identifier with variably
modified type and execution has left that scope in the interim, the behavior is undefined.

3 All accessible objects have values, and all other components of the abstract machine209)
have state, as of the time thelongjmpfunction was called, except that the values of
objects of automatic storage duration that are local to the function containing the
invocation of the correspondingsetjmpmacro that do not have volatile-qualified type
and have been changed between the setjmp invocation and longjmp call are
indeterminate.
Returns

4 After longjmp is completed, program execution continues as if the corresponding
invocation of the setjmpmacro had just returned the value specified by val. The
longjmpfunction cannot cause thesetjmpmacro to return the value 0; ifvalis 0,
thesetjmpmacro returns the value 1.

```
208) For example, by executing areturnstatement or because anotherlongjmpcall has caused a
transfer to asetjmpinvocation in a function earlier in the set of nested calls.
209) This includes, but is not limited to, the floating-point status flags and the state of open files.
```
```
§7.13.2.1 Library 243
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
5 EXAMPLE Thelongjmpfunction that returns control back to the point of thesetjmpinvocation
might cause memory associated with a variable length array object to be squandered.
#include <setjmp.h>
jmp_buf buf;
void g(int n);
void h(int n);
int n = 6;
void f(void)
{
int x[n]; // valid:fis not terminated
setjmp(buf);
g(n);
}
void g(int n)
{
int a[n]; // amay remain allocated
h(n);
}
void h(int n)
{
int b[n]; // bmay remain allocated
longjmp(buf, 2); // might cause memory loss
}

```
244 Library §7.13.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.14 Signal handling<signal.h>

1 The header<signal.h>declares a type and two functions and defines several macros,
for handling varioussignals(conditions that may be reported during program execution).

2 The type defined is

```
sig_atomic_t
which is the (possibly volatile-qualified) integer type of an object that can be accessed as
an atomic entity, even in the presence of asynchronous interrupts.
```
3 The macros defined are

```
SIG_DFL
SIG_ERR
SIG_IGN
which expand to constant expressions with distinct values that have type compatible with
the second argument to, and the return value of, thesignalfunction, and whose values
compare unequal to the address of any declarable function; and the following, which
expand to positive integer constant expressions with typeintand distinct values that are
the signal numbers, each corresponding to the specified condition:
SIGABRT abnormal termination, such as is initiated by theabortfunction
SIGFPE an erroneous arithmetic operation, such as zero divide or an operation
resulting in overflow
SIGILL detection of an invalid function image, such as an invalid instruction
SIGINT receipt of an interactive attention signal
SIGSEGV an invalid access to storage
SIGTERM a termination request sent to the program
```
4 An implementation need not generate any of these signals, except as a result of explicit
calls to theraisefunction. Additional signals and pointers to undeclarable functions,
with macro definitions beginning, respectively, with the letters SIGand an uppercase
letter or with SIG_ and an uppercase letter,210) may also be specified by the
implementation. The complete set of signals, their semantics, and their default handling
is implementation-defined; all signal numbers shall be positive.

```
210) See ‘‘future library directions’’ (7.26.9). The names of the signal numbers reflect the following terms
(respectively): abort, floating-point exception, illegal instruction, interrupt, segmentation violation,
and termination.
```
```
§7.14 Library 245
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.14.1 Specify signal handling

```
7.14.1.1 Thesignalfunction
Synopsis
```
1 #include <signal.h>
void (*signal(int sig, void (*func)(int)))(int);
Description

2 Thesignalfunction chooses one of three ways in which receipt of the signal number
sigis to be subsequently handled. If the value offuncisSIG_DFL, default handling
for that signal will occur. If the value offuncisSIG_IGN, the signal will be ignored.
Otherwise, funcshall point to a function to be called when that signal occurs. An
invocation of such a function because of a signal, or (recursively) of any further functions
called by that invocation (other than functions in the standard library), is called asignal
handler.

3 When a signal occurs and func points to a function, it is implementation-defined
whether the equivalent of signal(sig, SIG_DFL); is executed or the
implementation prevents some implementation-defined set of signals (at least including
sig) from occurring until the current signal handling has completed; in the case of
SIGILL, the implementation may alternatively define that no action is taken. Then the
equivalent of(*func)(sig);is executed. If and when the function returns, if the
value of sigisSIGFPE,SIGILL, SIGSEGV, or any other implementation-defined
value corresponding to a computational exception, the behavior is undefined; otherwise
the program will resume execution at the point it was interrupted.

4 If the signal occurs as the result of calling theabortorraisefunction, the signal
handler shall not call theraisefunction.

5 If the signal occurs other than as the result of calling theabortorraisefunction, the
behavior is undefined if the signal handler refers to any object with static storage duration
other than by assigning a value to an object declared asvolatile sig_atomic_t,or
the signal handler calls any function in the standard library other than the abort
function, the_Exitfunction, or thesignalfunction with the first argument equal to
the signal number corresponding to the signal that caused the invocation of the handler.
Furthermore, if such a call to thesignalfunction results in aSIG_ERRreturn, the
value oferrnois indeterminate.211)

6 At program startup, the equivalent of

```
signal(sig, SIG_IGN);
```
```
211) If any signal is generated by an asynchronous signal handler, the behavior is undefined.
```
```
246 Library §7.14.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
may be executed for some signals selected in an implementation-defined manner; the
equivalent of
signal(sig, SIG_DFL);
is executed for all other signals defined by the implementation.
```
7 The implementation shall behave as if no library function calls thesignalfunction.

```
Returns
```
8 If the request can be honored, thesignalfunction returns the value offuncfor the
most recent successful call tosignalfor the specified signalsig. Otherwise, a value of
SIG_ERRis returned and a positive value is stored inerrno.
Forward references: theabortfunction (7.20.4.1), theexitfunction (7.20.4.3), the
_Exitfunction (7.20.4.4).

### 7.14.2 Send signal

```
7.14.2.1 Theraisefunction
Synopsis
```
1 #include <signal.h>
int raise(int sig);
Description

2 Theraisefunction carries out the actions described in 7.14.1.1 for the signalsig.Ifa
signal handler is called, theraisefunction shall not return until after the signal handler
does.
Returns

3 Theraisefunction returns zero if successful, nonzero if unsuccessful.

```
§7.14.2.1 Library 247
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.15 Variable arguments<stdarg.h>

1 The header <stdarg.h> declares a type and defines four macros, for advancing
through a list of arguments whose number and types are not known to the called function
when it is translated.

2 A function may be called with a variable number of arguments of varying types. As
described in 6.9.1, its parameter list contains one or more parameters. The rightmost
parameter plays a special role in the access mechanism, and will be designatedparmNin
this description.

3 The type declared is

```
va_list
which is an object type suitable for holding information needed by the macros
va_start,va_arg,va_end, andva_copy. If access to the varying arguments is
desired, the called function shall declare an object (generally referred to asapin this
subclause) having type va_list. The object ap may be passed as an argument to
another function; if that function invokes theva_argmacro with parameterap, the
value ofapin the calling function is indeterminate and shall be passed to theva_end
macro prior to any further reference toap.212)
```
### 7.15.1 Variable argument list access macros

1 Theva_startandva_argmacros described in this subclause shall be implemented
as macros, not functions. It is unspecified whetherva_copyandva_endare macros or
identifiers declared with external linkage. If a macro definition is suppressed in order to
access an actual function, or a program defines an external identifier with the same name,
the behavior is undefined. Each invocation of theva_startandva_copy macros
shall be matched by a corresponding invocation of the va_end macro in the same
function.
7.15.1.1 Theva_argmacro
Synopsis

1 #include <stdarg.h>
type va_arg(va_list ap, type);
Description

2 Theva_argmacro expands to an expression that has the specified type and the value of
the next argument in the call. The parameter ap shall have been initialized by the
va_start or va_copy macro (without an intervening invocation of the va_end

```
212) It is permitted to create a pointer to ava_listand pass that pointer to another function, in which
case the original function may make further use of the original list after the other function returns.
```
```
248 Library §7.15.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
macro for the sameap). Each invocation of theva_argmacro modifiesapso that the
values of successive arguments are returned in turn. The parametertypeshall be a type
name specified such that the type of a pointer to an object that has the specified type can
be obtained simply by postfixing a*totype. If there is no actual next argument, or if
typeis not compatible with the type of the actual next argument (as promoted according
to the default argument promotions), the behavior is undefined, except for the following
cases:
— one type is a signed integer type, the other type is the corresponding unsigned integer
type, and the value is representable in both types;
— one type is pointer to void and the other is a pointer to a character type.
Returns
```
3 The first invocation of theva_argmacro after that of theva_startmacro returns the
value of the argument after that specified byparmN. Successive inv ocations return the
values of the remaining arguments in succession.
7.15.1.2 Theva_copymacro
Synopsis

1 #include <stdarg.h>
void va_copy(va_list dest, va_list src);
Description

2 Theva_copymacro initializesdestas a copy ofsrc,asiftheva_startmacro had
been applied todestfollowed by the same sequence of uses of theva_argmacro as
had previously been used to reach the present state ofsrc. Neither theva_copynor
va_start macro shall be invoked to reinitialize dest without an intervening
invocation of theva_endmacro for the samedest.
Returns

3 Theva_copymacro returns no value.

```
7.15.1.3 Theva_endmacro
Synopsis
```
1 #include <stdarg.h>
void va_end(va_list ap);
Description

2 The va_end macro facilitates a normal return from the function whose variable
argument list was referred to by the expansion of theva_startmacro, or the function
containing the expansion of theva_copymacro, that initialized theva_list ap. The
va_endmacro may modifyapso that it is no longer usable (without being reinitialized

```
§7.15.1.3 Library 249
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
by theva_startorva_copymacro). If there is no corresponding invocation of the
va_startor va_copymacro, or if the va_endmacro is not invoked before the
return, the behavior is undefined.
Returns
```
3 Theva_endmacro returns no value.

```
7.15.1.4 Theva_startmacro
Synopsis
```
1 #include <stdarg.h>
void va_start(va_list ap, parmN);
Description

2 Theva_startmacro shall be invoked before any access to the unnamed arguments.

3 Theva_startmacro initializesapfor subsequent use by theva_argandva_end
macros. Neither theva_startnorva_copymacro shall be invoked to reinitializeap
without an intervening invocation of theva_endmacro for the sameap.

4 The parameter parmN is the identifier of the rightmost parameter in the variable
parameter list in the function definition (the one just before the, ...). If the parameter
parmNis declared with theregisterstorage class, with a function or array type, or
with a type that is not compatible with the type that results after application of the default
argument promotions, the behavior is undefined.
Returns

5 Theva_startmacro returns no value.

6 EXAMPLE The functionf1gathers into an array a list of arguments that are pointers to strings (but not
more thanMAXARGSarguments), then passes the array as a single argument to functionf2. The number of
pointers is specified by the first argument tof1.
#include <stdarg.h>
#define MAXARGS 31
void f1(int n_ptrs, ...)
{
va_list ap;
char *array[MAXARGS];
int ptr_no = 0;

```
250 Library §7.15.1.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
if (n_ptrs > MAXARGS)
n_ptrs = MAXARGS;
va_start(ap, n_ptrs);
while (ptr_no < n_ptrs)
array[ptr_no++] = va_arg(ap, char *);
va_end(ap);
f2(n_ptrs, array);
}
Each call tof1is required to have visible the definition of the function or a declaration such as
void f1(int, ...);
```
7 The functionf3is similar, but saves the status of the variable argument list after the indicated number of
arguments; afterf2has been called once with the whole list, the trailing part of the list is gathered again
and passed to functionf4.
#include <stdarg.h>
#define MAXARGS 31
void f3(int n_ptrs, int f4_after, ...)
{
va_list ap, ap_save;
char *array[MAXARGS];
int ptr_no = 0;
if (n_ptrs > MAXARGS)
n_ptrs = MAXARGS;
va_start(ap, n_ptrs);
while (ptr_no < n_ptrs) {
array[ptr_no++] = va_arg(ap, char *);
if (ptr_no == f4_after)
va_copy(ap_save, ap);
}
va_end(ap);
f2(n_ptrs, array);
// Now process the saved copy.
n_ptrs -= f4_after;
ptr_no = 0;
while (ptr_no < n_ptrs)
array[ptr_no++] = va_arg(ap_save, char *);
va_end(ap_save);
f4(n_ptrs, array);
}

```
§7.15.1.4 Library 251
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.16 Boolean type and values<stdbool.h>

1 The header<stdbool.h>defines four macros.

2 The macro

```
bool
expands to_Bool.
```
3 The remaining three macros are suitable for use in#ifpreprocessing directives. They
are
true
which expands to the integer constant 1,
false
which expands to the integer constant 0, and
__bool_true_false_are_defined
which expands to the integer constant 1.

4 Notwithstanding the provisions of 7.1.3, a program may undefine and perhaps then
redefine the macrosbool,true, andfalse.213)

```
213) See ‘‘future library directions’’ (7.26.7).
```
```
252 Library §7.16
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.17 Common definitions<stddef.h>

1 The following types and macros are defined in the standard header<stddef.h>. Some
are also defined in other headers, as noted in their respective subclauses.

2 The types are

```
ptrdiff_t
which is the signed integer type of the result of subtracting two pointers;
size_t
which is the unsigned integer type of the result of thesizeofoperator; and
wchar_t
which is an integer type whose range of values can represent distinct codes for all
members of the largest extended character set specified among the supported locales; the
null character shall have the code value zero and each member of the basic character set
shall have a code value equal to its value when used as the lone character in an integer
character constant.
```
3 The macros are

```
NULL
which expands to an implementation-defined null pointer constant; and
offsetof(type, member-designator)
which expands to an integer constant expression that has typesize_t, the value of
which is the offset in bytes, to the structure member (designated bymember-designator),
from the beginning of its structure (designated bytype). The type and member designator
shall be such that given
static type t;
then the expression&(t.member-designator)evaluates to an address constant. (If the
specified member is a bit-field, the behavior is undefined.)
Forward references: localization (7.11).
```
```
§7.17 Library 253
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.18 Integer types<stdint.h>

1 The header<stdint.h>declares sets of integer types having specified widths, and
defines corresponding sets of macros.214) It also defines macros that specify limits of
integer types corresponding to types defined in other standard headers.

2 Types are defined in the following categories:

```
— integer types having certain exact widths;
— integer types having at least certain specified widths;
— fastest integer types having at least certain specified widths;
— integer types wide enough to hold pointers to objects;
— integer types having greatest width.
(Some of these types may denote the same type.)
```
3 Corresponding macros specify limits of the declared types and construct suitable
constants.

4 For each type described herein that the implementation provides,215)<stdint.h>shall
declare that typedef name and define the associated macros. Conversely, for each type
described herein that the implementation does not provide, <stdint.h> shall not
declare that typedef name nor shall it define the associated macros. An implementation
shall provide those types described as ‘‘required’’, but need not provide any of the others
(described as ‘‘optional’’).

### 7.18.1 Integer types

1 When typedef names differing only in the absence or presence of the initialuare defined,
they shall denote corresponding signed and unsigned types as described in 6.2.5; an
implementation providing one of these corresponding types shall also provide the other.

2 In the following descriptions, the symbolNrepresents an unsigned decimal integer with
no leading zeros (e.g., 8 or 24, but not 04 or 048).

```
214) See ‘‘future library directions’’ (7.26.8).
215) Some of these types may denote implementation-defined extended integer types.
```
```
254 Library §7.18.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.18.1.1 Exact-width integer types
```
1 The typedef nameintN_tdesignates a signed integer type with widthN, no padding
bits, and a two’s complement representation. Thus,int8_tdenotes a signed integer
type with a width of exactly 8 bits.

2 The typedef nameuintN_tdesignates an unsigned integer type with widthN. Thus,
uint24_tdenotes an unsigned integer type with a width of exactly 24 bits.

3 These types are optional. However, if an implementation provides integer types with
widths of 8, 16, 32, or 64 bits, it shall define the corresponding typedef names.
7.18.1.2 Minimum-width integer types

1 The typedef nameint_leastN_tdesignates a signed integer type with a width of at
leastN, such that no signed integer type with lesser size has at least the specified width.
Thus,int_least32_tdenotes a signed integer type with a width of at least 32 bits.

2 The typedef nameuint_leastN_tdesignates an unsigned integer type with a width
of at leastN, such that no unsigned integer type with lesser size has at least the specified
width. Thus,uint_least16_tdenotes an unsigned integer type with a width of at
least 16 bits.

3 The following types are required:

```
int_least8_t
int_least16_t
int_least32_t
int_least64_t
```
```
uint_least8_t
uint_least16_t
uint_least32_t
uint_least64_t
All other types of this form are optional.
7.18.1.3 Fastest minimum-width integer types
```
1 Each of the following types designates an integer type that is usually fastest216)to operate
with among all integer types that have at least the specified width.

2 The typedef nameint_fastN_tdesignates the fastest signed integer type with a width
of at leastN. The typedef nameuint_fastN_tdesignates the fastest unsigned integer
type with a width of at leastN.

```
216) The designated type is not guaranteed to be fastest for all purposes; if the implementation has no clear
grounds for choosing one type over another, it will simply pick some integer type satisfying the
signedness and width requirements.
```
```
§7.18.1.3 Library 255
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 The following types are required:

```
int_fast8_t
int_fast16_t
int_fast32_t
int_fast64_t
```
```
uint_fast8_t
uint_fast16_t
uint_fast32_t
uint_fast64_t
All other types of this form are optional.
7.18.1.4 Integer types capable of holding object pointers
```
1 The following type designates a signed integer type with the property that any valid
pointer tovoidcan be converted to this type, then converted back to pointer tovoid,
and the result will compare equal to the original pointer:
intptr_t
The following type designates an unsigned integer type with the property that any valid
pointer tovoidcan be converted to this type, then converted back to pointer tovoid,
and the result will compare equal to the original pointer:
uintptr_t
These types are optional.
7.18.1.5 Greatest-width integer types

1 The following type designates a signed integer type capable of representing any value of
any signed integer type:
intmax_t
The following type designates an unsigned integer type capable of representing any value
of any unsigned integer type:
uintmax_t
These types are required.

### 7.18.2 Limits of specified-width integer types

1 The following object-like macros217)specify the minimum and maximum limits of the
types declared in<stdint.h>. Each macro name corresponds to a similar type name in
7.18.1.

2 Each instance of any defined macro shall be replaced by a constant expression suitable
for use in#ifpreprocessing directives, and this expression shall have the same type as
would an expression that is an object of the corresponding type converted according to

```
217) C++ implementations should define these macros only when__STDC_LIMIT_MACROSis defined
before<stdint.h>is included.
```
```
256 Library §7.18.2
```

©ISO/IEC ISO/IEC 9899:1999 (E)

the integer promotions. Its implementation-defined value shall be equal to or greater in
magnitude (absolute value) than the corresponding value given below, with the same sign,
except where stated to be exactly the given value.

7.18.2.1 Limits of exact-width integer types

— minimum values of exact-width signed integer types

```
INTN_MIN exactly −(2N−^1 )
```
— maximum values of exact-width signed integer types

```
INTN_MAX exactly 2N−^1 − 1
```
— maximum values of exact-width unsigned integer types

```
UINTN_MAX exactly 2N− 1
```
7.18.2.2 Limits of minimum-width integer types

— minimum values of minimum-width signed integer types

```
INT_LEASTN_MIN −(2N−^1 −1)
```
— maximum values of minimum-width signed integer types

```
INT_LEASTN_MAX 2 N−^1 − 1
```
— maximum values of minimum-width unsigned integer types

```
UINT_LEASTN_MAX 2 N− 1
```
7.18.2.3 Limits of fastest minimum-width integer types

— minimum values of fastest minimum-width signed integer types

```
INT_FASTN_MIN −(2N−^1 −1)
```
— maximum values of fastest minimum-width signed integer types

```
INT_FASTN_MAX 2 N−^1 − 1
```
— maximum values of fastest minimum-width unsigned integer types

```
UINT_FASTN_MAX 2 N− 1
```
7.18.2.4 Limits of integer types capable of holding object pointers

— minimum value of pointer-holding signed integer type

```
INTPTR_MIN −(2^15 −1)
```
— maximum value of pointer-holding signed integer type

```
INTPTR_MAX 215 − 1
```
§7.18.2.4 Library 257


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— maximum value of pointer-holding unsigned integer type
UINTPTR_MAX 216 − 1
7.18.2.5 Limits of greatest-width integer types
— minimum value of greatest-width signed integer type
INTMAX_MIN −(2^63 −1)
— maximum value of greatest-width signed integer type
INTMAX_MAX 263 − 1
— maximum value of greatest-width unsigned integer type
UINTMAX_MAX 264 − 1
```
### 7.18.3 Limits of other integer types

1 The following object-like macros218) specify the minimum and maximum limits of
integer types corresponding to types defined in other standard headers.

2 Each instance of these macros shall be replaced by a constant expression suitable for use
in#ifpreprocessing directives, and this expression shall have the same type as would an
expression that is an object of the corresponding type converted according to the integer
promotions. Its implementation-defined value shall be equal to or greater in magnitude
(absolute value) than the corresponding value given below, with the same sign.
— limits ofptrdiff_t
PTRDIFF_MIN −65535
PTRDIFF_MAX +65535
— limits ofsig_atomic_t
SIG_ATOMIC_MIN see below
SIG_ATOMIC_MAX see below
— limit ofsize_t
SIZE_MAX 65535
— limits ofwchar_t
WCHAR_MIN see below
WCHAR_MAX see below

```
218) C++ implementations should define these macros only when__STDC_LIMIT_MACROSis defined
before<stdint.h>is included.
```
```
258 Library §7.18.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— limits ofwint_t
WINT_MIN see below
WINT_MAX see below
```
3Ifsig_atomic_t (see 7.14) is defined as a signed integer type, the value of
SIG_ATOMIC_MINshall be no greater than −127 and the value ofSIG_ATOMIC_MAX
shall be no less than 127; otherwise,sig_atomic_tis defined as an unsigned integer
type, and the value of SIG_ATOMIC_MIN shall be 0 and the value of
SIG_ATOMIC_MAXshall be no less than 255.

4Ifwchar_t(see 7.17) is defined as a signed integer type, the value of WCHAR_MIN
shall be no greater than −127 and the value ofWCHAR_MAXshall be no less than 127;
otherwise, wchar_t is defined as an unsigned integer type, and the value of
WCHAR_MINshall be 0 and the value ofWCHAR_MAXshall be no less than 255.219)

5Ifwint_t(see 7.24) is defined as a signed integer type, the value ofWINT_MINshall
be no greater than −32767 and the value ofWINT_MAXshall be no less than 32767;
otherwise,wint_tis defined as an unsigned integer type, and the value ofWINT_MIN
shall be 0 and the value ofWINT_MAXshall be no less than 65535.

### 7.18.4 Macros for integer constants

1 The following function-like macros220) expand to integer constants suitable for
initializing objects that have integer types corresponding to types defined in
<stdint.h>. Each macro name corresponds to a similar type name in 7.18.1.2 or
7.18.1.5.

2 The argument in any instance of these macros shall be a decimal, octal, or hexadecimal
constant (as defined in 6.4.4.1) with a value that does not exceed the limits for the
corresponding type.
7.18.4.1 Macros for minimum-width integer constants

1 Each of the following macros expands to an integer constant having the value specified
by its argument and a type with at least the specified width.221)

2 The macroINTN_C(value)shall expand to a signed integer constant with the specified
value and type int_leastN_t. The macro UINTN_C(value) shall expand to an
unsigned integer constant with the specified value and type uint_leastN_t.For

```
219) The valuesWCHAR_MINandWCHAR_MAXdo not necessarily correspond to members of the extended
character set.
220) C++ implementations should define these macros only when __STDC_CONSTANT_MACROSis
defined before<stdint.h>is included.
221) For each name described in 7.18.1.2 that the implementation provides, the corresponding macro in
this subclause is required.
```
```
§7.18.4.1 Library 259
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
example, ifuint_least64_tis a name for the typeunsigned long long int,
thenUINT64_C(0x123)might expand to the integer constant0x123ULL.
7.18.4.2 Macros for greatest-width integer constants
```
1 The following macro expands to an integer constant having the value specified by its
argument and the typeintmax_t:
INTMAX_C(value)
The following macro expands to an integer constant having the value specified by its
argument and the typeuintmax_t:
UINTMAX_C(value)

```
260 Library §7.18.4.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.19 Input/output<stdio.h>

### 7.19.1 Introduction

1 The header<stdio.h>declares three types, several macros, and many functions for
performing input and output.

2 The types declared aresize_t(described in 7.17);

```
FILE
which is an object type capable of recording all the information needed to control a
stream, including its file position indicator, a pointer to its associated buffer (if any), an
error indicator that records whether a read/write error has occurred, and anend-of-file
indicatorthat records whether the end of the file has been reached; and
fpos_t
which is an object type other than an array type capable of recording all the information
needed to specify uniquely every position within a file.
```
3 The macros areNULL(described in 7.17);

```
_IOFBF
_IOLBF
_IONBF
which expand to integer constant expressions with distinct values, suitable for use as the
third argument to thesetvbuffunction;
BUFSIZ
which expands to an integer constant expression that is the size of the buffer used by the
setbuffunction;
EOF
which expands to an integer constant expression, with typeintand a negative value, that
is returned by several functions to indicateend-of-file, that is, no more input from a
stream;
FOPEN_MAX
which expands to an integer constant expression that is the minimum number of files that
the implementation guarantees can be open simultaneously;
FILENAME_MAX
which expands to an integer constant expression that is the size needed for an array of
char large enough to hold the longest file name string that the implementation
```
```
§7.19.1 Library 261
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
guarantees can be opened;222)
L_tmpnam
which expands to an integer constant expression that is the size needed for an array of
char large enough to hold a temporary file name string generated by thetmpnam
function;
SEEK_CUR
SEEK_END
SEEK_SET
which expand to integer constant expressions with distinct values, suitable for use as the
third argument to thefseekfunction;
TMP_MAX
which expands to an integer constant expression that is the maximum number of unique
file names that can be generated by thetmpnamfunction;
stderr
stdin
stdout
which are expressions of type ‘‘pointer to FILE’’ that point to the FILE objects
associated, respectively, with the standard error, input, and output streams.
```
4 The header<wchar.h>declares a number of functions useful for wide character input
and output. The wide character input/output functions described in that subclause
provide operations analogous to most of those described here, except that the
fundamental units internal to the program are wide characters. The external
representation (in the file) is a sequence of ‘‘generalized’’ multibyte characters, as
described further in 7.19.3.

5 The input/output functions are given the following collective terms:

```
— Thewide character input functions— those functions described in 7.24 that perform
input into wide characters and wide strings:fgetwc,fgetws,getwc,getwchar,
fwscanf,wscanf,vfwscanf, andvwscanf.
— Thewide character output functions— those functions described in 7.24 that perform
output from wide characters and wide strings: fputwc, fputws, putwc,
putwchar,fwprintf,wprintf,vfwprintf, andvwprintf.
```
```
222) If the implementation imposes no practical limit on the length of file name strings, the value of
FILENAME_MAXshould instead be the recommended size of an array intended to hold a file name
string. Of course, file name string contents are subject to other system-specific constraints; therefore
allpossible strings of lengthFILENAME_MAXcannot be expected to be opened successfully.
```
```
262 Library §7.19.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— Thewide character input/output functions— the union of theungetwcfunction, the
wide character input functions, and the wide character output functions.
— Thebyte input/output functions— those functions described in this subclause that
perform input/output: fgetc, fgets, fprintf, fputc, fputs, fread,
fscanf,fwrite,getc,getchar,gets,printf,putc,putchar, puts,
scanf,ungetc,vfprintf,vfscanf,vprintf, andvscanf.
Forward references: files (7.19.3), thefseekfunction (7.19.9.2), streams (7.19.2), the
tmpnamfunction (7.19.4.4),<wchar.h>(7.24).
```
### 7.19.2 Streams

1 Input and output, whether to or from physical devices such as terminals and tape drives,
or whether to or from files supported on structured storage devices, are mapped into
logical datastreams, whose properties are more uniform than their various inputs and
outputs. Two forms of mapping are supported, for text streams and for binary
streams.223)

2 A text stream is an ordered sequence of characters composed into lines, each line
consisting of zero or more characters plus a terminating new-line character. Whether the
last line requires a terminating new-line character is implementation-defined. Characters
may have to be added, altered, or deleted on input and output to conform to differing
conventions for representing text in the host environment. Thus, there need not be a one-
to-one correspondence between the characters in a stream and those in the external
representation. Data read in from a text stream will necessarily compare equal to the data
that were earlier written out to that stream only if: the data consist only of printing
characters and the control characters horizontal tab and new-line; no new-line character is
immediately preceded by space characters; and the last character is a new-line character.
Whether space characters that are written out immediately before a new-line character
appear when read in is implementation-defined.

3 A binary stream is an ordered sequence of characters that can transparently record
internal data. Data read in from a binary stream shall compare equal to the data that were
earlier written out to that stream, under the same implementation. Such a stream may,
however, hav e an implementation-defined number of null characters appended to the end
of the stream.

4 Each stream has anorientation. After a stream is associated with an external file, but
before any operations are performed on it, the stream is without orientation. Once a wide
character input/output function has been applied to a stream without orientation, the

```
223) An implementation need not distinguish between text streams and binary streams. In such an
implementation, there need be no new-line characters in a text stream nor any limit to the length of a
line.
```
```
§7.19.2 Library 263
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
stream becomes awide-oriented stream. Similarly, once a byte input/output function has
been applied to a stream without orientation, the stream becomes abyte-oriented stream.
Only a call to thefreopen function or thefwidefunction can otherwise alter the
orientation of a stream. (A successful call tofreopenremoves any orientation.)224)
```
5 Byte input/output functions shall not be applied to a wide-oriented stream and wide
character input/output functions shall not be applied to a byte-oriented stream. The
remaining stream operations do not affect, and are not affected by, a stream’s orientation,
except for the following additional restrictions:
— Binary wide-oriented streams have the file-positioning restrictions ascribed to both
text and binary streams.
— For wide-oriented streams, after a successful call to a file-positioning function that
leaves the file position indicator prior to the end-of-file, a wide character output
function can overwrite a partial multibyte character; any file contents beyond the
byte(s) written are henceforth indeterminate.

6 Each wide-oriented stream has an associatedmbstate_tobject that stores the current
parse state of the stream. A successful call tofgetposstores a representation of the
value of thismbstate_tobject as part of the value of thefpos_tobject. A later
successful call tofsetposusing the same storedfpos_tvalue restores the value of
the associatedmbstate_tobject as well as the position within the controlled stream.
Environmental limits

7 An implementation shall support text files with lines containing at least 254 characters,
including the terminating new-line character. The value of the macroBUFSIZshall be at
least 256.
Forward references: thefreopenfunction (7.19.5.4), thefwidefunction (7.24.3.5),
mbstate_t (7.25.1), the fgetpos function (7.19.9.1), the fsetpos function
(7.19.9.3).

```
224) The three predefined streamsstdin,stdout, andstderrare unoriented at program startup.
```
```
264 Library §7.19.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.19.3 Files

1 A stream is associated with an external file (which may be a physical device) byopening
a file, which may involvecreatinga new file. Creating an existing file causes its former
contents to be discarded, if necessary. If a file can support positioning requests (such as a
disk file, as opposed to a terminal), then a file position indicatorassociated with the
stream is positioned at the start (character number zero) of the file, unless the file is
opened with append mode in which case it is implementation-defined whether the file
position indicator is initially positioned at the beginning or the end of the file. The file
position indicator is maintained by subsequent reads, writes, and positioning requests, to
facilitate an orderly progression through the file.

2 Binary files are not truncated, except as defined in 7.19.5.3. Whether a write on a text
stream causes the associated file to be truncated beyond that point is implementation-
defined.

3 When a stream isunbuffered, characters are intended to appear from the source or at the
destination as soon as possible. Otherwise characters may be accumulated and
transmitted to or from the host environment as a block. When a stream isfully buffered,
characters are intended to be transmitted to or from the host environment as a block when
a buffer is filled. When a stream is line buffered, characters are intended to be
transmitted to or from the host environment as a block when a new-line character is
encountered. Furthermore, characters are intended to be transmitted as a block to the host
environment when a buffer is filled, when input is requested on an unbuffered stream, or
when input is requested on a line buffered stream that requires the transmission of
characters from the host environment. Support for these characteristics is
implementation-defined, and may be affected via thesetbufandsetvbuffunctions.

4 A file may be disassociated from a controlling stream byclosingthe file. Output streams
are flushed (any unwritten buffer contents are transmitted to the host environment) before
the stream is disassociated from the file. The value of a pointer to aFILEobject is
indeterminate after the associated file is closed (including the standard text streams).
Whether a file of zero length (on which no characters have been written by an output
stream) actually exists is implementation-defined.

5 The file may be subsequently reopened, by the same or another program execution, and
its contents reclaimed or modified (if it can be repositioned at its start). If the main
function returns to its original caller, or if theexitfunction is called, all open files are
closed (hence all output streams are flushed) before program termination. Other paths to
program termination, such as calling the abort function, need not close all files
properly.

6 The address of theFILEobject used to control a stream may be significant; a copy of a
FILEobject need not serve in place of the original.

```
§7.19.3 Library 265
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
7 At program startup, three text streams are predefined and need not be opened explicitly
— standard input (for reading conventional input), standard output (for writing
conventional output), and standard error(for writing diagnostic output). As initially
opened, the standard error stream is not fully buffered; the standard input and standard
output streams are fully buffered if and only if the stream can be determined not to refer
to an interactive device.

8 Functions that open additional (nontemporary) files require afile name, which is a string.
The rules for composing valid file names are implementation-defined. Whether the same
file can be simultaneously open multiple times is also implementation-defined.

9 Although both text and binary wide-oriented streams are conceptually sequences of wide
characters, the external file associated with a wide-oriented stream is a sequence of
multibyte characters, generalized as follows:
— Multibyte encodings within files may contain embedded null bytes (unlike multibyte
encodings valid for use internal to the program).
— A file need not begin nor end in the initial shift state.225)

10 Moreover, the encodings used for multibyte characters may differ among files. Both the
nature and choice of such encodings are implementation-defined.

11 The wide character input functions read multibyte characters from the stream and convert
them to wide characters as if they were read by successive calls to thefgetwcfunction.
Each conversion occurs as if by a call to thembrtowcfunction, with the conversion state
described by the stream’s own mbstate_t object. The byte input functions read
characters from the stream as if by successive calls to thefgetcfunction.

12 The wide character output functions convert wide characters to multibyte characters and
write them to the stream as if they were written by successive calls to the fputwc
function. Each conversion occurs as if by a call to thewcrtomb function, with the
conversion state described by the stream’s ownmbstate_tobject. The byte output
functions write characters to the stream as if by successive calls to thefputcfunction.

13 In some cases, some of the byte input/output functions also perform conversions between
multibyte characters and wide characters. These conversions also occur as if by calls to
thembrtowcandwcrtombfunctions.

14 An encoding error occurs if the character sequence presented to the underlying
mbrtowcfunction does not form a valid (generalized) multibyte character, or if the code
value passed to the underlyingwcrtombdoes not correspond to a valid (generalized)

```
225) Setting the file position indicator to end-of-file, as withfseek(file, 0, SEEK_END), has
undefined behavior for a binary stream (because of possible trailing null characters) or for any stream
with state-dependent encoding that does not assuredly end in the initial shift state.
```
```
266 Library §7.19.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
multibyte character. The wide character input/output functions and the byte input/output
functions store the value of the macroEILSEQinerrnoif and only if an encoding error
occurs.
Environmental limits
```
15 The value of FOPEN_MAX shall be at least eight, including the three standard text
streams.
Forward references: theexitfunction (7.20.4.3), thefgetcfunction (7.19.7.1), the
fopen function (7.19.5.3), the fputc function (7.19.7.3), the setbuf function
(7.19.5.5), the setvbuf function (7.19.5.6), the fgetwc function (7.24.3.1), the
fputwc function (7.24.3.3), conversion state (7.24.6), the mbrtowc function
(7.24.6.3.2), thewcrtombfunction (7.24.6.3.3).

### 7.19.4 Operations on files

```
7.19.4.1 Theremovefunction
Synopsis
```
1 #include <stdio.h>
int remove(const char *filename);
Description

2 Theremovefunction causes the file whose name is the string pointed to byfilename
to be no longer accessible by that name. A subsequent attempt to open that file using that
name will fail, unless it is created anew. If the file is open, the behavior of theremove
function is implementation-defined.
Returns

3 Theremovefunction returns zero if the operation succeeds, nonzero if it fails.

```
7.19.4.2 Therenamefunction
Synopsis
```
1 #include <stdio.h>
int rename(const char *old, const char *new);
Description

2 Therenamefunction causes the file whose name is the string pointed to byoldto be
henceforth known by the name given by the string pointed to bynew. The file named
oldis no longer accessible by that name. If a file named by the string pointed to bynew
exists prior to the call to therenamefunction, the behavior is implementation-defined.

```
§7.19.4.2 Library 267
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Therenamefunction returns zero if the operation succeeds, nonzero if it fails,226)in
which case if the file existed previously it is still known by its original name.
7.19.4.3 Thetmpfilefunction
Synopsis

1 #include <stdio.h>
FILE *tmpfile(void);
Description

2 Thetmpfilefunction creates a temporary binary file that is different from any other
existing file and that will automatically be removed when it is closed or at program
termination. If the program terminates abnormally, whether an open temporary file is
removed is implementation-defined. The file is opened for update with"wb+"mode.
Recommended practice
It should be possible to open at leastTMP_MAXtemporary files during the lifetime of the
program (this limit may be shared withtmpnam) and there should be no limit on the
number simultaneously open other than this limit and any limit on the number of open
files (FOPEN_MAX).
Returns

3 Thetmpfilefunction returns a pointer to the stream of the file that it created. If the file
cannot be created, thetmpfilefunction returns a null pointer.
Forward references: thefopenfunction (7.19.5.3).
7.19.4.4 Thetmpnamfunction
Synopsis

1 #include <stdio.h>
char *tmpnam(char *s);
Description

2 Thetmpnamfunction generates a string that is a valid file name and that is not the same
as the name of an existing file.227) The function is potentially capable of generating

```
226) Among the reasons the implementation may cause therenamefunction to fail are that the file is open
or that it is necessary to copy its contents to effectuate its renaming.
227) Files created using strings generated by thetmpnamfunction are temporary only in the sense that
their names should not collide with those generated by conventional naming rules for the
implementation. It is still necessary to use theremovefunction to remove such files when their use
is ended, and before program termination.
```
```
268 Library §7.19.4.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
TMP_MAXdifferent strings, but any or all of them may already be in use by existing files
and thus not be suitable return values.
```
3 Thetmpnamfunction generates a different string each time it is called.

4 The implementation shall behave as if no library function calls thetmpnamfunction.

```
Returns
```
5 If no suitable string can be generated, the tmpnam function returns a null pointer.
Otherwise, if the argument is a null pointer, thetmpnamfunction leaves its result in an
internal static object and returns a pointer to that object (subsequent calls to thetmpnam
function may modify the same object). If the argument is not a null pointer, it is assumed
to point to an array of at leastL_tmpnam chars; thetmpnamfunction writes its result
in that array and returns the argument as its value.
Environmental limits

6 The value of the macroTMP_MAXshall be at least 25.

### 7.19.5 File access functions

```
7.19.5.1 Thefclosefunction
Synopsis
```
1 #include <stdio.h>
int fclose(FILE *stream);
Description

2 A successful call to thefclosefunction causes the stream pointed to bystreamto be
flushed and the associated file to be closed. Any unwritten buffered data for the stream
are delivered to the host environment to be written to the file; any unread buffered data
are discarded. Whether or not the call succeeds, the stream is disassociated from the file
and any buffer set by thesetbuforsetvbuffunction is disassociated from the stream
(and deallocated if it was automatically allocated).
Returns

3 Thefclosefunction returns zero if the stream was successfully closed, orEOFif any
errors were detected.
7.19.5.2 Thefflushfunction
Synopsis

1 #include <stdio.h>
int fflush(FILE *stream);

```
§7.19.5.2 Library 269
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2Ifstream points to an output stream or an update stream in which the most recent
operation was not input, thefflushfunction causes any unwritten data for that stream
to be delivered to the host environment to be written to the file; otherwise, the behavior is
undefined.

3Ifstreamis a null pointer, thefflushfunction performs this flushing action on all
streams for which the behavior is defined above.
Returns

4 Thefflushfunction sets the error indicator for the stream and returnsEOFif a write
error occurs, otherwise it returns zero.
Forward references: thefopenfunction (7.19.5.3).
7.19.5.3 Thefopenfunction
Synopsis

1 #include <stdio.h>
FILE *fopen(const char * restrict filename,
const char * restrict mode);
Description

2 Thefopenfunction opens the file whose name is the string pointed to byfilename,
and associates a stream with it.

3 The argumentmodepoints to a string. If the string is one of the following, the file is
open in the indicated mode. Otherwise, the behavior is undefined.228)
r open text file for reading
w truncate to zero length or create text file for writing
a append; open or create text file for writing at end-of-file
rb open binary file for reading
wb truncate to zero length or create binary file for writing
ab append; open or create binary file for writing at end-of-file
r+ open text file for update (reading and writing)
w+ truncate to zero length or create text file for update
a+ append; open or create text file for update, writing at end-of-file

```
228) If the string begins with one of the above sequences, the implementation might choose to ignore the
remaining characters, or it might use them to select different kinds of a file (some of which might not
conform to the properties in 7.19.2).
```
```
270 Library §7.19.5.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
r+b or rb+open binary file for update (reading and writing)
w+b or wb+truncate to zero length or create binary file for update
a+b or ab+append; open or create binary file for update, writing at end-of-file
```
4 Opening a file with read mode ('r'as the first character in themodeargument) fails if
the file does not exist or cannot be read.

5 Opening a file with append mode ('a'as the first character in themodeargument)
causes all subsequent writes to the file to be forced to the then current end-of-file,
regardless of intervening calls to thefseekfunction. In some implementations, opening
a binary file with append mode ('b'as the second or third character in the above list of
modeargument values) may initially position the file position indicator for the stream
beyond the last data written, because of null character padding.

6 When a file is opened with update mode ('+'as the second or third character in the
above list ofmodeargument values), both input and output may be performed on the
associated stream. However, output shall not be directly followed by input without an
intervening call to the fflush function or to a file positioning function (fseek,
fsetpos,orrewind), and input shall not be directly followed by output without an
intervening call to a file positioning function, unless the input operation encounters end-
of-file. Opening (or creating) a text file with update mode may instead open (or create) a
binary stream in some implementations.

7 When opened, a stream is fully buffered if and only if it can be determined not to refer to
an interactive device. The error and end-of-file indicators for the stream are cleared.
Returns

8 Thefopenfunction returns a pointer to the object controlling the stream. If the open
operation fails,fopenreturns a null pointer.
Forward references: file positioning functions (7.19.9).
7.19.5.4 Thefreopenfunction
Synopsis

1 #include <stdio.h>
FILE *freopen(const char * restrict filename,
const char * restrict mode,
FILE * restrict stream);
Description

2 Thefreopenfunction opens the file whose name is the string pointed to byfilename
and associates the stream pointed to bystreamwith it. Themodeargument is used just

```
§7.19.5.4 Library 271
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
as in thefopenfunction.229)
```
3Iffilenameis a null pointer, thefreopenfunction attempts to change the mode of
the stream to that specified bymode, as if the name of the file currently associated with
the stream had been used. It is implementation-defined which changes of mode are
permitted (if any), and under what circumstances.

4 Thefreopenfunction first attempts to close any file that is associated with the specified
stream. Failure to close the file is ignored. The error and end-of-file indicators for the
stream are cleared.
Returns

5 Thefreopen function returns a null pointer if the open operation fails. Otherwise,
freopenreturns the value ofstream.
7.19.5.5 Thesetbuffunction
Synopsis

1 #include <stdio.h>
void setbuf(FILE * restrict stream,
char * restrict buf);
Description

2 Except that it returns no value, the setbuf function is equivalent to thesetvbuf
function invoked with the values_IOFBFformodeandBUFSIZforsize,or(ifbuf
is a null pointer), with the value_IONBFformode.
Returns

3 Thesetbuffunction returns no value.

```
Forward references: thesetvbuffunction (7.19.5.6).
7.19.5.6 Thesetvbuffunction
Synopsis
```
1 #include <stdio.h>
int setvbuf(FILE * restrict stream,
char * restrict buf,
int mode, size_t size);

```
229) The primary use of thefreopenfunction is to change the file associated with a standard text stream
(stderr,stdin,orstdout), as those identifiers need not be modifiable lvalues to which the value
returned by thefopenfunction may be assigned.
```
```
272 Library §7.19.5.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Thesetvbuffunction may be used only after the stream pointed to bystreamhas
been associated with an open file and before any other operation (other than an
unsuccessful call to setvbuf) is performed on the stream. The argument mode
determines howstreamwill be buffered, as follows:_IOFBFcauses input/output to be
fully buffered; _IOLBF causes input/output to be line buffered; _IONBF causes
input/output to be unbuffered. Ifbufis not a null pointer, the array it points to may be
used instead of a buffer allocated by thesetvbuffunction230)and the argumentsize
specifies the size of the array; otherwise, sizemay determine the size of a buffer
allocated by the setvbuf function. The contents of the array at any time are
indeterminate.
Returns

3 Thesetvbuffunction returns zero on success, or nonzero if an invalid value is given
formodeor if the request cannot be honored.

### 7.19.6 Formatted input/output functions

1 The formatted input/output functions shall behave as if there is a sequence point after the
actions associated with each specifier.231)
7.19.6.1 Thefprintffunction
Synopsis

1 #include <stdio.h>
int fprintf(FILE * restrict stream,
const char * restrict format, ...);
Description

2 Thefprintffunction writes output to the stream pointed to bystream, under control
of the string pointed to by format that specifies how subsequent arguments are
converted for output. If there are insufficient arguments for the format, the behavior is
undefined. If the format is exhausted while arguments remain, the excess arguments are
evaluated (as always) but are otherwise ignored. Thefprintffunction returns when
the end of the format string is encountered.

3 The format shall be a multibyte character sequence, beginning and ending in its initial
shift state. The format is composed of zero or more directives: ordinary multibyte
characters (not %), which are copied unchanged to the output stream; and conversion

```
230) The buffer has to have a lifetime at least as great as the open stream, so the stream should be closed
before a buffer that has automatic storage duration is deallocated upon block exit.
231) Thefprintffunctions perform writes to memory for the%nspecifier.
```
```
§7.19.6.1 Library 273
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
specifications, each of which results in fetching zero or more subsequent arguments,
converting them, if applicable, according to the corresponding conversion specifier, and
then writing the result to the output stream.
```
4 Each conversion specification is introduced by the character%. After the%, the following
appear in sequence:
— Zero or more flags (in any order) that modify the meaning of the conversion
specification.
— An optional minimumfield width. If the converted value has fewer characters than the
field width, it is padded with spaces (by default) on the left (or right, if the left
adjustment flag, described later, has been given) to the field width. The field width
takes the form of an asterisk*(described later) or a decimal integer.232)
— An optionalprecisionthat gives the minimum number of digits to appear for thed,i,
o,u,x, andXconversions, the number of digits to appear after the decimal-point
character fora,A,e,E,f, andFconversions, the maximum number of significant
digits for thegandGconversions, or the maximum number of bytes to be written for
sconversions. The precision takes the form of a period (.) followed either by an
asterisk*(described later) or by an optional decimal integer; if only the period is
specified, the precision is taken as zero. If a precision appears with any other
conversion specifier, the behavior is undefined.
— An optionallength modifierthat specifies the size of the argument.
—Aconversion specifiercharacter that specifies the type of conversion to be applied.

5 As noted above, a field width, or precision, or both, may be indicated by an asterisk. In
this case, an int argument supplies the field width or precision. The arguments
specifying field width, or precision, or both, shall appear (in that order) before the
argument (if any) to be converted. A negative field width argument is taken as a-flag
followed by a positive field width. A neg ative precision argument is taken as if the
precision were omitted.

6 The flag characters and their meanings are:

- The result of the conversion is left-justified within the field. (It is right-justified if
    this flag is not specified.)
+ The result of a signed conversion always begins with a plus or minus sign. (It
    begins with a sign only when a negative value is converted if this flag is not

```
232) Note that 0 is taken as a flag, not as the beginning of a field width.
```
```
274 Library §7.19.6.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
specified.)233)
space If the first character of a signed conversion is not a sign, or if a signed conversion
results in no characters, a space is prefixed to the result. If thespaceand+flags
both appear, thespaceflag is ignored.
# The result is converted to an ‘‘alternative form’’. Foroconversion, it increases
the precision, if and only if necessary, to force the first digit of the result to be a
zero (if the value and precision are both 0, a single 0 is printed). Forx(orX)
conversion, a nonzero result has0x(or0X) prefixed to it. Fora,A,e,E,f,F,g,
and G conversions, the result of converting a floating-point number always
contains a decimal-point character, even if no digits follow it. (Normally, a
decimal-point character appears in the result of these conversions only if a digit
follows it.) Forgand Gconversions, trailing zeros arenot removed from the
result. For other conversions, the behavior is undefined.
0 For d, i, o, u, x,X,a, A, e, E, f,F,g, and G conversions, leading zeros
(following any indication of sign or base) are used to pad to the field width rather
than performing space padding, except when converting an infinity or NaN. If the
0 and - flags both appear, the 0 flag is ignored. For d, i, o,u,x, andX
conversions, if a precision is specified, the 0 flag is ignored. For other
conversions, the behavior is undefined.
```
7 The length modifiers and their meanings are:

```
hh Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
signed charorunsigned charargument (the argument will have
been promoted according to the integer promotions, but its value shall be
converted tosigned charorunsigned charbefore printing); or that
a followingnconversion specifier applies to a pointer to asigned char
argument.
h Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
short intorunsigned short intargument (the argument will
have been promoted according to the integer promotions, but its value shall
be converted toshort intorunsigned short intbefore printing);
or that a followingnconversion specifier applies to a pointer to ashort
intargument.
l(ell) Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
long int or unsigned long int argument; that a following n
conversion specifier applies to a pointer to along intargument; that a
```
```
233) The results of all floating conversions of a negative zero, and of negative values that round to zero,
include a minus sign.
```
```
§7.19.6.1 Library 275
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
following c conversion specifier applies to a wint_t argument; that a
following s conversion specifier applies to a pointer to a wchar_t
argument; or has no effect on a followinga,A,e,E,f,F,g,orGconversion
specifier.
ll(ell-ell) Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
long long intorunsigned long long intargument; or that a
followingnconversion specifier applies to a pointer to along long int
argument.
j Specifies that a followingd,i,o,u,x,orXconversion specifier applies to
anintmax_toruintmax_targument; or that a followingnconversion
specifier applies to a pointer to anintmax_targument.
z Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
size_t or the corresponding signed integer type argument; or that a
followingnconversion specifier applies to a pointer to a signed integer type
corresponding tosize_targument.
t Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
ptrdiff_tor the corresponding unsigned integer type argument; or that a
following n conversion specifier applies to a pointer to a ptrdiff_t
argument.
L Specifies that a following a,A, e,E, f,F,g,orGconversion specifier
applies to along doubleargument.
If a length modifier appears with any conversion specifier other than as specified above,
the behavior is undefined.
```
8 The conversion specifiers and their meanings are:

```
d,i Theintargument is converted to signed decimal in the style[−]dddd. The
precision specifies the minimum number of digits to appear; if the value
being converted can be represented in fewer digits, it is expanded with
leading zeros. The default precision is 1. The result of converting a zero
value with a precision of zero is no characters.
o,u,x,X Theunsigned intargument is converted to unsigned octal (o), unsigned
decimal (u), or unsigned hexadecimal notation (xorX) in the styledddd; the
letters abcdef are used forxconversion and the letters ABCDEF forX
conversion. The precision specifies the minimum number of digits to appear;
if the value being converted can be represented in fewer digits, it is expanded
with leading zeros. The default precision is 1. The result of converting a
zero value with a precision of zero is no characters.
```
```
276 Library §7.19.6.1
```

©ISO/IEC ISO/IEC 9899:1999 (E)

f,F Adouble argument representing a floating-point number is converted to
decimal notation in the style[−]ddd.ddd, where the number of digits after
the decimal-point character is equal to the precision specification. If the
precision is missing, it is taken as 6; if the precision is zero and the#flag is
not specified, no decimal-point character appears. If a decimal-point
character appears, at least one digit appears before it. The value is rounded to
the appropriate number of digits.
Adoubleargument representing an infinity is converted in one of the styles
[-]inf or [-]infinity — which style is implementation-defined. A
double argument representing a NaN is converted in one of the styles
[-]nanor[-]nan(n-char-sequence)— which style, and the meaning of
anyn-char-sequence, is implementation-defined. TheFconversion specifier
produces INF,INFINITY,orNANinstead ofinf,infinity,ornan,
respectively.234)

e,E Adoubleargument representing a floating-point number is converted in the
style [−]d.ddde±dd, where there is one digit (which is nonzero if the
argument is nonzero) before the decimal-point character and the number of
digits after it is equal to the precision; if the precision is missing, it is taken as
6; if the precision is zero and the#flag is not specified, no decimal-point
character appears. The value is rounded to the appropriate number of digits.
The E conversion specifier produces a number with E instead of e
introducing the exponent. The exponent always contains at least two digits,
and only as many more digits as necessary to represent the exponent. If the
value is zero, the exponent is zero.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.

g,G Adoubleargument representing a floating-point number is converted in
stylefore(or in styleForEin the case of aGconversion specifier), with
the precision specifying the number of significant digits. If the precision is
zero, it is taken as 1. The style used depends on the value converted; stylee
(orE) is used only if the exponent resulting from such a conversion is less
than −4 or greater than or equal to the precision. Trailing zeros are removed
from the fractional portion of the result unless the # flag is specified; a
decimal-point character appears only if it is followed by a digit.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.

234) When applied to infinite and NaN values, the-,+, andspaceflag characters have their usual meaning;
the#and 0 flag characters have no effect.

§7.19.6.1 Library 277


ISO/IEC 9899:1999 (E) ©ISO/IEC

a,A Adoubleargument representing a floating-point number is converted in the
style [−]0xh.hhhhp±d, where there is one hexadecimal digit (which is
nonzero if the argument is a normalized floating-point number and is
otherwise unspecified) before the decimal-point character235)and the number
of hexadecimal digits after it is equal to the precision; if the precision is
missing andFLT_RADIXis a power of 2, then the precision is sufficient for
an exact representation of the value; if the precision is missing and
FLT_RADIX is not a power of 2, then the precision is sufficient to
distinguish236) values of type double, except that trailing zeros may be
omitted; if the precision is zero and the#flag is not specified, no decimal-
point character appears. The lettersabcdefare used foraconversion and
the lettersABCDEFforAconversion. TheAconversion specifier produces a
number withXandPinstead ofxandp. The exponent always contains at
least one digit, and only as many more digits as necessary to represent the
decimal exponent of 2. If the value is zero, the exponent is zero.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.

c If no l length modifier is present, theintargument is converted to an
unsigned char, and the resulting character is written.
If anllength modifier is present, thewint_targument is converted as if by
anlsconversion specification with no precision and an argument that points
to the initial element of a two-element array ofwchar_t, the first element
containing thewint_targument to thelcconversion specification and the
second a null wide character.

s If nollength modifier is present, the argument shall be a pointer to the initial
element of an array of character type.237) Characters from the array are
written up to (but not including) the terminating null character. If the
precision is specified, no more than that many bytes are written. If the
precision is not specified or is greater than the size of the array, the array shall
contain a null character.
If anllength modifier is present, the argument shall be a pointer to the initial

235) Binary implementations can choose the hexadecimal digit to the left of the decimal-point character so
that subsequent digits align to nibble (4-bit) boundaries.

236)The precisionpis sufficient to distinguish values of the source type if 16 p−^1 >bn wherebis
FLT_RADIXandnis the number of base-bdigits in the significand of the source type. A smallerp
might suffice depending on the implementation’s scheme for determining the digit to the left of the
decimal-point character.

237) No special provisions are made for multibyte characters.

278 Library §7.19.6.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
element of an array ofwchar_ttype. Wide characters from the array are
converted to multibyte characters (each as if by a call to the wcrtomb
function, with the conversion state described by an mbstate_t object
initialized to zero before the first wide character is converted) up to and
including a terminating null wide character. The resulting multibyte
characters are written up to (but not including) the terminating null character
(byte). If no precision is specified, the array shall contain a null wide
character. If a precision is specified, no more than that many bytes are
written (including shift sequences, if any), and the array shall contain a null
wide character if, to equal the multibyte character sequence length given by
the precision, the function would need to access a wide character one past the
end of the array. In no case is a partial multibyte character written.238)
p The argument shall be a pointer to void. The value of the pointer is
converted to a sequence of printing characters, in an implementation-defined
manner.
n The argument shall be a pointer to signed integer into which iswrittenthe
number of characters written to the output stream so far by this call to
fprintf. No argument is converted, but one is consumed. If the conversion
specification includes any flags, a field width, or a precision, the behavior is
undefined.
% A % character is written. No argument is converted. The complete
conversion specification shall be%%.
```
9 If a conversion specification is invalid, the behavior is undefined.239)If any argument is
not the correct type for the corresponding conversion specification, the behavior is
undefined.

10 In no case does a nonexistent or small field width cause truncation of a field; if the result
of a conversion is wider than the field width, the field is expanded to contain the
conversion result.

11 ForaandAconversions, ifFLT_RADIXis a power of 2, the value is correctly rounded
to a hexadecimal floating number with the given precision.
Recommended practice

12 IfFLT_RADIXis not a power of 2, the result should be one of the two adjacent numbers
in hexadecimal floating style with the given precision, with the extra stipulation that the
error should have a correct sign for the current rounding direction.

```
238) Redundant shift sequences may result if multibyte characters have a state-dependent encoding.
239) See ‘‘future library directions’’ (7.26.9).
```
```
§7.19.6.1 Library 279
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
13 Fore,E,f,F,g, andGconversions, if the number of significant decimal digits is at most
DECIMAL_DIG, then the result should be correctly rounded.240) If the number of
significant decimal digits is more thanDECIMAL_DIGbut the source value is exactly
representable with DECIMAL_DIG digits, then the result should be an exact
representation with trailing zeros. Otherwise, the source value is bounded by two
adjacent decimal stringsL<U, both havingDECIMAL_DIGsignificant digits; the value
of the resultant decimal stringDshould satisfyL≤D≤U, with the extra stipulation that
the error should have a correct sign for the current rounding direction.
Returns

14 Thefprintffunction returns the number of characters transmitted, or a negative value
if an output or encoding error occurred.
Environmental limits

15 The number of characters that can be produced by any single conversion shall be at least
4095.

16 EXAMPLE 1 To print a date and time in the form ‘‘Sunday, July 3, 10:02’’ followed byπto five decimal
places:
#include <math.h>
#include <stdio.h>
/* ... */
char *weekday, *month; // pointers to strings
int day, hour, min;
fprintf(stdout, "%s, %s %d, %.2d:%.2d\n",
weekday, month, day, hour, min);
fprintf(stdout, "pi = %.5f\n", 4 * atan(1.0));

17 EXAMPLE 2 In this example, multibyte characters do not have a state-dependent encoding, and the
members of the extended character set that consist of more than one byte each consist of exactly two bytes,
the first of which is denoted here by a and the second by an uppercase letter.

18 Given the following wide string with length seven,

```
static wchar_t wstr[] = L" X Yabc Z W";
the seven calls
fprintf(stdout, "|1234567890123|\n");
fprintf(stdout, "|%13ls|\n", wstr);
fprintf(stdout, "|%-13.9ls|\n", wstr);
fprintf(stdout, "|%13.10ls|\n", wstr);
fprintf(stdout, "|%13.11ls|\n", wstr);
fprintf(stdout, "|%13.15ls|\n", &wstr[2]);
fprintf(stdout, "|%13lc|\n", wstr[5]);
```
```
240) For binary-to-decimal conversion, the result format’s values are the numbers representable with the
given format specifier. The number of significant digits is determined by the format specifier, and in
the case of fixed-point conversion by the source value as well.
```
```
280 Library §7.19.6.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
will print the following seven lines:
|1234567890123|
|XYabc Z W|
|XYabc Z |
|XYabc Z|
|XYabc Z W|
|abc Z W|
|Z|
Forward references: conversion state (7.24.6), thewcrtombfunction (7.24.6.3.3).
7.19.6.2 Thefscanffunction
Synopsis
```
1 #include <stdio.h>
int fscanf(FILE * restrict stream,
const char * restrict format, ...);
Description

2 Thefscanffunction reads input from the stream pointed to bystream, under control
of the string pointed to byformatthat specifies the admissible input sequences and how
they are to be converted for assignment, using subsequent arguments as pointers to the
objects to receive the converted input. If there are insufficient arguments for the format,
the behavior is undefined. If the format is exhausted while arguments remain, the excess
arguments are evaluated (as always) but are otherwise ignored.

3 The format shall be a multibyte character sequence, beginning and ending in its initial
shift state. The format is composed of zero or more directives: one or more white-space
characters, an ordinary multibyte character (neither%nor a white-space character), or a
conversion specification. Each conversion specification is introduced by the character%.
After the%, the following appear in sequence:
— An optional assignment-suppressing character*.
— An optional nonzero decimal integer that specifies the maximum field width (in
characters).
— An optionallength modifierthat specifies the size of the receiving object.
—Aconversion specifiercharacter that specifies the type of conversion to be applied.

4 Thefscanffunction executes each directive of the format in turn. If a directive fails, as
detailed below, the function returns. Failures are described as input failures (due to the
occurrence of an encoding error or the unavailability of input characters), or matching
failures (due to inappropriate input).

5 A directive composed of white-space character(s) is executed by reading input up to the
first non-white-space character (which remains unread), or until no more characters can

```
§7.19.6.2 Library 281
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
be read.
```
6 A directive that is an ordinary multibyte character is executed by reading the next
characters of the stream. If any of those characters differ from the ones composing the
directive, the directive fails and the differing and subsequent characters remain unread.
Similarly, if end-of-file, an encoding error, or a read error prevents a character from being
read, the directive fails.

7 A directive that is a conversion specification defines a set of matching input sequences, as
described below for each specifier. A conversion specification is executed in the
following steps:

8 Input white-space characters (as specified by theisspacefunction) are skipped, unless
the specification includes a[,c,ornspecifier.241)

9 An input item is read from the stream, unless the specification includes annspecifier. An
input item is defined as the longest sequence of input characters which does not exceed
any specified field width and which is, or is a prefix of, a matching input sequence.242)
The first character, if any, after the input item remains unread. If the length of the input
item is zero, the execution of the directive fails; this condition is a matching failure unless
end-of-file, an encoding error, or a read error prevented input from the stream, in which
case it is an input failure.

10 Except in the case of a%specifier, the input item (or, in the case of a%ndirective, the
count of input characters) is converted to a type appropriate to the conversion specifier. If
the input item is not a matching sequence, the execution of the directive fails: this
condition is a matching failure. Unless assignment suppression was indicated by a*, the
result of the conversion is placed in the object pointed to by the first argument following
theformatargument that has not already received a conversion result. If this object
does not have an appropriate type, or if the result of the conversion cannot be represented
in the object, the behavior is undefined.

11 The length modifiers and their meanings are:

```
hh Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tosigned charorunsigned char.
h Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer toshort intorunsigned short
int.
```
```
241) These white-space characters are not counted against a specified field width.
242)fscanfpushes back at most one input character onto the input stream. Therefore, some sequences
that are acceptable tostrtod,strtol, etc., are unacceptable tofscanf.
```
```
282 Library §7.19.6.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
l(ell) Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to long int or unsigned long
int; that a followinga,A,e,E,f,F,g,orGconversion specifier applies to
an argument with type pointer todouble; or that a followingc,s,or[
conversion specifier applies to an argument with type pointer towchar_t.
ll(ell-ell) Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to long long int or unsigned
long long int.
j Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tointmax_toruintmax_t.
z Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tosize_tor the corresponding signed
integer type.
t Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to ptrdiff_t or the corresponding
unsigned integer type.
L Specifies that a following a,A, e,E,f,F,g,orGconversion specifier
applies to an argument with type pointer tolong double.
If a length modifier appears with any conversion specifier other than as specified above,
the behavior is undefined.
```
12 The conversion specifiers and their meanings are:

```
d Matches an optionally signed decimal integer, whose format is the same as
expected for the subject sequence of thestrtolfunction with the value 10
for thebaseargument. The corresponding argument shall be a pointer to
signed integer.
i Matches an optionally signed integer, whose format is the same as expected
for the subject sequence of thestrtolfunction with the value 0 for the
baseargument. The corresponding argument shall be a pointer to signed
integer.
o Matches an optionally signed octal integer, whose format is the same as
expected for the subject sequence of thestrtoulfunction with the value 8
for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.
u Matches an optionally signed decimal integer, whose format is the same as
expected for the subject sequence of thestrtoulfunction with the value 10
for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.
§7.19.6.2 Library 283
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

x Matches an optionally signed hexadecimal integer, whose format is the same
as expected for the subject sequence of thestrtoulfunction with the value
16 for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.

a,e,f,g Matches an optionally signed floating-point number, infinity, or NaN, whose
format is the same as expected for the subject sequence of thestrtod
function. The corresponding argument shall be a pointer to floating.

c Matches a sequence of characters of exactly the number specified by the field
width (1 if no field width is present in the directive).243)
If no llength modifier is present, the corresponding argument shall be a
pointer to the initial element of a character array large enough to accept the
sequence. No null character is added.
If anllength modifier is present, the input shall be a sequence of multibyte
characters that begins in the initial shift state. Each multibyte character in the
sequence is converted to a wide character as if by a call to thembrtowc
function, with the conversion state described by an mbstate_t object
initialized to zero before the first multibyte character is converted. The
corresponding argument shall be a pointer to the initial element of an array of
wchar_tlarge enough to accept the resulting sequence of wide characters.
No null wide character is added.

s Matches a sequence of non-white-space characters.243)

```
If no llength modifier is present, the corresponding argument shall be a
pointer to the initial element of a character array large enough to accept the
sequence and a terminating null character, which will be added automatically.
If anllength modifier is present, the input shall be a sequence of multibyte
characters that begins in the initial shift state. Each multibyte character is
converted to a wide character as if by a call to thembrtowcfunction, with
the conversion state described by anmbstate_tobject initialized to zero
before the first multibyte character is converted. The corresponding argument
shall be a pointer to the initial element of an array ofwchar_tlarge enough
to accept the sequence and the terminating null wide character, which will be
added automatically.
```
243) No special provisions are made for multibyte characters in the matching rules used by thec,s, and[
conversion specifiers — the extent of the input field is determined on a byte-by-byte basis. The
resulting field is nevertheless a sequence of multibyte characters that begins in the initial shift state.

284 Library §7.19.6.2


©ISO/IEC ISO/IEC 9899:1999 (E)

[ Matches a nonempty sequence of characters from a set of expected characters
(thescanset).243)
If no llength modifier is present, the corresponding argument shall be a
pointer to the initial element of a character array large enough to accept the
sequence and a terminating null character, which will be added automatically.
If anllength modifier is present, the input shall be a sequence of multibyte
characters that begins in the initial shift state. Each multibyte character is
converted to a wide character as if by a call to thembrtowcfunction, with
the conversion state described by anmbstate_tobject initialized to zero
before the first multibyte character is converted. The corresponding argument
shall be a pointer to the initial element of an array ofwchar_tlarge enough
to accept the sequence and the terminating null wide character, which will be
added automatically.
The conversion specifier includes all subsequent characters in theformat
string, up to and including the matching right bracket (]). The characters
between the brackets (thescanlist) compose the scanset, unless the character
after the left bracket is a circumflex (^), in which case the scanset contains all
characters that do not appear in the scanlist between the circumflex and the
right bracket. If the conversion specifier begins with[]or[^], the right
bracket character is in the scanlist and the next following right bracket
character is the matching right bracket that ends the specification; otherwise
the first following right bracket character is the one that ends the
specification. If a-character is in the scanlist and is not the first, nor the
second where the first character is a^, nor the last character, the behavior is
implementation-defined.

p Matches an implementation-defined set of sequences, which should be the
same as the set of sequences that may be produced by the%pconversion of
thefprintffunction. The corresponding argument shall be a pointer to a
pointer to void. The input item is converted to a pointer value in an
implementation-defined manner. If the input item is a value converted earlier
during the same program execution, the pointer that results shall compare
equal to that value; otherwise the behavior of the%pconversion is undefined.

n No input is consumed. The corresponding argument shall be a pointer to
signed integer into which is to be written the number of characters read from
the input stream so far by this call to thefscanffunction. Execution of a
%n directive does not increment the assignment count returned at the
completion of execution of thefscanffunction. No argument is converted,
but one is consumed. If the conversion specification includes an assignment-
suppressing character or a field width, the behavior is undefined.

§7.19.6.2 Library 285


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
% Matches a single % character; no conversion or assignment occurs. The
complete conversion specification shall be%%.
```
13 If a conversion specification is invalid, the behavior is undefined.244)

14 The conversion specifiers A, E, F, G, andX are also valid and behave the same as,
respectively,a,e,f,g, andx.

15 Trailing white space (including new-line characters) is left unread unless matched by a
directive. The success of literal matches and suppressed assignments is not directly
determinable other than via the%ndirective.
Returns

16 Thefscanf function returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the function returns the number of input items
assigned, which can be fewer than provided for, or even zero, in the event of an early
matching failure.

17 EXAMPLE 1 The call:
#include <stdio.h>
/* ... */
int n, i; float x; char name[50];
n = fscanf(stdin, "%d%f%s", &i, &x, name);
with the input line:
25 54.32E-1 thompson
will assign tonthe value 3, toithe value 25, toxthe value 5.432, and tonamethe sequence
thompson\0.

18 EXAMPLE 2 The call:
#include <stdio.h>
/* ... */
int i; float x; char name[50];
fscanf(stdin, "%2d%f%*d %[0123456789]", &i, &x, name);
with input:
56789 0123 56a72
will assign toithe value 56 and toxthe value 789.0, will skip 0123 , and will assign tonamethe
sequence56\0. The next character read from the input stream will bea.

```
244) See ‘‘future library directions’’ (7.26.9).
```
```
286 Library §7.19.6.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
19 EXAMPLE 3 To accept repeatedly fromstdina quantity, a unit of measure, and an item name:
#include <stdio.h>
/* ... */
int count; float quant; char units[21], item[21];
do {
count = fscanf(stdin, "%f%20s of %20s", &quant, units, item);
fscanf(stdin,"%*[^\n]");
} while (!feof(stdin) && !ferror(stdin));

20 If thestdinstream contains the following lines:

```
2 quarts of oil
-12.8degrees Celsius
lots of luck
10.0LBS of
dirt
100ergs of energy
the execution of the above example will be analogous to the following assignments:
quant = 2; strcpy(units, "quarts"); strcpy(item, "oil");
count = 3;
quant = -12.8; strcpy(units, "degrees");
count = 2; // "C" fails to match "o"
count = 0; // "l" fails to match "%f"
quant = 10.0; strcpy(units, "LBS"); strcpy(item, "dirt");
count = 3;
count = 0; // "100e" fails to match "%f"
count = EOF;
```
21 EXAMPLE 4 In:
#include <stdio.h>
/* ... */
int d1, d2, n1, n2, i;
i = sscanf("123", "%d%n%n%d", &d1, &n1, &n2, &d2);
the value 123 is assigned tod1and the value 3 ton1. Because%ncan never get an input failure the value
of 3 is also assigned ton2. The value ofd2is not affected. The value 1 is assigned toi.

22 EXAMPLE 5 In these examples, multibyte characters do have a state-dependent encoding, and the
members of the extended character set that consist of more than one byte each consist of exactly two bytes,
the first of which is denoted here by a and the second by an uppercase letter, but are only recognized as
such when in the alternate shift state. The shift sequences are denoted by↑and↓, in which the first causes
entry into the alternate shift state.

23 After the call:

```
#include <stdio.h>
/* ... */
char str[50];
fscanf(stdin, "a%s", str);
with the input line:
a↑ XY↓ bc
```
```
§7.19.6.2 Library 287
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
strwill contain↑ XY↓\0assuming that none of the bytes of the shift sequences (or of the multibyte
characters, in the more general case) appears to be a single-byte white-space character.
```
24 In contrast, after the call:

```
#include <stdio.h>
#include <stddef.h>
/* ... */
wchar_t wstr[50];
fscanf(stdin, "a%ls", wstr);
with the same input line,wstrwill contain the two wide characters that correspond to Xand Yand a
terminating null wide character.
```
25 However, the call:

```
#include <stdio.h>
#include <stddef.h>
/* ... */
wchar_t wstr[50];
fscanf(stdin, "a↑ X↓%ls", wstr);
with the same input line will return zero due to a matching failure against the↓sequence in the format
string.
```
26 Assuming that the first byte of the multibyte character Xis the same as the first byte of the multibyte
character Y, after the call:
#include <stdio.h>
#include <stddef.h>
/* ... */
wchar_t wstr[50];
fscanf(stdin, "a↑ Y↓%ls", wstr);
with the same input line, zero will again be returned, butstdinwill be left with a partially consumed
multibyte character.
Forward references: thestrtod,strtof, andstrtoldfunctions (7.20.1.3), the
strtol,strtoll,strtoul, andstrtoullfunctions (7.20.1.4), conversion state
(7.24.6), thewcrtombfunction (7.24.6.3.3).
7.19.6.3 Theprintffunction
Synopsis

1 #include <stdio.h>
int printf(const char * restrict format, ...);
Description

2 Theprintffunction is equivalent tofprintfwith the argumentstdoutinterposed
before the arguments toprintf.
Returns

3 Theprintffunction returns the number of characters transmitted, or a negative value if
an output or encoding error occurred.

```
288 Library §7.19.6.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.19.6.4 Thescanffunction
Synopsis
```
1 #include <stdio.h>
int scanf(const char * restrict format, ...);
Description

2 The scanffunction is equivalent to fscanfwith the argument stdin interposed
before the arguments toscanf.
Returns

3 Thescanffunction returns the value of the macroEOFif an input failure occurs before
any conversion. Otherwise, the scanf function returns the number of input items
assigned, which can be fewer than provided for, or even zero, in the event of an early
matching failure.
7.19.6.5 Thesnprintffunction
Synopsis

1 #include <stdio.h>
int snprintf(char * restrict s, size_t n,
const char * restrict format, ...);
Description

2 Thesnprintffunction is equivalent tofprintf, except that the output is written into
an array (specified by arguments) rather than to a stream. Ifnis zero, nothing is written,
and s may be a null pointer. Otherwise, output characters beyond the n-1st are
discarded rather than being written to the array, and a null character is written at the end
of the characters actually written into the array. If copying takes place between objects
that overlap, the behavior is undefined.
Returns

3 Thesnprintffunction returns the number of characters that would have been written
hadnbeen sufficiently large, not counting the terminating null character, or a neg ative
value if an encoding error occurred. Thus, the null-terminated output has been
completely written if and only if the returned value is nonnegative and less thann.
7.19.6.6 Thesprintffunction
Synopsis

1 #include <stdio.h>
int sprintf(char * restrict s,
const char * restrict format, ...);

```
§7.19.6.6 Library 289
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thesprintffunction is equivalent tofprintf, except that the output is written into
an array (specified by the arguments) rather than to a stream. A null character is written
at the end of the characters written; it is not counted as part of the returned value. If
copying takes place between objects that overlap, the behavior is undefined.
Returns

3 The sprintf function returns the number of characters written in the array, not
counting the terminating null character, or a neg ative value if an encoding error occurred.
7.19.6.7 Thesscanffunction
Synopsis

1 #include <stdio.h>
int sscanf(const char * restrict s,
const char * restrict format, ...);
Description

2 Thesscanffunction is equivalent tofscanf, except that input is obtained from a
string (specified by the arguments) rather than from a stream. Reaching the end of the
string is equivalent to encountering end-of-file for the fscanf function. If copying
takes place between objects that overlap, the behavior is undefined.
Returns

3 Thesscanf function returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the sscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.
7.19.6.8 Thevfprintffunction
Synopsis

1 #include <stdarg.h>
#include <stdio.h>
int vfprintf(FILE * restrict stream,
const char * restrict format,
va_list arg);
Description

2 The vfprintffunction is equivalent tofprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vfprintf function does not invoke the

```
290 Library §7.19.6.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
va_endmacro.245)
Returns
```
3 The vfprintffunction returns the number of characters transmitted, or a negative
value if an output or encoding error occurred.

4 EXAMPLE The following shows the use of thevfprintffunction in a general error-reporting routine.
#include <stdarg.h>
#include <stdio.h>
void error(char *function_name, char *format, ...)
{
va_list args;
va_start(args, format);
// print out name of function causing error
fprintf(stderr, "ERROR in %s: ", function_name);
// print out remainder of message
vfprintf(stderr, format, args);
va_end(args);
}
7.19.6.9 Thevfscanffunction
Synopsis

1 #include <stdarg.h>
#include <stdio.h>
int vfscanf(FILE * restrict stream,
const char * restrict format,
va_list arg);
Description

2 The vfscanf function is equivalent to fscanf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vfscanf function does not invoke the
va_endmacro.245)
Returns

3 Thevfscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, thevfscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.

```
245) As the functions vfprintf,vfscanf,vprintf, vscanf,vsnprintf,vsprintf, and
vsscanfinvoke theva_argmacro, the value ofargafter the return is indeterminate.
```
```
§7.19.6.9 Library 291
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.19.6.10 Thevprintffunction
Synopsis
```
1 #include <stdarg.h>
#include <stdio.h>
int vprintf(const char * restrict format,
va_list arg);
Description

2 The vprintf function is equivalent to printf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vprintf function does not invoke the
va_endmacro.245)
Returns

3 Thevprintffunction returns the number of characters transmitted, or a negative value
if an output or encoding error occurred.
7.19.6.11 Thevscanffunction
Synopsis

1 #include <stdarg.h>
#include <stdio.h>
int vscanf(const char * restrict format,
va_list arg);
Description

2 Thevscanffunction is equivalent toscanf, with the variable argument list replaced
by arg, which shall have been initialized by the va_start macro (and possibly
subsequent va_arg calls). The vscanf function does not invoke the va_end
macro.245)
Returns

3 Thevscanf function returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the vscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.

```
292 Library §7.19.6.11
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.19.6.12 Thevsnprintffunction
Synopsis
```
1 #include <stdarg.h>
#include <stdio.h>
int vsprintf(char * restrict s, size_t n,
const char * restrict format,
va_list arg);
Description

2 Thevsnprintffunction is equivalent tosnprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vsnprintffunction does not invoke the
va_endmacro.245) If copying takes place between objects that overlap, the behavior is
undefined.
Returns

3 Thevsnprintffunction returns the number of characters that would have been written
hadnbeen sufficiently large, not counting the terminating null character, or a neg ative
value if an encoding error occurred. Thus, the null-terminated output has been
completely written if and only if the returned value is nonnegative and less thann.
7.19.6.13 Thevsprintffunction
Synopsis

1 #include <stdarg.h>
#include <stdio.h>
int vsprintf(char * restrict s,
const char * restrict format,
va_list arg);
Description

2 The vsprintffunction is equivalent tosprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vsprintf function does not invoke the
va_endmacro.245) If copying takes place between objects that overlap, the behavior is
undefined.
Returns

3 The vsprintf function returns the number of characters written in the array, not
counting the terminating null character, or a neg ative value if an encoding error occurred.

```
§7.19.6.13 Library 293
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.19.6.14 Thevsscanffunction
Synopsis
```
1 #include <stdarg.h>
#include <stdio.h>
int vsscanf(const char * restrict s,
const char * restrict format,
va_list arg);
Description

2 The vsscanf function is equivalent to sscanf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vsscanf function does not invoke the
va_endmacro.245)
Returns

3 Thevsscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the vscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.

### 7.19.7 Character input/output functions

```
7.19.7.1 Thefgetcfunction
Synopsis
```
1 #include <stdio.h>
int fgetc(FILE *stream);
Description

2 If the end-of-file indicator for the input stream pointed to bystreamis not set and a
next character is present, thefgetcfunction obtains that character as anunsigned
charconverted to anintand advances the associated file position indicator for the
stream (if defined).
Returns

3 If the end-of-file indicator for the stream is set, or if the stream is at end-of-file, the end-
of-file indicator for the stream is set and thefgetcfunction returnsEOF. Otherwise, the
fgetcfunction returns the next character from the input stream pointed to bystream.
If a read error occurs, the error indicator for the stream is set and thefgetcfunction
returnsEOF.246)

```
246) An end-of-file and a read error can be distinguished by use of thefeofandferrorfunctions.
```
```
294 Library §7.19.7.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.19.7.2 Thefgetsfunction
Synopsis
```
1 #include <stdio.h>
char *fgets(char * restrict s, int n,
FILE * restrict stream);
Description

2 Thefgetsfunction reads at most one less than the number of characters specified byn
from the stream pointed to bystreaminto the array pointed to bys. No additional
characters are read after a new-line character (which is retained) or after end-of-file. A
null character is written immediately after the last character read into the array.
Returns

3 The fgets function returns s if successful. If end-of-file is encountered and no
characters have been read into the array, the contents of the array remain unchanged and a
null pointer is returned. If a read error occurs during the operation, the array contents are
indeterminate and a null pointer is returned.
7.19.7.3 Thefputcfunction
Synopsis

1 #include <stdio.h>
int fputc(int c, FILE *stream);
Description

2 Thefputcfunction writes the character specified byc(converted to anunsigned
char) to the output stream pointed to by stream, at the position indicated by the
associated file position indicator for the stream (if defined), and advances the indicator
appropriately. If the file cannot support positioning requests, or if the stream was opened
with append mode, the character is appended to the output stream.
Returns

3 The fputcfunction returns the character written. If a write error occurs, the error
indicator for the stream is set andfputcreturnsEOF.
7.19.7.4 Thefputsfunction
Synopsis

1 #include <stdio.h>
int fputs(const char * restrict s,
FILE * restrict stream);

```
§7.19.7.4 Library 295
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 The fputs function writes the string pointed to by s to the stream pointed to by
stream. The terminating null character is not written.
Returns

3 The fputs function returns EOF if a write error occurs; otherwise it returns a
nonnegative value.
7.19.7.5 Thegetcfunction
Synopsis

1 #include <stdio.h>
int getc(FILE *stream);
Description

2 Thegetcfunction is equivalent tofgetc, except that if it is implemented as a macro, it
may evaluatestreammore than once, so the argument should never be an expression
with side effects.
Returns

3 The getc function returns the next character from the input stream pointed to by
stream. If the stream is at end-of-file, the end-of-file indicator for the stream is set and
getcreturnsEOF. If a read error occurs, the error indicator for the stream is set and
getcreturnsEOF.
7.19.7.6 Thegetcharfunction
Synopsis

1 #include <stdio.h>
int getchar(void);
Description

2 Thegetcharfunction is equivalent togetcwith the argumentstdin.

```
Returns
```
3 Thegetcharfunction returns the next character from the input stream pointed to by
stdin. If the stream is at end-of-file, the end-of-file indicator for the stream is set and
getcharreturnsEOF. If a read error occurs, the error indicator for the stream is set and
getcharreturnsEOF.

```
296 Library §7.19.7.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.19.7.7 Thegetsfunction
Synopsis
```
1 #include <stdio.h>
char *gets(char *s);
Description

2 Thegetsfunction reads characters from the input stream pointed to bystdin, into the
array pointed to bys, until end-of-file is encountered or a new-line character is read.
Any new-line character is discarded, and a null character is written immediately after the
last character read into the array.
Returns

3 The gets function returns s if successful. If end-of-file is encountered and no
characters have been read into the array, the contents of the array remain unchanged and a
null pointer is returned. If a read error occurs during the operation, the array contents are
indeterminate and a null pointer is returned.
7.19.7.8 Theputcfunction
Synopsis

1 #include <stdio.h>
int putc(int c, FILE *stream);
Description

2 Theputcfunction is equivalent tofputc, except that if it is implemented as a macro, it
may evaluatestreammore than once, so that argument should never be an expression
with side effects.
Returns

3 Theputc function returns the character written. If a write error occurs, the error
indicator for the stream is set andputcreturnsEOF.
7.19.7.9 Theputcharfunction
Synopsis

1 #include <stdio.h>
int putchar(int c);
Description

2 Theputcharfunction is equivalent toputcwith the second argumentstdout.

```
Returns
```
3 Theputcharfunction returns the character written. If a write error occurs, the error
indicator for the stream is set andputcharreturnsEOF.
§7.19.7.9 Library 297


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.19.7.10 Theputsfunction
Synopsis
```
1 #include <stdio.h>
int puts(const char *s);
Description

2 Theputsfunction writes the string pointed to bysto the stream pointed to bystdout,
and appends a new-line character to the output. The terminating null character is not
written.
Returns

3 Theputsfunction returnsEOFif a write error occurs; otherwise it returns a nonnegative
value.
7.19.7.11 Theungetcfunction
Synopsis

1 #include <stdio.h>
int ungetc(int c, FILE *stream);
Description

2 Theungetcfunction pushes the character specified byc(converted to anunsigned
char) back onto the input stream pointed to bystream. Pushed-back characters will be
returned by subsequent reads on that stream in the reverse order of their pushing. A
successful intervening call (with the stream pointed to bystream) to a file positioning
function (fseek,fsetpos,orrewind) discards any pushed-back characters for the
stream. The external storage corresponding to the stream is unchanged.

3 One character of pushback is guaranteed. If theungetcfunction is called too many
times on the same stream without an intervening read or file positioning operation on that
stream, the operation may fail.

4 If the value ofcequals that of the macroEOF, the operation fails and the input stream is
unchanged.

5 A successful call to theungetcfunction clears the end-of-file indicator for the stream.
The value of the file position indicator for the stream after reading or discarding all
pushed-back characters shall be the same as it was before the characters were pushed
back. For a text stream, the value of its file position indicator after a successful call to the
ungetcfunction is unspecified until all pushed-back characters are read or discarded.
For a binary stream, its file position indicator is decremented by each successful call to
theungetcfunction; if its value was zero before a call, it is indeterminate after the

```
298 Library §7.19.7.11
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
call.247)
Returns
```
6 Theungetcfunction returns the character pushed back after conversion, orEOFif the
operation fails.
Forward references: file positioning functions (7.19.9).

### 7.19.8 Direct input/output functions

```
7.19.8.1 Thefreadfunction
Synopsis
```
1 #include <stdio.h>
size_t fread(void * restrict ptr,
size_t size, size_t nmemb,
FILE * restrict stream);
Description

2 Thefreadfunction reads, into the array pointed to byptr,uptonmembelements
whose size is specified by size, from the stream pointed to by stream. For each
object,sizecalls are made to thefgetcfunction and the results stored, in the order
read, in an array ofunsigned charexactly overlaying the object. The file position
indicator for the stream (if defined) is advanced by the number of characters successfully
read. If an error occurs, the resulting value of the file position indicator for the stream is
indeterminate. If a partial element is read, its value is indeterminate.
Returns

3 Thefreadfunction returns the number of elements successfully read, which may be
less thannmembif a read error or end-of-file is encountered. Ifsizeornmembis zero,
fread returns zero and the contents of the array and the state of the stream remain
unchanged.
7.19.8.2 Thefwritefunction
Synopsis

1 #include <stdio.h>
size_t fwrite(const void * restrict ptr,
size_t size, size_t nmemb,
FILE * restrict stream);

```
247) See ‘‘future library directions’’ (7.26.9).
```
```
§7.19.8.2 Library 299
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thefwritefunction writes, from the array pointed to byptr,uptonmembelements
whose size is specified bysize, to the stream pointed to bystream. For each object,
sizecalls are made to thefputcfunction, taking the values (in order) from an array of
unsigned char exactly overlaying the object. The file position indicator for the
stream (if defined) is advanced by the number of characters successfully written. If an
error occurs, the resulting value of the file position indicator for the stream is
indeterminate.
Returns

3 Thefwritefunction returns the number of elements successfully written, which will be
less than nmemb only if a write error is encountered. Ifsize or nmemb is zero,
fwritereturns zero and the state of the stream remains unchanged.

##### 7.19.9 File positioning functions

```
7.19.9.1 Thefgetposfunction
Synopsis
```
1 #include <stdio.h>
int fgetpos(FILE * restrict stream,
fpos_t * restrict pos);
Description

2 The fgetpos function stores the current values of the parse state (if any) and file
position indicator for the stream pointed to bystreamin the object pointed to bypos.
The values stored contain unspecified information usable by thefsetposfunction for
repositioning the stream to its position at the time of the call to thefgetposfunction.
Returns

3 If successful, thefgetpos function returns zero; on failure, thefgetposfunction
returns nonzero and stores an implementation-defined positive value inerrno.
Forward references: thefsetposfunction (7.19.9.3).
7.19.9.2 Thefseekfunction
Synopsis

1 #include <stdio.h>
int fseek(FILE *stream, long int offset, int whence);
Description

2 Thefseekfunction sets the file position indicator for the stream pointed to bystream.
If a read or write error occurs, the error indicator for the stream is set andfseekfails.

```
300 Library §7.19.9.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
3 For a binary stream, the new position, measured in characters from the beginning of the
file, is obtained by addingoffsetto the position specified bywhence. The specified
position is the beginning of the file ifwhenceisSEEK_SET, the current value of the file
position indicator ifSEEK_CUR, or end-of-file ifSEEK_END. A binary stream need not
meaningfully supportfseekcalls with awhencevalue ofSEEK_END.

4 For a text stream, eitheroffsetshall be zero, oroffsetshall be a value returned by
an earlier successful call to theftellfunction on a stream associated with the same file
andwhenceshall beSEEK_SET.

5 After determining the new position, a successful call to thefseekfunction undoes any
effects of theungetcfunction on the stream, clears the end-of-file indicator for the
stream, and then establishes the new position. After a successfulfseekcall, the next
operation on an update stream may be either input or output.
Returns

6 Thefseekfunction returns nonzero only for a request that cannot be satisfied.

```
Forward references: theftellfunction (7.19.9.4).
7.19.9.3 Thefsetposfunction
Synopsis
```
1 #include <stdio.h>
int fsetpos(FILE *stream, const fpos_t *pos);
Description

2 Thefsetposfunction sets thembstate_tobject (if any) and file position indicator
for the stream pointed to bystreamaccording to the value of the object pointed to by
pos, which shall be a value obtained from an earlier successful call to thefgetpos
function on a stream associated with the same file. If a read or write error occurs, the
error indicator for the stream is set andfsetposfails.

3 A successful call to thefsetposfunction undoes any effects of theungetcfunction
on the stream, clears the end-of-file indicator for the stream, and then establishes the new
parse state and position. After a successful fsetposcall, the next operation on an
update stream may be either input or output.
Returns

4 If successful, thefsetpos function returns zero; on failure, thefsetpos function
returns nonzero and stores an implementation-defined positive value inerrno.

```
§7.19.9.3 Library 301
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.19.9.4 Theftellfunction
Synopsis
```
1 #include <stdio.h>
long int ftell(FILE *stream);
Description

2 Theftellfunction obtains the current value of the file position indicator for the stream
pointed to bystream. For a binary stream, the value is the number of characters from
the beginning of the file. For a text stream, its file position indicator contains unspecified
information, usable by thefseekfunction for returning the file position indicator for the
stream to its position at the time of theftellcall; the difference between two such
return values is not necessarily a meaningful measure of the number of characters written
or read.
Returns

3 If successful, theftellfunction returns the current value of the file position indicator
for the stream. On failure, the ftell function returns −1L and stores an
implementation-defined positive value inerrno.
7.19.9.5 Therewindfunction
Synopsis

1 #include <stdio.h>
void rewind(FILE *stream);
Description

2 The rewind function sets the file position indicator for the stream pointed to by
streamto the beginning of the file. It is equivalent to
(void)fseek(stream, 0L, SEEK_SET)
except that the error indicator for the stream is also cleared.
Returns

3 Therewindfunction returns no value.

```
302 Library §7.19.9.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.19.10 Error-handling functions

```
7.19.10.1 Theclearerrfunction
Synopsis
```
1 #include <stdio.h>
void clearerr(FILE *stream);
Description

2 Theclearerrfunction clears the end-of-file and error indicators for the stream pointed
to bystream.
Returns

3 Theclearerrfunction returns no value.

```
7.19.10.2 Thefeoffunction
Synopsis
```
1 #include <stdio.h>
int feof(FILE *stream);
Description

2 Thefeoffunction tests the end-of-file indicator for the stream pointed to bystream.

```
Returns
```
3 The feoffunction returns nonzero if and only if the end-of-file indicator is set for
stream.
7.19.10.3 Theferrorfunction
Synopsis

1 #include <stdio.h>
int ferror(FILE *stream);
Description

2 Theferrorfunction tests the error indicator for the stream pointed to bystream.

```
Returns
```
3 The ferror function returns nonzero if and only if the error indicator is set for
stream.

```
§7.19.10.3 Library 303
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.19.10.4 Theperrorfunction
Synopsis
```
1 #include <stdio.h>
void perror(const char *s);
Description

2 Theperrorfunction maps the error number in the integer expression errnoto an
error message. It writes a sequence of characters to the standard error stream thus: first
(ifsis not a null pointer and the character pointed to bysis not the null character), the
string pointed to bysfollowed by a colon (:) and a space; then an appropriate error
message string followed by a new-line character. The contents of the error message
strings are the same as those returned by thestrerrorfunction with argumenterrno.
Returns

3 Theperrorfunction returns no value.

```
Forward references: thestrerrorfunction (7.21.6.2).
```
```
304 Library §7.19.10.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.20 General utilities<stdlib.h>

1 The header<stdlib.h>declares five types and several functions of general utility, and
defines several macros.248)

2 The types declared aresize_tandwchar_t(both described in 7.17),

```
div_t
which is a structure type that is the type of the value returned by thedivfunction,
ldiv_t
which is a structure type that is the type of the value returned by theldivfunction, and
lldiv_t
which is a structure type that is the type of the value returned by thelldivfunction.
```
3 The macros defined areNULL(described in 7.17);

```
EXIT_FAILURE
and
EXIT_SUCCESS
which expand to integer constant expressions that can be used as the argument to the
exitfunction to return unsuccessful or successful termination status, respectively, to the
host environment;
RAND_MAX
which expands to an integer constant expression that is the maximum value returned by
therandfunction; and
MB_CUR_MAX
which expands to a positive integer expression with typesize_tthat is the maximum
number of bytes in a multibyte character for the extended character set specified by the
current locale (categoryLC_CTYPE), which is never greater thanMB_LEN_MAX.
```
```
248) See ‘‘future library directions’’ (7.26.10).
```
```
§7.20 Library 305
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.20.1 Numeric conversion functions

1 The functionsatof,atoi,atol, andatollneed not affect the value of the integer
expression errnoon an error. If the value of the result cannot be represented, the
behavior is undefined.
7.20.1.1 Theatoffunction
Synopsis

1 #include <stdlib.h>
double atof(const char *nptr);
Description

2 The atoffunction converts the initial portion of the string pointed to by nptrto
doublerepresentation. Except for the behavior on error, it is equivalent to
strtod(nptr, (char **)NULL)
Returns

3 Theatoffunction returns the converted value.

```
Forward references: thestrtod,strtof, andstrtoldfunctions (7.20.1.3).
7.20.1.2 Theatoi,atol, andatollfunctions
Synopsis
```
1 #include <stdlib.h>
int atoi(const char *nptr);
long int atol(const char *nptr);
long long int atoll(const char *nptr);
Description

2 Theatoi,atol, andatollfunctions convert the initial portion of the string pointed
to bynptrtoint,long int, andlong long intrepresentation, respectively.
Except for the behavior on error, they are equivalent to
atoi: (int)strtol(nptr, (char **)NULL, 10)
atol: strtol(nptr, (char **)NULL, 10)
atoll: strtoll(nptr, (char **)NULL, 10)
Returns

3 Theatoi,atol, andatollfunctions return the converted value.

```
Forward references: thestrtol,strtoll,strtoul, andstrtoullfunctions
(7.20.1.4).
```
```
306 Library §7.20.1.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.20.1.3 Thestrtod,strtof, andstrtoldfunctions
Synopsis
```
1 #include <stdlib.h>
double strtod(const char * restrict nptr,
char ** restrict endptr);
float strtof(const char * restrict nptr,
char ** restrict endptr);
long double strtold(const char * restrict nptr,
char ** restrict endptr);
Description

2 Thestrtod,strtof, andstrtoldfunctions convert the initial portion of the string
pointed to by nptr to double, float, and long double representation,
respectively. First, they decompose the input string into three parts: an initial, possibly
empty, sequence of white-space characters (as specified by theisspacefunction), a
subject sequence resembling a floating-point constant or representing an infinity or NaN;
and a final string of one or more unrecognized characters, including the terminating null
character of the input string. Then, they attempt to convert the subject sequence to a
floating-point number, and return the result.

3 The expected form of the subject sequence is an optional plus or minus sign, then one of
the following:
— a nonempty sequence of decimal digits optionally containing a decimal-point
character, then an optional exponent part as defined in 6.4.4.2;
—a0xor0X, then a nonempty sequence of hexadecimal digits optionally containing a
decimal-point character, then an optional binary exponent part as defined in 6.4.4.2;
— one ofINForINFINITY, ignoring case
— one ofNANorNAN(n-char-sequenceopt), ignoring case in theNANpart, where:
n-char-sequence:
digit
nondigit
n-char-sequence digit
n-char-sequence nondigit
The subject sequence is defined as the longest initial subsequence of the input string,
starting with the first non-white-space character, that is of the expected form. The subject
sequence contains no characters if the input string is not of the expected form.

4 If the subject sequence has the expected form for a floating-point number, the sequence of
characters starting with the first digit or the decimal-point character (whichever occurs
first) is interpreted as a floating constant according to the rules of 6.4.4.2, except that the
§7.20.1.3 Library 307


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
decimal-point character is used in place of a period, and that if neither an exponent part
nor a decimal-point character appears in a decimal floating point number, or if a binary
exponent part does not appear in a hexadecimal floating point number, an exponent part
of the appropriate type with value zero is assumed to follow the last digit in the string. If
the subject sequence begins with a minus sign, the sequence is interpreted as negated.249)
A character sequenceINForINFINITYis interpreted as an infinity, if representable in
the return type, else like a floating constant that is too large for the range of the return
type. A character sequenceNANorNAN(n-char-sequenceopt), is interpreted as a quiet
NaN, if supported in the return type, else like a subject sequence part that does not have
the expected form; the meaning of the n-char sequences is implementation-defined.250) A
pointer to the final string is stored in the object pointed to byendptr, provided that
endptris not a null pointer.
```
5 If the subject sequence has the hexadecimal form andFLT_RADIXis a power of 2, the
value resulting from the conversion is correctly rounded.

6 In other than the"C"locale, additional locale-specific subject sequence forms may be
accepted.

7 If the subject sequence is empty or does not have the expected form, no conversion is
performed; the value ofnptris stored in the object pointed to byendptr, provided
thatendptris not a null pointer.
Recommended practice

8 If the subject sequence has the hexadecimal form andFLT_RADIXis not a power of 2,
the result should be one of the two numbers in the appropriate internal format that are
adjacent to the hexadecimal floating source value, with the extra stipulation that the error
should have a correct sign for the current rounding direction.

9 If the subject sequence has the decimal form and at mostDECIMAL_DIG(defined in
<float.h>) significant digits, the result should be correctly rounded. If the subject
sequence D has the decimal form and more thanDECIMAL_DIG significant digits,
consider the two bounding, adjacent decimal strings L and U, both having
DECIMAL_DIGsignificant digits, such that the values ofL,D, andUsatisfyL≤D≤U.
The result should be one of the (equal or adjacent) values that would be obtained by
correctly roundingLandUaccording to the current rounding direction, with the extra
stipulation that the error with respect toDshould have a correct sign for the current

```
249) It is unspecified whether a minus-signed sequence is converted to a negative number directly or by
negating the value resulting from converting the corresponding unsigned sequence (see F.5); the two
methods may yield different results if rounding is toward positive or neg ative infinity. In either case,
the functions honor the sign of zero if floating-point arithmetic supports signed zeros.
250) An implementation may use the n-char sequence to determine extra information to be represented in
the NaN’s significand.
```
```
308 Library §7.20.1.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
rounding direction.251)
Returns
```
10 The functions return the converted value, if any. If no conversion could be performed,
zero is returned. If the correct value is outside the range of representable values, plus or
minus HUGE_VAL,HUGE_VALF,orHUGE_VALLis returned (according to the return
type and sign of the value), and the value of the macroERANGEis stored inerrno.If
the result underflows (7.12.1), the functions return a value whose magnitude is no greater
than the smallest normalized positive number in the return type; whethererrnoacquires
the valueERANGEis implementation-defined.
7.20.1.4 Thestrtol,strtoll,strtoul, andstrtoullfunctions
Synopsis

1 #include <stdlib.h>
long int strtol(
const char * restrict nptr,
char ** restrict endptr,
int base);
long long int strtoll(
const char * restrict nptr,
char ** restrict endptr,
int base);
unsigned long int strtoul(
const char * restrict nptr,
char ** restrict endptr,
int base);
unsigned long long int strtoull(
const char * restrict nptr,
char ** restrict endptr,
int base);
Description

2 The strtol, strtoll, strtoul, and strtoull functions convert the initial
portion of the string pointed to bynptrtolong int,long long int,unsigned
long int, and unsigned long long intrepresentation, respectively. First,
they decompose the input string into three parts: an initial, possibly empty, sequence of
white-space characters (as specified by the isspace function), a subject sequence
resembling an integer represented in some radix determined by the value ofbase, and a

```
251)DECIMAL_DIG, defined in<float.h>, should be sufficiently large thatLandUwill usually round
to the same internal floating value, but if not will round to adjacent values.
```
```
§7.20.1.4 Library 309
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
final string of one or more unrecognized characters, including the terminating null
character of the input string. Then, they attempt to convert the subject sequence to an
integer, and return the result.
```
3 If the value ofbaseis zero, the expected form of the subject sequence is that of an
integer constant as described in 6.4.4.1, optionally preceded by a plus or minus sign, but
not including an integer suffix. If the value ofbaseis between 2 and 36 (inclusive), the
expected form of the subject sequence is a sequence of letters and digits representing an
integer with the radix specified bybase, optionally preceded by a plus or minus sign,
but not including an integer suffix. The letters from a (orA) throughz (or Z) are
ascribed the values 10 through 35; only letters and digits whose ascribed values are less
than that ofbaseare permitted. If the value ofbaseis 16, the characters0xor0Xmay
optionally precede the sequence of letters and digits, following the sign if present.

4 The subject sequence is defined as the longest initial subsequence of the input string,
starting with the first non-white-space character, that is of the expected form. The subject
sequence contains no characters if the input string is empty or consists entirely of white
space, or if the first non-white-space character is other than a sign or a permissible letter
or digit.

5 If the subject sequence has the expected form and the value ofbaseis zero, the sequence
of characters starting with the first digit is interpreted as an integer constant according to
the rules of 6.4.4.1. If the subject sequence has the expected form and the value ofbase
is between 2 and 36, it is used as the base for conversion, ascribing to each letter its value
as given above. If the subject sequence begins with a minus sign, the value resulting from
the conversion is negated (in the return type). A pointer to the final string is stored in the
object pointed to byendptr, provided thatendptris not a null pointer.

6 In other than the"C"locale, additional locale-specific subject sequence forms may be
accepted.

7 If the subject sequence is empty or does not have the expected form, no conversion is
performed; the value ofnptris stored in the object pointed to byendptr, provided
thatendptris not a null pointer.
Returns

8 The strtol,strtoll, strtoul, and strtoullfunctions return the converted
value, if any. If no conversion could be performed, zero is returned. If the correct value
is outside the range of representable values, LONG_MIN, LONG_MAX, LLONG_MIN,
LLONG_MAX,ULONG_MAX,orULLONG_MAXis returned (according to the return type
and sign of the value, if any), and the value of the macroERANGEis stored inerrno.

```
310 Library §7.20.1.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.20.2 Pseudo-random sequence generation functions

```
7.20.2.1 Therandfunction
Synopsis
```
1 #include <stdlib.h>
int rand(void);
Description

2 Therandfunction computes a sequence of pseudo-random integers in the range 0 to
RAND_MAX.

3 The implementation shall behave as if no library function calls therandfunction.

```
Returns
```
4 Therandfunction returns a pseudo-random integer.

```
Environmental limits
```
5 The value of theRAND_MAXmacro shall be at least 32767.

```
7.20.2.2 Thesrandfunction
Synopsis
```
1 #include <stdlib.h>
void srand(unsigned int seed);
Description

2 Thesrandfunction uses the argument as a seed for a new sequence of pseudo-random
numbers to be returned by subsequent calls torand.Ifsrandis then called with the
same seed value, the sequence of pseudo-random numbers shall be repeated. Ifrandis
called before any calls tosrandhave been made, the same sequence shall be generated
as whensrandis first called with a seed value of 1.

3 The implementation shall behave as if no library function calls thesrandfunction.

```
Returns
```
4 Thesrandfunction returns no value.

5 EXAMPLE The following functions define a portable implementation ofrandandsrand.
static unsigned long int next = 1;
int rand(void) // RAND_MAX assumed to be 32767
{
next = next * 1103515245 + 12345;
return (unsigned int)(next/65536) % 32768;
}

```
§7.20.2.2 Library 311
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
void srand(unsigned int seed)
{
next = seed;
}
```
### 7.20.3 Memory management functions

1 The order and contiguity of storage allocated by successive calls to the calloc,
malloc, andreallocfunctions is unspecified. The pointer returned if the allocation
succeeds is suitably aligned so that it may be assigned to a pointer to any type of object
and then used to access such an object or an array of such objects in the space allocated
(until the space is explicitly deallocated). The lifetime of an allocated object extends
from the allocation until the deallocation. Each such allocation shall yield a pointer to an
object disjoint from any other object. The pointer returned points to the start (lowest byte
address) of the allocated space. If the space cannot be allocated, a null pointer is
returned. If the size of the space requested is zero, the behavior is implementation-
defined: either a null pointer is returned, or the behavior is as if the size were some
nonzero value, except that the returned pointer shall not be used to access an object.
7.20.3.1 Thecallocfunction
Synopsis

1 #include <stdlib.h>
void *calloc(size_t nmemb, size_t size);
Description

2 Thecallocfunction allocates space for an array ofnmembobjects, each of whose size
issize. The space is initialized to all bits zero.252)
Returns

3 Thecallocfunction returns either a null pointer or a pointer to the allocated space.

```
7.20.3.2 Thefreefunction
Synopsis
```
1 #include <stdlib.h>
void free(void *ptr);
Description

2 Thefreefunction causes the space pointed to byptrto be deallocated, that is, made
available for further allocation. Ifptris a null pointer, no action occurs. Otherwise, if
the argument does not match a pointer earlier returned by the calloc,malloc,or

```
252) Note that this need not be the same as the representation of floating-point zero or a null pointer
constant.
```
```
312 Library §7.20.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
reallocfunction, or if the space has been deallocated by a call tofreeorrealloc,
the behavior is undefined.
Returns
```
3 Thefreefunction returns no value.

```
7.20.3.3 Themallocfunction
Synopsis
```
1 #include <stdlib.h>
void *malloc(size_t size);
Description

2 Themallocfunction allocates space for an object whose size is specified bysizeand
whose value is indeterminate.
Returns

3 Themallocfunction returns either a null pointer or a pointer to the allocated space.

```
7.20.3.4 Thereallocfunction
Synopsis
```
1 #include <stdlib.h>
void *realloc(void *ptr, size_t size);
Description

2 The realloc function deallocates the old object pointed to by ptrand returns a
pointer to a new object that has the size specified bysize. The contents of the new
object shall be the same as that of the old object prior to deallocation, up to the lesser of
the new and old sizes. Any bytes in the new object beyond the size of the old object have
indeterminate values.

3Ifptris a null pointer, thereallocfunction behaves like themallocfunction for the
specified size. Otherwise, if ptr does not match a pointer earlier returned by the
calloc,malloc,orreallocfunction, or if the space has been deallocated by a call
to thefreeorreallocfunction, the behavior is undefined. If memory for the new
object cannot be allocated, the old object is not deallocated and its value is unchanged.
Returns

4 Thereallocfunction returns a pointer to the new object (which may have the same
value as a pointer to the old object), or a null pointer if the new object could not be
allocated.

```
§7.20.3.4 Library 313
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.20.4 Communication with the environment

```
7.20.4.1 Theabortfunction
Synopsis
```
1 #include <stdlib.h>
void abort(void);
Description

2 Theabortfunction causes abnormal program termination to occur, unless the signal
SIGABRTis being caught and the signal handler does not return. Whether open streams
with unwritten buffered data are flushed, open streams are closed, or temporary files are
removed is implementation-defined. An implementation-defined form of the status
unsuccessful terminationis returned to the host environment by means of the function
callraise(SIGABRT).
Returns

3 Theabortfunction does not return to its caller.

```
7.20.4.2 Theatexitfunction
Synopsis
```
1 #include <stdlib.h>
int atexit(void (*func)(void));
Description

2 Theatexitfunction registers the function pointed to byfunc, to be called without
arguments at normal program termination.
Environmental limits

3 The implementation shall support the registration of at least 32 functions.

```
Returns
```
4 Theatexitfunction returns zero if the registration succeeds, nonzero if it fails.

```
Forward references: theexitfunction (7.20.4.3).
7.20.4.3 Theexitfunction
Synopsis
```
1 #include <stdlib.h>
void exit(int status);
Description

2 Theexitfunction causes normal program termination to occur. If more than one call to
theexitfunction is executed by a program, the behavior is undefined.

```
314 Library §7.20.4.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
3 First, all functions registered by theatexitfunction are called, in the reverse order of
their registration,253) except that a function is called after any previously registered
functions that had already been called at the time it was registered. If, during the call to
any such function, a call to thelongjmpfunction is made that would terminate the call
to the registered function, the behavior is undefined.

4 Next, all open streams with unwritten buffered data are flushed, all open streams are
closed, and all files created by thetmpfilefunction are removed.

5 Finally, control is returned to the host environment. If the value ofstatusis zero or
EXIT_SUCCESS, an implementation-defined form of the statussuccessful terminationis
returned. If the value ofstatusisEXIT_FAILURE, an implementation-defined form
of the status unsuccessful termination is returned. Otherwise the status returned is
implementation-defined.
Returns

6 Theexitfunction cannot return to its caller.

```
7.20.4.4 The_Exitfunction
Synopsis
```
1 #include <stdlib.h>
void _Exit(int status);
Description

2 The _Exitfunction causes normal program termination to occur and control to be
returned to the host environment. No functions registered by theatexitfunction or
signal handlers registered by thesignalfunction are called. The status returned to the
host environment is determined in the same way as for the exitfunction (7.20.4.3).
Whether open streams with unwritten buffered data are flushed, open streams are closed,
or temporary files are removed is implementation-defined.
Returns

3 The_Exitfunction cannot return to its caller.

```
253) Each function is called as many times as it was registered, and in the correct order with respect to
other registered functions.
```
```
§7.20.4.4 Library 315
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.20.4.5 Thegetenvfunction
Synopsis
```
1 #include <stdlib.h>
char *getenv(const char *name);
Description

2 Thegetenvfunction searches anenvironment list, provided by the host environment,
for a string that matches the string pointed to byname. The set of environment names
and the method for altering the environment list are implementation-defined.

3 The implementation shall behave as if no library function calls thegetenvfunction.

```
Returns
```
4 The getenv function returns a pointer to a string associated with the matched list
member. The string pointed to shall not be modified by the program, but may be
overwritten by a subsequent call to thegetenvfunction. If the specifiednamecannot
be found, a null pointer is returned.
7.20.4.6 Thesystemfunction
Synopsis

1 #include <stdlib.h>
int system(const char *string);
Description

2Ifstring is a null pointer, the system function determines whether the host
environment has acommand processor.Ifstringis not a null pointer, thesystem
function passes the string pointed to by string to that command processor to be
executed in a manner which the implementation shall document; this might then cause the
program callingsystemto behave in a non-conforming manner or to terminate.
Returns

3 If the argument is a null pointer, the system function returns nonzero only if a
command processor is available. If the argument is not a null pointer, and thesystem
function does return, it returns an implementation-defined value.

```
316 Library §7.20.4.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.20.5 Searching and sorting utilities

1 These utilities make use of a comparison function to search or sort arrays of unspecified
type. Where an argument declared assize_t nmembspecifies the length of the array
for a function,nmembcan have the value zero on a call to that function; the comparison
function is not called, a search finds no matching element, and sorting performs no
rearrangement. Pointer arguments on such a call shall still have valid values, as described
in 7.1.4.

2 The implementation shall ensure that the second argument of the comparison function
(when called from bsearch), or both arguments (when called from qsort), are
pointers to elements of the array.254) The first argument when called frombsearch
shall equalkey.

3 The comparison function shall not alter the contents of the array. The implementation
may reorder elements of the array between calls to the comparison function, but shall not
alter the contents of any individual element.

4 When the same objects (consisting ofsizebytes, irrespective of their current positions
in the array) are passed more than once to the comparison function, the results shall be
consistent with one another. That is, forqsortthey shall define a total ordering on the
array, and forbsearchthe same object shall always compare the same way with the
key.

5 A sequence point occurs immediately before and immediately after each call to the
comparison function, and also between any call to the comparison function and any
movement of the objects passed as arguments to that call.
7.20.5.1 Thebsearchfunction
Synopsis

1 #include <stdlib.h>
void *bsearch(const void *key, const void *base,
size_t nmemb, size_t size,
int (*compar)(const void *, const void *));
Description

2 Thebsearchfunction searches an array ofnmembobjects, the initial element of which
is pointed to bybase, for an element that matches the object pointed to bykey. The

```
254) That is, if the value passed isp, then the following expressions are always nonzero:
((char *)p - (char *)base) % size == 0
(char *)p >= (char *)base
(char *)p < (char *)base + nmemb * size
```
```
§7.20.5.1 Library 317
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
size of each element of the array is specified bysize.
```
3 The comparison function pointed to bycomparis called with two arguments that point
to thekeyobject and to an array element, in that order. The function shall return an
integer less than, equal to, or greater than zero if the key object is considered,
respectively, to be less than, to match, or to be greater than the array element. The array
shall consist of: all the elements that compare less than, all the elements that compare
equal to, and all the elements that compare greater than thekeyobject, in that order.255)
Returns

4 Thebsearchfunction returns a pointer to a matching element of the array, or a null
pointer if no match is found. If two elements compare as equal, which element is
matched is unspecified.
7.20.5.2 Theqsortfunction
Synopsis

1 #include <stdlib.h>
void qsort(void *base, size_t nmemb, size_t size,
int (*compar)(const void *, const void *));
Description

2 Theqsortfunction sorts an array ofnmembobjects, the initial element of which is
pointed to bybase. The size of each object is specified bysize.

3 The contents of the array are sorted into ascending order according to a comparison
function pointed to bycompar, which is called with two arguments that point to the
objects being compared. The function shall return an integer less than, equal to, or
greater than zero if the first argument is considered to be respectively less than, equal to,
or greater than the second.

4 If two elements compare as equal, their order in the resulting sorted array is unspecified.

```
Returns
```
5 Theqsortfunction returns no value.

```
255) In practice, the entire array is sorted according to the comparison function.
```
```
318 Library §7.20.5.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.20.6 Integer arithmetic functions

```
7.20.6.1 Theabs,labsandllabsfunctions
Synopsis
```
1 #include <stdlib.h>
int abs(int j);
long int labs(long int j);
long long int llabs(long long int j);
Description

2 Theabs,labs, andllabsfunctions compute the absolute value of an integerj.Ifthe
result cannot be represented, the behavior is undefined.256)
Returns

3 Theabs,labs, andllabs, functions return the absolute value.

```
7.20.6.2 Thediv,ldiv, andlldivfunctions
Synopsis
```
1 #include <stdlib.h>
div_t div(int numer, int denom);
ldiv_t ldiv(long int numer, long int denom);
lldiv_t lldiv(long long int numer, long long int denom);
Description

2 Thediv,ldiv, andlldiv, functions computenumer / denomand numer %
denomin a single operation.
Returns

3 Thediv,ldiv, andlldivfunctions return a structure of typediv_t,ldiv_t, and
lldiv_t, respectively, comprising both the quotient and the remainder. The structures
shall contain (in either order) the membersquot(the quotient) andrem(the remainder),
each of which has the same type as the argumentsnumeranddenom. If either part of
the result cannot be represented, the behavior is undefined.

```
256) The absolute value of the most negative number cannot be represented in two’s complement.
```
```
§7.20.6.2 Library 319
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.20.7 Multibyte/wide character conversion functions

1 The behavior of the multibyte character functions is affected by theLC_CTYPEcategory
of the current locale. For a state-dependent encoding, each function is placed into its
initial conversion state by a call for which its character pointer argument, s, is a null
pointer. Subsequent calls withsas other than a null pointer cause the internal conversion
state of the function to be altered as necessary. A call withsas a null pointer causes
these functions to return a nonzero value if encodings have state dependency, and zero
otherwise.257) Changing theLC_CTYPEcategory causes the conversion state of these
functions to be indeterminate.
7.20.7.1 Themblenfunction
Synopsis

1 #include <stdlib.h>
int mblen(const char *s, size_t n);
Description

2Ifsis not a null pointer, themblenfunction determines the number of bytes contained
in the multibyte character pointed to by s. Except that the conversion state of the
mbtowcfunction is not affected, it is equivalent to
mbtowc((wchar_t *)0, s, n);

3 The implementation shall behave as if no library function calls themblenfunction.

```
Returns
```
4Ifsis a null pointer, themblenfunction returns a nonzero or zero value, if multibyte
character encodings, respectively, do or do not have state-dependent encodings. Ifsis
not a null pointer, themblenfunction either returns 0 (ifspoints to the null character),
or returns the number of bytes that are contained in the multibyte character (if the nextn
or fewer bytes form a valid multibyte character), or returns −1 (if they do not form a valid
multibyte character).
Forward references: thembtowcfunction (7.20.7.2).

```
257) If the locale employs special bytes to change the shift state, these bytes do not produce separate wide
character codes, but are grouped with an adjacent multibyte character.
```
```
320 Library §7.20.7.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.20.7.2 Thembtowcfunction
Synopsis
```
1 #include <stdlib.h>
int mbtowc(wchar_t * restrict pwc,
const char * restrict s,
size_t n);
Description

2Ifsis not a null pointer, thembtowcfunction inspects at mostnbytes beginning with
the byte pointed to bysto determine the number of bytes needed to complete the next
multibyte character (including any shift sequences). If the function determines that the
next multibyte character is complete and valid, it determines the value of the
corresponding wide character and then, ifpwcis not a null pointer, stores that value in
the object pointed to by pwc. If the corresponding wide character is the null wide
character, the function is left in the initial conversion state.

3 The implementation shall behave as if no library function calls thembtowcfunction.

```
Returns
Ifsis a null pointer, thembtowcfunction returns a nonzero or zero value, if multibyte
character encodings, respectively, do or do not have state-dependent encodings. Ifsis
not a null pointer, thembtowcfunction either returns 0 (ifspoints to the null character),
or returns the number of bytes that are contained in the converted multibyte character (if
the nextnor fewer bytes form a valid multibyte character), or returns −1 (if they do not
form a valid multibyte character).
```
4 In no case will the value returned be greater thannor the value of theMB_CUR_MAX
macro.
7.20.7.3 Thewctombfunction
Synopsis

1 #include <stdlib.h>
int wctomb(char *s, wchar_t wc);
Description

2 Thewctombfunction determines the number of bytes needed to represent the multibyte
character corresponding to the wide character given by wc (including any shift
sequences), and stores the multibyte character representation in the array whose first
element is pointed to bys(ifsis not a null pointer). At mostMB_CUR_MAXcharacters
are stored. Ifwcis a null wide character, a null byte is stored, preceded by any shift
sequence needed to restore the initial shift state, and the function is left in the initial
conversion state.

```
§7.20.7.3 Library 321
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
3 The implementation shall behave as if no library function calls thewctombfunction.

```
Returns
```
4Ifsis a null pointer, thewctombfunction returns a nonzero or zero value, if multibyte
character encodings, respectively, do or do not have state-dependent encodings. Ifsis
not a null pointer, thewctombfunction returns −1 if the value ofwcdoes not correspond
to a valid multibyte character, or returns the number of bytes that are contained in the
multibyte character corresponding to the value ofwc.

5 In no case will the value returned be greater than the value of theMB_CUR_MAXmacro.

### 7.20.8 Multibyte/wide string conversion functions

1 The behavior of the multibyte string functions is affected by theLC_CTYPEcategory of
the current locale.
7.20.8.1 Thembstowcsfunction
Synopsis

1 #include <stdlib.h>
size_t mbstowcs(wchar_t * restrict pwcs,
const char * restrict s,
size_t n);
Description

2 Thembstowcsfunction converts a sequence of multibyte characters that begins in the
initial shift state from the array pointed to bysinto a sequence of corresponding wide
characters and stores not more thannwide characters into the array pointed to bypwcs.
No multibyte characters that follow a null character (which is converted into a null wide
character) will be examined or converted. Each multibyte character is converted as if by
a call to thembtowcfunction, except that the conversion state of thembtowcfunction is
not affected.

3 No more thannelements will be modified in the array pointed to bypwcs. If copying
takes place between objects that overlap, the behavior is undefined.
Returns

4 If an invalid multibyte character is encountered, the mbstowcs function returns
(size_t)(-1). Otherwise, the mbstowcs function returns the number of array
elements modified, not including a terminating null wide character, if any.258)

```
258) The array will not be null-terminated if the value returned isn.
```
```
322 Library §7.20.8.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.20.8.2 Thewcstombsfunction
Synopsis
```
1 #include <stdlib.h>
size_t wcstombs(char * restrict s,
const wchar_t * restrict pwcs,
size_t n);
Description

2 Thewcstombsfunction converts a sequence of wide characters from the array pointed
to bypwcsinto a sequence of corresponding multibyte characters that begins in the
initial shift state, and stores these multibyte characters into the array pointed to bys,
stopping if a multibyte character would exceed the limit ofn total bytes or if a null
character is stored. Each wide character is converted as if by a call to the wctomb
function, except that the conversion state of thewctombfunction is not affected.

3 No more thannbytes will be modified in the array pointed to bys. If copying takes place
between objects that overlap, the behavior is undefined.
Returns

4 If a wide character is encountered that does not correspond to a valid multibyte character,
thewcstombsfunction returns(size_t)(-1). Otherwise, thewcstombsfunction
returns the number of bytes modified, not including a terminating null character, if
any.258)

```
§7.20.8.2 Library 323
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.21 String handling<string.h>

### 7.21.1 String function conventions

1 The header <string.h> declares one type and several functions, and defines one
macro useful for manipulating arrays of character type and other objects treated as arrays
of character type.259) The type issize_tand the macro isNULL(both described in
7.17). Various methods are used for determining the lengths of the arrays, but in all cases
achar *orvoid *argument points to the initial (lowest addressed) character of the
array. If an array is accessed beyond the end of an object, the behavior is undefined.

2 Where an argument declared as size_t n specifies the length of the array for a
function,ncan have the value zero on a call to that function. Unless explicitly stated
otherwise in the description of a particular function in this subclause, pointer arguments
on such a call shall still have valid values, as described in 7.1.4. On such a call, a
function that locates a character finds no occurrence, a function that compares two
character sequences returns zero, and a function that copies characters copies zero
characters.

### 7.21.2 Copying functions

```
7.21.2.1 Thememcpyfunction
Synopsis
```
1 #include <string.h>
void *memcpy(void * restrict s1,
const void * restrict s2,
size_t n);
Description

2 Thememcpyfunction copiesn characters from the object pointed to bys2 into the
object pointed to bys1. If copying takes place between objects that overlap, the behavior
is undefined.
Returns

3 Thememcpyfunction returns the value ofs1.

```
259) See ‘‘future library directions’’ (7.26.11).
```
```
324 Library §7.21.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.21.2.2 Thememmovefunction
Synopsis
```
1 #include <string.h>
void *memmove(void *s1, const void *s2, size_t n);
Description

2 Thememmovefunction copiesncharacters from the object pointed to bys2into the
object pointed to by s1. Copying takes place as if the ncharacters from the object
pointed to bys2are first copied into a temporary array ofncharacters that does not
overlap the objects pointed to by s1 and s2, and then the n characters from the
temporary array are copied into the object pointed to bys1.
Returns

3 Thememmovefunction returns the value ofs1.

```
7.21.2.3 Thestrcpyfunction
Synopsis
```
1 #include <string.h>
char *strcpy(char * restrict s1,
const char * restrict s2);
Description

2 Thestrcpyfunction copies the string pointed to bys2(including the terminating null
character) into the array pointed to bys1. If copying takes place between objects that
overlap, the behavior is undefined.
Returns

3 Thestrcpyfunction returns the value ofs1.

```
7.21.2.4 Thestrncpyfunction
Synopsis
```
1 #include <string.h>
char *strncpy(char * restrict s1,
const char * restrict s2,
size_t n);
Description

2 Thestrncpyfunction copies not more thanncharacters (characters that follow a null
character are not copied) from the array pointed to bys2 to the array pointed to by

```
§7.21.2.4 Library 325
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
s1.260) If copying takes place between objects that overlap, the behavior is undefined.
```
3 If the array pointed to bys2is a string that is shorter thanncharacters, null characters
are appended to the copy in the array pointed to bys1, untilncharacters in all have been
written.
Returns

4 Thestrncpyfunction returns the value ofs1.

### 7.21.3 Concatenation functions

```
7.21.3.1 Thestrcatfunction
Synopsis
```
1 #include <string.h>
char *strcat(char * restrict s1,
const char * restrict s2);
Description

2 Thestrcat function appends a copy of the string pointed to bys2 (including the
terminating null character) to the end of the string pointed to bys1. The initial character
ofs2 overwrites the null character at the end ofs1. If copying takes place between
objects that overlap, the behavior is undefined.
Returns

3 Thestrcatfunction returns the value ofs1.

```
7.21.3.2 Thestrncatfunction
Synopsis
```
1 #include <string.h>
char *strncat(char * restrict s1,
const char * restrict s2,
size_t n);
Description

2 The strncat function appends not more than n characters (a null character and
characters that follow it are not appended) from the array pointed to bys2to the end of
the string pointed to bys1. The initial character ofs2overwrites the null character at the
end ofs1. A terminating null character is always appended to the result.261) If copying

```
260) Thus, if there is no null character in the firstncharacters of the array pointed to bys2, the result will
not be null-terminated.
261) Thus, the maximum number of characters that can end up in the array pointed to by s1 is
strlen(s1)+n+1.
```
```
326 Library §7.21.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
takes place between objects that overlap, the behavior is undefined.
Returns
```
3 Thestrncatfunction returns the value ofs1.

```
Forward references: thestrlenfunction (7.21.6.3).
```
### 7.21.4 Comparison functions

1 The sign of a nonzero value returned by the comparison functionsmemcmp,strcmp,
andstrncmpis determined by the sign of the difference between the values of the first
pair of characters (both interpreted asunsigned char) that differ in the objects being
compared.
7.21.4.1 Thememcmpfunction
Synopsis

1 #include <string.h>
int memcmp(const void *s1, const void *s2, size_t n);
Description

2 Thememcmpfunction compares the firstncharacters of the object pointed to bys1to
the firstncharacters of the object pointed to bys2.262)
Returns

3 The memcmp function returns an integer greater than, equal to, or less than zero,
accordingly as the object pointed to bys1is greater than, equal to, or less than the object
pointed to bys2.
7.21.4.2 Thestrcmpfunction
Synopsis

1 #include <string.h>
int strcmp(const char *s1, const char *s2);
Description

2 Thestrcmpfunction compares the string pointed to bys1to the string pointed to by
s2.
Returns

3 The strcmp function returns an integer greater than, equal to, or less than zero,
accordingly as the string pointed to bys1is greater than, equal to, or less than the string

```
262) The contents of ‘‘holes’’ used as padding for purposes of alignment within structure objects are
indeterminate. Strings shorter than their allocated space and unions may also cause problems in
comparison.
```
```
§7.21.4.2 Library 327
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
pointed to bys2.
7.21.4.3 Thestrcollfunction
Synopsis
```
1 #include <string.h>
int strcoll(const char *s1, const char *s2);
Description
Thestrcollfunction compares the string pointed to bys1to the string pointed to by
s2, both interpreted as appropriate to theLC_COLLATEcategory of the current locale.
Returns

2 The strcoll function returns an integer greater than, equal to, or less than zero,
accordingly as the string pointed to bys1is greater than, equal to, or less than the string
pointed to bys2when both are interpreted as appropriate to the current locale.
7.21.4.4 Thestrncmpfunction
Synopsis

1 #include <string.h>
int strncmp(const char *s1, const char *s2, size_t n);
Description

2 Thestrncmpfunction compares not more thanncharacters (characters that follow a
null character are not compared) from the array pointed to bys1to the array pointed to
bys2.
Returns

3 The strncmp function returns an integer greater than, equal to, or less than zero,
accordingly as the possibly null-terminated array pointed to bys1is greater than, equal
to, or less than the possibly null-terminated array pointed to bys2.
7.21.4.5 Thestrxfrmfunction
Synopsis

1 #include <string.h>
size_t strxfrm(char * restrict s1,
const char * restrict s2,
size_t n);
Description

2 Thestrxfrmfunction transforms the string pointed to bys2and places the resulting
string into the array pointed to bys1. The transformation is such that if thestrcmp
function is applied to two transformed strings, it returns a value greater than, equal to, or

```
328 Library §7.21.4.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
less than zero, corresponding to the result of thestrcollfunction applied to the same
two original strings. No more than n characters are placed into the resulting array
pointed to bys1, including the terminating null character. Ifnis zero,s1is permitted to
be a null pointer. If copying takes place between objects that overlap, the behavior is
undefined.
Returns
```
3 Thestrxfrmfunction returns the length of the transformed string (not including the
terminating null character). If the value returned isnor more, the contents of the array
pointed to bys1are indeterminate.

4 EXAMPLE The value of the following expression is the size of the array needed to hold the
transformation of the string pointed to bys.
1 + strxfrm(NULL, s, 0)

### 7.21.5 Search functions

```
7.21.5.1 Thememchrfunction
Synopsis
```
1 #include <string.h>
void *memchr(const void *s, int c, size_t n);
Description

2 The memchrfunction locates the first occurrence of c(converted to an unsigned
char) in the initialncharacters (each interpreted asunsigned char) of the object
pointed to bys.
Returns

3 Thememchrfunction returns a pointer to the located character, or a null pointer if the
character does not occur in the object.
7.21.5.2 Thestrchrfunction
Synopsis

1 #include <string.h>
char *strchr(const char *s, int c);
Description

2 Thestrchr function locates the first occurrence ofc(converted to achar)inthe
string pointed to by s. The terminating null character is considered to be part of the
string.
Returns

3 Thestrchrfunction returns a pointer to the located character, or a null pointer if the
character does not occur in the string.
§7.21.5.2 Library 329


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.21.5.3 Thestrcspnfunction
Synopsis
```
1 #include <string.h>
size_t strcspn(const char *s1, const char *s2);
Description

2 Thestrcspnfunction computes the length of the maximum initial segment of the string
pointed to bys1which consists entirely of charactersnotfrom the string pointed to by
s2.
Returns

3 Thestrcspnfunction returns the length of the segment.

```
7.21.5.4 Thestrpbrkfunction
Synopsis
```
1 #include <string.h>
char *strpbrk(const char *s1, const char *s2);
Description

2 Thestrpbrkfunction locates the first occurrence in the string pointed to bys1of any
character from the string pointed to bys2.
Returns

3 Thestrpbrkfunction returns a pointer to the character, or a null pointer if no character
froms2occurs ins1.
7.21.5.5 Thestrrchrfunction
Synopsis

1 #include <string.h>
char *strrchr(const char *s, int c);
Description

2 Thestrrchrfunction locates the last occurrence ofc(converted to achar)inthe
string pointed to bys. The terminating null character is considered to be part of the
string.
Returns

3 Thestrrchrfunction returns a pointer to the character, or a null pointer ifcdoes not
occur in the string.

```
330 Library §7.21.5.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.21.5.6 Thestrspnfunction
Synopsis
```
1 #include <string.h>
size_t strspn(const char *s1, const char *s2);
Description

2 Thestrspnfunction computes the length of the maximum initial segment of the string
pointed to bys1which consists entirely of characters from the string pointed to bys2.
Returns

3 Thestrspnfunction returns the length of the segment.

```
7.21.5.7 Thestrstrfunction
Synopsis
```
1 #include <string.h>
char *strstr(const char *s1, const char *s2);
Description

2 Thestrstrfunction locates the first occurrence in the string pointed to bys1of the
sequence of characters (excluding the terminating null character) in the string pointed to
bys2.
Returns

3 Thestrstrfunction returns a pointer to the located string, or a null pointer if the string
is not found. Ifs2points to a string with zero length, the function returnss1.
7.21.5.8 Thestrtokfunction
Synopsis

1 #include <string.h>
char *strtok(char * restrict s1,
const char * restrict s2);
Description

2 A sequence of calls to thestrtokfunction breaks the string pointed to bys1into a
sequence of tokens, each of which is delimited by a character from the string pointed to
bys2. The first call in the sequence has a non-null first argument; subsequent calls in the
sequence have a null first argument. The separator string pointed to by s2 may be
different from call to call.

3 The first call in the sequence searches the string pointed to bys1for the first character
that isnotcontained in the current separator string pointed to bys2. If no such character
is found, then there are no tokens in the string pointed to bys1and thestrtokfunction

```
§7.21.5.8 Library 331
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
returns a null pointer. If such a character is found, it is the start of the first token.
```
4 Thestrtokfunction then searches from there for a character thatiscontained in the
current separator string. If no such character is found, the current token extends to the
end of the string pointed to bys1, and subsequent searches for a token will return a null
pointer. If such a character is found, it is overwritten by a null character, which
terminates the current token. The strtokfunction saves a pointer to the following
character, from which the next search for a token will start.

5 Each subsequent call, with a null pointer as the value of the first argument, starts
searching from the saved pointer and behaves as described above.

6 The implementation shall behave as if no library function calls thestrtokfunction.

```
Returns
```
7 Thestrtokfunction returns a pointer to the first character of a token, or a null pointer
if there is no token.

8 EXAMPLE
#include <string.h>
static char str[] = "?a???b,,,#c";
char *t;
t = strtok(str, "?"); // t points to the token "a"
t = strtok(NULL, ","); // t points to the token "??b"
t = strtok(NULL, "#,"); // t points to the token "c"
t = strtok(NULL, "?"); // t is a null pointer

### 7.21.6 Miscellaneous functions

```
7.21.6.1 Thememsetfunction
Synopsis
```
1 #include <string.h>
void *memset(void *s, int c, size_t n);
Description

2 Thememsetfunction copies the value ofc(converted to anunsigned char) into
each of the firstncharacters of the object pointed to bys.
Returns

3 Thememsetfunction returns the value ofs.

```
332 Library §7.21.6.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.21.6.2 Thestrerrorfunction
Synopsis
```
1 #include <string.h>
char *strerror(int errnum);
Description

2 Thestrerrorfunction maps the number inerrnumto a message string. Typically,
the values forerrnumcome fromerrno,butstrerrorshall map any value of type
intto a message.

3 The implementation shall behave as if no library function calls thestrerrorfunction.

```
Returns
```
4 Thestrerrorfunction returns a pointer to the string, the contents of which are locale-
specific. The array pointed to shall not be modified by the program, but may be
overwritten by a subsequent call to thestrerrorfunction.
7.21.6.3 Thestrlenfunction
Synopsis

1 #include <string.h>
size_t strlen(const char *s);
Description

2 Thestrlenfunction computes the length of the string pointed to bys.

```
Returns
```
3 Thestrlenfunction returns the number of characters that precede the terminating null
character.

```
§7.21.6.3 Library 333
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.22 Type-generic math<tgmath.h>

1 The header<tgmath.h> includes the headers<math.h>and <complex.h>and
defines several type-generic macros.

2 Of the<math.h>and <complex.h>functions without anf(float)orl(long
double) suffix, several have one or more parameters whose corresponding real type is
double. For each such function, exceptmodf, there is a corresponding type-generic
macro.263) The parameters whose corresponding real type isdoublein the function
synopsis are generic parameters. Use of the macro invokes a function whose
corresponding real type and type domain are determined by the arguments for the generic
parameters.264)

3 Use of the macro invokes a function whose generic parameters have the corresponding
real type determined as follows:
— First, if any argument for generic parameters has type long double, the type
determined islong double.
— Otherwise, if any argument for generic parameters has typedoubleor is of integer
type, the type determined isdouble.
— Otherwise, the type determined isfloat.

4 For each unsuffixed function in <math.h> for which there is a function in
<complex.h> with the same name except for a c prefix, the corresponding type-
generic macro (for both functions) has the same name as the function in<math.h>. The
corresponding type-generic macro forfabsandcabsisfabs.

```
263) Like other function-like macros in Standard libraries, each type-generic macro can be suppressed to
make available the corresponding ordinary function.
264) If the type of the argument is not compatible with the type of the parameter for the selected function,
the behavior is undefined.
```
```
334 Library §7.22
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
<math.h> <complex.h> type-generic
function function macro
acos cacos acos
asin casin asin
atan catan atan
acosh cacosh acosh
asinh casinh asinh
atanh catanh atanh
cos ccos cos
sin csin sin
tan ctan tan
cosh ccosh cosh
sinh csinh sinh
tanh ctanh tanh
exp cexp exp
log clog log
pow cpow pow
sqrt csqrt sqrt
fabs cabs fabs
If at least one argument for a generic parameter is complex, then use of the macro invokes
a complex function; otherwise, use of the macro invokes a real function.
```
5 For each unsuffixed function in <math.h> without a c-prefixed counterpart in
<complex.h>, the corresponding type-generic macro has the same name as the
function. These type-generic macros are:
atan2
cbrt
ceil
copysign
erf
erfc
exp2
expm1
fdim
floor

```
fma
fmax
fmin
fmod
frexp
hypot
ilogb
ldexp
lgamma
llrint
```
```
llround
log10
log1p
log2
logb
lrint
lround
nearbyint
nextafter
nexttoward
```
```
remainder
remquo
rint
round
scalbn
scalbln
tgamma
trunc
```
```
If all arguments for generic parameters are real, then use of the macro invokes a real
function; otherwise, use of the macro results in undefined behavior.
```
6 For each unsuffixed function in<complex.h>that is not ac-prefixed counterpart to a
function in<math.h>, the corresponding type-generic macro has the same name as the
function. These type-generic macros are:

```
§7.22 Library 335
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
carg
cimag
```
```
conj
cproj
```
```
creal
```
```
Use of the macro with any real or complex argument invokes a complex function.
```
7 EXAMPLE With the declarations
#include <tgmath.h>
int n;
float f;
double d;
long double ld;
float complex fc;
double complex dc;
long double complex ldc;
functions invoked by use of type-generic macros are shown in the following table:
macro use invokes
exp(n) exp(n), the function
acosh(f) acoshf(f)
sin(d) sin(d), the function
atan(ld) atanl(ld)
log(fc) clogf(fc)
sqrt(dc) csqrt(dc)
pow(ldc, f) cpowl(ldc, f)
remainder(n, n) remainder(n, n), the function
nextafter(d, f) nextafter(d, f), the function
nexttoward(f, ld) nexttowardf(f, ld)
copysign(n, ld) copysignl(n, ld)
ceil(fc) undefined behavior
rint(dc) undefined behavior
fmax(ldc, ld) undefined behavior
carg(n) carg(n), the function
cproj(f) cprojf(f)
creal(d) creal(d), the function
cimag(ld) cimagl(ld)
cabs(fc) cabsf(fc)
carg(dc) carg(dc), the function
cproj(ldc) cprojl(ldc)

```
336 Library §7.22
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.23 Date and time<time.h>

### 7.23.1 Components of time

1 The header<time.h>defines two macros, and declares several types and functions for
manipulating time. Many functions deal with acalendar timethat represents the current
date (according to the Gregorian calendar) and time. Some functions deal with local
time, which is the calendar time expressed for some specific time zone, and withDaylight
Saving Time, which is a temporary change in the algorithm for determining local time.
The local time zone and Daylight Saving Time are implementation-defined.

2 The macros defined areNULL(described in 7.17); and

```
CLOCKS_PER_SEC
which expands to a constant expression with typeclock_t(described below) that is the
number per second of the value returned by theclockfunction.
```
3 The types declared aresize_t(described in 7.17);

```
clock_t
and
time_t
which are arithmetic types capable of representing times; and
struct tm
which holds the components of a calendar time, called thebroken-down time.
```
4 The range and precision of times representable in clock_t and time_t are
implementation-defined. Thetmstructure shall contain at least the following members,
in any order. The semantics of the members and their normal ranges are expressed in the
comments.265)
int tm_sec; // seconds after the minute — [0, 60]
int tm_min; // minutes after the hour — [0, 59]
int tm_hour; // hours since midnight — [0, 23]
int tm_mday; // day of the month — [1, 31]
int tm_mon; // months since January — [0, 11]
int tm_year; // years since 1900
int tm_wday; // days since Sunday — [0, 6]
int tm_yday; // days since January 1 — [0, 365]
int tm_isdst; // Daylight Saving Time flag

```
265) The range [0, 60] fortm_secallows for a positive leap second.
```
```
§7.23.1 Library 337
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
The value oftm_isdstis positive if Daylight Saving Time is in effect, zero if Daylight
Saving Time is not in effect, and negative if the information is not available.
```
### 7.23.2 Time manipulation functions

```
7.23.2.1 Theclockfunction
Synopsis
```
1 #include <time.h>
clock_t clock(void);
Description

2 Theclockfunction determines the processor time used.

```
Returns
```
3 Theclockfunction returns the implementation’s best approximation to the processor
time used by the program since the beginning of an implementation-defined era related
only to the program invocation. To determine the time in seconds, the value returned by
theclockfunction should be divided by the value of the macroCLOCKS_PER_SEC.If
the processor time used is not available or its value cannot be represented, the function
returns the value(clock_t)(-1).266)
7.23.2.2 Thedifftimefunction
Synopsis

1 #include <time.h>
double difftime(time_t time1, time_t time0);
Description

2 Thedifftimefunction computes the difference between two calendar times:time1 -
time0.
Returns

3 Thedifftimefunction returns the difference expressed in seconds as adouble.

```
266) In order to measure the time spent in a program, theclockfunction should be called at the start of
the program and its return value subtracted from the value returned by subsequent calls.
```
```
338 Library §7.23.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.23.2.3 Themktimefunction
Synopsis
```
1 #include <time.h>
time_t mktime(struct tm *timeptr);
Description

2 Themktimefunction converts the broken-down time, expressed as local time, in the
structure pointed to bytimeptrinto a calendar time value with the same encoding as
that of the values returned by thetimefunction. The original values of thetm_wday
andtm_yday components of the structure are ignored, and the original values of the
other components are not restricted to the ranges indicated above.267) On successful
completion, the values of thetm_wdayandtm_ydaycomponents of the structure are
set appropriately, and the other components are set to represent the specified calendar
time, but with their values forced to the ranges indicated above; the final value of
tm_mdayis not set untiltm_monandtm_yearare determined.
Returns

3 Themktimefunction returns the specified calendar time encoded as a value of type
time_t. If the calendar time cannot be represented, the function returns the value
(time_t)(-1).

4 EXAMPLE What day of the week is July 4, 2001?
#include <stdio.h>
#include <time.h>
static const char *const wday[] = {
"Sunday", "Monday", "Tuesday", "Wednesday",
"Thursday", "Friday", "Saturday", "-unknown-"
};
struct tm time_str;
/* ... */

```
267) Thus, a positive or zero value fortm_isdstcauses themktimefunction to presume initially that
Daylight Saving Time, respectively, is or is not in effect for the specified time. A neg ative value
causes it to attempt to determine whether Daylight Saving Time is in effect for the specified time.
```
```
§7.23.2.3 Library 339
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
time_str.tm_year = 2001 - 1900;
time_str.tm_mon =7-1;
time_str.tm_mday = 4;
time_str.tm_hour = 0;
time_str.tm_min = 0;
time_str.tm_sec = 1;
time_str.tm_isdst = -1;
if (mktime(&time_str) == (time_t)(-1))
time_str.tm_wday = 7;
printf("%s\n", wday[time_str.tm_wday]);
7.23.2.4 Thetimefunction
Synopsis
```
1 #include <time.h>
time_t time(time_t *timer);
Description

2 Thetimefunction determines the current calendar time. The encoding of the value is
unspecified.
Returns

3 The time function returns the implementation’s best approximation to the current
calendar time. The value (time_t)(-1) is returned if the calendar time is not
available. Iftimeris not a null pointer, the return value is also assigned to the object it
points to.

### 7.23.3 Time conversion functions

1 Except for thestrftimefunction, these functions each return a pointer to one of two
types of static objects: a broken-down time structure or an array ofchar. Execution of
any of the functions that return a pointer to one of these object types may overwrite the
information in any object of the same type pointed to by the value returned from any
previous call to any of them. The implementation shall behave as if no other library
functions call these functions.
7.23.3.1 Theasctimefunction
Synopsis

1 #include <time.h>
char *asctime(const struct tm *timeptr);
Description

2 Theasctimefunction converts the broken-down time in the structure pointed to by
timeptrinto a string in the form
Sun Sep 16 01:03:52 1973\n\0

```
340 Library §7.23.3.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
using the equivalent of the following algorithm.
char *asctime(const struct tm *timeptr)
{
static const char wday_name[7][3] = {
"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
static const char mon_name[12][3] = {
"Jan", "Feb", "Mar", "Apr", "May", "Jun",
"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
static char result[26];
sprintf(result, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
wday_name[timeptr->tm_wday],
mon_name[timeptr->tm_mon],
timeptr->tm_mday, timeptr->tm_hour,
timeptr->tm_min, timeptr->tm_sec,
1900 + timeptr->tm_year);
return result;
}
Returns
```
3 Theasctimefunction returns a pointer to the string.

```
7.23.3.2 Thectimefunction
Synopsis
```
1 #include <time.h>
char *ctime(const time_t *timer);
Description

2 Thectimefunction converts the calendar time pointed to bytimerto local time in the
form of a string. It is equivalent to
asctime(localtime(timer))
Returns

3 Thectimefunction returns the pointer returned by theasctimefunction with that
broken-down time as argument.
Forward references: thelocaltimefunction (7.23.3.4).

```
§7.23.3.2 Library 341
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.23.3.3 Thegmtimefunction
Synopsis
```
1 #include <time.h>
struct tm *gmtime(const time_t *timer);
Description

2 Thegmtimefunction converts the calendar time pointed to bytimerinto a broken-
down time, expressed as UTC.
Returns

3 Thegmtimefunction returns a pointer to the broken-down time, or a null pointer if the
specified time cannot be converted to UTC.
7.23.3.4 Thelocaltimefunction
Synopsis

1 #include <time.h>
struct tm *localtime(const time_t *timer);
Description

2 The localtime function converts the calendar time pointed to by timer into a
broken-down time, expressed as local time.
Returns

3 Thelocaltimefunction returns a pointer to the broken-down time, or a null pointer if
the specified time cannot be converted to local time.
7.23.3.5 Thestrftimefunction
Synopsis

1 #include <time.h>
size_t strftime(char * restrict s,
size_t maxsize,
const char * restrict format,
const struct tm * restrict timeptr);
Description

2 Thestrftimefunction places characters into the array pointed to bysas controlled by
the string pointed to byformat. The format shall be a multibyte character sequence,
beginning and ending in its initial shift state. Theformatstring consists of zero or
more conversion specifiers and ordinary multibyte characters. A conversion specifier
consists of a%character, possibly followed by anEorOmodifier character (described
below), followed by a character that determines the behavior of the conversion specifier.
All ordinary multibyte characters (including the terminating null character) are copied
342 Library §7.23.3.5


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
unchanged into the array. If copying takes place between objects that overlap, the
behavior is undefined. No more thanmaxsizecharacters are placed into the array.
```
3 Each conversion specifier is replaced by appropriate characters as described in the
following list. The appropriate characters are determined using theLC_TIMEcategory
of the current locale and by the values of zero or more members of the broken-down time
structure pointed to bytimeptr, as specified in brackets in the description. If any of
the specified values is outside the normal range, the characters stored are unspecified.
%a is replaced by the locale’s abbreviated weekday name. [tm_wday]
%A is replaced by the locale’s full weekday name. [tm_wday]
%b is replaced by the locale’s abbreviated month name. [tm_mon]
%B is replaced by the locale’s full month name. [tm_mon]
%c is replaced by the locale’s appropriate date and time representation. [all specified
in 7.23.1]
%C is replaced by the year divided by 100 and truncated to an integer, as a decimal
number ( 00 − 99 ). [tm_year]
%d is replaced by the day of the month as a decimal number ( 01 − 31 ). [tm_mday]
%D is equivalent to ‘‘%m/%d/%y’’. [tm_mon,tm_mday,tm_year]
%e is replaced by the day of the month as a decimal number ( 1 − 31 ); a single digit is
preceded by a space. [tm_mday]
%F is equivalent to ‘‘%Y−%m−%d’’ (the ISO 8601 date format). [tm_year,tm_mon,
tm_mday]
%g is replaced by the last 2 digits of the week-based year (see below) as a decimal
number ( 00 − 99 ). [tm_year,tm_wday,tm_yday]
%G is replaced by the week-based year (see below) as a decimal number (e.g., 1997).
[tm_year,tm_wday,tm_yday]
%h is equivalent to ‘‘%b’’. [tm_mon]
%H is replaced by the hour (24-hour clock) as a decimal number ( 00 − 23 ). [tm_hour]
%I is replaced by the hour (12-hour clock) as a decimal number ( 01 − 12 ). [tm_hour]
%j is replaced by the day of the year as a decimal number ( 001 − 366 ). [tm_yday]
%m is replaced by the month as a decimal number ( 01 − 12 ). [tm_mon]
%M is replaced by the minute as a decimal number ( 00 − 59 ). [tm_min]
%n is replaced by a new-line character.
%p is replaced by the locale’s equivalent of the AM/PM designations associated with a
12-hour clock. [tm_hour]
%r is replaced by the locale’s 12-hour clock time. [tm_hour,tm_min,tm_sec]
%R is equivalent to ‘‘%H:%M’’. [tm_hour,tm_min]
%S is replaced by the second as a decimal number ( 00 − 60 ). [tm_sec]
%t is replaced by a horizontal-tab character.
%T is equivalent to ‘‘%H:%M:%S’’ (the ISO 8601 time format). [tm_hour,tm_min,
tm_sec]

```
§7.23.3.5 Library 343
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
%u is replaced by the ISO 8601 weekday as a decimal number ( 1 − 7 ),where Monday
is 1. [tm_wday]
%U is replaced by the week number of the year (the first Sunday as the first day of week
1) as a decimal number ( 00 − 53 ). [tm_year,tm_wday,tm_yday]
%V is replaced by the ISO 8601 week number (see below) as a decimal number
( 01 − 53 ). [tm_year,tm_wday,tm_yday]
%w is replaced by the weekday as a decimal number ( 0 − 6 ), where Sunday is 0.
[tm_wday]
%W is replaced by the week number of the year (the first Monday as the first day of
week 1) as a decimal number ( 00 − 53 ). [tm_year,tm_wday,tm_yday]
%x is replaced by the locale’s appropriate date representation. [all specified in 7.23.1]
%X is replaced by the locale’s appropriate time representation. [all specified in 7.23.1]
%y is replaced by the last 2 digits of the year as a decimal number ( 00 − 99 ).
[tm_year]
%Y is replaced by the year as a decimal number (e.g., 1997 ). [tm_year]
%z is replaced by the offset from UTC in the ISO 8601 format ‘‘−0430’’ (meaning 4
hours 30 minutes behind UTC, west of Greenwich), or by no characters if no time
zone is determinable. [tm_isdst]
%Z is replaced by the locale’s time zone name or abbreviation, or by no characters if no
time zone is determinable. [tm_isdst]
%% is replaced by%.
```
4 Some conversion specifiers can be modified by the inclusion of an E or O modifier
character to indicate an alternative format or specification. If the alternative format or
specification does not exist for the current locale, the modifier is ignored.
%Ec is replaced by the locale’s alternative date and time representation.
%EC is replaced by the name of the base year (period) in the locale’s alternative
representation.
%Ex is replaced by the locale’s alternative date representation.
%EX is replaced by the locale’s alternative time representation.
%Ey is replaced by the offset from %EC (year only) in the locale’s alternative
representation.
%EY is replaced by the locale’s full alternative year representation.
%Od is replaced by the day of the month, using the locale’s alternative numeric symbols
(filled as needed with leading zeros, or with leading spaces if there is no alternative
symbol for zero).
%Oe is replaced by the day of the month, using the locale’s alternative numeric symbols
(filled as needed with leading spaces).
%OH is replaced by the hour (24-hour clock), using the locale’s alternative numeric
symbols.

```
344 Library §7.23.3.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
%OI is replaced by the hour (12-hour clock), using the locale’s alternative numeric
symbols.
%Om is replaced by the month, using the locale’s alternative numeric symbols.
%OM is replaced by the minutes, using the locale’s alternative numeric symbols.
%OS is replaced by the seconds, using the locale’s alternative numeric symbols.
%Ou is replaced by the ISO 8601 weekday as a number in the locale’s alternative
representation, where Monday is 1.
%OU is replaced by the week number, using the locale’s alternative numeric symbols.
%OV is replaced by the ISO 8601 week number, using the locale’s alternative numeric
symbols.
%Ow is replaced by the weekday as a number, using the locale’s alternative numeric
symbols.
%OW is replaced by the week number of the year, using the locale’s alternative numeric
symbols.
%Oy is replaced by the last 2 digits of the year, using the locale’s alternative numeric
symbols.
```
5 %g,%G, and%Vgive values according to the ISO 8601 week-based year. In this system,
weeks begin on a Monday and week 1 of the year is the week that includes January 4th,
which is also the week that includes the first Thursday of the year, and is also the first
week that contains at least four days in the year. If the first Monday of January is the
2nd, 3rd, or 4th, the preceding days are part of the last week of the preceding year; thus,
for Saturday 2nd January 1999,%Gis replaced by 1998 and%Vis replaced by 53 .If
December 29th, 30th, or 31st is a Monday, it and any following days are part of week 1 of
the following year. Thus, for Tuesday 30th December 1997,%Gis replaced by 1998 and
%Vis replaced by 01.

6 If a conversion specifier is not one of the above, the behavior is undefined.

7 In the"C"locale, theEandOmodifiers are ignored and the replacement strings for the
following specifiers are:
%a the first three characters of%A.
%A one of ‘‘Sunday’’, ‘‘Monday’’, ... , ‘‘Saturday’’.
%b the first three characters of%B.
%B one of ‘‘January’’, ‘‘February’’, ... , ‘‘December’’.
%c equivalent to ‘‘%a %b %e %T %Y’’.
%p one of ‘‘AM’’ or ‘‘PM’’.
%r equivalent to ‘‘%I:%M:%S %p’’.
%x equivalent to ‘‘%m/%d/%y’’.
%X equivalent to%T.
%Z implementation-defined.

```
§7.23.3.5 Library 345
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
8 If the total number of resulting characters including the terminating null character is not
more thanmaxsize, thestrftimefunction returns the number of characters placed
into the array pointed to bysnot including the terminating null character. Otherwise,
zero is returned and the contents of the array are indeterminate.

```
346 Library §7.23.3.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## 7.24 Extended multibyte and wide character utilities<wchar.h>

### 7.24.1 Introduction

1 The header <wchar.h> declares four data types, one tag, four macros, and many
functions.268)

2 The types declared arewchar_tandsize_t(both described in 7.17);

```
mbstate_t
which is an object type other than an array type that can hold the conversion state
information necessary to convert between sequences of multibyte characters and wide
characters;
wint_t
which is an integer type unchanged by default argument promotions that can hold any
value corresponding to members of the extended character set, as well as at least one
value that does not correspond to any member of the extended character set (seeWEOF
below);269)and
struct tm
which is declared as an incomplete structure type (the contents are described in 7.23.1).
```
3 The macros defined are NULL (described in 7.17); WCHAR_MIN and WCHAR_MAX
(described in 7.18.3); and
WEOF
which expands to a constant expression of type wint_t whose value does not
correspond to any member of the extended character set.270) It is accepted (and returned)
by several functions in this subclause to indicateend-of-file, that is, no more input from a
stream. It is also used as a wide character value that does not correspond to any member
of the extended character set.

4 The functions declared are grouped as follows:

```
— Functions that perform input and output of wide characters, or multibyte characters,
or both;
— Functions that provide wide string numeric conversion;
```
```
268) See ‘‘future library directions’’ (7.26.12).
269)wchar_tandwint_tcan be the same integer type.
270) The value of the macroWEOFmay differ from that ofEOFand need not be negative.
```
```
§7.24.1 Library 347
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— Functions that perform general wide string manipulation;
— Functions for wide string date and time conversion; and
— Functions that provide extended capabilities for conversion between multibyte and
wide character sequences.
```
5 Unless explicitly stated otherwise, if the execution of a function described in this
subclause causes copying to take place between objects that overlap, the behavior is
undefined.

### 7.24.2 Formatted wide character input/output functions

1 The formatted wide character input/output functions shall behave as if there is a sequence
point after the actions associated with each specifier.271)
7.24.2.1 Thefwprintffunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
int fwprintf(FILE * restrict stream,
const wchar_t * restrict format, ...);
Description

2 The fwprintffunction writes output to the stream pointed to by stream, under
control of the wide string pointed to byformatthat specifies how subsequent arguments
are converted for output. If there are insufficient arguments for the format, the behavior
is undefined. If the format is exhausted while arguments remain, the excess arguments
are evaluated (as always) but are otherwise ignored. Thefwprintffunction returns
when the end of the format string is encountered.

3 The format is composed of zero or more directives: ordinary wide characters (not%),
which are copied unchanged to the output stream; and conversion specifications, each of
which results in fetching zero or more subsequent arguments, converting them, if
applicable, according to the corresponding conversion specifier, and then writing the
result to the output stream.

4 Each conversion specification is introduced by the wide character %. After the%, the
following appear in sequence:
— Zero or more flags (in any order) that modify the meaning of the conversion
specification.

```
271) Thefwprintffunctions perform writes to memory for the%nspecifier.
```
```
348 Library §7.24.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— An optional minimumfield width. If the converted value has fewer wide characters
than the field width, it is padded with spaces (by default) on the left (or right, if the
left adjustment flag, described later, has been given) to the field width. The field
width takes the form of an asterisk*(described later) or a decimal integer.272)
— An optionalprecisionthat gives the minimum number of digits to appear for thed,i,
o,u,x, andXconversions, the number of digits to appear after the decimal-point
wide character for a, A, e, E, f, andF conversions, the maximum number of
significant digits for the gand G conversions, or the maximum number of wide
characters to be written forsconversions. The precision takes the form of a period
(.) followed either by an asterisk* (described later) or by an optional decimal
integer; if only the period is specified, the precision is taken as zero. If a precision
appears with any other conversion specifier, the behavior is undefined.
— An optionallength modifierthat specifies the size of the argument.
—Aconversion specifier wide character that specifies the type of conversion to be
applied.
```
5 As noted above, a field width, or precision, or both, may be indicated by an asterisk. In
this case, an int argument supplies the field width or precision. The arguments
specifying field width, or precision, or both, shall appear (in that order) before the
argument (if any) to be converted. A negative field width argument is taken as a-flag
followed by a positive field width. A neg ative precision argument is taken as if the
precision were omitted.

6 The flag wide characters and their meanings are:

- The result of the conversion is left-justified within the field. (It is right-justified if
    this flag is not specified.)
+ The result of a signed conversion always begins with a plus or minus sign. (It
    begins with a sign only when a negative value is converted if this flag is not
    specified.)273)
space If the first wide character of a signed conversion is not a sign, or if a signed
conversion results in no wide characters, a space is prefixed to the result. If the
spaceand+flags both appear, thespaceflag is ignored.
# The result is converted to an ‘‘alternative form’’. Foroconversion, it increases
the precision, if and only if necessary, to force the first digit of the result to be a
zero (if the value and precision are both 0, a single 0 is printed). Forx(orX)

```
272) Note that 0 is taken as a flag, not as the beginning of a field width.
273) The results of all floating conversions of a negative zero, and of negative values that round to zero,
include a minus sign.
```
```
§7.24.2.1 Library 349
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
conversion, a nonzero result has0x(or0X) prefixed to it. Fora,A,e,E,f,F,g,
and G conversions, the result of converting a floating-point number always
contains a decimal-point wide character, even if no digits follow it. (Normally, a
decimal-point wide character appears in the result of these conversions only if a
digit follows it.) ForgandGconversions, trailing zeros arenotremoved from the
result. For other conversions, the behavior is undefined.
0 For d, i, o, u,x,X, a, A, e, E,f,F, g, and G conversions, leading zeros
(following any indication of sign or base) are used to pad to the field width rather
than performing space padding, except when converting an infinity or NaN. If the
0 and - flags both appear, the 0 flag is ignored. For d, i,o,u,x, and X
conversions, if a precision is specified, the 0 flag is ignored. For other
conversions, the behavior is undefined.
```
7 The length modifiers and their meanings are:

```
hh Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
signed charorunsigned char argument (the argument will have
been promoted according to the integer promotions, but its value shall be
converted tosigned charorunsigned charbefore printing); or that
a followingnconversion specifier applies to a pointer to asigned char
argument.
h Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
short intorunsigned short intargument (the argument will
have been promoted according to the integer promotions, but its value shall
be converted toshort intorunsigned short intbefore printing);
or that a followingnconversion specifier applies to a pointer to ashort
intargument.
l(ell) Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
long int or unsigned long int argument; that a following n
conversion specifier applies to a pointer to along intargument; that a
following c conversion specifier applies to a wint_t argument; that a
following s conversion specifier applies to a pointer to a wchar_t
argument; or has no effect on a followinga,A,e,E,f,F,g,orGconversion
specifier.
ll(ell-ell) Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
long long intorunsigned long long intargument; or that a
followingnconversion specifier applies to a pointer to along long int
argument.
j Specifies that a followingd,i,o,u,x,orXconversion specifier applies to
anintmax_toruintmax_targument; or that a followingnconversion
```
```
350 Library §7.24.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
specifier applies to a pointer to anintmax_targument.
z Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
size_t or the corresponding signed integer type argument; or that a
followingnconversion specifier applies to a pointer to a signed integer type
corresponding tosize_targument.
t Specifies that a followingd,i,o,u,x,orXconversion specifier applies to a
ptrdiff_tor the corresponding unsigned integer type argument; or that a
following n conversion specifier applies to a pointer to a ptrdiff_t
argument.
L Specifies that a following a,A, e,E,f,F,g,orGconversion specifier
applies to along doubleargument.
If a length modifier appears with any conversion specifier other than as specified above,
the behavior is undefined.
```
8 The conversion specifiers and their meanings are:

```
d,i Theintargument is converted to signed decimal in the style[−]dddd. The
precision specifies the minimum number of digits to appear; if the value
being converted can be represented in fewer digits, it is expanded with
leading zeros. The default precision is 1. The result of converting a zero
value with a precision of zero is no wide characters.
o,u,x,X Theunsigned intargument is converted to unsigned octal (o), unsigned
decimal (u), or unsigned hexadecimal notation (xorX) in the styledddd; the
letters abcdef are used forx conversion and the lettersABCDEF forX
conversion. The precision specifies the minimum number of digits to appear;
if the value being converted can be represented in fewer digits, it is expanded
with leading zeros. The default precision is 1. The result of converting a
zero value with a precision of zero is no wide characters.
f,F Adoubleargument representing a floating-point number is converted to
decimal notation in the style[−]ddd.ddd, where the number of digits after
the decimal-point wide character is equal to the precision specification. If the
precision is missing, it is taken as 6; if the precision is zero and the#flag is
not specified, no decimal-point wide character appears. If a decimal-point
wide character appears, at least one digit appears before it. The value is
rounded to the appropriate number of digits.
Adoubleargument representing an infinity is converted in one of the styles
[-]inf or [-]infinity — which style is implementation-defined. A
double argument representing a NaN is converted in one of the styles
[-]nanor[-]nan(n-wchar-sequence)— which style, and the meaning of
any n-wchar-sequence, is implementation-defined. The F conversion
§7.24.2.1 Library 351
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

```
specifier producesINF,INFINITY,orNANinstead ofinf,infinity,or
nan, respectively.274)
```
e,E Adoubleargument representing a floating-point number is converted in the
style [−]d.ddde±dd, where there is one digit (which is nonzero if the
argument is nonzero) before the decimal-point wide character and the number
of digits after it is equal to the precision; if the precision is missing, it is taken
as 6; if the precision is zero and the#flag is not specified, no decimal-point
wide character appears. The value is rounded to the appropriate number of
digits. TheEconversion specifier produces a number withEinstead ofe
introducing the exponent. The exponent always contains at least two digits,
and only as many more digits as necessary to represent the exponent. If the
value is zero, the exponent is zero.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.

g,G Adoubleargument representing a floating-point number is converted in
stylefore(or in styleForEin the case of aGconversion specifier), with
the precision specifying the number of significant digits. If the precision is
zero, it is taken as 1. The style used depends on the value converted; stylee
(orE) is used only if the exponent resulting from such a conversion is less
than −4 or greater than or equal to the precision. Trailing zeros are removed
from the fractional portion of the result unless the # flag is specified; a
decimal-point wide character appears only if it is followed by a digit.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.

a,A Adoubleargument representing a floating-point number is converted in the
style [−]0xh.hhhhp±d, where there is one hexadecimal digit (which is
nonzero if the argument is a normalized floating-point number and is
otherwise unspecified) before the decimal-point wide character275)and the
number of hexadecimal digits after it is equal to the precision; if the precision
is missing andFLT_RADIXis a power of 2, then the precision is sufficient
for an exact representation of the value; if the precision is missing and
FLT_RADIX is not a power of 2, then the precision is sufficient to

274) When applied to infinite and NaN values, the-,+, andspaceflag wide characters have their usual
meaning; the#and 0 flag wide characters have no effect.

275) Binary implementations can choose the hexadecimal digit to the left of the decimal-point wide
character so that subsequent digits align to nibble (4-bit) boundaries.

352 Library §7.24.2.1


©ISO/IEC ISO/IEC 9899:1999 (E)

```
distinguish276) values of type double, except that trailing zeros may be
omitted; if the precision is zero and the#flag is not specified, no decimal-
point wide character appears. The lettersabcdefare used foraconversion
and the letters ABCDEF for A conversion. The A conversion specifier
produces a number withXandPinstead ofxandp. The exponent always
contains at least one digit, and only as many more digits as necessary to
represent the decimal exponent of 2. If the value is zero, the exponent is
zero.
Adoubleargument representing an infinity or NaN is converted in the style
of anforFconversion specifier.
```
c If nollength modifier is present, theintargument is converted to a wide
character as if by callingbtowcand the resulting wide character is written.
If anl length modifier is present, thewint_targument is converted to
wchar_tand written.

s If nollength modifier is present, the argument shall be a pointer to the initial
element of a character array containing a multibyte character sequence
beginning in the initial shift state. Characters from the array are converted as
if by repeated calls to the mbrtowc function, with the conversion state
described by an mbstate_t object initialized to zero before the first
multibyte character is converted, and written up to (but not including) the
terminating null wide character. If the precision is specified, no more than
that many wide characters are written. If the precision is not specified or is
greater than the size of the converted array, the converted array shall contain a
null wide character.
If anllength modifier is present, the argument shall be a pointer to the initial
element of an array ofwchar_ttype. Wide characters from the array are
written up to (but not including) a terminating null wide character. If the
precision is specified, no more than that many wide characters are written. If
the precision is not specified or is greater than the size of the array, the array
shall contain a null wide character.

p The argument shall be a pointer to void. The value of the pointer is
converted to a sequence of printing wide characters, in an implementation-
defined manner.

276)The precisionpis sufficient to distinguish values of the source type if 16 p−^1 >bnwherebis
FLT_RADIXandnis the number of base-bdigits in the significand of the source type. A smallerp
might suffice depending on the implementation’s scheme for determining the digit to the left of the
decimal-point wide character.

§7.24.2.1 Library 353


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
n The argument shall be a pointer to signed integer into which iswrittenthe
number of wide characters written to the output stream so far by this call to
fwprintf. No argument is converted, but one is consumed. If the
conversion specification includes any flags, a field width, or a precision, the
behavior is undefined.
% A% wide character is written. No argument is converted. The complete
conversion specification shall be%%.
```
9 If a conversion specification is invalid, the behavior is undefined.277)If any argument is
not the correct type for the corresponding conversion specification, the behavior is
undefined.

10 In no case does a nonexistent or small field width cause truncation of a field; if the result
of a conversion is wider than the field width, the field is expanded to contain the
conversion result.

11 ForaandAconversions, ifFLT_RADIXis a power of 2, the value is correctly rounded
to a hexadecimal floating number with the given precision.
Recommended practice

12 IfFLT_RADIXis not a power of 2, the result should be one of the two adjacent numbers
in hexadecimal floating style with the given precision, with the extra stipulation that the
error should have a correct sign for the current rounding direction.

13 Fore,E,f,F,g, andGconversions, if the number of significant decimal digits is at most
DECIMAL_DIG, then the result should be correctly rounded.278) If the number of
significant decimal digits is more thanDECIMAL_DIGbut the source value is exactly
representable with DECIMAL_DIG digits, then the result should be an exact
representation with trailing zeros. Otherwise, the source value is bounded by two
adjacent decimal stringsL<U, both havingDECIMAL_DIGsignificant digits; the value
of the resultant decimal stringDshould satisfyL≤D≤U, with the extra stipulation that
the error should have a correct sign for the current rounding direction.
Returns

14 Thefwprintffunction returns the number of wide characters transmitted, or a negative
value if an output or encoding error occurred.

```
277) See ‘‘future library directions’’ (7.26.12).
278) For binary-to-decimal conversion, the result format’s values are the numbers representable with the
given format specifier. The number of significant digits is determined by the format specifier, and in
the case of fixed-point conversion by the source value as well.
```
```
354 Library §7.24.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Environmental limits
```
15 The number of wide characters that can be produced by any single conversion shall be at
least 4095.

16 EXAMPLE To print a date and time in the form ‘‘Sunday, July 3, 10:02’’ followed byπto five decimal
places:
#include <math.h>
#include <stdio.h>
#include <wchar.h>
/* ... */
wchar_t *weekday, *month; // pointers to wide strings
int day, hour, min;
fwprintf(stdout, L"%ls, %ls %d, %.2d:%.2d\n",
weekday, month, day, hour, min);
fwprintf(stdout, L"pi = %.5f\n", 4 * atan(1.0));
Forward references: the btowc function (7.24.6.1.1), the mbrtowc function
(7.24.6.3.2).
7.24.2.2 Thefwscanffunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
int fwscanf(FILE * restrict stream,
const wchar_t * restrict format, ...);
Description

2 The fwscanf function reads input from the stream pointed to by stream, under
control of the wide string pointed to by formatthat specifies the admissible input
sequences and how they are to be converted for assignment, using subsequent arguments
as pointers to the objects to receive the converted input. If there are insufficient
arguments for the format, the behavior is undefined. If the format is exhausted while
arguments remain, the excess arguments are evaluated (as always) but are otherwise
ignored.

3 The format is composed of zero or more directives: one or more white-space wide
characters, an ordinary wide character (neither%nor a white-space wide character), or a
conversion specification. Each conversion specification is introduced by the wide
character%. After the%, the following appear in sequence:
— An optional assignment-suppressing wide character*.
— An optional nonzero decimal integer that specifies the maximum field width (in wide
characters).

```
§7.24.2.2 Library 355
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— An optionallength modifierthat specifies the size of the receiving object.
—Aconversion specifier wide character that specifies the type of conversion to be
applied.
```
4 Thefwscanffunction executes each directive of the format in turn. If a directive fails,
as detailed below, the function returns. Failures are described as input failures (due to the
occurrence of an encoding error or the unavailability of input characters), or matching
failures (due to inappropriate input).

5 A directive composed of white-space wide character(s) is executed by reading input up to
the first non-white-space wide character (which remains unread), or until no more wide
characters can be read.

6 A directive that is an ordinary wide character is executed by reading the next wide
character of the stream. If that wide character differs from the directive, the directive
fails and the differing and subsequent wide characters remain unread. Similarly, if end-
of-file, an encoding error, or a read error prevents a wide character from being read, the
directive fails.

7 A directive that is a conversion specification defines a set of matching input sequences, as
described below for each specifier. A conversion specification is executed in the
following steps:

8 Input white-space wide characters (as specified by theiswspacefunction) are skipped,
unless the specification includes a[,c,ornspecifier.279)

9 An input item is read from the stream, unless the specification includes annspecifier. An
input item is defined as the longest sequence of input wide characters which does not
exceed any specified field width and which is, or is a prefix of, a matching input
sequence.280) The first wide character, if any, after the input item remains unread. If the
length of the input item is zero, the execution of the directive fails; this condition is a
matching failure unless end-of-file, an encoding error, or a read error prevented input
from the stream, in which case it is an input failure.

10 Except in the case of a%specifier, the input item (or, in the case of a%ndirective, the
count of input wide characters) is converted to a type appropriate to the conversion
specifier. If the input item is not a matching sequence, the execution of the directive fails:
this condition is a matching failure. Unless assignment suppression was indicated by a*,
the result of the conversion is placed in the object pointed to by the first argument
following theformatargument that has not already received a conversion result. If this

```
279) These white-space wide characters are not counted against a specified field width.
280)fwscanfpushes back at most one input wide character onto the input stream. Therefore, some
sequences that are acceptable towcstod,wcstol, etc., are unacceptable tofwscanf.
```
```
356 Library §7.24.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
object does not have an appropriate type, or if the result of the conversion cannot be
represented in the object, the behavior is undefined.
```
11 The length modifiers and their meanings are:

```
hh Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tosigned charorunsigned char.
h Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer toshort intorunsigned short
int.
l(ell) Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to long int or unsigned long
int; that a followinga,A,e,E,f,F,g,orGconversion specifier applies to
an argument with type pointer todouble; or that a followingc,s,or[
conversion specifier applies to an argument with type pointer towchar_t.
ll(ell-ell) Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to long long int or unsigned
long long int.
j Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tointmax_toruintmax_t.
z Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer tosize_tor the corresponding signed
integer type.
t Specifies that a followingd,i,o,u,x,X,ornconversion specifier applies
to an argument with type pointer to ptrdiff_t or the corresponding
unsigned integer type.
L Specifies that a following a,A, e,E,f, F,g,orG conversion specifier
applies to an argument with type pointer tolong double.
If a length modifier appears with any conversion specifier other than as specified above,
the behavior is undefined.
```
12 The conversion specifiers and their meanings are:

```
d Matches an optionally signed decimal integer, whose format is the same as
expected for the subject sequence of thewcstolfunction with the value 10
for thebaseargument. The corresponding argument shall be a pointer to
signed integer.
i Matches an optionally signed integer, whose format is the same as expected
for the subject sequence of thewcstolfunction with the value 0 for the
baseargument. The corresponding argument shall be a pointer to signed
```
```
§7.24.2.2 Library 357
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

```
integer.
```
o Matches an optionally signed octal integer, whose format is the same as
expected for the subject sequence of thewcstoulfunction with the value 8
for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.

u Matches an optionally signed decimal integer, whose format is the same as
expected for the subject sequence of thewcstoulfunction with the value 10
for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.

x Matches an optionally signed hexadecimal integer, whose format is the same
as expected for the subject sequence of thewcstoulfunction with the value
16 for thebaseargument. The corresponding argument shall be a pointer to
unsigned integer.

a,e,f,g Matches an optionally signed floating-point number, infinity, or NaN, whose
format is the same as expected for the subject sequence of thewcstod
function. The corresponding argument shall be a pointer to floating.

c Matches a sequence of wide characters of exactly the number specified by the
field width (1 if no field width is present in the directive).
If no l length modifier is present, characters from the input field are
converted as if by repeated calls to the wcrtomb function, with the
conversion state described by an mbstate_t object initialized to zero
before the first wide character is converted. The corresponding argument
shall be a pointer to the initial element of a character array large enough to
accept the sequence. No null character is added.
If anllength modifier is present, the corresponding argument shall be a
pointer to the initial element of an array ofwchar_tlarge enough to accept
the sequence. No null wide character is added.

s Matches a sequence of non-white-space wide characters.

```
If no l length modifier is present, characters from the input field are
converted as if by repeated calls to the wcrtomb function, with the
conversion state described by an mbstate_t object initialized to zero
before the first wide character is converted. The corresponding argument
shall be a pointer to the initial element of a character array large enough to
accept the sequence and a terminating null character, which will be added
automatically.
If anllength modifier is present, the corresponding argument shall be a
pointer to the initial element of an array ofwchar_tlarge enough to accept
```
358 Library §7.24.2.2


©ISO/IEC ISO/IEC 9899:1999 (E)

```
the sequence and the terminating null wide character, which will be added
automatically.
```
[ Matches a nonempty sequence of wide characters from a set of expected
characters (thescanset).
If no l length modifier is present, characters from the input field are
converted as if by repeated calls to the wcrtomb function, with the
conversion state described by an mbstate_t object initialized to zero
before the first wide character is converted. The corresponding argument
shall be a pointer to the initial element of a character array large enough to
accept the sequence and a terminating null character, which will be added
automatically.
If anl length modifier is present, the corresponding argument shall be a
pointer to the initial element of an array ofwchar_tlarge enough to accept
the sequence and the terminating null wide character, which will be added
automatically.
The conversion specifier includes all subsequent wide characters in the
formatstring, up to and including the matching right bracket (]). The wide
characters between the brackets (thescanlist) compose the scanset, unless the
wide character after the left bracket is a circumflex (^), in which case the
scanset contains all wide characters that do not appear in the scanlist between
the circumflex and the right bracket. If the conversion specifier begins with
[]or[^], the right bracket wide character is in the scanlist and the next
following right bracket wide character is the matching right bracket that ends
the specification; otherwise the first following right bracket wide character is
the one that ends the specification. If a-wide character is in the scanlist and
is not the first, nor the second where the first wide character is a^, nor the
last character, the behavior is implementation-defined.

p Matches an implementation-defined set of sequences, which should be the
same as the set of sequences that may be produced by the%pconversion of
thefwprintffunction. The corresponding argument shall be a pointer to a
pointer to void. The input item is converted to a pointer value in an
implementation-defined manner. If the input item is a value converted earlier
during the same program execution, the pointer that results shall compare
equal to that value; otherwise the behavior of the%pconversion is undefined.

n No input is consumed. The corresponding argument shall be a pointer to
signed integer into which is to be written the number of wide characters read
from the input stream so far by this call to thefwscanffunction. Execution
of a%n directive does not increment the assignment count returned at the
completion of execution of the fwscanf function. No argument is

§7.24.2.2 Library 359


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
converted, but one is consumed. If the conversion specification includes an
assignment-suppressing wide character or a field width, the behavior is
undefined.
% Matches a single%wide character; no conversion or assignment occurs. The
complete conversion specification shall be%%.
```
13 If a conversion specification is invalid, the behavior is undefined.281)

14 The conversion specifiers A, E, F, G, andX are also valid and behave the same as,
respectively,a,e,f,g, andx.

15 Trailing white space (including new-line wide characters) is left unread unless matched
by a directive. The success of literal matches and suppressed assignments is not directly
determinable other than via the%ndirective.
Returns

16 Thefwscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the function returns the number of input items
assigned, which can be fewer than provided for, or even zero, in the event of an early
matching failure.

17 EXAMPLE 1 The call:
#include <stdio.h>
#include <wchar.h>
/* ... */
int n, i; float x; wchar_t name[50];
n = fwscanf(stdin, L"%d%f%ls", &i, &x, name);
with the input line:
25 54.32E-1 thompson
will assign tonthe value 3 ,toithe value 25 ,toxthe value5.432, and tonamethe sequence
thompson\0.

18 EXAMPLE 2 The call:
#include <stdio.h>
#include <wchar.h>
/* ... */
int i; float x; double y;
fwscanf(stdin, L"%2d%f%*d %lf", &i, &x, &y);
with input:
56789 0123 56a72
will assign toithe value 56 and toxthe value789.0, will skip past 0123 , and will assign toythe value
56.0. The next wide character read from the input stream will bea.

```
281) See ‘‘future library directions’’ (7.26.12).
```
```
360 Library §7.24.2.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Forward references: thewcstod,wcstof, andwcstoldfunctions (7.24.4.1.1), the
wcstol,wcstoll,wcstoul, andwcstoullfunctions (7.24.4.1.2), thewcrtomb
function (7.24.6.3.3).
7.24.2.3 Theswprintffunction
Synopsis
```
1 #include <wchar.h>
int swprintf(wchar_t * restrict s,
size_t n,
const wchar_t * restrict format, ...);
Description

2 The swprintf function is equivalent to fwprintf, except that the argument s
specifies an array of wide characters into which the generated output is to be written,
rather than written to a stream. No more thannwide characters are written, including a
terminating null wide character, which is always added (unlessnis zero).
Returns

3 Theswprintffunction returns the number of wide characters written in the array, not
counting the terminating null wide character, or a neg ative value if an encoding error
occurred or ifnor more wide characters were requested to be written.
7.24.2.4 Theswscanffunction
Synopsis

1 #include <wchar.h>
int swscanf(const wchar_t * restrict s,
const wchar_t * restrict format, ...);
Description

2 Theswscanffunction is equivalent tofwscanf, except that the argumentsspecifies a
wide string from which the input is to be obtained, rather than from a stream. Reaching
the end of the wide string is equivalent to encountering end-of-file for the fwscanf
function.
Returns

3 Theswscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, theswscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.

```
§7.24.2.4 Library 361
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.2.5 Thevfwprintffunction
Synopsis
```
1 #include <stdarg.h>
#include <stdio.h>
#include <wchar.h>
int vfwprintf(FILE * restrict stream,
const wchar_t * restrict format,
va_list arg);
Description

2 Thevfwprintffunction is equivalent tofwprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vfwprintffunction does not invoke the
va_endmacro.282)
Returns

3 The vfwprintf function returns the number of wide characters transmitted, or a
negative value if an output or encoding error occurred.

4 EXAMPLE The following shows the use of the vfwprintffunction in a general error-reporting
routine.
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>
void error(char *function_name, wchar_t *format, ...)
{
va_list args;
va_start(args, format);
// print out name of function causing error
fwprintf(stderr, L"ERROR in %s: ", function_name);
// print out remainder of message
vfwprintf(stderr, format, args);
va_end(args);
}

```
282) As the functionsvfwprintf,vswprintf,vfwscanf,vwprintf,vwscanf, andvswscanf
invoke theva_argmacro, the value ofargafter the return is indeterminate.
```
```
362 Library §7.24.2.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.2.6 Thevfwscanffunction
Synopsis
```
1 #include <stdarg.h>
#include <stdio.h>
#include <wchar.h>
int vfwscanf(FILE * restrict stream,
const wchar_t * restrict format,
va_list arg);
Description

2 The vfwscanffunction is equivalent tofwscanf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vfwscanf function does not invoke the
va_endmacro.282)
Returns

3 Thevfwscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, thevfwscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.
7.24.2.7 Thevswprintffunction
Synopsis

1 #include <stdarg.h>
#include <wchar.h>
int vswprintf(wchar_t * restrict s,
size_t n,
const wchar_t * restrict format,
va_list arg);
Description

2 Thevswprintffunction is equivalent toswprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vswprintffunction does not invoke the
va_endmacro.282)
Returns

3 Thevswprintffunction returns the number of wide characters written in the array, not
counting the terminating null wide character, or a neg ative value if an encoding error
occurred or ifnor more wide characters were requested to be generated.

```
§7.24.2.7 Library 363
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.2.8 Thevswscanffunction
Synopsis
```
1 #include <stdarg.h>
#include <wchar.h>
int vswscanf(const wchar_t * restrict s,
const wchar_t * restrict format,
va_list arg);
Description

2 The vswscanffunction is equivalent toswscanf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vswscanf function does not invoke the
va_endmacro.282)
Returns

3 Thevswscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, thevswscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.
7.24.2.9 Thevwprintffunction
Synopsis

1 #include <stdarg.h>
#include <wchar.h>
int vwprintf(const wchar_t * restrict format,
va_list arg);
Description

2 The vwprintffunction is equivalent towprintf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vwprintf function does not invoke the
va_endmacro.282)
Returns

3 Thevwprintffunction returns the number of wide characters transmitted, or a negative
value if an output or encoding error occurred.

```
364 Library §7.24.2.9
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.2.10 Thevwscanffunction
Synopsis
```
1 #include <stdarg.h>
#include <wchar.h>
int vwscanf(const wchar_t * restrict format,
va_list arg);
Description

2 The vwscanf function is equivalent to wscanf, with the variable argument list
replaced by arg, which shall have been initialized by the va_start macro (and
possibly subsequent va_arg calls). The vwscanf function does not invoke the
va_endmacro.282)
Returns

3 Thevwscanffunction returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, thevwscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.
7.24.2.11 Thewprintffunction
Synopsis

1 #include <wchar.h>
int wprintf(const wchar_t * restrict format, ...);
Description

2 The wprintf function is equivalent to fwprintf with the argument stdout
interposed before the arguments towprintf.
Returns

3 Thewprintffunction returns the number of wide characters transmitted, or a negative
value if an output or encoding error occurred.
7.24.2.12 Thewscanffunction
Synopsis

1 #include <wchar.h>
int wscanf(const wchar_t * restrict format, ...);
Description

2 Thewscanffunction is equivalent tofwscanfwith the argumentstdininterposed
before the arguments towscanf.

```
§7.24.2.12 Library 365
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Returns
```
3 Thewscanf function returns the value of the macroEOFif an input failure occurs
before any conversion. Otherwise, the wscanffunction returns the number of input
items assigned, which can be fewer than provided for, or even zero, in the event of an
early matching failure.

### 7.24.3 Wide character input/output functions

```
7.24.3.1 Thefgetwcfunction
Synopsis
```
1 #include <stdio.h>
#include <wchar.h>
wint_t fgetwc(FILE *stream);
Description

2 If the end-of-file indicator for the input stream pointed to bystreamis not set and a
next wide character is present, the fgetwcfunction obtains that wide character as a
wchar_tconverted to awint_tand advances the associated file position indicator for
the stream (if defined).
Returns

3 If the end-of-file indicator for the stream is set, or if the stream is at end-of-file, the end-
of-file indicator for the stream is set and thefgetwcfunction returnsWEOF. Otherwise,
thefgetwcfunction returns the next wide character from the input stream pointed to by
stream. If a read error occurs, the error indicator for the stream is set and thefgetwc
function returnsWEOF. If an encoding error occurs (including too few bytes), the value of
the macroEILSEQis stored inerrnoand thefgetwcfunction returnsWEOF.283)
7.24.3.2 Thefgetwsfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
wchar_t *fgetws(wchar_t * restrict s,
int n, FILE * restrict stream);
Description

2 The fgetws function reads at most one less than the number of wide characters
specified bynfrom the stream pointed to bystreaminto the array pointed to bys.No

```
283) An end-of-file and a read error can be distinguished by use of thefeofandferrorfunctions.
Also,errnowill be set toEILSEQby input/output functions only if an encoding error occurs.
```
```
366 Library §7.24.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
additional wide characters are read after a new-line wide character (which is retained) or
after end-of-file. A null wide character is written immediately after the last wide
character read into the array.
Returns
```
3 The fgetws function returns s if successful. If end-of-file is encountered and no
characters have been read into the array, the contents of the array remain unchanged and a
null pointer is returned. If a read or encoding error occurs during the operation, the array
contents are indeterminate and a null pointer is returned.
7.24.3.3 Thefputwcfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
wint_t fputwc(wchar_t c, FILE *stream);
Description

2 The fputwcfunction writes the wide character specified by c to the output stream
pointed to bystream, at the position indicated by the associated file position indicator
for the stream (if defined), and advances the indicator appropriately. If the file cannot
support positioning requests, or if the stream was opened with append mode, the
character is appended to the output stream.
Returns

3 Thefputwcfunction returns the wide character written. If a write error occurs, the
error indicator for the stream is set and fputwcreturns WEOF. If an encoding error
occurs, the value of the macroEILSEQis stored inerrnoandfputwcreturnsWEOF.
7.24.3.4 Thefputwsfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
int fputws(const wchar_t * restrict s,
FILE * restrict stream);
Description

2 Thefputwsfunction writes the wide string pointed to bysto the stream pointed to by
stream. The terminating null wide character is not written.
Returns

3 Thefputws function returnsEOFif a write or encoding error occurs; otherwise, it
returns a nonnegative value.

```
§7.24.3.4 Library 367
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.3.5 Thefwidefunction
Synopsis
```
1 #include <stdio.h>
#include <wchar.h>
int fwide(FILE *stream, int mode);
Description

2 Thefwidefunction determines the orientation of the stream pointed to bystream.If
modeis greater than zero, the function first attempts to make the stream wide oriented. If
modeis less than zero, the function first attempts to make the stream byte oriented.284)
Otherwise,modeis zero and the function does not alter the orientation of the stream.
Returns

3 Thefwidefunction returns a value greater than zero if, after the call, the stream has
wide orientation, a value less than zero if the stream has byte orientation, or zero if the
stream has no orientation.
7.24.3.6 Thegetwcfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
wint_t getwc(FILE *stream);
Description

2 Thegetwc function is equivalent tofgetwc, except that if it is implemented as a
macro, it may evaluatestreammore than once, so the argument should never be an
expression with side effects.
Returns

3 Thegetwcfunction returns the next wide character from the input stream pointed to by
stream,orWEOF.
7.24.3.7 Thegetwcharfunction
Synopsis

1 #include <wchar.h>
wint_t getwchar(void);

```
284) If the orientation of the stream has already been determined,fwidedoes not change it.
```
```
368 Library §7.24.3.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Thegetwcharfunction is equivalent togetwcwith the argumentstdin.

```
Returns
```
3 Thegetwcharfunction returns the next wide character from the input stream pointed to
bystdin,orWEOF.
7.24.3.8 Theputwcfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
wint_t putwc(wchar_t c, FILE *stream);
Description

2 The putwcfunction is equivalent tofputwc, except that if it is implemented as a
macro, it may evaluatestreammore than once, so that argument should never be an
expression with side effects.
Returns

3 Theputwcfunction returns the wide character written, orWEOF.

```
7.24.3.9 Theputwcharfunction
Synopsis
```
1 #include <wchar.h>
wint_t putwchar(wchar_t c);
Description

2 Theputwcharfunction is equivalent toputwcwith the second argumentstdout.

```
Returns
```
3 Theputwcharfunction returns the character written, orWEOF.

```
7.24.3.10 Theungetwcfunction
Synopsis
```
1 #include <stdio.h>
#include <wchar.h>
wint_t ungetwc(wint_t c, FILE *stream);
Description

2 Theungetwcfunction pushes the wide character specified by cback onto the input
stream pointed to by stream. Pushed-back wide characters will be returned by
subsequent reads on that stream in the reverse order of their pushing. A successful

```
§7.24.3.10 Library 369
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
intervening call (with the stream pointed to bystream) to a file positioning function
(fseek, fsetpos,orrewind) discards any pushed-back wide characters for the
stream. The external storage corresponding to the stream is unchanged.
```
3 One wide character of pushback is guaranteed, even if the call to theungetwcfunction
follows just after a call to a formatted wide character input function fwscanf,
vfwscanf,vwscanf,orwscanf.Iftheungetwcfunction is called too many times
on the same stream without an intervening read or file positioning operation on that
stream, the operation may fail.

4 If the value ofcequals that of the macroWEOF, the operation fails and the input stream is
unchanged.

5 A successful call to theungetwcfunction clears the end-of-file indicator for the stream.
The value of the file position indicator for the stream after reading or discarding all
pushed-back wide characters is the same as it was before the wide characters were pushed
back. For a text or binary stream, the value of its file position indicator after a successful
call to theungetwcfunction is unspecified until all pushed-back wide characters are
read or discarded.
Returns

6 Theungetwcfunction returns the wide character pushed back, orWEOFif the operation
fails.

### 7.24.4 General wide string utilities

1 The header <wchar.h> declares a number of functions useful for wide string
manipulation. Various methods are used for determining the lengths of the arrays, but in
all cases awchar_t *argument points to the initial (lowest addressed) element of the
array. If an array is accessed beyond the end of an object, the behavior is undefined.

2 Where an argument declared as size_t ndetermines the length of the array for a
function,ncan have the value zero on a call to that function. Unless explicitly stated
otherwise in the description of a particular function in this subclause, pointer arguments
on such a call shall still have valid values, as described in 7.1.4. On such a call, a
function that locates a wide character finds no occurrence, a function that compares two
wide character sequences returns zero, and a function that copies wide characters copies
zero wide characters.

```
370 Library §7.24.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.4.1 Wide string numeric conversion functions
7.24.4.1.1 Thewcstod,wcstof, andwcstoldfunctions
Synopsis
```
1 #include <wchar.h>
double wcstod(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
float wcstof(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
long double wcstold(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
Description

2 Thewcstod,wcstof, andwcstoldfunctions convert the initial portion of the wide
string pointed to by nptrto double,float, andlong double representation,
respectively. First, they decompose the input string into three parts: an initial, possibly
empty, sequence of white-space wide characters (as specified by the iswspace
function), a subject sequence resembling a floating-point constant or representing an
infinity or NaN; and a final wide string of one or more unrecognized wide characters,
including the terminating null wide character of the input wide string. Then, they attempt
to convert the subject sequence to a floating-point number, and return the result.

3 The expected form of the subject sequence is an optional plus or minus sign, then one of
the following:
— a nonempty sequence of decimal digits optionally containing a decimal-point wide
character, then an optional exponent part as defined for the corresponding single-byte
characters in 6.4.4.2;
—a0xor0X, then a nonempty sequence of hexadecimal digits optionally containing a
decimal-point wide character, then an optional binary exponent part as defined in
6.4.4.2;
— one ofINForINFINITY, or any other wide string equivalent except for case
— one of NAN or NAN(n-wchar-sequenceopt), or any other wide string equivalent
except for case in theNANpart, where:
n-wchar-sequence:
digit
nondigit
n-wchar-sequence digit
n-wchar-sequence nondigit
The subject sequence is defined as the longest initial subsequence of the input wide
string, starting with the first non-white-space wide character, that is of the expected form.
§7.24.4.1.1 Library 371


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
The subject sequence contains no wide characters if the input wide string is not of the
expected form.
```
4 If the subject sequence has the expected form for a floating-point number, the sequence of
wide characters starting with the first digit or the decimal-point wide character
(whichever occurs first) is interpreted as a floating constant according to the rules of
6.4.4.2, except that the decimal-point wide character is used in place of a period, and that
if neither an exponent part nor a decimal-point wide character appears in a decimal
floating point number, or if a binary exponent part does not appear in a hexadecimal
floating point number, an exponent part of the appropriate type with value zero is
assumed to follow the last digit in the string. If the subject sequence begins with a minus
sign, the sequence is interpreted as negated.285) A wide character sequence INFor
INFINITYis interpreted as an infinity, if representable in the return type, else like a
floating constant that is too large for the range of the return type. A wide character
sequenceNANorNAN(n-wchar-sequenceopt)is interpreted as a quiet NaN, if supported
in the return type, else like a subject sequence part that does not have the expected form;
the meaning of the n-wchar sequences is implementation-defined.286) A pointer to the
final wide string is stored in the object pointed to byendptr, provided thatendptris
not a null pointer.

5 If the subject sequence has the hexadecimal form andFLT_RADIXis a power of 2, the
value resulting from the conversion is correctly rounded.

6 In other than the"C"locale, additional locale-specific subject sequence forms may be
accepted.

7 If the subject sequence is empty or does not have the expected form, no conversion is
performed; the value ofnptris stored in the object pointed to byendptr, provided
thatendptris not a null pointer.
Recommended practice

8 If the subject sequence has the hexadecimal form andFLT_RADIXis not a power of 2,
the result should be one of the two numbers in the appropriate internal format that are
adjacent to the hexadecimal floating source value, with the extra stipulation that the error
should have a correct sign for the current rounding direction.

```
285) It is unspecified whether a minus-signed sequence is converted to a negative number directly or by
negating the value resulting from converting the corresponding unsigned sequence (see F.5); the two
methods may yield different results if rounding is toward positive or neg ative infinity. In either case,
the functions honor the sign of zero if floating-point arithmetic supports signed zeros.
286) An implementation may use the n-wchar sequence to determine extra information to be represented in
the NaN’s significand.
```
```
372 Library §7.24.4.1.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
9 If the subject sequence has the decimal form and at mostDECIMAL_DIG(defined in
<float.h>) significant digits, the result should be correctly rounded. If the subject
sequence D has the decimal form and more than DECIMAL_DIG significant digits,
consider the two bounding, adjacent decimal strings L and U, both having
DECIMAL_DIGsignificant digits, such that the values ofL,D, andUsatisfyL≤D≤U.
The result should be one of the (equal or adjacent) values that would be obtained by
correctly roundingLandUaccording to the current rounding direction, with the extra
stipulation that the error with respect toDshould have a correct sign for the current
rounding direction.287)
Returns

10 The functions return the converted value, if any. If no conversion could be performed,
zero is returned. If the correct value is outside the range of representable values, plus or
minus HUGE_VAL,HUGE_VALF,orHUGE_VALLis returned (according to the return
type and sign of the value), and the value of the macroERANGEis stored inerrno.If
the result underflows (7.12.1), the functions return a value whose magnitude is no greater
than the smallest normalized positive number in the return type; whethererrnoacquires
the valueERANGEis implementation-defined.

```
287)DECIMAL_DIG, defined in<float.h>, should be sufficiently large thatLandUwill usually round
to the same internal floating value, but if not will round to adjacent values.
```
```
§7.24.4.1.1 Library 373
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.4.1.2 Thewcstol,wcstoll,wcstoul, andwcstoullfunctions
Synopsis
```
1 #include <wchar.h>
long int wcstol(
const wchar_t * restrict nptr,
wchar_t ** restrict endptr,
int base);
long long int wcstoll(
const wchar_t * restrict nptr,
wchar_t ** restrict endptr,
int base);
unsigned long int wcstoul(
const wchar_t * restrict nptr,
wchar_t ** restrict endptr,
int base);
unsigned long long int wcstoull(
const wchar_t * restrict nptr,
wchar_t ** restrict endptr,
int base);
Description

2 The wcstol, wcstoll, wcstoul, and wcstoull functions convert the initial
portion of the wide string pointed to by nptr to long int, long long int,
unsigned long int, and unsigned long long int representation,
respectively. First, they decompose the input string into three parts: an initial, possibly
empty, sequence of white-space wide characters (as specified by the iswspace
function), a subject sequence resembling an integer represented in some radix determined
by the value of base, and a final wide string of one or more unrecognized wide
characters, including the terminating null wide character of the input wide string. Then,
they attempt to convert the subject sequence to an integer, and return the result.

3 If the value ofbaseis zero, the expected form of the subject sequence is that of an
integer constant as described for the corresponding single-byte characters in 6.4.4.1,
optionally preceded by a plus or minus sign, but not including an integer suffix. If the
value ofbaseis between 2 and 36 (inclusive), the expected form of the subject sequence
is a sequence of letters and digits representing an integer with the radix specified by
base, optionally preceded by a plus or minus sign, but not including an integer suffix.
The letters froma(orA) throughz(orZ) are ascribed the values 10 through 35; only
letters and digits whose ascribed values are less than that ofbaseare permitted. If the
value ofbaseis 16, the wide characters0xor0Xmay optionally precede the sequence
of letters and digits, following the sign if present.

```
374 Library §7.24.4.1.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
4 The subject sequence is defined as the longest initial subsequence of the input wide
string, starting with the first non-white-space wide character, that is of the expected form.
The subject sequence contains no wide characters if the input wide string is empty or
consists entirely of white space, or if the first non-white-space wide character is other
than a sign or a permissible letter or digit.

5 If the subject sequence has the expected form and the value ofbaseis zero, the sequence
of wide characters starting with the first digit is interpreted as an integer constant
according to the rules of 6.4.4.1. If the subject sequence has the expected form and the
value ofbaseis between 2 and 36, it is used as the base for conversion, ascribing to each
letter its value as given above. If the subject sequence begins with a minus sign, the value
resulting from the conversion is negated (in the return type). A pointer to the final wide
string is stored in the object pointed to byendptr, provided thatendptris not a null
pointer.

6 In other than the"C"locale, additional locale-specific subject sequence forms may be
accepted.

7 If the subject sequence is empty or does not have the expected form, no conversion is
performed; the value ofnptris stored in the object pointed to byendptr, provided
thatendptris not a null pointer.
Returns

8 The wcstol, wcstoll, wcstoul, and wcstoullfunctions return the converted
value, if any. If no conversion could be performed, zero is returned. If the correct value
is outside the range of representable values, LONG_MIN,LONG_MAX, LLONG_MIN,
LLONG_MAX,ULONG_MAX,orULLONG_MAXis returned (according to the return type
sign of the value, if any), and the value of the macroERANGEis stored inerrno.
7.24.4.2 Wide string copying functions
7.24.4.2.1 Thewcscpyfunction
Synopsis

1 #include <wchar.h>
wchar_t *wcscpy(wchar_t * restrict s1,
const wchar_t * restrict s2);
Description

2 Thewcscpyfunction copies the wide string pointed to bys2(including the terminating
null wide character) into the array pointed to bys1.
Returns

3 Thewcscpyfunction returns the value ofs1.

```
§7.24.4.2.1 Library 375
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.4.2.2 Thewcsncpyfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wcsncpy(wchar_t * restrict s1,
const wchar_t * restrict s2,
size_t n);
Description

2 Thewcsncpyfunction copies not more thannwide characters (those that follow a null
wide character are not copied) from the array pointed to bys2to the array pointed to by
s1.288)

3 If the array pointed to bys2is a wide string that is shorter thannwide characters, null
wide characters are appended to the copy in the array pointed to bys1, untilnwide
characters in all have been written.
Returns

4 Thewcsncpyfunction returns the value ofs1.

```
7.24.4.2.3 Thewmemcpyfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wmemcpy(wchar_t * restrict s1,
const wchar_t * restrict s2,
size_t n);
Description

2 Thewmemcpyfunction copiesnwide characters from the object pointed to bys2to the
object pointed to bys1.
Returns

3 Thewmemcpyfunction returns the value ofs1.

```
288) Thus, if there is no null wide character in the firstnwide characters of the array pointed to bys2, the
result will not be null-terminated.
```
```
376 Library §7.24.4.2.3
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.4.2.4 Thewmemmovefunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2,
size_t n);
Description

2 Thewmemmovefunction copiesnwide characters from the object pointed to bys2to
the object pointed to bys1. Copying takes place as if thenwide characters from the
object pointed to bys2are first copied into a temporary array ofnwide characters that
does not overlap the objects pointed to bys1ors2, and then thenwide characters from
the temporary array are copied into the object pointed to bys1.
Returns

3 Thewmemmovefunction returns the value ofs1.

```
7.24.4.3 Wide string concatenation functions
7.24.4.3.1 Thewcscatfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wcscat(wchar_t * restrict s1,
const wchar_t * restrict s2);
Description

2 Thewcscatfunction appends a copy of the wide string pointed to bys2(including the
terminating null wide character) to the end of the wide string pointed to bys1. The initial
wide character ofs2overwrites the null wide character at the end ofs1.
Returns

3 Thewcscatfunction returns the value ofs1.

```
7.24.4.3.2 Thewcsncatfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wcsncat(wchar_t * restrict s1,
const wchar_t * restrict s2,
size_t n);
Description

2 Thewcsncatfunction appends not more thannwide characters (a null wide character
and those that follow it are not appended) from the array pointed to bys2to the end of

```
§7.24.4.3.2 Library 377
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
the wide string pointed to bys1. The initial wide character ofs2overwrites the null
wide character at the end ofs1. A terminating null wide character is always appended to
the result.289)
Returns
```
3 Thewcsncatfunction returns the value ofs1.

```
7.24.4.4 Wide string comparison functions
```
1 Unless explicitly stated otherwise, the functions described in this subclause order two
wide characters the same way as two integers of the underlying integer type designated
bywchar_t.
7.24.4.4.1 Thewcscmpfunction
Synopsis

1 #include <wchar.h>
int wcscmp(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcscmp function compares the wide string pointed to bys1to the wide string
pointed to bys2.
Returns

3 The wcscmp function returns an integer greater than, equal to, or less than zero,
accordingly as the wide string pointed to bys1is greater than, equal to, or less than the
wide string pointed to bys2.
7.24.4.4.2 Thewcscollfunction
Synopsis

1 #include <wchar.h>
int wcscoll(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcscollfunction compares the wide string pointed to bys1to the wide string
pointed to bys2, both interpreted as appropriate to theLC_COLLATEcategory of the
current locale.
Returns

3 The wcscoll function returns an integer greater than, equal to, or less than zero,
accordingly as the wide string pointed to bys1is greater than, equal to, or less than the

```
289) Thus, the maximum number of wide characters that can end up in the array pointed to bys1is
wcslen(s1)+n+1.
```
```
378 Library §7.24.4.4.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
wide string pointed to by s2when both are interpreted as appropriate to the current
locale.
7.24.4.4.3 Thewcsncmpfunction
Synopsis
```
1 #include <wchar.h>
int wcsncmp(const wchar_t *s1, const wchar_t *s2,
size_t n);
Description

2 Thewcsncmpfunction compares not more thannwide characters (those that follow a
null wide character are not compared) from the array pointed to by s1 to the array
pointed to bys2.
Returns

3 The wcsncmp function returns an integer greater than, equal to, or less than zero,
accordingly as the possibly null-terminated array pointed to bys1is greater than, equal
to, or less than the possibly null-terminated array pointed to bys2.
7.24.4.4.4 Thewcsxfrmfunction
Synopsis

1 #include <wchar.h>
size_t wcsxfrm(wchar_t * restrict s1,
const wchar_t * restrict s2,
size_t n);
Description

2 The wcsxfrm function transforms the wide string pointed to bys2 and places the
resulting wide string into the array pointed to bys1. The transformation is such that if
thewcscmpfunction is applied to two transformed wide strings, it returns a value greater
than, equal to, or less than zero, corresponding to the result of thewcscollfunction
applied to the same two original wide strings. No more thannwide characters are placed
into the resulting array pointed to bys1, including the terminating null wide character. If
nis zero,s1is permitted to be a null pointer.
Returns

3 Thewcsxfrmfunction returns the length of the transformed wide string (not including
the terminating null wide character). If the value returned isnor greater, the contents of
the array pointed to bys1are indeterminate.

4 EXAMPLE The value of the following expression is the length of the array needed to hold the
transformation of the wide string pointed to bys:

```
§7.24.4.4.4 Library 379
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
1 + wcsxfrm(NULL, s, 0)
7.24.4.4.5 Thewmemcmpfunction
Synopsis
```
1 #include <wchar.h>
int wmemcmp(const wchar_t * s1, const wchar_t * s2,
size_t n);
Description

2 Thewmemcmpfunction compares the firstnwide characters of the object pointed to by
s1to the firstnwide characters of the object pointed to bys2.
Returns

3 The wmemcmp function returns an integer greater than, equal to, or less than zero,
accordingly as the object pointed to bys1is greater than, equal to, or less than the object
pointed to bys2.
7.24.4.5 Wide string search functions
7.24.4.5.1 Thewcschrfunction
Synopsis

1 #include <wchar.h>
wchar_t *wcschr(const wchar_t *s, wchar_t c);
Description

2 Thewcschrfunction locates the first occurrence ofcin the wide string pointed to bys.
The terminating null wide character is considered to be part of the wide string.
Returns

3 Thewcschrfunction returns a pointer to the located wide character, or a null pointer if
the wide character does not occur in the wide string.
7.24.4.5.2 Thewcscspnfunction
Synopsis

1 #include <wchar.h>
size_t wcscspn(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcscspnfunction computes the length of the maximum initial segment of the wide
string pointed to bys1 which consists entirely of wide charactersnotfrom the wide
string pointed to bys2.

```
380 Library §7.24.4.5.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Thewcscspnfunction returns the length of the segment.

```
7.24.4.5.3 Thewcspbrkfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcspbrkfunction locates the first occurrence in the wide string pointed to bys1of
any wide character from the wide string pointed to bys2.
Returns

3 Thewcspbrkfunction returns a pointer to the wide character ins1, or a null pointer if
no wide character froms2occurs ins1.
7.24.4.5.4 Thewcsrchrfunction
Synopsis

1 #include <wchar.h>
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
Description

2 Thewcsrchrfunction locates the last occurrence ofcin the wide string pointed to by
s. The terminating null wide character is considered to be part of the wide string.
Returns

3 Thewcsrchrfunction returns a pointer to the wide character, or a null pointer ifcdoes
not occur in the wide string.
7.24.4.5.5 Thewcsspnfunction
Synopsis

1 #include <wchar.h>
size_t wcsspn(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcsspnfunction computes the length of the maximum initial segment of the wide
string pointed to bys1which consists entirely of wide characters from the wide string
pointed to bys2.
Returns

3 Thewcsspnfunction returns the length of the segment.

```
§7.24.4.5.5 Library 381
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.4.5.6 Thewcsstrfunction
Synopsis
```
1 #include <wchar.h>
wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2);
Description

2 Thewcsstrfunction locates the first occurrence in the wide string pointed to bys1of
the sequence of wide characters (excluding the terminating null wide character) in the
wide string pointed to bys2.
Returns

3 Thewcsstrfunction returns a pointer to the located wide string, or a null pointer if the
wide string is not found. Ifs2 points to a wide string with zero length, the function
returnss1.
7.24.4.5.7 Thewcstokfunction
Synopsis

1 #include <wchar.h>
wchar_t *wcstok(wchar_t * restrict s1,
const wchar_t * restrict s2,
wchar_t ** restrict ptr);
Description

2 A sequence of calls to thewcstokfunction breaks the wide string pointed to bys1into
a sequence of tokens, each of which is delimited by a wide character from the wide string
pointed to bys2. The third argument points to a caller-providedwchar_tpointer into
which thewcstokfunction stores information necessary for it to continue scanning the
same wide string.

3 The first call in a sequence has a non-null first argument and stores an initial value in the
object pointed to byptr. Subsequent calls in the sequence have a null first argument and
the object pointed to byptris required to have the value stored by the previous call in
the sequence, which is then updated. The separator wide string pointed to bys2may be
different from call to call.

4 The first call in the sequence searches the wide string pointed to bys1for the first wide
character that isnotcontained in the current separator wide string pointed to bys2.Ifno
such wide character is found, then there are no tokens in the wide string pointed to bys1
and thewcstokfunction returns a null pointer. If such a wide character is found, it is
the start of the first token.

5 Thewcstokfunction then searches from there for a wide character thatiscontained in
the current separator wide string. If no such wide character is found, the current token

```
382 Library §7.24.4.5.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
extends to the end of the wide string pointed to bys1, and subsequent searches in the
same wide string for a token return a null pointer. If such a wide character is found, it is
overwritten by a null wide character, which terminates the current token.
```
6 In all cases, thewcstokfunction stores sufficient information in the pointer pointed to
byptrso that subsequent calls, with a null pointer fors1and the unmodified pointer
value for ptr, shall start searching just past the element overwritten by a null wide
character (if any).
Returns

7 Thewcstokfunction returns a pointer to the first wide character of a token, or a null
pointer if there is no token.

8 EXAMPLE
#include <wchar.h>
static wchar_t str1[] = L"?a???b,,,#c";
static wchar_t str2[] = L"\t \t";
wchar_t *t, *ptr1, *ptr2;
t = wcstok(str1, L"?", &ptr1); // t points to the token L"a"
t = wcstok(NULL, L",", &ptr1); // t points to the token L"??b"
t = wcstok(str2, L" \t", &ptr2); // t is a null pointer
t = wcstok(NULL, L"#,", &ptr1); // t points to the token L"c"
t = wcstok(NULL, L"?", &ptr1); // tis a null pointer
7.24.4.5.8 Thewmemchrfunction
Synopsis

1 #include <wchar.h>
wchar_t *wmemchr(const wchar_t *s, wchar_t c,
size_t n);
Description

2 Thewmemchrfunction locates the first occurrence ofcin the initialnwide characters of
the object pointed to bys.
Returns

3 Thewmemchrfunction returns a pointer to the located wide character, or a null pointer if
the wide character does not occur in the object.
7.24.4.6 Miscellaneous functions
7.24.4.6.1 Thewcslenfunction
Synopsis

1 #include <wchar.h>
size_t wcslen(const wchar_t *s);

```
§7.24.4.6.1 Library 383
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Thewcslenfunction computes the length of the wide string pointed to bys.

```
Returns
```
3 Thewcslenfunction returns the number of wide characters that precede the terminating
null wide character.
7.24.4.6.2 Thewmemsetfunction
Synopsis

1 #include <wchar.h>
wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n);
Description

2 Thewmemsetfunction copies the value ofcinto each of the firstnwide characters of
the object pointed to bys.
Returns

3 Thewmemsetfunction returns the value ofs.

### 7.24.5 Wide character time conversion functions

```
7.24.5.1 Thewcsftimefunction
Synopsis
```
1 #include <time.h>
#include <wchar.h>
size_t wcsftime(wchar_t * restrict s,
size_t maxsize,
const wchar_t * restrict format,
const struct tm * restrict timeptr);
Description

2 Thewcsftimefunction is equivalent to thestrftimefunction, except that:

```
— The argumentspoints to the initial element of an array of wide characters into which
the generated output is to be placed.
— The argumentmaxsizeindicates the limiting number of wide characters.
— The argumentformatis a wide string and the conversion specifiers are replaced by
corresponding sequences of wide characters.
— The return value indicates the number of wide characters.
```
```
384 Library §7.24.5.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 If the total number of resulting wide characters including the terminating null wide
character is not more than maxsize, thewcsftimefunction returns the number of
wide characters placed into the array pointed to bysnot including the terminating null
wide character. Otherwise, zero is returned and the contents of the array are
indeterminate.

### 7.24.6 Extended multibyte/wide character conversion utilities

1 The header <wchar.h>declares an extended set of functions useful for conversion
between multibyte characters and wide characters.

2 Most of the following functions — those that are listed as ‘‘restartable’’, 7.24.6.3 and
7.24.6.4 — take as a last argument a pointer to an object of typembstate_tthat is used
to describe the currentconversion statefrom a particular multibyte character sequence to
a wide character sequence (or the reverse) under the rules of a particular setting for the
LC_CTYPEcategory of the current locale.

3 The initial conversion state corresponds, for a conversion in either direction, to the
beginning of a new multibyte character in the initial shift state. A zero-valued
mbstate_tobject is (at least) one way to describe an initial conversion state. A zero-
valuedmbstate_tobject can be used to initiate conversion involving any multibyte
character sequence, in anyLC_CTYPEcategory setting. If anmbstate_tobject has
been altered by any of the functions described in this subclause, and is then used with a
different multibyte character sequence, or in the other conversion direction, or with a
different LC_CTYPEcategory setting than on earlier function calls, the behavior is
undefined.290)

4 On entry, each function takes the described conversion state (either internal or pointed to
by an argument) as current. The conversion state described by the pointed-to object is
altered as needed to track the shift state, and the position within a multibyte character, for
the associated multibyte character sequence.

```
290) Thus, a particularmbstate_tobject can be used, for example, with both thembrtowcand
mbsrtowcsfunctions as long as they are used to step sequentially through the same multibyte
character string.
```
```
§7.24.6 Library 385
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.6.1 Single-byte/wide character conversion functions
7.24.6.1.1 Thebtowcfunction
Synopsis
```
1 #include <stdio.h>
#include <wchar.h>
wint_t btowc(int c);
Description

2 Thebtowcfunction determines whethercconstitutes a valid single-byte character in the
initial shift state.
Returns

3 ThebtowcreturnsWEOFifchas the valueEOFor if(unsigned char)cdoes not
constitute a valid single-byte character in the initial shift state. Otherwise, it returns the
wide character representation of that character.
7.24.6.1.2 Thewctobfunction
Synopsis

1 #include <stdio.h>
#include <wchar.h>
int wctob(wint_t c);
Description

2 Thewctobfunction determines whetherccorresponds to a member of the extended
character set whose multibyte character representation is a single byte when in the initial
shift state.
Returns

3 ThewctobreturnsEOFifcdoes not correspond to a multibyte character with length
one in the initial shift state. Otherwise, it returns the single-byte representation of that
character as anunsigned charconverted to anint.
7.24.6.2 Conversion state functions
7.24.6.2.1 Thembsinitfunction
Synopsis

1 #include <wchar.h>
int mbsinit(const mbstate_t *ps);
Description

2Ifps is not a null pointer, thembsinitfunction determines whether the pointed-to
mbstate_tobject describes an initial conversion state.
386 Library §7.24.6.2.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Returns
```
3 Thembsinitfunction returns nonzero ifpsis a null pointer or if the pointed-to object
describes an initial conversion state; otherwise, it returns zero.
7.24.6.3 Restartable multibyte/wide character conversion functions

1 These functions differ from the corresponding multibyte character functions of 7.20.7
(mblen, mbtowc, and wctomb) in that they hav e an extra parameter, ps, of type
pointer tombstate_tthat points to an object that can completely describe the current
conversion state of the associated multibyte character sequence. Ifpsis a null pointer,
each function uses its own internalmbstate_tobject instead, which is initialized at
program startup to the initial conversion state. The implementation behaves as if no
library function calls these functions with a null pointer forps.

2 Also unlike their corresponding functions, the return value does not represent whether the
encoding is state-dependent.
7.24.6.3.1 Thembrlenfunction
Synopsis

1 #include <wchar.h>
size_t mbrlen(const char * restrict s,
size_t n,
mbstate_t * restrict ps);
Description

2 Thembrlenfunction is equivalent to the call:

```
mbrtowc(NULL, s, n, ps != NULL? ps : &internal)
whereinternalis thembstate_tobject for thembrlenfunction, except that the
expression designated bypsis evaluated only once.
Returns
```
3 Thembrlenfunction returns a value between zero andn, inclusive,(size_t)(-2),
or(size_t)(-1).
Forward references: thembrtowcfunction (7.24.6.3.2).

```
§7.24.6.3.1 Library 387
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.6.3.2 Thembrtowcfunction
Synopsis
```
1 #include <wchar.h>
size_t mbrtowc(wchar_t * restrict pwc,
const char * restrict s,
size_t n,
mbstate_t * restrict ps);
Description

2Ifsis a null pointer, thembrtowcfunction is equivalent to the call:

```
mbrtowc(NULL, "", 1, ps)
In this case, the values of the parameterspwcandnare ignored.
```
3Ifsis not a null pointer, thembrtowcfunction inspects at mostnbytes beginning with
the byte pointed to bysto determine the number of bytes needed to complete the next
multibyte character (including any shift sequences). If the function determines that the
next multibyte character is complete and valid, it determines the value of the
corresponding wide character and then, ifpwcis not a null pointer, stores that value in
the object pointed to by pwc. If the corresponding wide character is the null wide
character, the resulting state described is the initial conversion state.
Returns

4 Thembrtowcfunction returns the first of the following that applies (given the current
conversion state):
0 if the nextn or fewer bytes complete the multibyte character that
corresponds to the null wide character (which is the value stored).
positive if the nextn or fewer bytes complete a valid multibyte character
(which is the value stored); the value returned is the number of bytes
that complete the multibyte character.
(size_t)(-2) if the nextnbytes contribute to an incomplete (but potentially valid)
multibyte character, and allnbytes have been processed (no value is
stored).291)
(size_t)(-1) if an encoding error occurs, in which case the nextnor fewer bytes
do not contribute to a complete and valid multibyte character (no
value is stored); the value of the macroEILSEQis stored inerrno,
and the conversion state is unspecified.

```
291) Whennhas at least the value of theMB_CUR_MAXmacro, this case can only occur ifspoints at a
sequence of redundant shift sequences (for implementations with state-dependent encodings).
```
```
388 Library §7.24.6.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.6.3.3 Thewcrtombfunction
Synopsis
```
1 #include <wchar.h>
size_t wcrtomb(char * restrict s,
wchar_t wc,
mbstate_t * restrict ps);
Description

2Ifsis a null pointer, thewcrtombfunction is equivalent to the call

```
wcrtomb(buf, L'\0', ps)
wherebufis an internal buffer.
```
3Ifsis not a null pointer, thewcrtombfunction determines the number of bytes needed
to represent the multibyte character that corresponds to the wide character given bywc
(including any shift sequences), and stores the multibyte character representation in the
array whose first element is pointed to bys. At mostMB_CUR_MAXbytes are stored. If
wcis a null wide character, a null byte is stored, preceded by any shift sequence needed
to restore the initial shift state; the resulting state described is the initial conversion state.
Returns

4 Thewcrtombfunction returns the number of bytes stored in the array object (including
any shift sequences). Whenwcis not a valid wide character, an encoding error occurs:
the function stores the value of the macro EILSEQ in errno and returns
(size_t)(-1); the conversion state is unspecified.
7.24.6.4 Restartable multibyte/wide string conversion functions

1 These functions differ from the corresponding multibyte string functions of 7.20.8
(mbstowcsandwcstombs) in that they hav e an extra parameter,ps, of type pointer to
mbstate_tthat points to an object that can completely describe the current conversion
state of the associated multibyte character sequence. Ifpsis a null pointer, each function
uses its own internalmbstate_tobject instead, which is initialized at program startup
to the initial conversion state. The implementation behaves as if no library function calls
these functions with a null pointer forps.

2 Also unlike their corresponding functions, the conversion source parameter,src, has a
pointer-to-pointer type. When the function is storing the results of conversions (that is,
whendstis not a null pointer), the pointer object pointed to by this parameter is updated
to reflect the amount of the source processed by that invocation.

```
§7.24.6.4 Library 389
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
7.24.6.4.1 Thembsrtowcsfunction
Synopsis
```
1 #include <wchar.h>
size_t mbsrtowcs(wchar_t * restrict dst,
const char ** restrict src,
size_t len,
mbstate_t * restrict ps);
Description

2 Thembsrtowcsfunction converts a sequence of multibyte characters that begins in the
conversion state described by the object pointed to by ps, from the array indirectly
pointed to bysrcinto a sequence of corresponding wide characters. Ifdstis not a null
pointer, the converted characters are stored into the array pointed to bydst. Conversion
continues up to and including a terminating null character, which is also stored.
Conversion stops earlier in two cases: when a sequence of bytes is encountered that does
not form a valid multibyte character, or (ifdstis not a null pointer) whenlenwide
characters have been stored into the array pointed to bydst.292)Each conversion takes
place as if by a call to thembrtowcfunction.

3Ifdstis not a null pointer, the pointer object pointed to bysrcis assigned either a null
pointer (if conversion stopped due to reaching a terminating null character) or the address
just past the last multibyte character converted (if any). If conversion stopped due to
reaching a terminating null character and ifdstis not a null pointer, the resulting state
described is the initial conversion state.
Returns

4 If the input conversion encounters a sequence of bytes that do not form a valid multibyte
character, an encoding error occurs: the mbsrtowcsfunction stores the value of the
macro EILSEQ in errno and returns (size_t)(-1); the conversion state is
unspecified. Otherwise, it returns the number of multibyte characters successfully
converted, not including the terminating null character (if any).

```
292) Thus, the value oflenis ignored ifdstis a null pointer.
```
```
390 Library §7.24.6.4.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.24.6.4.2 Thewcsrtombsfunction
Synopsis
```
1 #include <wchar.h>
size_t wcsrtombs(char * restrict dst,
const wchar_t ** restrict src,
size_t len,
mbstate_t * restrict ps);
Description

2 The wcsrtombs function converts a sequence of wide characters from the array
indirectly pointed to bysrcinto a sequence of corresponding multibyte characters that
begins in the conversion state described by the object pointed to byps.Ifdstis not a
null pointer, the converted characters are then stored into the array pointed to bydst.
Conversion continues up to and including a terminating null wide character, which is also
stored. Conversion stops earlier in two cases: when a wide character is reached that does
not correspond to a valid multibyte character, or (ifdstis not a null pointer) when the
next multibyte character would exceed the limit oflentotal bytes to be stored into the
array pointed to bydst. Each conversion takes place as if by a call to thewcrtomb
function.293)

3Ifdstis not a null pointer, the pointer object pointed to bysrcis assigned either a null
pointer (if conversion stopped due to reaching a terminating null wide character) or the
address just past the last wide character converted (if any). If conversion stopped due to
reaching a terminating null wide character, the resulting state described is the initial
conversion state.
Returns

4 If conversion stops because a wide character is reached that does not correspond to a
valid multibyte character, an encoding error occurs: thewcsrtombsfunction stores the
value of the macroEILSEQin errnoand returns(size_t)(-1); the conversion
state is unspecified. Otherwise, it returns the number of bytes in the resulting multibyte
character sequence, not including the terminating null character (if any).

```
293) If conversion stops because a terminating null wide character has been reached, the bytes stored
include those necessary to reach the initial shift state immediately before the null byte.
```
```
§7.24.6.4.2 Library 391
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.25 Wide character classification and mapping utilities<wctype.h>

### 7.25.1 Introduction

1 The header<wctype.h>declares three data types, one macro, and many functions.294)

2 The types declared are

```
wint_t
described in 7.24.1;
wctrans_t
which is a scalar type that can hold values which represent locale-specific character
mappings; and
wctype_t
which is a scalar type that can hold values which represent locale-specific character
classifications.
```
3 The macro defined isWEOF(described in 7.24.1).

4 The functions declared are grouped as follows:

```
— Functions that provide wide character classification;
— Extensible functions that provide wide character classification;
— Functions that provide wide character case mapping;
— Extensible functions that provide wide character mapping.
```
5 For all functions described in this subclause that accept an argument of typewint_t, the
value shall be representable as awchar_tor shall equal the value of the macroWEOF.If
this argument has any other value, the behavior is undefined.

6 The behavior of these functions is affected by theLC_CTYPEcategory of the current
locale.

```
294) See ‘‘future library directions’’ (7.26.13).
```
```
392 Library §7.25.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.25.2 Wide character classification utilities

1 The header <wctype.h> declares several functions useful for classifying wide
characters.

2 The termprinting wide character refers to a member of a locale-specific set of wide
characters, each of which occupies at least one printing position on a display device. The
termcontrol wide characterrefers to a member of a locale-specific set of wide characters
that are not printing wide characters.
7.25.2.1 Wide character classification functions

1 The functions in this subclause return nonzero (true) if and only if the value of the
argumentwcconforms to that in the description of the function.

2 Each of the following functions returns true for each wide character that corresponds (as
if by a call to thewctobfunction) to a single-byte character for which the corresponding
character classification function from 7.4.1 returns true, except that theiswgraphand
iswpunctfunctions may differ with respect to wide characters other thanL' 'that are
both printing and white-space wide characters.295)
Forward references: thewctobfunction (7.24.6.1.2).
7.25.2.1.1 Theiswalnumfunction
Synopsis

1 #include <wctype.h>
int iswalnum(wint_t wc);
Description

2 The iswalnum function tests for any wide character for which iswalpha or
iswdigitis true.
7.25.2.1.2 Theiswalphafunction
Synopsis

1 #include <wctype.h>
int iswalpha(wint_t wc);
Description

2 The iswalpha function tests for any wide character for which iswupper or
iswloweris true, or any wide character that is one of a locale-specific set of alphabetic

```
295) For example, if the expression isalpha(wctob(wc)) evaluates to true, then the call
iswalpha(wc)also returns true. But, if the expressionisgraph(wctob(wc))evaluates to true
(which cannot occur forwc == L' 'of course), then eitheriswgraph(wc)oriswprint(wc)
&& iswspace(wc)is true, but not both.
```
```
§7.25.2.1.2 Library 393
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
wide characters for which none ofiswcntrl,iswdigit,iswpunct,oriswspace
is true.296)
7.25.2.1.3 Theiswblankfunction
Synopsis
```
1 #include <wctype.h>
int iswblank(wint_t wc);
Description

2 The iswblankfunction tests for any wide character that is a standard blank wide
character or is one of a locale-specific set of wide characters for whichiswspaceis true
and that is used to separate words within a line of text. The standard blank wide
characters are the following: space (L' '), and horizontal tab (L'\t'). In the "C"
locale,iswblankreturns true only for the standard blank characters.
7.25.2.1.4 Theiswcntrlfunction
Synopsis

1 #include <wctype.h>
int iswcntrl(wint_t wc);
Description

2 Theiswcntrlfunction tests for any control wide character.

```
7.25.2.1.5 Theiswdigitfunction
Synopsis
```
1 #include <wctype.h>
int iswdigit(wint_t wc);
Description

2 Theiswdigitfunction tests for any wide character that corresponds to a decimal-digit
character (as defined in 5.2.1).
7.25.2.1.6 Theiswgraphfunction
Synopsis

1 #include <wctype.h>
int iswgraph(wint_t wc);

```
296) The functionsiswlowerandiswuppertest true or false separately for each of these additional
wide characters; all four combinations are possible.
```
```
394 Library §7.25.2.1.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
Description
```
2 Theiswgraphfunction tests for any wide character for whichiswprintis true and
iswspaceis false.297)
7.25.2.1.7 Theiswlowerfunction
Synopsis

1 #include <wctype.h>
int iswlower(wint_t wc);
Description

2 Theiswlowerfunction tests for any wide character that corresponds to a lowercase
letter or is one of a locale-specific set of wide characters for which none ofiswcntrl,
iswdigit,iswpunct,oriswspaceis true.
7.25.2.1.8 Theiswprintfunction
Synopsis

1 #include <wctype.h>
int iswprint(wint_t wc);
Description

2 Theiswprintfunction tests for any printing wide character.

```
7.25.2.1.9 Theiswpunctfunction
Synopsis
```
1 #include <wctype.h>
int iswpunct(wint_t wc);
Description

2 Theiswpunctfunction tests for any printing wide character that is one of a locale-
specific set of punctuation wide characters for which neitheriswspacenoriswalnum
is true.297)
7.25.2.1.10 Theiswspacefunction
Synopsis

1 #include <wctype.h>
int iswspace(wint_t wc);

```
297) Note that the behavior of the iswgraph and iswpunct functions may differ from their
corresponding functions in 7.4.1 with respect to printing, white-space, single-byte execution
characters other than''.
```
```
§7.25.2.1.10 Library 395
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
Description
```
2 Theiswspacefunction tests for any wide character that corresponds to a locale-specific
set of white-space wide characters for which none of iswalnum, iswgraph,or
iswpunctis true.
7.25.2.1.11 Theiswupperfunction
Synopsis

1 #include <wctype.h>
int iswupper(wint_t wc);
Description

2 Theiswupperfunction tests for any wide character that corresponds to an uppercase
letter or is one of a locale-specific set of wide characters for which none ofiswcntrl,
iswdigit,iswpunct,oriswspaceis true.
7.25.2.1.12 Theiswxdigitfunction
Synopsis

1 #include <wctype.h>
int iswxdigit(wint_t wc);
Description

2 The iswxdigit function tests for any wide character that corresponds to a
hexadecimal-digit character (as defined in 6.4.4.1).
7.25.2.2 Extensible wide character classification functions

1 The functionswctypeandiswctypeprovide extensible wide character classification
as well as testing equivalent to that performed by the functions described in the previous
subclause (7.25.2.1).
7.25.2.2.1 Theiswctypefunction
Synopsis

1 #include <wctype.h>
int iswctype(wint_t wc, wctype_t desc);
Description

2 Theiswctypefunction determines whether the wide characterwc has the property
described bydesc. The current setting of theLC_CTYPEcategory shall be the same as
during the call towctypethat returned the valuedesc.

3 Each of the following expressions has a truth-value equivalent to the call to the wide
character classification function (7.25.2.1) in the comment that follows the expression:

```
396 Library §7.25.2.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
iswctype(wc, wctype("alnum")) // iswalnum(wc)
iswctype(wc, wctype("alpha")) // iswalpha(wc)
iswctype(wc, wctype("blank")) // iswblank(wc)
iswctype(wc, wctype("cntrl")) // iswcntrl(wc)
iswctype(wc, wctype("digit")) // iswdigit(wc)
iswctype(wc, wctype("graph")) // iswgraph(wc)
iswctype(wc, wctype("lower")) // iswlower(wc)
iswctype(wc, wctype("print")) // iswprint(wc)
iswctype(wc, wctype("punct")) // iswpunct(wc)
iswctype(wc, wctype("space")) // iswspace(wc)
iswctype(wc, wctype("upper")) // iswupper(wc)
iswctype(wc, wctype("xdigit")) // iswxdigit(wc)
Returns
```
4 The iswctypefunction returns nonzero (true) if and only if the value of the wide
characterwchas the property described bydesc.
7.25.2.2.2 Thewctypefunction
Synopsis

1 #include <wctype.h>
wctype_t wctype(const char *property);
Description

2 Thewctypefunction constructs a value with typewctype_tthat describes a class of
wide characters identified by the string argumentproperty.

3 The strings listed in the description of the iswctypefunction shall be valid in all
locales aspropertyarguments to thewctypefunction.
Returns

4Ifpropertyidentifies a valid class of wide characters according to theLC_CTYPE
category of the current locale, thewctypefunction returns a nonzero value that is valid
as the second argument to theiswctypefunction; otherwise, it returns zero.
Forward references: theiswctypefunction (7.25.2.2.1).

```
§7.25.2.2.2 Library 397
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### 7.25.3 Wide character case mapping utilities

1 The header<wctype.h>declares several functions useful for mapping wide characters.

```
7.25.3.1 Wide character case mapping functions
7.25.3.1.1 Thetowlowerfunction
Synopsis
```
1 #include <wctype.h>
wint_t towlower(wint_t wc);
Description

2 Thetowlowerfunction converts an uppercase letter to a corresponding lowercase letter.

```
Returns
```
3 If the argument is a wide character for whichiswupperis true and there are one or
more corresponding wide characters, as specified by the current locale, for which
iswlower is true, the towlowerfunction returns one of the corresponding wide
characters (always the same one for any giv en locale); otherwise, the argument is
returned unchanged.
7.25.3.1.2 Thetowupperfunction
Synopsis

1 #include <wctype.h>
wint_t towupper(wint_t wc);
Description

2 Thetowupperfunction converts a lowercase letter to a corresponding uppercase letter.

```
Returns
```
3 If the argument is a wide character for whichiswloweris true and there are one or
more corresponding wide characters, as specified by the current locale, for which
iswupper is true, the towupperfunction returns one of the corresponding wide
characters (always the same one for any giv en locale); otherwise, the argument is
returned unchanged.
7.25.3.2 Extensible wide character case mapping functions

1 The functionswctransandtowctransprovide extensible wide character mapping as
well as case mapping equivalent to that performed by the functions described in the
previous subclause (7.25.3.1).

```
398 Library §7.25.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
7.25.3.2.1 Thetowctransfunction
Synopsis
```
1 #include <wctype.h>
wint_t towctrans(wint_t wc, wctrans_t desc);
Description

2 Thetowctransfunction maps the wide characterwcusing the mapping described by
desc. The current setting of theLC_CTYPEcategory shall be the same as during the call
towctransthat returned the valuedesc.

3 Each of the following expressions behaves the same as the call to the wide character case
mapping function (7.25.3.1) in the comment that follows the expression:
towctrans(wc, wctrans("tolower")) // towlower(wc)
towctrans(wc, wctrans("toupper")) // towupper(wc)
Returns

4 Thetowctransfunction returns the mapped value ofwcusing the mapping described
bydesc.
7.25.3.2.2 Thewctransfunction
Synopsis

1 #include <wctype.h>
wctrans_t wctrans(const char *property);
Description

2 The wctrans function constructs a value with type wctrans_t that describes a
mapping between wide characters identified by the string argumentproperty.

3 The strings listed in the description of the towctransfunction shall be valid in all
locales aspropertyarguments to thewctransfunction.
Returns

4Ifpropertyidentifies a valid mapping of wide characters according to theLC_CTYPE
category of the current locale, thewctransfunction returns a nonzero value that is valid
as the second argument to thetowctransfunction; otherwise, it returns zero.

```
§7.25.3.2.2 Library 399
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## 7.26 Future library directions

1 The following names are grouped under individual headers for convenience. All external
names described below are reserved no matter what headers are included by the program.

### 7.26.1 Complex arithmetic<complex.h>

1 The function names

```
cerf
cerfc
cexp2
```
```
cexpm1
clog10
clog1p
```
```
clog2
clgamma
ctgamma
and the same names suffixed with f orl may be added to the declarations in the
<complex.h>header.
```
### 7.26.2 Character handling<ctype.h>

1 Function names that begin with eitherisorto, and a lowercase letter may be added to
the declarations in the<ctype.h>header.

### 7.26.3 Errors<errno.h>

1 Macros that begin withEand a digit orEand an uppercase letter may be added to the
declarations in the<errno.h>header.

### 7.26.4 Format conversion of integer types<inttypes.h>

1 Macro names beginning withPRIorSCNfollowed by any lowercase letter orXmay be
added to the macros defined in the<inttypes.h>header.

### 7.26.5 Localization<locale.h>

1 Macros that begin withLC_and an uppercase letter may be added to the definitions in
the<locale.h>header.

### 7.26.6 Signal handling<signal.h>

1 Macros that begin with eitherSIGand an uppercase letter orSIG_and an uppercase
letter may be added to the definitions in the<signal.h>header.

### 7.26.7 Boolean type and values<stdbool.h>

1 The ability to undefine and perhaps then redefine the macrosbool,true, andfalseis
an obsolescent feature.

### 7.26.8 Integer types<stdint.h>

1 Typedef names beginning withintoruintand ending with_tmay be added to the
types defined in the<stdint.h>header. Macro names beginning withINTorUINT
and ending with _MAX, _MIN,or_C may be added to the macros defined in the
<stdint.h>header.

```
400 Library §7.26.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### 7.26.9 Input/output<stdio.h>

1 Lowercase letters may be added to the conversion specifiers and length modifiers in
fprintfandfscanf. Other characters may be used in extensions.

2 The use ofungetcon a binary stream where the file position indicator is zero prior to
the call is an obsolescent feature.

##### 7.26.10 General utilities<stdlib.h>

1 Function names that begin with str and a lowercase letter may be added to the
declarations in the<stdlib.h>header.

###### 7.26.11 String handling<string.h>

1 Function names that begin withstr,mem,orwcsand a lowercase letter may be added
to the declarations in the<string.h>header.

##### 7.26.12 Extended multibyte and wide character utilities<wchar.h>

1 Function names that begin with wcs and a lowercase letter may be added to the
declarations in the<wchar.h>header.

2 Lowercase letters may be added to the conversion specifiers and length modifiers in
fwprintfandfwscanf. Other characters may be used in extensions.

##### 7.26.13 Wide character classification and mapping utilities

##### <wctype.h>

1 Function names that begin withisortoand a lowercase letter may be added to the
declarations in the<wctype.h>header.

```
§7.26.13 Library 401
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### Annex A (informative) Language syntax summary

1 NOTE The notation is described in 6.1.

##### A.1 Lexical grammar

##### A.1.1 Lexical elements

```
(6.4) token:
keyword
identifier
constant
string-literal
punctuator
```
```
(6.4) preprocessing-token:
header-name
identifier
pp-number
character-constant
string-literal
punctuator
each non-white-space character that cannot be one of the above
```
##### A.1.2 Keywords

```
(6.4.1) keyword: one of
auto
break
case
char
const
continue
default
do
double
else
```
```
enum
extern
float
for
goto
if
inline
int
long
register
```
```
restrict
return
short
signed
sizeof
static
struct
switch
typedef
union
```
```
unsigned
void
volatile
while
_Bool
_Complex
_Imaginary
```
```
402 Language syntax summary §A.1.2
```

©ISO/IEC ISO/IEC 9899:1999 (E)

##### A.1.3 Identifiers

(6.4.2.1) identifier:
identifier-nondigit
identifier identifier-nondigit
identifier digit

(6.4.2.1) identifier-nondigit:
nondigit
universal-character-name
other implementation-defined characters

(6.4.2.1) nondigit: one of
_abcdefghijklm
nopqrstuvwxyz
ABCDEFGHIJKLM
NOPQRSTUVWXYZ

(6.4.2.1) digit: one of
0123456789

##### A.1.4 Universal character names

(6.4.3) universal-character-name:
\u hex-quad
\U hex-quad hex-quad

(6.4.3) hex-quad:
hexadecimal-digit hexadecimal-digit
hexadecimal-digit hexadecimal-digit

##### A.1.5 Constants

(6.4.4) constant:
integer-constant
floating-constant
enumeration-constant
character-constant

(6.4.4.1) integer-constant:
decimal-constant integer-suffixopt
octal-constant integer-suffixopt
hexadecimal-constant integer-suffixopt

(6.4.4.1) decimal-constant:
nonzero-digit
decimal-constant digit

§A.1.5 Language syntax summary 403


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.4.4.1) octal-constant:
0
octal-constant octal-digit

(6.4.4.1) hexadecimal-constant:
hexadecimal-prefix hexadecimal-digit
hexadecimal-constant hexadecimal-digit

(6.4.4.1) hexadecimal-prefix: one of
0x 0X

(6.4.4.1) nonzero-digit: one of
123456789

(6.4.4.1) octal-digit: one of
01234567

(6.4.4.1) hexadecimal-digit: one of
0123456789
abcdef
ABCDEF

(6.4.4.1) integer-suffix:
unsigned-suffix long-suffixopt
unsigned-suffix long-long-suffix
long-suffix unsigned-suffixopt
long-long-suffix unsigned-suffixopt

(6.4.4.1) unsigned-suffix: one of
uU

(6.4.4.1) long-suffix: one of
lL

(6.4.4.1) long-long-suffix: one of
ll LL

(6.4.4.2) floating-constant:
decimal-floating-constant
hexadecimal-floating-constant

(6.4.4.2) decimal-floating-constant:
fractional-constant exponent-partopt floating-suffixopt
digit-sequence exponent-part floating-suffixopt

404 Language syntax summary §A.1.5


©ISO/IEC ISO/IEC 9899:1999 (E)

(6.4.4.2) hexadecimal-floating-constant:
hexadecimal-prefix hexadecimal-fractional-constant
binary-exponent-part floating-suffixopt
hexadecimal-prefix hexadecimal-digit-sequence
binary-exponent-part floating-suffixopt

(6.4.4.2) fractional-constant:
digit-sequenceopt. digit-sequence
digit-sequence.

(6.4.4.2) exponent-part:
e signopt digit-sequence
E signopt digit-sequence

(6.4.4.2) sign: one of
+-

(6.4.4.2) digit-sequence:
digit
digit-sequence digit

(6.4.4.2) hexadecimal-fractional-constant:
hexadecimal-digit-sequenceopt.
hexadecimal-digit-sequence
hexadecimal-digit-sequence.

(6.4.4.2) binary-exponent-part:
p signopt digit-sequence
P signopt digit-sequence

(6.4.4.2) hexadecimal-digit-sequence:
hexadecimal-digit
hexadecimal-digit-sequence hexadecimal-digit

(6.4.4.2) floating-suffix: one of
flFL

(6.4.4.3) enumeration-constant:
identifier

(6.4.4.4) character-constant:
' c-char-sequence '
L' c-char-sequence '

§A.1.5 Language syntax summary 405


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.4.4.4) c-char-sequence:
c-char
c-char-sequence c-char

(6.4.4.4) c-char:
any member of the source character set except
the single-quote', backslash\, or new-line character
escape-sequence

(6.4.4.4) escape-sequence:
simple-escape-sequence
octal-escape-sequence
hexadecimal-escape-sequence
universal-character-name

(6.4.4.4) simple-escape-sequence: one of
\' \" \? \\
\a \b \f \n \r \t \v

(6.4.4.4) octal-escape-sequence:
\ octal-digit
\ octal-digit octal-digit
\ octal-digit octal-digit octal-digit

(6.4.4.4) hexadecimal-escape-sequence:
\x hexadecimal-digit
hexadecimal-escape-sequence hexadecimal-digit

##### A.1.6 String literals

(6.4.5) string-literal:
" s-char-sequenceopt "
L" s-char-sequenceopt "

(6.4.5) s-char-sequence:
s-char
s-char-sequence s-char

(6.4.5) s-char:
any member of the source character set except
the double-quote", backslash\, or new-line character
escape-sequence

406 Language syntax summary §A.1.6


©ISO/IEC ISO/IEC 9899:1999 (E)

##### A.1.7 Punctuators

(6.4.6) punctuator: one of
[](){}.->
++ -- & * + - ~!
/%<<>><><=>===!=^|&&||
?:;...
= *= /= %= += -= <<= >>= &= ^= |=
,###
<: :> <% %> %: %:%:

##### A.1.8 Header names

(6.4.7) header-name:
< h-char-sequence >
" q-char-sequence "

(6.4.7) h-char-sequence:
h-char
h-char-sequence h-char

(6.4.7) h-char:
any member of the source character set except
the new-line character and>

(6.4.7) q-char-sequence:
q-char
q-char-sequence q-char

(6.4.7) q-char:
any member of the source character set except
the new-line character and"

##### A.1.9 Preprocessing numbers

(6.4.8) pp-number:
digit

. digit
pp-number digit
pp-number identifier-nondigit
pp-number e sign
pp-number E sign
pp-number p sign
pp-number P sign
pp-number.

§A.1.9 Language syntax summary 407


ISO/IEC 9899:1999 (E) ©ISO/IEC

##### A.2 Phrase structure grammar

##### A.2.1 Expressions

(6.5.1) primary-expression:
identifier
constant
string-literal
( expression )

(6.5.2) postfix-expression:
primary-expression
postfix-expression [ expression ]
postfix-expression ( argument-expression-listopt )
postfix-expression. identifier
postfix-expression -> identifier
postfix-expression ++
postfix-expression --
( type-name ){initializer-list }
( type-name ){initializer-list ,}

(6.5.2) argument-expression-list:
assignment-expression
argument-expression-list , assignment-expression

(6.5.3) unary-expression:
postfix-expression
++ unary-expression
-- unary-expression
unary-operator cast-expression
sizeof unary-expression
sizeof ( type-name )

(6.5.3) unary-operator: one of
&*+-~!

(6.5.4) cast-expression:
unary-expression
( type-name ) cast-expression

(6.5.5) multiplicative-expression:
cast-expression
multiplicative-expression * cast-expression
multiplicative-expression / cast-expression
multiplicative-expression % cast-expression

408 Language syntax summary §A.2.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
(6.5.6) additive-expression:
multiplicative-expression
additive-expression + multiplicative-expression
additive-expression - multiplicative-expression
(6.5.7) shift-expression:
additive-expression
shift-expression << additive-expression
shift-expression >> additive-expression
```
```
(6.5.8) relational-expression:
shift-expression
relational-expression < shift-expression
relational-expression > shift-expression
relational-expression <= shift-expression
relational-expression >= shift-expression
(6.5.9) equality-expression:
relational-expression
equality-expression == relational-expression
equality-expression != relational-expression
```
(6.5.10) AND-expression:
equality-expression
AND-expression & equality-expression

(6.5.11) exclusive-OR-expression:
AND-expression
exclusive-OR-expression ^ AND-expression

(6.5.12) inclusive-OR-expression:
exclusive-OR-expression
inclusive-OR-expression | exclusive-OR-expression

(6.5.13) logical-AND-expression:
inclusive-OR-expression
logical-AND-expression && inclusive-OR-expression

(6.5.14) logical-OR-expression:
logical-AND-expression
logical-OR-expression || logical-AND-expression

(6.5.15) conditional-expression:
logical-OR-expression
logical-OR-expression? expression : conditional-expression

§A.2.1 Language syntax summary 409


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.5.16) assignment-expression:
conditional-expression
unary-expression assignment-operator assignment-expression

(6.5.16) assignment-operator: one of
= *= /= %= += -= <<= >>= &= ^= |=

(6.5.17) expression:
assignment-expression
expression , assignment-expression

(6.6) constant-expression:
conditional-expression

##### A.2.2 Declarations

(6.7) declaration:
declaration-specifiers init-declarator-listopt ;

(6.7) declaration-specifiers:
storage-class-specifier declaration-specifiersopt
type-specifier declaration-specifiersopt
type-qualifier declaration-specifiersopt
function-specifier declaration-specifiersopt

(6.7) init-declarator-list:
init-declarator
init-declarator-list , init-declarator

(6.7) init-declarator:
declarator
declarator = initializer

(6.7.1) storage-class-specifier:
typedef
extern
static
auto
register

410 Language syntax summary §A.2.2


©ISO/IEC ISO/IEC 9899:1999 (E)

(6.7.2) type-specifier:
void
char
short
int
long
float
double
signed
unsigned
_Bool
_Complex
_Imaginary
struct-or-union-specifier
enum-specifier
typedef-name

(6.7.2.1) struct-or-union-specifier:
struct-or-union identifieropt { struct-declaration-list }
struct-or-union identifier

(6.7.2.1) struct-or-union:
struct
union

(6.7.2.1) struct-declaration-list:
struct-declaration
struct-declaration-list struct-declaration

(6.7.2.1) struct-declaration:
specifier-qualifier-list struct-declarator-list ;

(6.7.2.1) specifier-qualifier-list:
type-specifier specifier-qualifier-listopt
type-qualifier specifier-qualifier-listopt

(6.7.2.1) struct-declarator-list:
struct-declarator
struct-declarator-list , struct-declarator

(6.7.2.1) struct-declarator:
declarator
declaratoropt : constant-expression

§A.2.2 Language syntax summary 411


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.7.2.2) enum-specifier:
enum identifieropt { enumerator-list }
enum identifieropt { enumerator-list ,}
enum identifier

(6.7.2.2) enumerator-list:
enumerator
enumerator-list , enumerator

(6.7.2.2) enumerator:
enumeration-constant
enumeration-constant = constant-expression

(6.7.3) type-qualifier:
const
restrict
volatile

(6.7.4) function-specifier:
inline

(6.7.5) declarator:
pointeropt direct-declarator

(6.7.5) direct-declarator:
identifier
( declarator )
direct-declarator[type-qualifier-listopt assignment-expressionopt]
direct-declarator[ static type-qualifier-listopt assignment-expression]
direct-declarator[type-qualifier-list static assignment-expression]
direct-declarator[type-qualifier-listopt *]
direct-declarator(parameter-type-list)
direct-declarator(identifier-listopt)

(6.7.5) pointer:
* type-qualifier-listopt
* type-qualifier-listopt pointer

(6.7.5) type-qualifier-list:
type-qualifier
type-qualifier-list type-qualifier

(6.7.5) parameter-type-list:
parameter-list
parameter-list , ...

412 Language syntax summary §A.2.2


©ISO/IEC ISO/IEC 9899:1999 (E)

(6.7.5) parameter-list:
parameter-declaration
parameter-list , parameter-declaration

(6.7.5) parameter-declaration:
declaration-specifiers declarator
declaration-specifiers abstract-declaratoropt

(6.7.5) identifier-list:
identifier
identifier-list , identifier

(6.7.6) type-name:
specifier-qualifier-list abstract-declaratoropt

(6.7.6) abstract-declarator:
pointer
pointeropt direct-abstract-declarator

(6.7.6) direct-abstract-declarator:
( abstract-declarator )
direct-abstract-declaratoropt [ assignment-expressionopt ]
direct-abstract-declaratoropt [*]
direct-abstract-declaratoropt ( parameter-type-listopt )

(6.7.7) typedef-name:
identifier

(6.7.8) initializer:
assignment-expression
{ initializer-list }
{ initializer-list ,}

(6.7.8) initializer-list:
designationopt initializer
initializer-list , designationopt initializer

(6.7.8) designation:
designator-list =

(6.7.8) designator-list:
designator
designator-list designator

§A.2.2 Language syntax summary 413


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.7.8) designator:
[ constant-expression ]

. identifier

##### A.2.3 Statements

(6.8) statement:
labeled-statement
compound-statement
expression-statement
selection-statement
iteration-statement
jump-statement

(6.8.1) labeled-statement:
identifier : statement
case constant-expression : statement
default : statement

(6.8.2) compound-statement:
{ block-item-listopt }

(6.8.2) block-item-list:
block-item
block-item-list block-item

(6.8.2) block-item:
declaration
statement

(6.8.3) expression-statement:
expressionopt ;

(6.8.4) selection-statement:
if ( expression ) statement
if ( expression ) statement else statement
switch ( expression ) statement

(6.8.5) iteration-statement:
while ( expression ) statement
do statement while ( expression );
for ( expressionopt ; expressionopt ; expressionopt ) statement
for ( declaration expressionopt ; expressionopt ) statement

414 Language syntax summary §A.2.3


©ISO/IEC ISO/IEC 9899:1999 (E)

(6.8.6) jump-statement:
goto identifier ;
continue ;
break ;
return expressionopt ;

##### A.2.4 External definitions

(6.9) translation-unit:
external-declaration
translation-unit external-declaration

(6.9) external-declaration:
function-definition
declaration

(6.9.1) function-definition:
declaration-specifiers declarator declaration-listopt compound-statement

(6.9.1) declaration-list:
declaration
declaration-list declaration

##### A.3 Preprocessing directives

(6.10) preprocessing-file:
groupopt

(6.10) group:
group-part
group group-part

(6.10) group-part:
if-section
control-line
text-line
# non-directive

(6.10) if-section:
if-group elif-groupsopt else-groupopt endif-line

(6.10) if-group:
#if constant-expression new-line groupopt
# ifdef identifier new-line groupopt
# ifndef identifier new-line groupopt

§A.3 Language syntax summary 415


ISO/IEC 9899:1999 (E) ©ISO/IEC

(6.10) elif-groups:
elif-group
elif-groups elif-group

(6.10) elif-group:
# elif constant-expression new-line groupopt

(6.10) else-group:
# else new-line groupopt

(6.10) endif-line:
# endif new-line

(6.10) control-line:
# include pp-tokens new-line
# define identifier replacement-list new-line
# define identifier lparen identifier-listopt )
replacement-list new-line
# define identifier lparen ... ) replacement-list new-line
# define identifier lparen identifier-list , ... )
replacement-list new-line
# undef identifier new-line
# line pp-tokens new-line
# error pp-tokensopt new-line
# pragma pp-tokensopt new-line
# new-line

(6.10) text-line:
pp-tokensopt new-line

(6.10) non-directive:
pp-tokens new-line

(6.10) lparen:
a ( character not immediately preceded by white-space

(6.10) replacement-list:
pp-tokensopt

(6.10) pp-tokens:
preprocessing-token
pp-tokens preprocessing-token

(6.10) new-line:
the new-line character

416 Language syntax summary §A.3


©ISO/IEC ISO/IEC 9899:1999 (E)

### Annex B (informative) Library summary

##### B.1 Diagnostics<assert.h>

```
NDEBUG
void assert(scalar expression);
```
##### B.2 Complex<complex.h>

```
complex
_Complex_I
```
```
imaginary
_Imaginary_I
```
```
I
```
```
#pragma STDC CX_LIMITED_RANGE on-off-switch
double complex cacos(double complex z);
float complex cacosf(float complex z);
long double complex cacosl(long double complex z);
double complex casin(double complex z);
float complex casinf(float complex z);
long double complex casinl(long double complex z);
double complex catan(double complex z);
float complex catanf(float complex z);
long double complex catanl(long double complex z);
double complex ccos(double complex z);
float complex ccosf(float complex z);
long double complex ccosl(long double complex z);
double complex csin(double complex z);
float complex csinf(float complex z);
long double complex csinl(long double complex z);
double complex ctan(double complex z);
float complex ctanf(float complex z);
long double complex ctanl(long double complex z);
double complex cacosh(double complex z);
float complex cacoshf(float complex z);
long double complex cacoshl(long double complex z);
double complex casinh(double complex z);
float complex casinhf(float complex z);
long double complex casinhl(long double complex z);
double complex catanh(double complex z);
float complex catanhf(float complex z);
long double complex catanhl(long double complex z);
```
§B.2 Library summary 417


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
double complex ccosh(double complex z);
float complex ccoshf(float complex z);
long double complex ccoshl(long double complex z);
double complex csinh(double complex z);
float complex csinhf(float complex z);
long double complex csinhl(long double complex z);
double complex ctanh(double complex z);
float complex ctanhf(float complex z);
long double complex ctanhl(long double complex z);
double complex cexp(double complex z);
float complex cexpf(float complex z);
long double complex cexpl(long double complex z);
double complex clog(double complex z);
float complex clogf(float complex z);
long double complex clogl(long double complex z);
double cabs(double complex z);
float cabsf(float complex z);
long double cabsl(long double complex z);
double complex cpow(double complex x, double complex y);
float complex cpowf(float complex x, float complex y);
long double complex cpowl(long double complex x,
long double complex y);
double complex csqrt(double complex z);
float complex csqrtf(float complex z);
long double complex csqrtl(long double complex z);
double carg(double complex z);
float cargf(float complex z);
long double cargl(long double complex z);
double cimag(double complex z);
float cimagf(float complex z);
long double cimagl(long double complex z);
double complex conj(double complex z);
float complex conjf(float complex z);
long double complex conjl(long double complex z);
double complex cproj(double complex z);
float complex cprojf(float complex z);
long double complex cprojl(long double complex z);
double creal(double complex z);
float crealf(float complex z);
long double creall(long double complex z);
```
418 Library summary §B.2


©ISO/IEC ISO/IEC 9899:1999 (E)

#### B.3 Character handling<ctype.h>

```
int isalnum(int c);
int isalpha(int c);
int isblank(int c);
int iscntrl(int c);
int isdigit(int c);
int isgraph(int c);
int islower(int c);
int isprint(int c);
int ispunct(int c);
int isspace(int c);
int isupper(int c);
int isxdigit(int c);
int tolower(int c);
int toupper(int c);
```
#### B.4 Errors<errno.h>

```
EDOM EILSEQ ERANGE errno
```
#### B.5 Floating-point environment<fenv.h>

```
fenv_t
fexcept_t
FE_DIVBYZERO
FE_INEXACT
FE_INVALID
```
```
FE_OVERFLOW
FE_UNDERFLOW
FE_ALL_EXCEPT
FE_DOWNWARD
FE_TONEAREST
```
```
FE_TOWARDZERO
FE_UPWARD
FE_DFL_ENV
```
```
#pragma STDC FENV_ACCESS on-off-switch
void feclearexcept(int excepts);
void fegetexceptflag(fexcept_t *flagp, int excepts);
void feraiseexcept(int excepts);
void fesetexceptflag(const fexcept_t *flagp,
int excepts);
int fetestexcept(int excepts);
int fegetround(void);
int fesetround(int round);
void fegetenv(fenv_t *envp);
int feholdexcept(fenv_t *envp);
void fesetenv(const fenv_t *envp);
void feupdateenv(const fenv_t *envp);
```
§B.5 Library summary 419


ISO/IEC 9899:1999 (E) ©ISO/IEC

#### B.6 Characteristics of floating types<float.h>

```
FLT_ROUNDS
FLT_EVAL_METHOD
FLT_RADIX
FLT_MANT_DIG
DBL_MANT_DIG
LDBL_MANT_DIG
DECIMAL_DIG
FLT_DIG
DBL_DIG
LDBL_DIG
FLT_MIN_EXP
```
```
DBL_MIN_EXP
LDBL_MIN_EXP
FLT_MIN_10_EXP
DBL_MIN_10_EXP
LDBL_MIN_10_EXP
FLT_MAX_EXP
DBL_MAX_EXP
LDBL_MAX_EXP
FLT_MAX_10_EXP
DBL_MAX_10_EXP
LDBL_MAX_10_EXP
```
```
FLT_MAX
DBL_MAX
LDBL_MAX
FLT_EPSILON
DBL_EPSILON
LDBL_EPSILON
FLT_MIN
DBL_MIN
LDBL_MIN
```
#### B.7 Format conversion of integer types<inttypes.h>

```
imaxdiv_t
```
```
PRIdN PRIdLEASTN PRIdFASTN PRIdMAX PRIdPTR
PRIiN PRIiLEASTN PRIiFASTN PRIiMAX PRIiPTR
PRIoN PRIoLEASTN PRIoFASTN PRIoMAX PRIoPTR
PRIuN PRIuLEASTN PRIuFASTN PRIuMAX PRIuPTR
PRIxN PRIxLEASTN PRIxFASTN PRIxMAX PRIxPTR
PRIXN PRIXLEASTN PRIXFASTN PRIXMAX PRIXPTR
SCNdN SCNdLEASTN SCNdFASTN SCNdMAX SCNdPTR
SCNiN SCNiLEASTN SCNiFASTN SCNiMAX SCNiPTR
SCNoN SCNoLEASTN SCNoFASTN SCNoMAX SCNoPTR
SCNuN SCNuLEASTN SCNuFASTN SCNuMAX SCNuPTR
SCNxN SCNxLEASTN SCNxFASTN SCNxMAX SCNxPTR
intmax_t imaxabs(intmax_t j);
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom);
intmax_t strtoimax(const char * restrict nptr,
char ** restrict endptr, int base);
uintmax_t strtoumax(const char * restrict nptr,
char ** restrict endptr, int base);
intmax_t wcstoimax(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
uintmax_t wcstoumax(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
```
420 Library summary §B.7


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
#### B.8 Alternative spellings<iso646.h>

```
and
and_eq
bitand
```
```
bitor
compl
not
```
```
not_eq
or
or_eq
```
```
xor
xor_eq
```
#### B.9 Sizes of integer types<limits.h>

```
CHAR_BIT
SCHAR_MIN
SCHAR_MAX
UCHAR_MAX
CHAR_MIN
```
```
CHAR_MAX
MB_LEN_MAX
SHRT_MIN
SHRT_MAX
USHRT_MAX
```
```
INT_MIN
INT_MAX
UINT_MAX
LONG_MIN
LONG_MAX
```
```
ULONG_MAX
LLONG_MIN
LLONG_MAX
ULLONG_MAX
```
#### B.10 Localization<locale.h>

```
struct lconv
NULL
```
```
LC_ALL
LC_COLLATE
```
```
LC_CTYPE
LC_MONETARY
```
```
LC_NUMERIC
LC_TIME
```
```
char *setlocale(int category, const char *locale);
struct lconv *localeconv(void);
```
#### B.11 Mathematics<math.h>

```
float_t
double_t
HUGE_VAL
HUGE_VALF
HUGE_VALL
INFINITY
NAN
```
```
FP_INFINITE
FP_NAN
FP_NORMAL
FP_SUBNORMAL
FP_ZERO
FP_FAST_FMA
FP_FAST_FMAF
```
```
FP_FAST_FMAL
FP_ILOGB0
FP_ILOGBNAN
MATH_ERRNO
MATH_ERREXCEPT
math_errhandling
```
#pragma STDC FP_CONTRACT on-off-switch
int fpclassify(real-floating x);
int isfinite(real-floating x);
int isinf(real-floating x);
int isnan(real-floating x);
int isnormal(real-floating x);
int signbit(real-floating x);
double acos(double x);
float acosf(float x);
long double acosl(long double x);
double asin(double x);
float asinf(float x);
long double asinl(long double x);
double atan(double x);
§B.11 Library summary 421


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
float atanf(float x);
long double atanl(long double x);
double atan2(double y, double x);
float atan2f(float y, float x);
long double atan2l(long double y, long double x);
double cos(double x);
float cosf(float x);
long double cosl(long double x);
double sin(double x);
float sinf(float x);
long double sinl(long double x);
double tan(double x);
float tanf(float x);
long double tanl(long double x);
double acosh(double x);
float acoshf(float x);
long double acoshl(long double x);
double asinh(double x);
float asinhf(float x);
long double asinhl(long double x);
double atanh(double x);
float atanhf(float x);
long double atanhl(long double x);
double cosh(double x);
float coshf(float x);
long double coshl(long double x);
double sinh(double x);
float sinhf(float x);
long double sinhl(long double x);
double tanh(double x);
float tanhf(float x);
long double tanhl(long double x);
double exp(double x);
float expf(float x);
long double expl(long double x);
double exp2(double x);
float exp2f(float x);
long double exp2l(long double x);
double expm1(double x);
float expm1f(float x);
long double expm1l(long double x);
```
422 Library summary §B.11


©ISO/IEC ISO/IEC 9899:1999 (E)

```
double frexp(double value, int *exp);
float frexpf(float value, int *exp);
long double frexpl(long double value, int *exp);
int ilogb(double x);
int ilogbf(float x);
int ilogbl(long double x);
double ldexp(double x, int exp);
float ldexpf(float x, int exp);
long double ldexpl(long double x, int exp);
double log(double x);
float logf(float x);
long double logl(long double x);
double log10(double x);
float log10f(float x);
long double log10l(long double x);
double log1p(double x);
float log1pf(float x);
long double log1pl(long double x);
double log2(double x);
float log2f(float x);
long double log2l(long double x);
double logb(double x);
float logbf(float x);
long double logbl(long double x);
double modf(double value, double *iptr);
float modff(float value, float *iptr);
long double modfl(long double value, long double *iptr);
double scalbn(double x, int n);
float scalbnf(float x, int n);
long double scalbnl(long double x, int n);
double scalbln(double x, long int n);
float scalblnf(float x, long int n);
long double scalblnl(long double x, long int n);
double cbrt(double x);
float cbrtf(float x);
long double cbrtl(long double x);
double fabs(double x);
float fabsf(float x);
long double fabsl(long double x);
double hypot(double x, double y);
float hypotf(float x, float y);
```
§B.11 Library summary 423


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
long double hypotl(long double x, long double y);
double pow(double x, double y);
float powf(float x, float y);
long double powl(long double x, long double y);
double sqrt(double x);
float sqrtf(float x);
long double sqrtl(long double x);
double erf(double x);
float erff(float x);
long double erfl(long double x);
double erfc(double x);
float erfcf(float x);
long double erfcl(long double x);
double lgamma(double x);
float lgammaf(float x);
long double lgammal(long double x);
double tgamma(double x);
float tgammaf(float x);
long double tgammal(long double x);
double ceil(double x);
float ceilf(float x);
long double ceill(long double x);
double floor(double x);
float floorf(float x);
long double floorl(long double x);
double nearbyint(double x);
float nearbyintf(float x);
long double nearbyintl(long double x);
double rint(double x);
float rintf(float x);
long double rintl(long double x);
long int lrint(double x);
long int lrintf(float x);
long int lrintl(long double x);
long long int llrint(double x);
long long int llrintf(float x);
long long int llrintl(long double x);
double round(double x);
float roundf(float x);
long double roundl(long double x);
long int lround(double x);
```
424 Library summary §B.11


©ISO/IEC ISO/IEC 9899:1999 (E)

```
long int lroundf(float x);
long int lroundl(long double x);
long long int llround(double x);
long long int llroundf(float x);
long long int llroundl(long double x);
double trunc(double x);
float truncf(float x);
long double truncl(long double x);
double fmod(double x, double y);
float fmodf(float x, float y);
long double fmodl(long double x, long double y);
double remainder(double x, double y);
float remainderf(float x, float y);
long double remainderl(long double x, long double y);
double remquo(double x, double y, int *quo);
float remquof(float x, float y, int *quo);
long double remquol(long double x, long double y,
int *quo);
double copysign(double x, double y);
float copysignf(float x, float y);
long double copysignl(long double x, long double y);
double nan(const char *tagp);
float nanf(const char *tagp);
long double nanl(const char *tagp);
double nextafter(double x, double y);
float nextafterf(float x, float y);
long double nextafterl(long double x, long double y);
double nexttoward(double x, long double y);
float nexttowardf(float x, long double y);
long double nexttowardl(long double x, long double y);
double fdim(double x, double y);
float fdimf(float x, float y);
long double fdiml(long double x, long double y);
double fmax(double x, double y);
float fmaxf(float x, float y);
long double fmaxl(long double x, long double y);
double fmin(double x, double y);
float fminf(float x, float y);
long double fminl(long double x, long double y);
double fma(double x, double y, double z);
float fmaf(float x, float y, float z);
```
§B.11 Library summary 425


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
long double fmal(long double x, long double y,
long double z);
int isgreater(real-floating x, real-floating y);
int isgreaterequal(real-floating x, real-floating y);
int isless(real-floating x, real-floating y);
int islessequal(real-floating x, real-floating y);
int islessgreater(real-floating x, real-floating y);
int isunordered(real-floating x, real-floating y);
```
#### B.12 Nonlocal jumps<setjmp.h>

```
jmp_buf
int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);
```
#### B.13 Signal handling<signal.h>

```
sig_atomic_t
SIG_DFL
SIG_ERR
```
```
SIG_IGN
SIGABRT
SIGFPE
```
```
SIGILL
SIGINT
SIGSEGV
```
```
SIGTERM
```
```
void (*signal(int sig, void (*func)(int)))(int);
int raise(int sig);
```
#### B.14 Variable arguments<stdarg.h>

```
va_list
type va_arg(va_list ap, type);
void va_copy(va_list dest, va_list src);
void va_end(va_list ap);
void va_start(va_list ap, parmN);
```
#### B.15 Boolean type and values<stdbool.h>

```
bool
true
false
__bool_true_false_are_defined
```
426 Library summary §B.15


©ISO/IEC ISO/IEC 9899:1999 (E)

#### B.16 Common definitions<stddef.h>

```
ptrdiff_t size_t wchar_t NULL
```
```
offsetof(type, member-designator)
```
#### B.17 Integer types<stdint.h>

```
intN_t
uintN_t
int_leastN_t
uint_leastN_t
int_fastN_t
uint_fastN_t
intptr_t
uintptr_t
intmax_t
uintmax_t
INTN_MIN
INTN_MAX
UINTN_MAX
```
```
INT_LEASTN_MIN
INT_LEASTN_MAX
UINT_LEASTN_MAX
INT_FASTN_MIN
INT_FASTN_MAX
UINT_FASTN_MAX
INTPTR_MIN
INTPTR_MAX
UINTPTR_MAX
INTMAX_MIN
INTMAX_MAX
UINTMAX_MAX
PTRDIFF_MIN
```
```
PTRDIFF_MAX
SIG_ATOMIC_MIN
SIG_ATOMIC_MAX
SIZE_MAX
WCHAR_MIN
WCHAR_MAX
WINT_MIN
WINT_MAX
INTN_C(value)
UINTN_C(value)
INTMAX_C(value)
UINTMAX_C(value)
```
#### B.18 Input/output<stdio.h>

```
size_t
FILE
fpos_t
NULL
_IOFBF
```
```
_IOLBF
_IONBF
BUFSIZ
EOF
FOPEN_MAX
```
```
FILENAME_MAX
L_tmpnam
SEEK_CUR
SEEK_END
SEEK_SET
```
```
TMP_MAX
stderr
stdin
stdout
```
```
int remove(const char *filename);
int rename(const char *old, const char *new);
FILE *tmpfile(void);
char *tmpnam(char *s);
int fclose(FILE *stream);
int fflush(FILE *stream);
FILE *fopen(const char * restrict filename,
const char * restrict mode);
FILE *freopen(const char * restrict filename,
const char * restrict mode,
FILE * restrict stream);
void setbuf(FILE * restrict stream,
char * restrict buf);
```
§B.18 Library summary 427


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
int setvbuf(FILE * restrict stream,
char * restrict buf,
int mode, size_t size);
int fprintf(FILE * restrict stream,
const char * restrict format, ...);
int fscanf(FILE * restrict stream,
const char * restrict format, ...);
int printf(const char * restrict format, ...);
int scanf(const char * restrict format, ...);
int snprintf(char * restrict s, size_t n,
const char * restrict format, ...);
int sprintf(char * restrict s,
const char * restrict format, ...);
int sscanf(const char * restrict s,
const char * restrict format, ...);
int vfprintf(FILE * restrict stream,
const char * restrict format, va_list arg);
int vfscanf(FILE * restrict stream,
const char * restrict format, va_list arg);
int vprintf(const char * restrict format, va_list arg);
int vscanf(const char * restrict format, va_list arg);
int vsnprintf(char * restrict s, size_t n,
const char * restrict format, va_list arg);
int vsprintf(char * restrict s,
const char * restrict format, va_list arg);
int vsscanf(const char * restrict s,
const char * restrict format, va_list arg);
int fgetc(FILE *stream);
char *fgets(char * restrict s, int n,
FILE * restrict stream);
int fputc(int c, FILE *stream);
int fputs(const char * restrict s,
FILE * restrict stream);
int getc(FILE *stream);
int getchar(void);
char *gets(char *s);
int putc(int c, FILE *stream);
int putchar(int c);
int puts(const char *s);
int ungetc(int c, FILE *stream);
```
428 Library summary §B.18


©ISO/IEC ISO/IEC 9899:1999 (E)

```
size_t fread(void * restrict ptr,
size_t size, size_t nmemb,
FILE * restrict stream);
size_t fwrite(const void * restrict ptr,
size_t size, size_t nmemb,
FILE * restrict stream);
int fgetpos(FILE * restrict stream,
fpos_t * restrict pos);
int fseek(FILE *stream, long int offset, int whence);
int fsetpos(FILE *stream, const fpos_t *pos);
long int ftell(FILE *stream);
void rewind(FILE *stream);
void clearerr(FILE *stream);
int feof(FILE *stream);
int ferror(FILE *stream);
void perror(const char *s);
```
#### B.19 General utilities<stdlib.h>

```
size_t
wchar_t
div_t
```
```
ldiv_t
lldiv_t
NULL
```
```
EXIT_FAILURE
EXIT_SUCCESS
RAND_MAX
```
```
MB_CUR_MAX
```
```
double atof(const char *nptr);
int atoi(const char *nptr);
long int atol(const char *nptr);
long long int atoll(const char *nptr);
double strtod(const char * restrict nptr,
char ** restrict endptr);
float strtof(const char * restrict nptr,
char ** restrict endptr);
long double strtold(const char * restrict nptr,
char ** restrict endptr);
long int strtol(const char * restrict nptr,
char ** restrict endptr, int base);
long long int strtoll(const char * restrict nptr,
char ** restrict endptr, int base);
unsigned long int strtoul(
const char * restrict nptr,
char ** restrict endptr, int base);
```
§B.19 Library summary 429


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
unsigned long long int strtoull(
const char * restrict nptr,
char ** restrict endptr, int base);
int rand(void);
void srand(unsigned int seed);
void *calloc(size_t nmemb, size_t size);
void free(void *ptr);
void *malloc(size_t size);
void *realloc(void *ptr, size_t size);
void abort(void);
int atexit(void (*func)(void));
void exit(int status);
void _Exit(int status);
char *getenv(const char *name);
int system(const char *string);
void *bsearch(const void *key, const void *base,
size_t nmemb, size_t size,
int (*compar)(const void *, const void *));
void qsort(void *base, size_t nmemb, size_t size,
int (*compar)(const void *, const void *));
int abs(int j);
long int labs(long int j);
long long int llabs(long long int j);
div_t div(int numer, int denom);
ldiv_t ldiv(long int numer, long int denom);
lldiv_t lldiv(long long int numer,
long long int denom);
int mblen(const char *s, size_t n);
int mbtowc(wchar_t * restrict pwc,
const char * restrict s, size_t n);
int wctomb(char *s, wchar_t wchar);
size_t mbstowcs(wchar_t * restrict pwcs,
const char * restrict s, size_t n);
size_t wcstombs(char * restrict s,
const wchar_t * restrict pwcs, size_t n);
```
430 Library summary §B.19


©ISO/IEC ISO/IEC 9899:1999 (E)

#### B.20 String handling<string.h>

```
size_t
NULL
void *memcpy(void * restrict s1,
const void * restrict s2, size_t n);
void *memmove(void *s1, const void *s2, size_t n);
char *strcpy(char * restrict s1,
const char * restrict s2);
char *strncpy(char * restrict s1,
const char * restrict s2, size_t n);
char *strcat(char * restrict s1,
const char * restrict s2);
char *strncat(char * restrict s1,
const char * restrict s2, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);
int strcmp(const char *s1, const char *s2);
int strcoll(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
size_t strxfrm(char * restrict s1,
const char * restrict s2, size_t n);
void *memchr(const void *s, int c, size_t n);
char *strchr(const char *s, int c);
size_t strcspn(const char *s1, const char *s2);
char *strpbrk(const char *s1, const char *s2);
char *strrchr(const char *s, int c);
size_t strspn(const char *s1, const char *s2);
char *strstr(const char *s1, const char *s2);
char *strtok(char * restrict s1,
const char * restrict s2);
void *memset(void *s, int c, size_t n);
char *strerror(int errnum);
size_t strlen(const char *s);
```
§B.20 Library summary 431


ISO/IEC 9899:1999 (E) ©ISO/IEC

#### B.21 Type-generic math<tgmath.h>

```
acos
asin
atan
acosh
asinh
atanh
cos
sin
tan
cosh
sinh
tanh
exp
log
pow
```
```
sqrt
fabs
atan2
cbrt
ceil
copysign
erf
erfc
exp2
expm1
fdim
floor
fma
fmax
fmin
```
```
fmod
frexp
hypot
ilogb
ldexp
lgamma
llrint
llround
log10
log1p
log2
logb
lrint
lround
nearbyint
```
```
nextafter
nexttoward
remainder
remquo
rint
round
scalbn
scalbln
tgamma
trunc
carg
cimag
conj
cproj
creal
```
#### B.22 Date and time<time.h>

```
NULL
CLOCKS_PER_SEC
```
```
size_t
clock_t
```
```
time_t
struct tm
```
```
clock_t clock(void);
double difftime(time_t time1, time_t time0);
time_t mktime(struct tm *timeptr);
time_t time(time_t *timer);
char *asctime(const struct tm *timeptr);
char *ctime(const time_t *timer);
struct tm *gmtime(const time_t *timer);
struct tm *localtime(const time_t *timer);
size_t strftime(char * restrict s,
size_t maxsize,
const char * restrict format,
const struct tm * restrict timeptr);
```
432 Library summary §B.22


©ISO/IEC ISO/IEC 9899:1999 (E)

#### B.23 Extended multibyte/wide character utilities<wchar.h>

```
wchar_t
size_t
mbstate_t
```
```
wint_t
struct tm
NULL
```
```
WCHAR_MAX
WCHAR_MIN
WEOF
```
```
int fwprintf(FILE * restrict stream,
const wchar_t * restrict format, ...);
int fwscanf(FILE * restrict stream,
const wchar_t * restrict format, ...);
int swprintf(wchar_t * restrict s, size_t n,
const wchar_t * restrict format, ...);
int swscanf(const wchar_t * restrict s,
const wchar_t * restrict format, ...);
int vfwprintf(FILE * restrict stream,
const wchar_t * restrict format, va_list arg);
int vfwscanf(FILE * restrict stream,
const wchar_t * restrict format, va_list arg);
int vswprintf(wchar_t * restrict s, size_t n,
const wchar_t * restrict format, va_list arg);
int vswscanf(const wchar_t * restrict s,
const wchar_t * restrict format, va_list arg);
int vwprintf(const wchar_t * restrict format,
va_list arg);
int vwscanf(const wchar_t * restrict format,
va_list arg);
int wprintf(const wchar_t * restrict format, ...);
int wscanf(const wchar_t * restrict format, ...);
wint_t fgetwc(FILE *stream);
wchar_t *fgetws(wchar_t * restrict s, int n,
FILE * restrict stream);
wint_t fputwc(wchar_t c, FILE *stream);
int fputws(const wchar_t * restrict s,
FILE * restrict stream);
int fwide(FILE *stream, int mode);
wint_t getwc(FILE *stream);
wint_t getwchar(void);
wint_t putwc(wchar_t c, FILE *stream);
wint_t putwchar(wchar_t c);
wint_t ungetwc(wint_t c, FILE *stream);
```
§B.23 Library summary 433


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
double wcstod(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
float wcstof(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
long double wcstold(const wchar_t * restrict nptr,
wchar_t ** restrict endptr);
long int wcstol(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
long long int wcstoll(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
unsigned long int wcstoul(const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
unsigned long long int wcstoull(
const wchar_t * restrict nptr,
wchar_t ** restrict endptr, int base);
wchar_t *wcscpy(wchar_t * restrict s1,
const wchar_t * restrict s2);
wchar_t *wcsncpy(wchar_t * restrict s1,
const wchar_t * restrict s2, size_t n);
wchar_t *wcscat(wchar_t * restrict s1,
const wchar_t * restrict s2);
wchar_t *wcsncat(wchar_t * restrict s1,
const wchar_t * restrict s2, size_t n);
int wcscmp(const wchar_t *s1, const wchar_t *s2);
int wcscoll(const wchar_t *s1, const wchar_t *s2);
int wcsncmp(const wchar_t *s1, const wchar_t *s2,
size_t n);
size_t wcsxfrm(wchar_t * restrict s1,
const wchar_t * restrict s2, size_t n);
wchar_t *wcschr(const wchar_t *s, wchar_t c);
size_t wcscspn(const wchar_t *s1, const wchar_t *s2);
size_t wcslen(const wchar_t *s);
wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
size_t wcsspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcstok(wchar_t * restrict s1,
const wchar_t * restrict s2,
wchar_t ** restrict ptr);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
```
434 Library summary §B.23


©ISO/IEC ISO/IEC 9899:1999 (E)

```
int wmemcmp(wchar_t * restrict s1,
const wchar_t * restrict s2, size_t n);
wchar_t *wmemcpy(wchar_t * restrict s1,
const wchar_t * restrict s2, size_t n);
wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2,
size_t n);
wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n);
size_t wcsftime(wchar_t * restrict s, size_t maxsize,
const wchar_t * restrict format,
const struct tm * restrict timeptr);
wint_t btowc(int c);
int wctob(wint_t c);
int mbsinit(const mbstate_t *ps);
size_t mbrlen(const char * restrict s, size_t n,
mbstate_t * restrict ps);
size_t mbrtowc(wchar_t * restrict pwc,
const char * restrict s, size_t n,
mbstate_t * restrict ps);
size_t wcrtomb(char * restrict s, wchar_t wc,
mbstate_t * restrict ps);
size_t mbsrtowcs(wchar_t * restrict dst,
const char ** restrict src, size_t len,
mbstate_t * restrict ps);
size_t wcsrtombs(char * restrict dst,
const wchar_t ** restrict src, size_t len,
mbstate_t * restrict ps);
```
#### B.24 Wide character classification and mapping utilities<wctype.h>

```
wint_t wctrans_t wctype_t WEOF
int iswalnum(wint_t wc);
int iswalpha(wint_t wc);
int iswblank(wint_t wc);
int iswcntrl(wint_t wc);
int iswdigit(wint_t wc);
int iswgraph(wint_t wc);
int iswlower(wint_t wc);
int iswprint(wint_t wc);
int iswpunct(wint_t wc);
int iswspace(wint_t wc);
int iswupper(wint_t wc);
int iswxdigit(wint_t wc);
```
§B.24 Library summary 435


ISO/IEC 9899:1999 (E) ©ISO/IEC

```
int iswctype(wint_t wc, wctype_t desc);
wctype_t wctype(const char *property);
wint_t towlower(wint_t wc);
wint_t towupper(wint_t wc);
wint_t towctrans(wint_t wc, wctrans_t desc);
wctrans_t wctrans(const char *property);
```
436 Library summary §B.24


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## Annex C (informative) Sequence points

1 The following are the sequence points described in 5.1.2.3:

```
— The call to a function, after the arguments have been evaluated (6.5.2.2).
— The end of the first operand of the following operators: logical AND&&(6.5.13);
logicalOR||(6.5.14); conditional?(6.5.15); comma,(6.5.17).
— The end of a full declarator: declarators (6.7.5);
— The end of a full expression: an initializer (6.7.8); the expression in an expression
statement (6.8.3); the controlling expression of a selection statement (iforswitch)
(6.8.4); the controlling expression of awhileordostatement (6.8.5); each of the
expressions of a forstatement (6.8.5.3); the expression in a returnstatement
(6.8.6.4).
— Immediately before a library function returns (7.1.4).
— After the actions associated with each formatted input/output function conversion
specifier (7.19.6, 7.24.2).
— Immediately before and immediately after each call to a comparison function, and
also between any call to a comparison function and any movement of the objects
passed as arguments to that call (7.20.5).
```
```
§C Sequence points 437
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## Annex D (normative) Universal character names for identifiers

1 This clause lists the hexadecimal code values that are valid in universal character names
in identifiers.

2 This table is reproduced unchanged from ISO/IEC TR 10176:1998, produced by ISO/IEC
JTC 1/SC 22/WG 20, except for the omission of ranges that are part of the basic character
sets.
Latin: 00AA, 00BA, 00C0−00D6, 00D8−00F6, 00F8−01F5, 01FA−0217,
0250−02A8, 1E00−1E9B, 1EA0−1EF9, 207F
Greek: 0386, 0388−038A, 038C, 038E−03A1, 03A3−03CE, 03D0−03D6,
03DA, 03DC, 03DE, 03E0, 03E2−03F3, 1F00−1F15, 1F18−1F1D,
1F20−1F45, 1F48−1F4D, 1F50−1F57, 1F59, 1F5B, 1F5D,
1F5F−1F7D, 1F80−1FB4, 1FB6−1FBC, 1FC2−1FC4, 1FC6−1FCC,
1FD0−1FD3, 1FD6−1FDB, 1FE0−1FEC, 1FF2−1FF4, 1FF6−1FFC
Cyrillic: 0401−040C, 040E−044F, 0451−045C, 045E−0481, 0490−04C4,
04C7−04C8, 04CB−04CC, 04D0−04EB, 04EE−04F5, 04F8−04F9
Armenian: 0531−0556, 0561−0587
Hebrew: 05B0−05B9, 05BB−05BD, 05BF, 05C1−05C2, 05D0−05EA,
05F0−05F2
Arabic: 0621−063A, 0640−0652, 0670−06B7, 06BA−06BE, 06C0−06CE,
06D0−06DC, 06E5−06E8, 06EA−06ED
Devanagari: 0901−0903, 0905−0939, 093E−094D, 0950−0952, 0958−0963
Bengali: 0981−0983, 0985−098C, 098F−0990, 0993−09A8, 09AA−09B0,
09B2, 09B6−09B9, 09BE−09C4, 09C7−09C8, 09CB−09CD,
09DC−09DD, 09DF−09E3, 09F0−09F1
Gurmukhi: 0A02, 0A05−0A0A, 0A0F−0A10, 0A13−0A28, 0A2A−0A30,
0A32−0A33, 0A35−0A36, 0A38−0A39, 0A3E−0A42, 0A47−0A48,
0A4B−0A4D, 0A59−0A5C, 0A5E, 0A74
Gujarati: 0A81−0A83, 0A85−0A8B, 0A8D, 0A8F−0A91, 0A93−0AA8,
0AAA−0AB0, 0AB2−0AB3, 0AB5−0AB9, 0ABD−0AC5,
0AC7−0AC9, 0ACB−0ACD, 0AD0, 0AE0

```
438 Universal character names for identifiers §D
```

©ISO/IEC ISO/IEC 9899:1999 (E)

Oriya: 0B01−0B03, 0B05−0B0C, 0B0F−0B10, 0B13−0B28, 0B2A−0B30,
0B32−0B33, 0B36−0B39, 0B3E−0B43, 0B47−0B48, 0B4B−0B4D,
0B5C−0B5D, 0B5F−0B61

Tamil: 0B82−0B83, 0B85−0B8A, 0B8E−0B90, 0B92−0B95, 0B99−0B9A,
0B9C, 0B9E−0B9F, 0BA3−0BA4, 0BA8−0BAA, 0BAE−0BB5,
0BB7−0BB9, 0BBE−0BC2, 0BC6−0BC8, 0BCA−0BCD

Telugu: 0C01−0C03, 0C05−0C0C, 0C0E−0C10, 0C12−0C28, 0C2A−0C33,
0C35−0C39, 0C3E−0C44, 0C46−0C48, 0C4A−0C4D, 0C60−0C61

Kannada: 0C82−0C83, 0C85−0C8C, 0C8E−0C90, 0C92−0CA8, 0CAA−0CB3,
0CB5−0CB9, 0CBE−0CC4, 0CC6−0CC8, 0CCA−0CCD, 0CDE,
0CE0−0CE1

Malayalam: 0D02−0D03, 0D05−0D0C, 0D0E−0D10, 0D12−0D28, 0D2A−0D39,
0D3E−0D43, 0D46−0D48, 0D4A−0D4D, 0D60−0D61

Thai: 0E01−0E3A, 0E40−0E5B

Lao: 0E81−0E82, 0E84, 0E87−0E88, 0E8A, 0E8D, 0E94−0E97,
0E99−0E9F, 0EA1−0EA3, 0EA5, 0EA7, 0EAA−0EAB,
0EAD−0EAE, 0EB0−0EB9, 0EBB−0EBD, 0EC0−0EC4, 0EC6,
0EC8−0ECD, 0EDC−0EDD

Tibetan: 0F00, 0F18−0F19, 0F35, 0F37, 0F39, 0F3E−0F47, 0F49−0F69,
0F71−0F84, 0F86−0F8B, 0F90−0F95, 0F97, 0F99−0FAD,
0FB1−0FB7, 0FB9

Georgian: 10A0−10C5, 10D0−10F6

Hiragana: 3041−3093, 309B−309C

Katakana: 30A1−30F6, 30FB−30FC

Bopomofo: 3105−312C

CJK Unified Ideographs: 4E00−9FA5

Hangul: AC00−D7A3

Digits: 0660−0669, 06F0−06F9, 0966−096F, 09E6−09EF, 0A66−0A6F,
0AE6−0AEF, 0B66−0B6F, 0BE7−0BEF, 0C66−0C6F, 0CE6−0CEF,
0D66−0D6F, 0E50−0E59, 0ED0−0ED9, 0F20−0F33

Special characters: 00B5, 00B7, 02B0−02B8, 02BB, 02BD−02C1, 02D0−02D1,
02E0−02E4, 037A, 0559, 093D, 0B3D, 1FBE, 203F−2040, 2102,
2107, 210A−2113, 2115, 2118−211D, 2124, 2126, 2128, 212A−2131,
2133−2138, 2160−2182, 3005−3007, 3021−3029

§D Universal character names for identifiers 439


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## Annex E (informative) Implementation limits

1 The contents of the header<limits.h>are given below, in alphabetical order. The
minimum magnitudes shown shall be replaced by implementation-defined magnitudes
with the same sign. The values shall all be constant expressions suitable for use in#if
preprocessing directives. The components are described further in 5.2.4.2.1.
#define CHAR_BIT 8
#define CHAR_MAX UCHAR_MAX or SCHAR_MAX
#define CHAR_MIN 0 or SCHAR_MIN
#define INT_MAX +32767
#define INT_MIN -32767
#define LONG_MAX +2147483647
#define LONG_MIN -2147483647
#define LLONG_MAX +9223372036854775807
#define LLONG_MIN -9223372036854775807
#define MB_LEN_MAX 1
#define SCHAR_MAX +127
#define SCHAR_MIN -127
#define SHRT_MAX +32767
#define SHRT_MIN -32767
#define UCHAR_MAX 255
#define USHRT_MAX 65535
#define UINT_MAX 65535
#define ULONG_MAX 4294967295
#define ULLONG_MAX 18446744073709551615

2 The contents of the header<float.h>are given below. All integer values, except
FLT_ROUNDS, shall be constant expressions suitable for use in #if preprocessing
directives; all floating values shall be constant expressions. The components are
described further in 5.2.4.2.2.

3 The values given in the following list shall be replaced by implementation-defined
expressions:
#define FLT_EVAL_METHOD
#define FLT_ROUNDS

4 The values given in the following list shall be replaced by implementation-defined
constant expressions that are greater or equal in magnitude (absolute value) to those
shown, with the same sign:
440 Implementation limits §E


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
#define DBL_DIG 10
#define DBL_MANT_DIG
#define DBL_MAX_10_EXP +37
#define DBL_MAX_EXP
#define DBL_MIN_10_EXP -37
#define DBL_MIN_EXP
#define DECIMAL_DIG 10
#define FLT_DIG 6
#define FLT_MANT_DIG
#define FLT_MAX_10_EXP +37
#define FLT_MAX_EXP
#define FLT_MIN_10_EXP -37
#define FLT_MIN_EXP
#define FLT_RADIX 2
#define LDBL_DIG 10
#define LDBL_MANT_DIG
#define LDBL_MAX_10_EXP +37
#define LDBL_MAX_EXP
#define LDBL_MIN_10_EXP -37
#define LDBL_MIN_EXP
```
5 The values given in the following list shall be replaced by implementation-defined
constant expressions with values that are greater than or equal to those shown:
#define DBL_MAX 1E+37
#define FLT_MAX 1E+37
#define LDBL_MAX 1E+37

6 The values given in the following list shall be replaced by implementation-defined
constant expressions with (positive) values that are less than or equal to those shown:
#define DBL_EPSILON 1E-9
#define DBL_MIN 1E-37
#define FLT_EPSILON 1E-5
#define FLT_MIN 1E-37
#define LDBL_EPSILON 1E-9
#define LDBL_MIN 1E-37

```
§E Implementation limits 441
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
## Annex F (normative) IEC 60559 floating-point arithmetic

#### F.1 Introduction

1 This annex specifies C language support for the IEC 60559 floating-point standard. The
IEC 60559 floating-point standard is specifically Binary floating-point arithmetic for
microprocessor systems, second edition (IEC 60559:1989), previously designated
IEC 559:1989 and as IEEE Standard for Binary Floating-Point Arithmetic
(ANSI/IEEE 754−1985). IEEE Standard for Radix-Independent Floating-Point
Arithmetic (ANSI/IEEE 854−1987) generalizes the binary standard to remove
dependencies on radix and word length. IEC 60559generally refers to the floating-point
standard, as in IEC 60559 operation, IEC 60559 format, etc. An implementation that
defines__STDC_IEC_559_ _shall conform to the specifications in this annex. Where
a binding between the C language and IEC 60559 is indicated, the IEC 60559-specified
behavior is adopted by reference, unless stated otherwise.

#### F.2 Types

1 The C floating types match the IEC 60559 formats as follows:

```
— Thefloattype matches the IEC 60559 single format.
— Thedoubletype matches the IEC 60559 double format.
— The long double type matches an IEC 60559 extended format,298) else a
non-IEC 60559 extended format, else the IEC 60559doubleformat.
Any non-IEC 60559 extended format used for thelong doubletype shall have more
precision than IEC 60559 double and at least the range of IEC 60559 double.299)
Recommended practice
```
2 Thelong doubletype should match an IEC 60559 extended format.

```
298) ‘‘Extended’’ is IEC 60559’s double-extended data format. Extended refers to both the common 80-bit
and quadruple 128-bit IEC 60559 formats.
299) A non-IEC 60559long doubletype is required to provide infinity and NaNs, as its values include
alldoublevalues.
```
```
442 IEC 60559 floating-point arithmetic §F.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### F.2.1 Infinities, signed zeros, and NaNs

1 This specification does not define the behavior of signaling NaNs.300) It generally uses
the termNaNto denote quiet NaNs. TheNANandINFINITYmacros and thenan
functions in<math.h>provide designations for IEC 60559 NaNs and infinities.

#### F.3 Operators and functions

1 C operators and functions provide IEC 60559 required and recommended facilities as
listed below.
— The +,−, *, and/ operators provide the IEC 60559 add, subtract, multiply, and
divide operations.
— Thesqrtfunctions in<math.h>provide the IEC 60559 square root operation.
— The remainder functions in <math.h> provide the IEC 60559 remainder
operation. The remquo functions in<math.h>provide the same operation but
with additional information.
— Therintfunctions in<math.h>provide the IEC 60559 operation that rounds a
floating-point number to an integer value (in the same precision). Thenearbyint
functions in <math.h> provide the nearbyinteger function recommended in the
Appendix to ANSI/IEEE 854.
— The conversions for floating types provide the IEC 60559 conversions between
floating-point precisions.
— The conversions from integer to floating types provide the IEC 60559 conversions
from integer to floating point.
— The conversions from floating to integer types provide IEC 60559-like conversions
but always round toward zero.
— The lrint and llrint functions in <math.h> provide the IEC 60559
conversions, which honor the directed rounding mode, from floating point to the
long int and long long int integer formats. Thelrint and llrint
functions can be used to implement IEC 60559 conversions from floating to other
integer formats.
— The translation time conversion of floating constants and thestrtod,strtof,
strtold, fprintf, fscanf, and related library functions in <stdlib.h>,
<stdio.h>, and<wchar.h>provide IEC 60559 binary-decimal conversions. The
strtoldfunction in<stdlib.h>provides the conv function recommended in the
Appendix to ANSI/IEEE 854.

```
300) Since NaNs created by IEC 60559 operations are always quiet, quiet NaNs (along with infinities) are
sufficient for closure of the arithmetic.
```
```
§F.3 IEC 60559 floating-point arithmetic 443
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— The relational and equality operators provide IEC 60559 comparisons. IEC 60559
identifies a need for additional comparison predicates to facilitate writing code that
accounts for NaNs. The comparison macros (isgreater, isgreaterequal,
isless,islessequal,islessgreater, andisunordered)in<math.h>
supplement the language operators to address this need. Theislessgreaterand
isunorderedmacros provide respectively a quiet version of the <> predicate and
the unordered predicate recommended in the Appendix to IEC 60559.
```
— The feclearexcept, feraiseexcept, and fetestexcept functions in
<fenv.h> provide the facility to test and alter the IEC 60559 floating-point
exception status flags. The fegetexceptflag and fesetexceptflag
functions in<fenv.h>provide the facility to save and restore all five status flags at
one time. These functions are used in conjunction with the typefexcept_tand the
floating-point exception macros (FE_INEXACT, FE_DIVBYZERO,
FE_UNDERFLOW,FE_OVERFLOW,FE_INVALID) also in<fenv.h>.

— Thefegetroundandfesetroundfunctions in<fenv.h>provide the facility
to select among the IEC 60559 directed rounding modes represented by the rounding
direction macros in<fenv.h>(FE_TONEAREST,FE_UPWARD,FE_DOWNWARD,
FE_TOWARDZERO) and the values 0 , 1 , 2 , and 3 of FLT_ROUNDS are the
IEC 60559 directed rounding modes.

— Thefegetenv,feholdexcept,fesetenv, andfeupdateenvfunctions in
<fenv.h>provide a facility to manage the floating-point environment, comprising
the IEC 60559 status flags and control modes.

— The copysign functions in <math.h> provide the copysign function
recommended in the Appendix to IEC 60559.

— The unary minus (−) operator provides the minus (−) operation recommended in the
Appendix to IEC 60559.

— The scalbn and scalbln functions in<math.h>provide the scalb function
recommended in the Appendix to IEC 60559.

— Thelogbfunctions in<math.h>provide the logb function recommended in the
Appendix to IEC 60559, but following the newer specifications in ANSI/IEEE 854.

— Thenextafterandnexttowardfunctions in<math.h>provide the nextafter
function recommended in the Appendix to IEC 60559 (but with a minor change to
better handle signed zeros).

— Theisfinitemacro in<math.h>provides the finite function recommended in
the Appendix to IEC 60559.

444 IEC 60559 floating-point arithmetic §F.3


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— Theisnanmacro in<math.h>provides the isnan function recommended in the
Appendix to IEC 60559.
— The signbit macro and the fpclassify macro in <math.h>, used in
conjunction with the number classification macros (FP_NAN, FP_INFINITE,
FP_NORMAL, FP_SUBNORMAL, FP_ZERO), provide the facility of the class
function recommended in the Appendix to IEC 60559 (except that the classification
macros defined in 7.12.3 do not distinguish signaling from quiet NaNs).
```
##### F.4 Floating to integer conversion

1 If the floating value is infinite or NaN or if the integral part of the floating value exceeds
the range of the integer type, then the ‘‘invalid’’ floating-point exception is raised and the
resulting value is unspecified. Whether conversion of non-integer floating values whose
integral part is within the range of the integer type raises the ‘‘inexact’’ floating-point
exception is unspecified.301)

###### F.5 Binary-decimal conversion

1 Conversion from the widest supported IEC 60559 format to decimal with
DECIMAL_DIGdigits and back is the identity function.302)

2 Conversions involving IEC 60559 formats follow all pertinent recommended practice. In
particular, conversion between any supported IEC 60559 format and decimal with
DECIMAL_DIG or fewer significant digits is correctly rounded, which assures that
conversion from the widest supported IEC 60559 format to decimal withDECIMAL_DIG
digits and back is the identity function.

3 Functions such asstrtodthat convert character sequences to floating types honor the
rounding direction. Hence, if the rounding direction might be upward or downward, the
implementation cannot convert a minus-signed sequence by negating the converted
unsigned sequence.

```
301) ANSI/IEEE 854, but not IEC 60559 (ANSI/IEEE 754), directly specifies that floating-to-integer
conversions raise the ‘‘inexact’’ floating-point exception for non-integer in-range values. In those
cases where it matters, library functions can be used to effect such conversions with or without raising
the ‘‘inexact’’ floating-point exception. See rint, lrint, llrint, and nearbyint in
<math.h>.
302) If the minimum-width IEC 60559 extended format (64 bits of precision) is supported,
DECIMAL_DIGshall be at least 21. If IEC 60559 double (53 bits of precision) is the widest
IEC 60559 format supported, thenDECIMAL_DIGshall be at least 17. (By contrast,LDBL_DIGand
DBL_DIGare 18 and 15, respectively, for these formats.)
```
```
§F.5 IEC 60559 floating-point arithmetic 445
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
###### F.6 Contracted expressions

1 A contracted expression treats infinities, NaNs, signed zeros, subnormals, and the
rounding directions in a manner consistent with the basic arithmetic operations covered
by IEC 60559.
Recommended practice

2 A contracted expression should raise floating-point exceptions in a manner generally
consistent with the basic arithmetic operations. A contracted expression should deliver
the same value as its uncontracted counterpart, else should be correctly rounded (once).

###### F.7 Floating-point environment

1 The floating-point environment defined in<fenv.h>includes the IEC 60559 floating-
point exception status flags and directed-rounding control modes. It includes also
IEC 60559 dynamic rounding precision and trap enablement modes, if the
implementation supports them.303)

##### F.7.1 Environment management

1 IEC 60559 requires that floating-point operations implicitly raise floating-point exception
status flags, and that rounding control modes can be set explicitly to affect result values of
floating-point operations. When the state for the FENV_ACCESSpragma (defined in
<fenv.h>) is ‘‘on’’, these changes to the floating-point state are treated as side effects
which respect sequence points.304)

##### F.7.2 Translation

1 During translation the IEC 60559 default modes are in effect:

```
— The rounding direction mode is rounding to nearest.
— The rounding precision mode (if supported) is set so that results are not shortened.
— Trapping or stopping (if supported) is disabled on all floating-point exceptions.
Recommended practice
```
2 The implementation should produce a diagnostic message for each translation-time

```
303) This specification does not require dynamic rounding precision nor trap enablement modes.
304) If the state for theFENV_ACCESSpragma is ‘‘off’’, the implementation is free to assume the floating-
point control modes will be the default ones and the floating-point status flags will not be tested,
which allows certain optimizations (see F.8).
```
```
446 IEC 60559 floating-point arithmetic §F.7.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
floating-point exception, other than ‘‘inexact’’;305) the implementation should then
proceed with the translation of the program.
```
##### F.7.3 Execution

1 At program startup the floating-point environment is initialized as prescribed by
IEC 60559:
— All floating-point exception status flags are cleared.
— The rounding direction mode is rounding to nearest.
— The dynamic rounding precision mode (if supported) is set so that results are not
shortened.
— Trapping or stopping (if supported) is disabled on all floating-point exceptions.

##### F.7.4 Constant expressions

1 An arithmetic constant expression of floating type, other than one in an initializer for an
object that has static storage duration, is evaluated (as if) during execution; thus, it is
affected by any operative floating-point control modes and raises floating-point
exceptions as required by IEC 60559 (provided the state for theFENV_ACCESSpragma
is ‘‘on’’).306)

2 EXAMPLE
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
void f(void)
{
float w[] = { 0.0/0.0 }; // raises an exception
static float x = 0.0/0.0; // does not raise an exception
float y = 0.0/0.0; // raises an exception
double z = 0.0/0.0; // raises an exception
/* ... */
}

3 For the static initialization, the division is done at translation time, raising no (execution-time) floating-
point exceptions. On the other hand, for the three automatic initializations the invalid division occurs at

```
305) As floating constants are converted to appropriate internal representations at translation time, their
conversion is subject to default rounding modes and raises no execution-time floating-point exceptions
(even where the state of theFENV_ACCESSpragma is ‘‘on’’). Library functions, for example
strtod, provide execution-time conversion of numeric strings.
306) Where the state for theFENV_ACCESSpragma is ‘‘on’’, results of inexact expressions like1.0/3.0
are affected by rounding modes set at execution time, and expressions such as0.0/0.0and
1.0/0.0generate execution-time floating-point exceptions. The programmer can achieve the
efficiency of translation-time evaluation through static initialization, such as
const static double one_third = 1.0/3.0;
```
```
§F.7.4 IEC 60559 floating-point arithmetic 447
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
execution time.
```
##### F.7.5 Initialization

1 All computation for automatic initialization is done (as if) at execution time; thus, it is
affected by any operative modes and raises floating-point exceptions as required by
IEC 60559 (provided the state for theFENV_ACCESSpragma is ‘‘on’’). All computation
for initialization of objects that have static storage duration is done (as if) at translation
time.

2 EXAMPLE
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
void f(void)
{
float u[] = { 1.1e75 }; // raises exceptions
static float v = 1.1e75; // does not raise exceptions
float w = 1.1e75; // raises exceptions
double x = 1.1e75; // may raise exceptions
float y = 1.1e75f; // may raise exceptions
long double z = 1.1e75; // does not raise exceptions
/* ... */
}

3 The static initialization ofvraises no (execution-time) floating-point exceptions because its computation is
done at translation time. The automatic initialization ofuandwrequire an execution-time conversion to
floatof the wider value1.1e75, which raises floating-point exceptions. The automatic initializations
of x and yentail execution-time conversion; however, in some expression evaluation methods, the
conversions is not to a narrower format, in which case no floating-point exception is raised.307)The
automatic initialization ofzentails execution-time conversion, but not to a narrower format, so no floating-
point exception is raised. Note that the conversions of the floating constants1.1e75and1.1e75fto
their internal representations occur at translation time in all cases.

```
307) Use offloat_tanddouble_tvariables increases the likelihood of translation-time computation.
For example, the automatic initialization
double_t x = 1.1e75;
could be done at translation time, regardless of the expression evaluation method.
```
```
448 IEC 60559 floating-point arithmetic §F.7.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### F.7.6 Changing the environment

1 Operations defined in 6.5 and functions and macros defined for the standard libraries
change floating-point status flags and control modes just as indicated by their
specifications (including conformance to IEC 60559). They do not change flags or modes
(so as to be detectable by the user) in any other cases.

2 If the argument to theferaiseexceptfunction in<fenv.h>represents IEC 60559
valid coincident floating-point exceptions for atomic operations (namely ‘‘overflow’’ and
‘‘inexact’’, or ‘‘underflow’’ and ‘‘inexact’’), then ‘‘overflow’’ or ‘‘underflow’’ is raised
before ‘‘inexact’’.

###### F.8 Optimization

1 This section identifies code transformations that might subvert IEC 60559-specified
behavior, and others that do not.

##### F.8.1 Global transformations

1 Floating-point arithmetic operations and external function calls may entail side effects
which optimization shall honor, at least where the state of theFENV_ACCESSpragma is
‘‘on’’. The flags and modes in the floating-point environment may be regarded as global
variables; floating-point operations (+,*, etc.) implicitly read the modes and write the
flags.

2 Concern about side effects may inhibit code motion and removal of seemingly useless
code. For example, in
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
void f(double x)
{
/* ... */
for (i = 0; i < n; i++) x + 1;
/* ... */
}
x+1might raise floating-point exceptions, so cannot be removed. And since the loop
body might not execute (maybe 0≥n),x+1cannot be moved out of the loop. (Of
course these optimizations are valid if the implementation can rule out the nettlesome
cases.)

3 This specification does not require support for trap handlers that maintain information
about the order or count of floating-point exceptions. Therefore, between function calls,
floating-point exceptions need not be precise: the actual order and number of occurrences
of floating-point exceptions (> 1) may vary from what the source code expresses. Thus,
the preceding loop could be treated as

```
§F.8.1 IEC 60559 floating-point arithmetic 449
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
if (0 < n) x + 1;
```
##### F.8.2 Expression transformations

1 x/2↔x * 0.5 Although similar transformations involving inexact
constants generally do not yield numerically equivalent
expressions, if the constants are exact then such
transformations can be made on IEC 60559 machines
and others that round perfectly.
1*xandx/1→x The expressions1*x,x/1, andxare equivalent
(on IEC 60559 machines, among others).308)
x/x→1.0 The expressionsx/xand1.0are not equivalent ifx
can be zero, infinite, or NaN.
x−y↔x + (−y) The expressionsx−y,x + (−y), and(−y) + x
are equivalent (on IEC 60559 machines, among others).
x−y↔−(y − x) The expressions x−yand −(y − x) are not
equivalent because 1 − 1 is +0 but −(1 − 1) is −0 (in the
default rounding direction).309)
x−x→0.0 The expressionsx−xand0.0are not equivalent if
xis a NaN or infinite.
0*x→0.0 The expressions0*xand0.0are not equivalent if
xis a NaN, infinite, or −0.
x+0→x The expressionsx+0andxare not equivalent ifxis
−0, because (−0) + (+0) yields +0 (in the default
rounding direction), not −0.
x−0→x (+0) − (+0) yields −0 when rounding is downward

### (toward−∞), but +0 otherwise, and (−0) − (+0) always

```
yields −0; so, if the state of theFENV_ACCESSpragma
is ‘‘off’’, promising default rounding, then the
implementation can replacex− 0 byx,evenifx
```
```
308) Strict support for signaling NaNs — not required by this specification — would invalidate these and
other transformations that remove arithmetic operators.
309) IEC 60559 prescribes a signed zero to preserve mathematical identities across certain discontinuities.
Examples include:
1/(1/±∞)is±∞
and
conj(csqrt(z)) is csqrt(conj(z)),
for complexz.
```
```
450 IEC 60559 floating-point arithmetic §F.8.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
might be zero.
−x↔0−x The expressions−xand0−xare not equivalent ifx
is +0, because −(+0) yields −0, but 0 − (+0) yields +0
(unless rounding is downward).
```
##### F.8.3 Relational operators

1 x!=x→false The statementx!=xis true ifxis a NaN.

```
x==x→true The statementx==xis false ifxis a NaN.
x<y→isless(x,y) (and similarly for <=, >, >=) Though numerically
equal, these expressions are not equivalent because of
side effects whenxoryis a NaN and the state of the
FENV_ACCESSpragma is ‘‘on’’. This transformation,
which would be desirable if extra code were required to
cause the ‘‘invalid’’ floating-point exception for
unordered cases, could be performed provided the state
of theFENV_ACCESSpragma is ‘‘off’’.
The sense of relational operators shall be maintained. This includes handling unordered
cases as expressed by the source code.
```
2 EXAMPLE
// callsgand raises ‘‘invalid’’ ifaandbare unordered
if (a < b)
f();
else
g();
is not equivalent to
// callsfand raises ‘‘invalid’’ ifaandbare unordered
if (a >= b)
g();
else
f();
nor to
// calls f without raising ‘‘invalid’’ if a and b are unordered
if (isgreaterequal(a,b))
g();
else
f();
nor, unless the state of theFENV_ACCESSpragma is ‘‘off’’, to

```
§F.8.3 IEC 60559 floating-point arithmetic 451
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
// callsgwithout raising ‘‘invalid’’ ifaandbare unordered
if (isless(a,b))
f();
else
g();
but is equivalent to
if (!(a < b))
g();
else
f();
```
##### F.8.4 Constant arithmetic

1 The implementation shall honor floating-point exceptions raised by execution-time
constant arithmetic wherever the state of theFENV_ACCESSpragma is ‘‘on’’. (See F.7.4
and F.7.5.) An operation on constants that raises no floating-point exception can be
folded during translation, except, if the state of theFENV_ACCESSpragma is ‘‘on’’, a
further check is required to assure that changing the rounding direction to downward does
not alter the sign of the result,310)and implementations that support dynamic rounding
precision modes shall assure further that the result of the operation raises no floating-
point exception when converted to the semantic type of the operation.

###### F.9 Mathematics<math.h>

1 This subclause contains specifications of<math.h>facilities that are particularly suited
for IEC 60559 implementations.

2 The Standard C macro HUGE_VAL and its float and long double analogs,
HUGE_VALF and HUGE_VALL, expand to expressions whose values are positive
infinities.

3 Special cases for functions in <math.h> are covered directly or indirectly by
IEC 60559. The functions that IEC 60559 specifies directly are identified in F.3. The
other functions in <math.h> treat infinities, NaNs, signed zeros, subnormals, and
(provided the state of theFENV_ACCESSpragma is ‘‘on’’) the floating-point status flags
in a manner consistent with the basic arithmetic operations covered by IEC 60559.

4 The expression math_errhandling & MATH_ERREXCEPT shall evaluate to a
nonzero value.

5 The ‘‘invalid’’ and ‘‘divide-by-zero’’ floating-point exceptions are raised as specified in
subsequent subclauses of this annex.

6 The ‘‘overflow’’ floating-point exception is raised whenever an infinity — or, because of
rounding direction, a maximal-magnitude finite number — is returned in lieu of a value

```
310)0 − 0 yields −0 instead of +0 just when the rounding direction is downward.
```
```
452 IEC 60559 floating-point arithmetic §F.9
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
whose magnitude is too large.
```
7 The ‘‘underflow’’ floating-point exception is raised whenever a result is tiny (essentially
subnormal or zero) and suffers loss of accuracy.311)

8 Whether or when the trigonometric, hyperbolic, base-eexponential, base-elogarithmic,
error, and log gamma functions raise the ‘‘inexact’’ floating-point exception is
implementation-defined. For other functions, the ‘‘inexact’’ floating-point exception is
raised whenever the rounded result is not identical to the mathematical result.

9 Whether the ‘‘inexact’’ floating-point exception can be raised when the rounded result
actually does equal the mathematical result is implementation-defined. Whether the
‘‘underflow’’ (and ‘‘inexact’’) floating-point exception can be raised when a result is tiny
but not inexact is implementation-defined.312) Otherwise, as implied by F.7.6, the
<math.h>functions do not raise spurious floating-point exceptions (detectable by the
user).

10 Whether the functions honor the rounding direction mode is implementation-defined.

11 Functions with a NaN argument return a NaN result and raise no floating-point exception,
except where stated otherwise.

12 The specifications in the following subclauses append to the definitions in<math.h>.
For families of functions, the specifications apply to all of the functions even though only
the principal function is shown. Unless otherwise specified, where the symbol ‘‘±’’
occurs in both an argument and the result, the result has the same sign as the argument.
Recommended practice

13 If a function with one or more NaN arguments returns a NaN result, the result should be
the same as one of the NaN arguments (after possible type conversion), except perhaps
for the sign.

```
311) IEC 60559 allows different definitions of underflow. They all result in the same values, but differ on
when the floating-point exception is raised.
312) It is intended that undeserved ‘‘underflow’’ and ‘‘inexact’’ floating-point exceptions are raised only if
determining inexactness would be too costly.
```
```
§F.9 IEC 60559 floating-point arithmetic 453
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### F.9.1 Trigonometric functions

```
F.9.1.1 Theacosfunctions
```
1—acos( 1 )returns +0.

```
— acos(x) returns a NaN and raises the ‘‘invalid’’ floating-point exception for
|x|>1.
F.9.1.2 Theasinfunctions
```
1—asin(± 0 )returns±0.

```
— asin(x) returns a NaN and raises the ‘‘invalid’’ floating-point exception for
|x|>1.
F.9.1.3 Theatanfunctions
```
1—atan(± 0 )returns±0.

### — atan(±∞)returns±π/2.

```
F.9.1.4 Theatan2functions
```
1—atan2(± 0 , − 0 )returns±π.313)

```
— atan2(± 0 , + 0 )returns±0.
— atan2(± 0 , x)returns±πforx<0.
— atan2(± 0 , x)returns±0 forx>0.
— atan2(y, ± 0 )returns−π/2 fory<0.
— atan2(y, ± 0 )returnsπ/2 fory>0.
```
### — atan2(±y, −∞)returns±πfor finitey>0.

### — atan2(±y, +∞)returns±0 for finitey>0.

### — atan2(±∞, x)returns±π/2 for finitex.

### — atan2(±∞, −∞)returns± 3 π/4.

### — atan2(±∞, +∞)returns±π/4.

```
313)atan2( 0 , 0 )does not raise the ‘‘invalid’’ floating-point exception, nor doesatan2(y, 0 )raise
the ‘‘divide-by-zero’’ floating-point exception.
```
```
454 IEC 60559 floating-point arithmetic §F.9.1.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
F.9.1.5 Thecosfunctions
```
1—cos(± 0 )returns 1.

### — cos(±∞)returns a NaN and raises the ‘‘invalid’’ floating-point exception.

```
F.9.1.6 Thesinfunctions
```
1—sin(± 0 )returns±0.

### — sin(±∞)returns a NaN and raises the ‘‘invalid’’ floating-point exception.

```
F.9.1.7 Thetanfunctions
```
1—tan(± 0 )returns±0.

### — tan(±∞)returns a NaN and raises the ‘‘invalid’’ floating-point exception.

##### F.9.2 Hyperbolic functions

```
F.9.2.1 Theacoshfunctions
```
1—acosh( 1 )returns+0.

```
— acosh(x)returns a NaN and raises the ‘‘invalid’’ floating-point exception forx<1.
```
### — acosh(+∞)returns+∞.

```
F.9.2.2 Theasinhfunctions
```
1—asinh(± 0 )returns±0.

### — asinh(±∞)returns±∞.

```
F.9.2.3 Theatanhfunctions
```
1—atanh(± 0 )returns±0.

### — atanh(± 1 )returns±∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— atanh(x) returns a NaN and raises the ‘‘invalid’’ floating-point exception for
|x|>1.
F.9.2.4 Thecoshfunctions
```
1—cosh(± 0 )returns 1.

### — cosh(±∞)returns+∞.

```
§F.9.2.4 IEC 60559 floating-point arithmetic 455
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
F.9.2.5 Thesinhfunctions
```
1—sinh(± 0 )returns±0.

### — sinh(±∞)returns±∞.

```
F.9.2.6 Thetanhfunctions
```
1—tanh(± 0 )returns±0.

### — tanh(±∞)returns±1.

##### F.9.3 Exponential and logarithmic functions

```
F.9.3.1 Theexpfunctions
```
1—exp(± 0 )returns 1.

### — exp(−∞)returns+0.

### — exp(+∞)returns+∞.

```
F.9.3.2 Theexp2functions
```
1—exp2(± 0 )returns 1.

### — exp2(−∞)returns+0.

### — exp2(+∞)returns+∞.

```
F.9.3.3 Theexpm1functions
```
1—expm1(± 0 )returns±0.

### — expm1(−∞)returns−1.

### — expm1(+∞)returns+∞.

```
F.9.3.4 Thefrexpfunctions
```
1—frexp(± 0 , exp)returns±0, and stores 0 in the object pointed to byexp.

### — frexp(±∞, exp) returns ±∞, and stores an unspecified value in the object

```
pointed to byexp.
— frexp(NaN, exp)stores an unspecified value in the object pointed to byexp
(and returns a NaN).
```
2 frexpraises no floating-point exceptions.

3 On a binary system, the body of thefrexpfunction might be

```
456 IEC 60559 floating-point arithmetic §F.9.3.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
{
*exp = (value == 0)? 0 : (int)(1 + logb(value));
return scalbn(value, -(*exp));
}
F.9.3.5 Theilogbfunctions
```
1 No additional requirements.

```
F.9.3.6 Theldexpfunctions
```
1 On a binary system,ldexp(x, exp)is equivalent toscalbn(x, exp).

```
F.9.3.7 Thelogfunctions
```
### 1—log(± 0 )returns−∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— log( 1 )returns +0.
— log(x)returns a NaN and raises the ‘‘invalid’’ floating-point exception forx<0.
```
### — log(+∞)returns+∞.

```
F.9.3.8 Thelog10functions
```
### 1—log10(± 0 )returns−∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— log10( 1 )returns+0.
— log10(x)returns a NaN and raises the ‘‘invalid’’ floating-point exception forx<0.
```
### — log10(+∞)returns+∞.

```
F.9.3.9 Thelog1pfunctions
```
1—log1p(± 0 )returns±0.

### — log1p(− 1 )returns−∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— log1p(x) returns a NaN and raises the ‘‘invalid’’ floating-point exception for
x<−1.
```
### — log1p(+∞)returns+∞.

```
F.9.3.10 Thelog2functions
```
### 1—log2(± 0 )returns−∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— log2( 1 )returns+0.
— log2(x)returns a NaN and raises the ‘‘invalid’’ floating-point exception forx<0.
```
### — log2(+∞)returns+∞.

```
§F.9.3.10 IEC 60559 floating-point arithmetic 457
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
F.9.3.11 Thelogbfunctions
```
### 1—logb(± 0 )returns−∞and raises the ‘‘divide-by-zero’’ floating-point exception.

### — logb(±∞)returns+∞.

```
F.9.3.12 Themodffunctions
```
1—modf(±x, iptr)returns a result with the same sign asx.

### — modf(±∞, iptr)returns±0 and stores±∞in the object pointed to byiptr.

```
— modf(NaN, iptr)stores a NaN in the object pointed to byiptr(and returns a
NaN).
```
2 modfbehaves as though implemented by

```
#include <math.h>
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
double modf(double value, double *iptr)
{
int save_round = fegetround();
fesetround(FE_TOWARDZERO);
*iptr = nearbyint(value);
fesetround(save_round);
return copysign(
isinf(value)? 0.0 :
value - (*iptr), value);
}
F.9.3.13 Thescalbnandscalblnfunctions
```
1—scalbn(± 0 , n)returns±0.

```
— scalbn(x, 0 )returnsx.
```
### — scalbn(±∞, n)returns±∞.

##### F.9.4 Power and absolute value functions

```
F.9.4.1 Thecbrtfunctions
```
1—cbrt(± 0 )returns±0.

### — cbrt(±∞)returns±∞.

```
458 IEC 60559 floating-point arithmetic §F.9.4.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
F.9.4.2 Thefabsfunctions
```
1—fabs(± 0 )returns+0.

### — fabs(±∞)returns+∞.

```
F.9.4.3 Thehypotfunctions
```
1—hypot(x, y),hypot(y, x), andhypot(x, −y)are equivalent.

```
— hypot(x, ± 0 )is equivalent tofabs(x).
```
### — hypot(±∞, y)returns+∞,evenifyis a NaN.

```
F.9.4.4 Thepowfunctions
```
### 1—pow(± 0 , y)returns±∞and raises the ‘‘divide-by-zero’’ floating-point exception

```
foryan odd integer < 0.
```
### — pow(± 0 , y)returns+∞and raises the ‘‘divide-by-zero’’ floating-point exception

```
fory< 0 and not an odd integer.
— pow(± 0 , y)returns±0 foryan odd integer > 0.
— pow(± 0 , y)returns+0 fory> 0 and not an odd integer.
```
### — pow(− 1 , ±∞)returns 1.

```
— pow(+ 1 , y)returns 1 for anyy, even a NaN.
— pow(x, ± 0 )returns 1 for anyx, even a NaN.
— pow(x, y)returns a NaN and raises the ‘‘invalid’’ floating-point exception for
finitex< 0 and finite non-integery.
```
### — pow(x, −∞)returns+∞for |x|<1.

### — pow(x, −∞)returns+0 for |x|>1.

### — pow(x, +∞)returns+0 for |x|<1.

### — pow(x, +∞)returns+∞for |x|>1.

### — pow(−∞, y)returns−0 foryan odd integer < 0.

### — pow(−∞, y)returns+0 fory< 0 and not an odd integer.

### — pow(−∞, y)returns−∞foryan odd integer > 0.

### — pow(−∞, y)returns+∞fory> 0 and not an odd integer.

### — pow(+∞, y)returns+0 fory<0.

### — pow(+∞, y)returns+∞fory>0.

```
§F.9.4.4 IEC 60559 floating-point arithmetic 459
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
F.9.4.5 Thesqrtfunctions
```
1 sqrtis fully specified as a basic arithmetic operation in IEC 60559.

##### F.9.5 Error and gamma functions

```
F.9.5.1 Theerffunctions
```
1—erf(± 0 )returns±0.

### — erf(±∞)returns±1.

```
F.9.5.2 Theerfcfunctions
```
### 1—erfc(−∞)returns 2.

### — erfc(+∞)returns+0.

```
F.9.5.3 Thelgammafunctions
```
1—lgamma( 1 )returns +0.

```
— lgamma( 2 )returns +0.
```
### — lgamma(x)returns+∞and raises the ‘‘divide-by-zero’’ floating-point exception for

```
xa neg ative integer or zero.
```
### — lgamma(−∞)returns+∞.

### — lgamma(+∞)returns+∞.

```
F.9.5.4 Thetgammafunctions
```
### 1—tgamma(± 0 )returns±∞and raises the ‘‘divide-by-zero’’ floating-point exception.

```
— tgamma(x)returns a NaN and raises the ‘‘invalid’’ floating-point exception forxa
negative integer.
```
### — tgamma(−∞)returns a NaN and raises the ‘‘invalid’’ floating-point exception.

### — tgamma(+∞)returns+∞.

##### F.9.6 Nearest integer functions

```
F.9.6.1 Theceilfunctions
```
1—ceil(± 0 )returns±0.

### — ceil(±∞)returns±∞.

2 Thedoubleversion ofceilbehaves as though implemented by

```
460 IEC 60559 floating-point arithmetic §F.9.6.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
#include <math.h>
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
double ceil(double x)
{
double result;
int save_round = fegetround();
fesetround(FE_UPWARD);
result = rint(x); // ornearbyintinstead ofrint
fesetround(save_round);
return result;
}
F.9.6.2 Thefloorfunctions
```
1—floor(± 0 )returns±0.

### — floor(±∞)returns±∞.

2 See the sample implementation forceilin F.9.6.1.

```
F.9.6.3 Thenearbyintfunctions
```
1 Thenearbyintfunctions use IEC 60559 rounding according to the current rounding
direction. They do not raise the ‘‘inexact’’ floating-point exception if the result differs in
value from the argument.
— nearbyint(± 0 )returns±0 (for all rounding directions).

### — nearbyint(±∞)returns±∞(for all rounding directions).

```
F.9.6.4 Therintfunctions
```
1 Therintfunctions differ from thenearbyintfunctions only in that they do raise the
‘‘inexact’’ floating-point exception if the result differs in value from the argument.
F.9.6.5 Thelrintandllrintfunctions

1 Thelrintandllrintfunctions provide floating-to-integer conversion as prescribed
by IEC 60559. They round according to the current rounding direction. If the rounded
value is outside the range of the return type, the numeric result is unspecified and the
‘‘invalid’’ floating-point exception is raised. When they raise no other floating-point
exception and the result differs from the argument, they raise the ‘‘inexact’’ floating-point
exception.

```
§F.9.6.5 IEC 60559 floating-point arithmetic 461
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
F.9.6.6 Theroundfunctions
```
1—round(± 0 )returns±0.

### — round(±∞)returns±∞.

2 Thedoubleversion ofroundbehaves as though implemented by

```
#include <math.h>
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
double round(double x)
{
double result;
fenv_t save_env;
feholdexcept(&save_env);
result = rint(x);
if (fetestexcept(FE_INEXACT)) {
fesetround(FE_TOWARDZERO);
result = rint(copysign(0.5 + fabs(x), x));
}
feupdateenv(&save_env);
return result;
}
Theroundfunctions may, but are not required to, raise the ‘‘inexact’’ floating-point
exception for non-integer numeric arguments, as this implementation does.
F.9.6.7 Thelroundandllroundfunctions
```
1 Thelroundandllroundfunctions differ from thelrintandllrintfunctions
with the default rounding direction just in that thelround andllround functions
round halfway cases away from zero and need not raise the ‘‘inexact’’ floating-point
exception for non-integer arguments that round to within the range of the return type.
F.9.6.8 Thetruncfunctions

1 Thetruncfunctions use IEC 60559 rounding toward zero (regardless of the current
rounding direction).
— trunc(± 0 )returns±0.

### — trunc(±∞)returns±∞.

```
462 IEC 60559 floating-point arithmetic §F.9.6.8
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### F.9.7 Remainder functions

```
F.9.7.1 Thefmodfunctions
```
1—fmod(± 0 , y)returns±0 forynot zero.

```
— fmod(x, y)returns a NaN and raises the ‘‘invalid’’ floating-point exception forx
infinite oryzero.
```
### — fmod(x, ±∞)returnsxforxnot infinite.

2 Thedoubleversion offmodbehaves as though implemented by

```
#include <math.h>
#include <fenv.h>
#pragma STDC FENV_ACCESS ON
double fmod(double x, double y)
{
double result;
result = remainder(fabs(x), (y = fabs(y)));
if (signbit(result)) result += y;
return copysign(result, x);
}
F.9.7.2 Theremainderfunctions
```
1 The remainder functions are fully specified as a basic arithmetic operation in
IEC 60559.
F.9.7.3 Theremquofunctions

1 Theremquofunctions follow the specifications for theremainderfunctions. They
have no further specifications special to IEC 60559 implementations.

##### F.9.8 Manipulation functions

```
F.9.8.1 Thecopysignfunctions
```
1 copysignis specified in the Appendix to IEC 60559.

```
F.9.8.2 Thenanfunctions
```
1 All IEC 60559 implementations support quiet NaNs, in all floating formats.

```
§F.9.8.2 IEC 60559 floating-point arithmetic 463
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
F.9.8.3 Thenextafterfunctions
```
1—nextafter(x, y)raises the ‘‘overflow’’ and ‘‘inexact’’ floating-point exceptions
forxfinite and the function value infinite.
— nextafter(x, y) raises the ‘‘underflow’’ and ‘‘inexact’’ floating-point
exceptions for the function value subnormal or zero andx≠y.
F.9.8.4 Thenexttowardfunctions
No additional requirements.

##### F.9.9 Maximum, minimum, and positive difference functions

```
F.9.9.1 Thefdimfunctions
```
1 No additional requirements.

```
F.9.9.2 Thefmaxfunctions
```
1 If just one argument is a NaN, thefmaxfunctions return the other argument (if both
arguments are NaNs, the functions return a NaN).

2 The body of thefmaxfunction might be314)

```
{ return (isgreaterequal(x, y) ||
isnan(y))? x : y; }
F.9.9.3 Thefminfunctions
```
1 Thefminfunctions are analogous to thefmaxfunctions (see F.9.9.2).

##### F.9.10 Floating multiply-add

```
F.9.10.1 Thefmafunctions
```
1—fma(x, y, z)computesxy+z, correctly rounded once.

```
— fma(x, y, z)returns a NaN and optionally raises the ‘‘invalid’’ floating-point
exception if one ofxandyis infinite, the other is zero, andzis a NaN.
— fma(x, y, z)returns a NaN and raises the ‘‘invalid’’ floating-point exception if
one ofxandyis infinite, the other is zero, andzis not a NaN.
— fma(x, y, z)returns a NaN and raises the ‘‘invalid’’ floating-point exception if x
timesyis an exact infinity andzis also an infinity but with the opposite sign.
```
```
314) Ideally,fmaxwould be sensitive to the sign of zero, for examplefmax(−0. 0, +0. 0)would
return+ 0 ; howev er, implementation in software might be impractical.
```
```
464 IEC 60559 floating-point arithmetic §F.9.10.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### Annex G (informative) IEC 60559-compatible complex arithmetic

###### G.1 Introduction

1 This annex supplements annex F to specify complex arithmetic for compatibility with
IEC 60559 real floating-point arithmetic. Although these specifications have been
carefully designed, there is little existing practice to validate the design decisions.
Therefore, these specifications are not normative, but should be viewed more as
recommended practice. An implementation that defines
__STDC_IEC_559_COMPLEX_ _should conform to the specifications in this annex.

###### G.2 Types

1 There are three imaginary types, designated as float _Imaginary, double
_Imaginary, andlong double _Imaginary. The imaginary types (along with
the real floating and complex types) are floating types.

2 For imaginary types, the corresponding real type is given by deleting the keyword
_Imaginaryfrom the type name.

3 Each imaginary type has the same representation and alignment requirements as the
corresponding real type. The value of an object of imaginary type is the value of the real
representation times the imaginary unit.

4 Theimaginary type domaincomprises the imaginary types.

###### G.3 Conventions

```
A complex or imaginary value with at least one infinite part is regarded as aninfinity
(even if its other part is a NaN). A complex or imaginary value is afinite numberif each
of its parts is a finite number (neither infinite nor NaN). A complex or imaginary value is
azeroif each of its parts is a zero.
```
```
§G.3 IEC 60559-compatible complex arithmetic 465
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
###### G.4 Conversions

##### G.4.1 Imaginary types

1 Conversions among imaginary types follow rules analogous to those for real floating
types.

##### G.4.2 Real and imaginary

1 When a value of imaginary type is converted to a real type, the result is a positive zero.

2 When a value of real type is converted to an imaginary type, the result is a positive
imaginary zero.

##### G.4.3 Imaginary and complex

1 When a value of imaginary type is converted to a complex type, the real part of the
complex result value is a positive zero and the imaginary part of the complex result value
is determined by the conversion rules for the corresponding real types.

2 When a value of complex type is converted to an imaginary type, the real part of the
complex value is discarded and the value of the imaginary part is converted according to
the conversion rules for the corresponding real types.

###### G.5 Binary operators

1 The following subclauses supplement 6.5 in order to specify the type of the result for an
operation with an imaginary operand.

2 For most operand types, the value of the result of a binary operator with an imaginary or
complex operand is completely determined, with reference to real arithmetic, by the usual
mathematical formula. For some operand types, the usual mathematical formula is
problematic because of its treatment of infinities and because of undue overflow or
underflow; in these cases the result satisfies certain properties (specified in G.5.1), but is
not completely determined.

##### G.5.1 Multiplicative operators

```
Semantics
```
1 If one operand has real type and the other operand has imaginary type, then the result has
imaginary type. If both operands have imaginary type, then the result has real type. (If
either operand has complex type, then the result has complex type.)

2 If the operands are not both complex, then the result and floating-point exception
behavior of the*operator is defined by the usual mathematical formula:

```
466 IEC 60559-compatible complex arithmetic §G.5.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
* uivu+iv
```
```
xxui(xv)(xu)+i(xv)
```
```
iy i(yu) −yv (−yv)+i(yu)
```
```
x+iy (xu)+i(yu)(−yv)+i(xv)
```
3 If the second operand is not complex, then the result and floating-point exception
behavior of the/operator is defined by the usual mathematical formula:
/ uiv

```
xx/ui(−x/v)
```
```
iy i(y/u) y/v
```
```
x+iy (x/u)+i(y/u)(y/v)+i(−x/v)
```
4 The*and/operators satisfy the following infinity properties for all real, imaginary, and
complex operands:315)
— if one operand is an infinity and the other operand is a nonzero finite number or an
infinity, then the result of the*operator is an infinity;
— if the first operand is an infinity and the second operand is a finite number, then the
result of the/operator is an infinity;
— if the first operand is a finite number and the second operand is an infinity, then the
result of the/operator is a zero;
— if the first operand is a nonzero finite number or an infinity and the second operand is
a zero, then the result of the/operator is an infinity.

5 If both operands of the*operator are complex or if the second operand of the/operator
is complex, the operator raises floating-point exceptions if appropriate for the calculation
of the parts of the result, and may raise spurious floating-point exceptions.

6 EXAMPLE 1 Multiplication ofdouble _Complexoperands could be implemented as follows. Note
that the imaginary unitIhas imaginary type (see G.6).

```
315) These properties are already implied for those cases covered in the tables, but are required for all cases
(at least where the state forCX_LIMITED_RANGEis ‘‘off’’).
```
```
§G.5.1 IEC 60559-compatible complex arithmetic 467
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
#include <math.h>
#include <complex.h>
/* Multiplyz*w... */
double complex _Cmultd(double complex z, double complex w)
{
#pragma STDC FP_CONTRACT OFF
double a, b, c, d, ac, bd, ad, bc, x, y;
a = creal(z); b = cimag(z)
c = creal(w); d = cimag(w);
ac = a * c; bd = b * d;
ad = a * d; bc = b * c;
x = ac - bd; y = ad + bc;
if (isnan(x) && isnan(y)) {
/* Recover infinities that computed as NaN+iNaN ... */
int recalc = 0;
if ( isinf(a) || isinf(b) ) { // z is infinite
/* "Box" the infinity and change NaNs in the other factor to 0 */
a = copysign(isinf(a)? 1.0 : 0.0, a);
b = copysign(isinf(b)? 1.0 : 0.0, b);
if (isnan(c)) c = copysign(0.0, c);
if (isnan(d)) d = copysign(0.0, d);
recalc = 1;
}
if ( isinf(c) || isinf(d) ) { // w is infinite
/* "Box" the infinity and change NaNs in the other factor to 0 */
c = copysign(isinf(c)? 1.0 : 0.0, c);
d = copysign(isinf(d)? 1.0 : 0.0, d);
if (isnan(a)) a = copysign(0.0, a);
if (isnan(b)) b = copysign(0.0, b);
recalc = 1;
}
if (!recalc && (isinf(ac) || isinf(bd) ||
isinf(ad) || isinf(bc))) {
/* Recover infinities from overflow by changing NaNs to 0 ... */
if (isnan(a)) a = copysign(0.0, a);
if (isnan(b)) b = copysign(0.0, b);
if (isnan(c)) c = copysign(0.0, c);
if (isnan(d)) d = copysign(0.0, d);
recalc = 1;
}
if (recalc) {
x = INFINITY * ( a * c - b * d );
y = INFINITY * ( a * d + b * c );
}
}
return x + I * y;
}
```
7 This implementation achieves the required treatment of infinities at the cost of only oneisnantest in
ordinary (finite) cases. It is less than ideal in that undue overflow and underflow may occur.

```
468 IEC 60559-compatible complex arithmetic §G.5.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
8 EXAMPLE 2 Division of twodouble _Complexoperands could be implemented as follows.
#include <math.h>
#include <complex.h>
/* Dividez/w...*/
double complex _Cdivd(double complex z, double complex w)
{
#pragma STDC FP_CONTRACT OFF
double a, b, c, d, logbw, denom, x, y;
int ilogbw = 0;
a = creal(z); b = cimag(z);
c = creal(w); d = cimag(w);
logbw = logb(fmax(fabs(c), fabs(d)));
if (isfinite(logbw)) {
ilogbw = (int)logbw;
c = scalbn(c, -ilogbw); d = scalbn(d, -ilogbw);
}
denom = c * c + d * d;
x = scalbn((a * c + b * d) / denom, -ilogbw);
y = scalbn((b * c - a * d) / denom, -ilogbw);
/* Recover infinities and zeros that computed as NaN+iNaN; */
/* the only cases are non-zero/zero, infinite/finite, and finite/infinite, ... */
if (isnan(x) && isnan(y)) {
if ((denom == 0.0) &&
(!isnan(a) || !isnan(b))) {
x = copysign(INFINITY, c) * a;
y = copysign(INFINITY, c) * b;
}
else if ((isinf(a) || isinf(b)) &&
isfinite(c) && isfinite(d)) {
a = copysign(isinf(a)? 1.0 : 0.0, a);
b = copysign(isinf(b)? 1.0 : 0.0, b);
x = INFINITY * ( a * c + b * d );
y = INFINITY * ( b * c - a * d );
}
else if (isinf(logbw) &&
isfinite(a) && isfinite(b)) {
c = copysign(isinf(c)? 1.0 : 0.0, c);
d = copysign(isinf(d)? 1.0 : 0.0, d);
x = 0.0 * ( a * c + b * d );
y = 0.0 * ( b * c - a * d );
}
}
return x + I * y;
}

9 Scaling the denominator alleviates the main overflow and underflow problem, which is more serious than
for multiplication. In the spirit of the multiplication example above, this code does not defend against
overflow and underflow in the calculation of the numerator. Scaling with thescalbnfunction, instead of
with division, provides better roundoff characteristics.

```
§G.5.1 IEC 60559-compatible complex arithmetic 469
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### G.5.2 Additive operators

```
Semantics
```
1 If both operands have imaginary type, then the result has imaginary type. (If one operand
has real type and the other operand has imaginary type, or if either operand has complex
type, then the result has complex type.)

2 In all cases the result and floating-point exception behavior of a+or-operator is defined
by the usual mathematical formula:
+or− uivu+iv

```
xx±ux±iv (x±u)±iv
```
```
iy ±u+iy i(y±v) ±u+i(y±v)
```
```
x+iy (x±u)+iy x+i(y±v)(x±u)+i(y±v)
```
###### G.6 Complex arithmetic<complex.h>

1 The macros

```
imaginary
and
_Imaginary_I
are defined, and the macro
I
is defined to be_Imaginary_I(7.3).
```
2 This subclause contains specifications for the <complex.h> functions that are
particularly suited to IEC 60559 implementations. For families of functions, the
specifications apply to all of the functions even though only the principal function is
shown. Unless otherwise specified, where the symbol ‘‘±’’ occurs in both an argument
and the result, the result has the same sign as the argument.

3 The functions are continuous onto both sides of their branch cuts, taking into account the
sign of zero. For example,csqrt(− 2 ±i 0 ) =±i√2.

4 Since complex and imaginary values are composed of real values, each function may be
regarded as computing real values from real values. Except as noted, the functions treat
real infinities, NaNs, signed zeros, subnormals, and the floating-point exception flags in a

```
470 IEC 60559-compatible complex arithmetic §G.6
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
manner consistent with the specifications for real functions in F.9.316)
```
5 The functions cimag, conj, cproj, and creal are fully specified for all
implementations, including IEC 60559 ones, in 7.3.9. These functions raise no floating-
point exceptions.

6 Each of the functionscabsand carg is specified by a formula in terms of a real
function (whose special cases are covered in annex F):
cabs(x+iy) = hypot(x, y)
carg(x+iy) = atan2(y, x)

7 Each of the functionscasin,catan,ccos,csin, andctanis specified implicitly by
a formula in terms of other complex functions (whose special cases are specified below):
casin(z) =−i casinh(iz)
catan(z) =−i catanh(iz)
ccos(z) = ccosh(iz)
csin(z) =−i csinh(iz)
ctan(z) =−i ctanh(iz)

8 For the other functions, the following subclauses specify behavior for special cases,
including treatment of the ‘‘invalid’’ and ‘‘divide-by-zero’’ floating-point exceptions. For
families of functions, the specifications apply to all of the functions even though only the
principal function is shown. For a function f satisfying f(conj(z))=conj(f(z)), the
specifications for the upper half-plane imply the specifications for the lower half-plane; if
the function f is also either even, f(−z)= f(z), or odd, f(−z)=−f(z), then the
specifications for the first quadrant imply the specifications for the other three quadrants.

9 In the following subclauses, cis(y) is defined as cos(y)+isin(y).

##### G.6.1 Trigonometric functions

```
G.6.1.1 Thecacosfunctions
```
1—cacos(conj(z)) = conj(cacos(z)).

```
— cacos(± 0 +i 0 )returnsπ/2−i0.
— cacos(± 0 +iNaN)returnsπ/2+iNaN.
```
### — cacos(x+i∞)returnsπ/2−i∞, for finitex.

```
— cacos(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for nonzero finitex.
```
```
316) As noted in G.3, a complex value with at least one infinite part is regarded as an infinity even if its
other part is a NaN.
```
```
§G.6.1.1 IEC 60559-compatible complex arithmetic 471
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
### — cacos(−∞+iy)returnsπ−i∞, for positive-signed finitey.

### — cacos(+∞+iy)returns+ 0 −i∞, for positive-signed finitey.

### — cacos(−∞+i∞)returns 3π/4−i∞.

### — cacos(+∞+i∞)returnsπ/4−i∞.

### — cacos(±∞+iNaN)returns NaN±i∞(where the sign of the imaginary part of the

```
result is unspecified).
— cacos(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitey.
```
### — cacos(NaN+i∞)returns NaN−i∞.

```
— cacos(NaN+iNaN)returns NaN+iNaN.
```
##### G.6.2 Hyperbolic functions

```
G.6.2.1 Thecacoshfunctions
```
1—cacosh(conj(z)) = conj(cacosh(z)).

```
— cacosh(± 0 +i 0 )returns+ 0 +iπ/2.
```
### — cacosh(x+i∞)returns+∞+iπ/2, for finitex.

```
— cacosh(x+iNaN) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for finitex.
```
### — cacosh(−∞+iy)returns+∞+iπ, for positive-signed finitey.

### — cacosh(+∞+iy)returns+∞+i0, for positive-signed finitey.

### — cacosh(−∞+i∞)returns+∞+i 3 π/4.

### — cacosh(+∞+i∞)returns+∞+iπ/4.

### — cacosh(±∞+iNaN)returns+∞+iNaN.

```
— cacosh(NaN+iy) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for finitey.
```
### — cacosh(NaN+i∞)returns+∞+iNaN.

```
— cacosh(NaN+iNaN)returns NaN+iNaN.
```
```
472 IEC 60559-compatible complex arithmetic §G.6.2.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
G.6.2.2 Thecasinhfunctions
— casinh(conj(z)) = conj(casinh(z))andcasinhis odd.
— casinh(+ 0 +i 0 )returns 0+i0.
```
### — casinh(x+i∞)returns+∞+iπ/2 for positive-signed finitex.

```
— casinh(x+iNaN) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for finitex.
```
### — casinh(+∞+iy)returns+∞+i0 for positive-signed finitey.

### — casinh(+∞+i∞)returns+∞+iπ/4.

### — casinh(+∞+iNaN)returns+∞+iNaN.

```
— casinh(NaN+i 0 )returns NaN+i0.
— casinh(NaN+iy) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for finite nonzeroy.
```
### — casinh(NaN+i∞)returns±∞+iNaN (where the sign of the real part of the result

```
is unspecified).
— casinh(NaN+iNaN)returns NaN+iNaN.
G.6.2.3 Thecatanhfunctions
```
1—catanh(conj(z)) = conj(catanh(z))andcatanhis odd.

```
— catanh(+ 0 +i 0 )returns+ 0 +i0.
— catanh(+ 0 +iNaN)returns+ 0 +iNaN.
```
### — catanh(+ 1 +i 0 ) returns +∞+i0 and raises the ‘‘divide-by-zero’’ floating-point

```
exception.
```
### — catanh(x+i∞)returns+ 0 +iπ/2, for finite positive-signedx.

```
— catanh(x+iNaN) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for nonzero finitex.
```
### — catanh(+∞+iy)returns+ 0 +iπ/2, for finite positive-signedy.

### — catanh(+∞+i∞)returns+ 0 +iπ/2.

### — catanh(+∞+iNaN)returns+ 0 +iNaN.

```
— catanh(NaN+iy) returns NaN+iNaN and optionally raises the ‘‘invalid’’
floating-point exception, for finitey.
```
### — catanh(NaN+i∞)returns± 0 +iπ/2 (where the sign of the real part of the result is

```
unspecified).
```
```
§G.6.2.3 IEC 60559-compatible complex arithmetic 473
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— catanh(NaN+iNaN)returns NaN+iNaN.
G.6.2.4 Theccoshfunctions
```
1—ccosh(conj(z)) = conj(ccosh(z))andccoshis even.

```
— ccosh(+ 0 +i 0 )returns 1+i0.
```
### — ccosh(+ 0 +i∞) returns NaN±i0 (where the sign of the imaginary part of the

```
result is unspecified) and raises the ‘‘invalid’’ floating-point exception.
— ccosh(+ 0 +iNaN)returns NaN±i0 (where the sign of the imaginary part of the
result is unspecified).
```
### — ccosh(x+i∞) returns NaN+iNaN and raises the ‘‘invalid’’ floating-point

```
exception, for finite nonzerox.
— ccosh(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finite nonzerox.
```
### — ccosh(+∞+i 0 )returns+∞+i0.

### — ccosh(+∞+iy)returns+∞cis(y), for finite nonzeroy.

### — ccosh(+∞+i∞)returns±∞+iNaN (where the sign of the real part of the result is

```
unspecified) and raises the ‘‘invalid’’ floating-point exception.
```
### — ccosh(+∞+iNaN)returns+∞+iNaN.

```
— ccosh(NaN+i 0 )returns NaN±i0 (where the sign of the imaginary part of the
result is unspecified).
— ccosh(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for all nonzero numbersy.
— ccosh(NaN+iNaN)returns NaN+iNaN.
G.6.2.5 Thecsinhfunctions
```
1—csinh(conj(z)) = conj(csinh(z))andcsinhis odd.

```
— csinh(+ 0 +i 0 )returns+ 0 +i0.
```
### — csinh(+ 0 +i∞)returns± 0 +iNaN (where the sign of the real part of the result is

```
unspecified) and raises the ‘‘invalid’’ floating-point exception.
— csinh(+ 0 +iNaN)returns± 0 +iNaN (where the sign of the real part of the result is
unspecified).
```
### — csinh(x+i∞) returns NaN+iNaN and raises the ‘‘invalid’’ floating-point

```
exception, for positive finitex.
```
```
474 IEC 60559-compatible complex arithmetic §G.6.2.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— csinh(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finite nonzerox.
```
### — csinh(+∞+i 0 )returns+∞+i0.

### — csinh(+∞+iy)returns+∞cis(y), for positive finitey.

### — csinh(+∞+i∞)returns±∞+iNaN (where the sign of the real part of the result is

```
unspecified) and raises the ‘‘invalid’’ floating-point exception.
```
### — csinh(+∞+iNaN)returns±∞+iNaN (where the sign of the real part of the result

```
is unspecified).
— csinh(NaN+i 0 )returns NaN+i0.
— csinh(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for all nonzero numbersy.
— csinh(NaN+iNaN)returns NaN+iNaN.
G.6.2.6 Thectanhfunctions
```
1—ctanh(conj(z)) = conj(ctanh(z))andctanhis odd.

```
— ctanh(+ 0 +i 0 )returns+ 0 +i0.
```
### — ctanh(x+i∞) returns NaN+iNaN and raises the ‘‘invalid’’ floating-point

```
exception, for finitex.
— ctanh(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitex.
```
### — ctanh(+∞+iy)returns 1+i0 sin(2y), for positive-signed finitey.

### — ctanh(+∞+i∞)returns 1±i0 (where the sign of the imaginary part of the result

```
is unspecified).
```
### — ctanh(+∞+iNaN) returns 1±i0 (where the sign of the imaginary part of the

```
result is unspecified).
— ctanh(NaN+i 0 )returns NaN+i0.
— ctanh(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for all nonzero numbersy.
— ctanh(NaN+iNaN)returns NaN+iNaN.
```
```
§G.6.2.6 IEC 60559-compatible complex arithmetic 475
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### G.6.3 Exponential and logarithmic functions

```
G.6.3.1 Thecexpfunctions
```
1—cexp(conj(z)) = conj(cexp(z)).

```
— cexp(± 0 +i 0 )returns 1+i0.
```
### — cexp(x+i∞) returns NaN+iNaN and raises the ‘‘invalid’’ floating-point

```
exception, for finitex.
— cexp(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitex.
```
### — cexp(+∞+i 0 )returns+∞+i0.

### — cexp(−∞+iy)returns+0 cis(y), for finitey.

### — cexp(+∞+iy)returns+∞cis(y), for finite nonzeroy.

### — cexp(−∞+i∞)returns± 0 ±i0 (where the signs of the real and imaginary parts of

```
the result are unspecified).
```
### — cexp(+∞+i∞) returns ±∞+iNaN and raises the ‘‘invalid’’ floating-point

```
exception (where the sign of the real part of the result is unspecified).
```
### — cexp(−∞+iNaN)returns± 0 ±i0 (where the signs of the real and imaginary parts

```
of the result are unspecified).
```
### — cexp(+∞+iNaN)returns±∞+iNaN (where the sign of the real part of the result

```
is unspecified).
— cexp(NaN+i 0 )returns NaN+i0.
— cexp(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for all non-zero numbersy.
— cexp(NaN+iNaN)returns NaN+iNaN.
G.6.3.2 Theclogfunctions
```
1—clog(conj(z)) = conj(clog(z)).

### — clog(− 0 +i 0 ) returns −∞+iπ and raises the ‘‘divide-by-zero’’ floating-point

```
exception.
```
### — clog(+ 0 +i 0 ) returns −∞+i0 and raises the ‘‘divide-by-zero’’ floating-point

```
exception.
```
### — clog(x+i∞)returns+∞+iπ/2, for finitex.

```
— clog(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitex.
```
```
476 IEC 60559-compatible complex arithmetic §G.6.3.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### — clog(−∞+iy)returns+∞+iπ, for finite positive-signedy.

### — clog(+∞+iy)returns+∞+i0, for finite positive-signedy.

### — clog(−∞+i∞)returns+∞+i 3 π/4.

### — clog(+∞+i∞)returns+∞+iπ/4.

### — clog(±∞+iNaN)returns+∞+iNaN.

```
— clog(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitey.
```
### — clog(NaN+i∞)returns+∞+iNaN.

```
— clog(NaN+iNaN)returns NaN+iNaN.
```
##### G.6.4 Power and absolute-value functions

```
G.6.4.1 Thecpowfunctions
```
1 Thecpowfunctions raise floating-point exceptions if appropriate for the calculation of
the parts of the result, and may raise spurious exceptions.317)
G.6.4.2 Thecsqrtfunctions

1—csqrt(conj(z)) = conj(csqrt(z)).

```
— csqrt(± 0 +i 0 )returns+ 0 +i0.
```
### — csqrt(x+i∞)returns+∞+i∞, for allx(including NaN).

```
— csqrt(x+iNaN)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitex.
```
### — csqrt(−∞+iy)returns+ 0 +i∞, for finite positive-signedy.

### — csqrt(+∞+iy)returns+∞+i0, for finite positive-signedy.

### — csqrt(−∞+iNaN)returns NaN±i∞(where the sign of the imaginary part of the

```
result is unspecified).
```
### — csqrt(+∞+iNaN)returns+∞+iNaN.

```
— csqrt(NaN+iy)returns NaN+iNaN and optionally raises the ‘‘invalid’’ floating-
point exception, for finitey.
— csqrt(NaN+iNaN)returns NaN+iNaN.
```
```
317) This allows cpow(z, c) to be implemented as cexp(c clog(z)) without precluding
implementations that treat special cases more carefully.
```
```
§G.6.4.2 IEC 60559-compatible complex arithmetic 477
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
###### G.7 Type-generic math<tgmath.h>

1 Type-generic macros that accept complex arguments also accept imaginary arguments. If
an argument is imaginary, the macro expands to an expression whose type is real,
imaginary, or complex, as appropriate for the particular function: if the argument is
imaginary, then the types ofcos,cosh,fabs,carg,cimag, andcrealare real; the
types ofsin,tan,sinh,tanh,asin,atan,asinh, andatanhare imaginary; and
the types of the others are complex.

2 Given an imaginary argument, each of the type-generic macroscos,sin,tan,cosh,
sinh,tanh,asin,atan,asinh,atanhis specified by a formula in terms of real
functions:
cos(iy) = cosh(y)
sin(iy) = i sinh(y)
tan(iy) = i tanh(y)
cosh(iy) = cos(y)
sinh(iy) = i sin(y)
tanh(iy) = i tan(y)
asin(iy) = i asinh(y)
atan(iy) = i atanh(y)
asinh(iy) = i asin(y)
atanh(iy) = i atan(y)

```
478 IEC 60559-compatible complex arithmetic §G.7
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
### Annex H (informative) Language independent arithmetic

###### H.1 Introduction

1 This annex documents the extent to which the C language supports the ISO/IEC 10967−1
standard for language-independent arithmetic (LIA−1). LIA−1 is more general than
IEC 60559 (annex F) in that it covers integer and diverse floating-point arithmetics.

###### H.2 Types

1 The relevant C arithmetic types meet the requirements of LIA−1 types if an
implementation adds notification of exceptional arithmetic operations and meets the 1
unit in the last place (ULP) accuracy requirement (LIA−1 subclause 5.2.8).

##### H.2.1 Boolean type

1 The LIA−1 data type Boolean is implemented by the C data typeboolwith values of
trueandfalse, all from<stdbool.h>.

##### H.2.2 Integer types

1 The signed C integer typesint,long int,long long int, and the corresponding
unsigned types are compatible with LIA−1. If an implementation adds support for the
LIA−1 exceptional values ‘‘integer_overflow’’ and ‘‘undefined’’, then those types are
LIA−1 conformant types. C’s unsigned integer types are ‘‘modulo’’ in the LIA−1 sense
in that overflows or out-of-bounds results silently wrap. An implementation that defines
signed integer types as also being modulo need not detect integer overflow, in which case,
only integer divide-by-zero need be detected.

2 The parameters for the integer data types can be accessed by the following:

```
maxint INT_MAX,LONG_MAX,LLONG_MAX,UINT_MAX,ULONG_MAX,
ULLONG_MAX
minint INT_MIN,LONG_MIN,LLONG_MIN
```
3 The parameter ‘‘bounded’’ is always true, and is not provided. The parameter ‘‘minint’’
is always 0 for the unsigned types, and is not provided for those types.

```
§H.2.2 Language independent arithmetic 479
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
H.2.2.1 Integer operations
```
1 The integer operations on integer types are the following:

```
addI x+y
subI x-y
mulI x*y
divI, divtI x/y
remI, remtI x%y
negI -x
absI abs(x),labs(x),llabs(x)
eqI x==y
neqI x!=y
lssI x<y
leqI x<=y
gtrI x>y
geqI x>=y
wherexandyare expressions of the same integer type.
```
##### H.2.3 Floating-point types

1 The C floating-point typesfloat,double, andlong doubleare compatible with
LIA−1. If an implementation adds support for the LIA−1 exceptional values
‘‘underflow’’, ‘‘floating_overflow’’, and ‘‘"undefined’’, then those types are conformant
with LIA−1. An implementation that uses IEC 60559 floating-point formats and
operations (see annex F) along with IEC 60559 status flags and traps has LIA−1
conformant types.
H.2.3.1 Floating-point parameters

1 The parameters for a floating point data type can be accessed by the following:

```
r FLT_RADIX
p FLT_MANT_DIG,DBL_MANT_DIG,LDBL_MANT_DIG
emax FLT_MAX_EXP,DBL_MAX_EXP,LDBL_MAX_EXP
emin FLT_MIN_EXP,DBL_MIN_EXP,LDBL_MIN_EXP
```
2 The derived constants for the floating point types are accessed by the following:

```
480 Language independent arithmetic §H.2.3.1
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
fmax FLT_MAX,DBL_MAX,LDBL_MAX
fminN FLT_MIN,DBL_MIN,LDBL_MIN
epsilon FLT_EPSILON,DBL_EPSILON,LDBL_EPSILON
rnd_style FLT_ROUNDS
H.2.3.2 Floating-point operations
```
1 The floating-point operations on floating-point types are the following:

```
addF x+y
subF x-y
mulF x*y
divF x/y
negF -x
absF fabsf(x),fabs(x),fabsl(x)
exponentF 1.f+logbf(x),1.0+logb(x),1.L+logbl(x)
scaleF scalbnf(x, n),scalbn(x, n),scalbnl(x, n),
scalblnf(x, li),scalbln(x, li),scalblnl(x, li)
intpartF modff(x, &y),modf(x, &y),modfl(x, &y)
fractpartF modff(x, &y),modf(x, &y),modfl(x, &y)
eqF x==y
neqF x!=y
lssF x<y
leqF x<=y
gtrF x>y
geqF x>=y
wherexandyare expressions of the same floating point type,nis of typeint, andli
is of typelong int.
H.2.3.3 Rounding styles
```
1 The C Standard requires all floating types to use the same radix and rounding style, so
that only one identifier for each is provided to map to LIA−1.

2 TheFLT_ROUNDSparameter can be used to indicate the LIA−1 rounding styles:

```
§H.2.3.3 Language independent arithmetic 481
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
truncate FLT_ROUNDS == 0
nearest FLT_ROUNDS == 1
other FLT_ROUNDS != 0 && FLT_ROUNDS != 1
provided that an implementation extendsFLT_ROUNDSto cover the rounding style used
in all relevant LIA−1 operations, not just addition as in C.
```
##### H.2.4 Type conversions

1 The LIA−1 type conversions are the following type casts:

```
cvtI’→I (int)i,(long int)i,(long long int)i,
(unsigned int)i,(unsigned long int)i,
(unsigned long long int)i
cvtF→I (int)x,(long int)x,(long long int)x,
(unsigned int)x,(unsigned long int)x,
(unsigned long long int)x
cvtI→F (float)i,(double)i,(long double)i
cvtF’→F (float)x,(double)x,(long double)x
```
2 In the above conversions from floating to integer, the use of(cast)xcan be replaced with
(cast)round(x),(cast)rint(x),(cast)nearbyint(x),(cast)trunc(x),
(cast)ceil(x),or(cast)floor(x). In addition, C’s floating-point to integer
conversion functions,lrint(),llrint(),lround(), andllround(), can be
used. They all meet LIA−1’s requirements on floating to integer rounding for in-range
values. For out-of-range values, the conversions shall silently wrap for the modulo types.

3 Thefmod()function is useful for doing silent wrapping to unsigned integer types, e.g.,
fmod( fabs(rint(x)), 65536.0 )or(0.0 <= (y = fmod( rint(x),
65536.0 ))? y : 65536.0 + y)will compute an integer value in the range 0.0
to 65535.0 which can then be cast tounsigned short int. But, the
remainder()function is not useful for doing silent wrapping to signed integer types,
e.g.,remainder( rint(x), 65536.0 )will compute an integer value in the
range −32767.0 to +32768.0 which is not, in general, in the range ofsigned short
int.

4 C’s conversions (casts) from floating-point to floating-point can meet LIA−1
requirements if an implementation uses round-to-nearest (IEC 60559 default).

5 C’s conversions (casts) from integer to floating-point can meet LIA−1 requirements if an
implementation uses round-to-nearest.

```
482 Language independent arithmetic §H.2.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### H.3 Notification

1 Notification is the process by which a user or program is informed that an exceptional
arithmetic operation has occurred. C’s operations are compatible with LIA−1 in that C
allows an implementation to cause a notification to occur when any arithmetic operation
returns an exceptional value as defined in LIA−1 clause 5.

##### H.3.1 Notification alternatives

1 LIA−1 requires at least the following two alternatives for handling of notifications:
setting indicators or trap-and-terminate. LIA−1 allows a third alternative: trap-and-
resume.

2 An implementation need only support a given notification alternative for the entire
program. An implementation may support the ability to switch between notification
alternatives during execution, but is not required to do so. An implementation can
provide separate selection for each kind of notification, but this is not required.

3 C allows an implementation to provide notification. C’s SIGFPE (for traps) and
FE_INVALID, FE_DIVBYZERO, FE_OVERFLOW, FE_UNDERFLOW (for indicators)
can provide LIA−1 notification.

4 C’s signal handlers are compatible with LIA−1. Default handling of SIGFPE can
provide trap-and-terminate behavior, except for those LIA−1 operations implemented by
math library function calls. User-provided signal handlers forSIGFPEallow for trap-
and-resume behavior with the same constraint.
H.3.1.1 Indicators

1C’s<fenv.h>status flags are compatible with the LIA−1 indicators.

2 The following mapping is for floating-point types:

```
undefined FE_INVALID,FE_DIVBYZERO
floating_overflow FE_OVERFLOW
underflow FE_UNDERFLOW
```
3 The floating-point indicator interrogation and manipulation operations are:

```
set_indicators feraiseexcept(i)
clear_indicators feclearexcept(i)
test_indicators fetestexcept(i)
current_indicators fetestexcept(FE_ALL_EXCEPT)
whereiis an expression of typeintrepresenting a subset of the LIA−1 indicators.
```
4 C allows an implementation to provide the following LIA−1 required behavior: at
program termination if any indicator is set the implementation shall send an unambiguous
§H.3.1.1 Language independent arithmetic 483


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
and ‘‘hard to ignore’’ message (see LIA−1 subclause 6.1.2)
```
5 LIA−1 does not make the distinction between floating-point and integer for ‘‘undefined’’.
This documentation makes that distinction because<fenv.h>covers only the floating-
point indicators.
H.3.1.2 Traps

1 C is compatible with LIA−1’s trap requirements for arithmetic operations, but not for
math library functions (which are not permitted to generate any externally visible
exceptional conditions). An implementation can provide an alternative of notification
through termination with a ‘‘hard-to-ignore’’ message (see LIA−1 subclause 6.1.3).

2 LIA−1 does not require that traps be precise.

3 C does require thatSIGFPEbe the signal corresponding to arithmetic exceptions, if there
is any signal raised for them.

4 C supports signal handlers for SIGFPEand allows trapping of arithmetic exceptions.
When arithmetic exceptions do trap, C’s signal-handler mechanism allows trap-and-
terminate (either default implementation behavior or user replacement for it) or trap-and-
resume, at the programmer’s option.

```
484 Language independent arithmetic §H.3.1.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## Annex I (informative) Common warnings

1 An implementation may generate warnings in many situations, none of which are
specified as part of this International Standard. The following are a few of the more
common situations.

2—Anewstructoruniontype appears in a function prototype (6.2.1, 6.7.2.3).

```
— A block with initialization of an object that has automatic storage duration is jumped
into (6.2.4).
— An implicit narrowing conversion is encountered, such as the assignment of along
intor adoubleto anint, or a pointer tovoidto a pointer to any type other than
a character type (6.3).
— A hexadecimal floating constant cannot be represented exactly in its evaluation format
(6.4.4.2).
— An integer character constant includes more than one character or a wide character
constant includes more than one multibyte character (6.4.4.4).
— The characters/*are found in a comment (6.4.7).
— An ‘‘unordered’’ binary operator (not comma,&&or||) contains a side-effect to an
lvalue in one operand, and a side-effect to, or an access to the value of, the identical
lvalue in the other operand (6.5).
— A function is called but no prototype has been supplied (6.5.2.2).
— The arguments in a function call do not agree in number and type with those of the
parameters in a function definition that is not a prototype (6.5.2.2).
— An object is defined but not used (6.7).
— A value is given to an object of an enumeration type other than by assignment of an
enumeration constant that is a member of that type, or an enumeration variable that
has the same type, or the value of a function that returns the same enumeration type
(6.7.2.2).
— An aggregate has a partly bracketed initialization (6.7.7).
— A statement cannot be reached (6.8).
— A statement with no apparent effect is encountered (6.8).
```
```
§I Common warnings 485
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— A constant expression is used as the controlling expression of a selection statement
(6.8.4).

— An incorrectly formed preprocessing group is encountered while skipping a
preprocessing group (6.10.1).

— An unrecognized#pragmadirective is encountered (6.10.6).

486 Common warnings §I


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
## Annex J (informative) Portability issues

1 This annex collects some information about portability that appears in this International
Standard.

##### J.1 Unspecified behavior

1 The following are unspecified:

```
— The manner and timing of static initialization (5.1.2).
— The termination status returned to the hosted environment if the return type ofmain
is not compatible with int (5.1.2.2.3).
— The behavior of the display device if a printing character is written when the active
position is at the final position of a line (5.2.2).
— The behavior of the display device if a backspace character is written when the active
position is at the initial position of a line (5.2.2).
— The behavior of the display device if a horizontal tab character is written when the
active position is at or past the last defined horizontal tabulation position (5.2.2).
— The behavior of the display device if a vertical tab character is written when the active
position is at or past the last defined vertical tabulation position (5.2.2).
— How an extended source character that does not correspond to a universal character
name counts toward the significant initial characters in an external identifier (5.2.4.1).
— Many aspects of the representations of types (6.2.6).
— The value of padding bytes when storing values in structures or unions (6.2.6.1).
— The value of a union member other than the last one stored into (6.2.6.1).
— The representation used when storing a value in an object that has more than one
object representation for that value (6.2.6.1).
— The values of any padding bits in integer representations (6.2.6.2).
— Whether certain operators can generate negative zeros and whether a negative zero
becomes a normal zero when stored in an object (6.2.6.2).
— Whether two string literals result in distinct arrays (6.4.5).
— The order in which subexpressions are evaluated and the order in which side effects
take place, except as specified for the function-call(),&&,||, ?:, and comma
operators (6.5).
§J.1 Portability issues 487
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— The order in which the function designator, arguments, and subexpressions within the
arguments are evaluated in a function call (6.5.2.2).

— The order of side effects among compound literal initialization list expressions
(6.5.2.5).

— The order in which the operands of an assignment operator are evaluated (6.5.16).

— The alignment of the addressable storage unit allocated to hold a bit-field (6.7.2.1).

— Whether a call to an inline function uses the inline definition or the external definition
of the function (6.7.4).

— Whether or not a size expression is evaluated when it is part of the operand of a
sizeofoperator and changing the value of the size expression would not affect the
result of the operator (6.7.5.2).

— The order in which any side effects occur among the initialization list expressions in
an initializer (6.7.8).

— The layout of storage for function parameters (6.9.1).

— When a fully expanded macro replacement list contains a function-like macro name
as its last preprocessing token and the next preprocessing token from the source file is
a(, and the fully expanded replacement of that macro ends with the name of the first
macro and the next preprocessing token from the source file is again a(, whether that
is considered a nested replacement (6.10.3).

— The order in which #and ## operations are evaluated during macro substitution
(6.10.3.2, 6.10.3.3).

— Whethererrnois a macro or an identifier with external linkage (7.5).

— The state of the floating-point status flags when execution passes from a part of the
program translated with FENV_ACCESS ‘‘off’’ to a part translated with
FENV_ACCESS‘‘on’’ (7.6.1).

— The order in which feraiseexceptraises floating-point exceptions, except as
stated in F.7.6 (7.6.2.3).

— Whether math_errhandling is a macro or an identifier with external linkage
(7.12).

— The results of thefrexpfunctions when the specified value is not a floating-point
number (7.12.6.4).

— The result of rounding when the value is out of range (7.12.9.5, 7.12.9.7, F.9.6.5).

— Whethersetjmpis a macro or an identifier with external linkage (7.13).

488 Portability issues §J.1


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— Whether va_copy and va_end are macros or identifiers with external linkage
(7.15.1).
— The hexadecimal digit before the decimal point when a non-normalized floating-point
number is printed with anaorAconversion specifier (7.19.6.1, 7.24.2.1).
— The value of the file position indicator after a successful call to theungetcfunction
for a text stream, or theungetwcfunction for any stream, until all pushed-back
characters are read or discarded (7.19.7.11, 7.24.3.10).
— The details of the value stored by thefgetposfunction (7.19.9.1).
— The details of the value returned by theftellfunction for a text stream (7.19.9.4).
— Whether the strtod, strtof, strtold, wcstod, wcstof, and wcstold
functions convert a minus-signed sequence to a negative number directly or by
negating the value resulting from converting the corresponding unsigned sequence
(7.20.1.3, 7.24.4.1.1).
— The order and contiguity of storage allocated by successive calls to thecalloc,
malloc, andreallocfunctions (7.20.3).
```
— The amount of storage allocated by a successful call to thecalloc,malloc,or
reallocfunction when 0 bytes was requested (7.20.3).

— Which of two elements that compare as equal is matched by thebsearchfunction
(7.20.5.1).

— The order of two elements that compare as equal in an array sorted by theqsort
function (7.20.5.2).

— The encoding of the calendar time returned by thetimefunction (7.23.2.4).

— The characters stored by thestrftimeorwcsftimefunction if any of the time
values being converted is outside the normal range (7.23.3.5, 7.24.5.1).

— The conversion state after an encoding error occurs (7.24.6.3.2, 7.24.6.3.3, 7.24.6.4.1,
7.24.6.4.2,

— The resulting value when the ‘‘invalid’’ floating-point exception is raised during
IEC 60559 floating to integer conversion (F.4).

— Whether conversion of non-integer IEC 60559 floating values to integer raises the
‘‘inexact’’ floating-point exception (F.4).

— The exponent value stored byfrexpfor a NaN or infinity (F.9.3.4).

— The numeric result returned by the lrint, llrint, lround, and llround
functions if the rounded value is outside the range of the return type (F.9.6.5, F.9.6.7).

§J.1 Portability issues 489


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
```
— The sign of one part of thecomplexresult of several math functions for certain
exceptional values in IEC 60559 compatible implementations (G.6.1.1, G.6.2.2,
G.6.2.3, G.6.2.4, G.6.2.5, G.6.2.6, G.6.3.1, G.6.4.2).
```
##### J.2 Undefined behavior

1 The behavior is undefined in the following circumstances:

```
— A ‘‘shall’’ or ‘‘shall not’’ requirement that appears outside of a constraint is violated
(clause 4).
— A nonempty source file does not end in a new-line character which is not immediately
preceded by a backslash character or ends in a partial preprocessing token or
comment (5.1.1.2).
— Token concatenation produces a character sequence matching the syntax of a
universal character name (5.1.1.2).
— A program in a hosted environment does not define a function namedmainusing one
of the specified forms (5.1.2.2.1).
— A character not in the basic source character set is encountered in a source file, except
in an identifier, a character constant, a string literal, a header name, a comment, or a
preprocessing token that is never converted to a token (5.2.1).
— An identifier, comment, string literal, character constant, or header name contains an
invalid multibyte character or does not begin and end in the initial shift state (5.2.1.2).
— The same identifier has both internal and external linkage in the same translation unit
(6.2.2).
— An object is referred to outside of its lifetime (6.2.4).
— The value of a pointer to an object whose lifetime has ended is used (6.2.4).
— The value of an object with automatic storage duration is used while it is
indeterminate (6.2.4, 6.7.8, 6.8).
— A trap representation is read by an lvalue expression that does not have character type
(6.2.6.1).
— A trap representation is produced by a side effect that modifies any part of the object
using an lvalue expression that does not have character type (6.2.6.1).
— The arguments to certain operators are such that could produce a negative zero result,
but the implementation does not support negative zeros (6.2.6.2).
— Two declarations of the same object or function specify types that are not compatible
(6.2.7).
```
```
490 Portability issues §J.2
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— Conversion to or from an integer type produces a value outside the range that can be
represented (6.3.1.4).
— Demotion of one real floating type to another produces a value outside the range that
can be represented (6.3.1.5).
— An lvalue does not designate an object when evaluated (6.3.2.1).
— A non-array lvalue with an incomplete type is used in a context that requires the value
of the designated object (6.3.2.1).
— An lvalue having array type is converted to a pointer to the initial element of the
array, and the array object has register storage class (6.3.2.1).
— An attempt is made to use the value of a void expression, or an implicit or explicit
conversion (except tovoid) is applied to a void expression (6.3.2.2).
— Conversion of a pointer to an integer type produces a value outside the range that can
be represented (6.3.2.3).
— Conversion between two pointer types produces a result that is incorrectly aligned
(6.3.2.3).
— A pointer is used to call a function whose type is not compatible with the pointed-to
type (6.3.2.3).
— An unmatched' or " character is encountered on a logical source line during
tokenization (6.4).
```
— A reserved keyword token is used in translation phase 7 or 8 for some purpose other
than as a keyword (6.4.1).

— A universal character name in an identifier does not designate a character whose
encoding falls into one of the specified ranges (6.4.2.1).

— The initial character of an identifier is a universal character name designating a digit
(6.4.2.1).

— Two identifiers differ only in nonsignificant characters (6.4.2.1).

— The identifier__func_ _is explicitly declared (6.4.2.2).

— The program attempts to modify a string literal (6.4.5).

— The characters ',\, ", //,or/* occur in the sequence between the < and >
delimiters, or the characters',\,//,or/* occur in the sequence between the"
delimiters, in a header name preprocessing token (6.4.7).

— Between two sequence points, an object is modified more than once, or is modified
and the prior value is read other than to determine the value to be stored (6.5).

§J.2 Portability issues 491


ISO/IEC 9899:1999 (E) ©ISO/IEC

— An exceptional condition occurs during the evaluation of an expression (6.5).

— An object has its stored value accessed other than by an lvalue of an allowable type
(6.5).

— An attempt is made to modify the result of a function call, a conditional operator, an
assignment operator, or a comma operator, or to access it after the next sequence
point (6.5.2.2, 6.5.15, 6.5.16, 6.5.17).

— For a call to a function without a function prototype in scope, the number of
arguments does not equal the number of parameters (6.5.2.2).

— For call to a function without a function prototype in scope where the function is
defined with a function prototype, either the prototype ends with an ellipsis or the
types of the arguments after promotion are not compatible with the types of the
parameters (6.5.2.2).

— For a call to a function without a function prototype in scope where the function is not
defined with a function prototype, the types of the arguments after promotion are not
compatible with those of the parameters after promotion (with certain exceptions)
(6.5.2.2).

— A function is defined with a type that is not compatible with the type (of the
expression) pointed to by the expression that denotes the called function (6.5.2.2).

— The operand of the unary*operator has an invalid value (6.5.3.2).

— A pointer is converted to other than an integer or pointer type (6.5.4).

— The value of the second operand of the/or%operator is zero (6.5.5).

— Addition or subtraction of a pointer into, or just beyond, an array object and an
integer type produces a result that does not point into, or just beyond, the same array
object (6.5.6).

— Addition or subtraction of a pointer into, or just beyond, an array object and an
integer type produces a result that points just beyond the array object and is used as
the operand of a unary*operator that is evaluated (6.5.6).

— Pointers that do not point into, or just beyond, the same array object are subtracted
(6.5.6).

— An array subscript is out of range, even if an object is apparently accessible with the
given subscript (as in the lvalue expressiona[1][7] given the declaration int
a[4][5]) (6.5.6).

— The result of subtracting two pointers is not representable in an object of type
ptrdiff_t(6.5.6).

492 Portability issues §J.2


©ISO/IEC ISO/IEC 9899:1999 (E)

— An expression is shifted by a negative number or by an amount greater than or equal
to the width of the promoted expression (6.5.7).

— An expression having signed promoted type is left-shifted and either the value of the
expression is negative or the result of shifting would be not be representable in the
promoted type (6.5.7).

— Pointers that do not point to the same aggregate or union (nor just beyond the same
array object) are compared using relational operators (6.5.8).

— An object is assigned to an inexactly overlapping object or to an exactly overlapping
object with incompatible type (6.5.16.1).

— An expression that is required to be an integer constant expression does not have an
integer type; has operands that are not integer constants, enumeration constants,
character constants, sizeof expressions whose results are integer constants, or
immediately-cast floating constants; or contains casts (outside operands tosizeof
operators) other than conversions of arithmetic types to integer types (6.6).

— A constant expression in an initializer is not, or does not evaluate to, one of the
following: an arithmetic constant expression, a null pointer constant, an address
constant, or an address constant for an object type plus or minus an integer constant
expression (6.6).

— An arithmetic constant expression does not have arithmetic type; has operands that
are not integer constants, floating constants, enumeration constants, character
constants, orsizeofexpressions; or contains casts (outside operands tosizeof
operators) other than conversions of arithmetic types to arithmetic types (6.6).

— The value of an object is accessed by an array-subscript[], member-access.or−>,
address&, or indirection*operator or a pointer cast in creating an address constant
(6.6).
— An identifier for an object is declared with no linkage and the type of the object is
incomplete after its declarator, or after its init-declarator if it has an initializer (6.7).
— A function is declared at block scope with an explicit storage-class specifier other
thanextern(6.7.1).
— A structure or union is defined as containing no named members (6.7.2.1).
— An attempt is made to access, or generate a pointer to just past, a flexible array
member of a structure when the referenced object provides no elements for that array
(6.7.2.1).
— When the complete type is needed, an incomplete structure or union type is not
completed in the same scope by another declaration of the tag that defines the content
(6.7.2.3).

```
§J.2 Portability issues 493
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— An attempt is made to modify an object defined with a const-qualified type through
use of an lvalue with non-const-qualified type (6.7.3).

— An attempt is made to refer to an object defined with a volatile-qualified type through
use of an lvalue with non-volatile-qualified type (6.7.3).

— The specification of a function type includes any type qualifiers (6.7.3).

— Two qualified types that are required to be compatible do not have the identically
qualified version of a compatible type (6.7.3).

— An object which has been modified is accessed through a restrict-qualified pointer to
a const-qualified type, or through a restrict-qualified pointer and another pointer that
are not both based on the same object (6.7.3.1).

— A restrict-qualified pointer is assigned a value based on another restricted pointer
whose associated block neither began execution before the block associated with this
pointer, nor ended before the assignment (6.7.3.1).

— A function with external linkage is declared with aninlinefunction specifier, but is
not also defined in the same translation unit (6.7.4).

— Two pointer types that are required to be compatible are not identically qualified, or
are not pointers to compatible types (6.7.5.1).

— The size expression in an array declaration is not a constant expression and evaluates
at program execution time to a nonpositive value (6.7.5.2).

— In a context requiring two array types to be compatible, they do not have compatible
element types, or their size specifiers evaluate to unequal values (6.7.5.2).

— A declaration of an array parameter includes the keywordstaticwithin the[and
]and the corresponding argument does not provide access to the first element of an
array with at least the specified number of elements (6.7.5.3).

— A storage-class specifier or type qualifier modifies the keywordvoidas a function
parameter type list (6.7.5.3).

— In a context requiring two function types to be compatible, they do not have
compatible return types, or their parameters disagree in use of the ellipsis terminator
or the number and type of parameters (after default argument promotion, when there
is no parameter type list or when one type is specified by a function definition with an
identifier list) (6.7.5.3).

— The value of an unnamed member of a structure or union is used (6.7.8).

— The initializer for a scalar is neither a single expression nor a single expression
enclosed in braces (6.7.8).

494 Portability issues §J.2


©ISO/IEC ISO/IEC 9899:1999 (E)

— The initializer for a structure or union object that has automatic storage duration is
neither an initializer list nor a single expression that has compatible structure or union
type (6.7.8).

— The initializer for an aggregate or union, other than an array initialized by a string
literal, is not a brace-enclosed list of initializers for its elements or members (6.7.8).

— An identifier with external linkage is used, but in the program there does not exist
exactly one external definition for the identifier, or the identifier is not used and there
exist multiple external definitions for the identifier (6.9).

— A function definition includes an identifier list, but the types of the parameters are not
declared in a following declaration list (6.9.1).

— An adjusted parameter type in a function definition is not an object type (6.9.1).

— A function that accepts a variable number of arguments is defined without a
parameter type list that ends with the ellipsis notation (6.9.1).

— The}that terminates a function is reached, and the value of the function call is used
by the caller (6.9.1).

— An identifier for an object with internal linkage and an incomplete type is declared
with a tentative definition (6.9.2).

— The token defined is generated during the expansion of a #if or #elif
preprocessing directive, or the use of thedefinedunary operator does not match
one of the two specified forms prior to macro replacement (6.10.1).

— The#includepreprocessing directive that results after expansion does not match
one of the two header name forms (6.10.2).

— The character sequence in an#includepreprocessing directive does not start with a
letter (6.10.2).

— There are sequences of preprocessing tokens within the list of macro arguments that
would otherwise act as preprocessing directives (6.10.3).

— The result of the preprocessing operator # is not a valid character string literal
(6.10.3.2).

— The result of the preprocessing operator ## is not a valid preprocessing token
(6.10.3.3).

— The#linepreprocessing directive that results after expansion does not match one of
the two well-defined forms, or its digit sequence specifies zero or a number greater
than 2147483647 (6.10.4).

§J.2 Portability issues 495


ISO/IEC 9899:1999 (E) ©ISO/IEC

— A non-STDC #pragma preprocessing directive that is documented as causing
translation failure or some other form of undefined behavior is encountered (6.10.6).

—A#pragma STDCpreprocessing directive does not match one of the well-defined
forms (6.10.6).

— The name of a predefined macro, or the identifierdefined, is the subject of a
#defineor#undefpreprocessing directive (6.10.8).

— An attempt is made to copy an object to an overlapping object by use of a library
function, other than as explicitly allowed (e.g.,memmove) (clause 7).

— A file with the same name as one of the standard headers, not provided as part of the
implementation, is placed in any of the standard places that are searched for included
source files (7.1.2).

— A header is included within an external declaration or definition (7.1.2).

— A function, object, type, or macro that is specified as being declared or defined by
some standard header is used before any header that declares or defines it is included
(7.1.2).

— A standard header is included while a macro is defined with the same name as a
keyword (7.1.2).

— The program attempts to declare a library function itself, rather than via a standard
header, but the declaration does not have external linkage (7.1.2).

— The program declares or defines a reserved identifier, other than as allowed by 7.1.4
(7.1.3).

— The program removes the definition of a macro whose name begins with an
underscore and either an uppercase letter or another underscore (7.1.3).

— An argument to a library function has an invalid value or a type not expected by a
function with variable number of arguments (7.1.4).

— The pointer passed to a library function array parameter does not have a value such
that all address computations and object accesses are valid (7.1.4).

— The macro definition ofassertis suppressed in order to access an actual function
(7.2).

— The argument to theassertmacro does not have a scalar type (7.2).

— TheCX_LIMITED_RANGE,FENV_ACCESS,orFP_CONTRACTpragma is used in
any context other than outside all external declarations or preceding all explicit
declarations and statements inside a compound statement (7.3.4, 7.6.1, 7.12.2).

496 Portability issues §J.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— The value of an argument to a character handling function is neither equal to the value
ofEOFnor representable as anunsigned char(7.4).
— A macro definition oferrnois suppressed in order to access an actual object, or the
program defines an identifier with the nameerrno(7.5).
— Part of the program tests floating-point status flags, sets floating-point control modes,
or runs under non-default mode settings, but was translated with the state for the
FENV_ACCESSpragma ‘‘off’’ (7.6.1).
— The exception-mask argument for one of the functions that provide access to the
floating-point status flags has a nonzero value not obtained by bitwiseOR of the
floating-point exception macros (7.6.2).
— Thefesetexceptflagfunction is used to set floating-point status flags that were
not specified in the call to thefegetexceptflagfunction that provided the value
of the correspondingfexcept_tobject (7.6.2.4).
— The argument tofesetenvorfeupdateenvis neither an object set by a call to
fegetenvorfeholdexcept, nor is it an environment macro (7.6.4.3, 7.6.4.4).
— The value of the result of an integer arithmetic or conversion function cannot be
represented (7.8.2.1, 7.8.2.2, 7.8.2.3, 7.8.2.4, 7.20.6.1, 7.20.6.2, 7.20.1).
— The program modifies the string pointed to by the value returned by thesetlocale
function (7.11.1.1).
— The program modifies the structure pointed to by the value returned by the
localeconvfunction (7.11.2.1).
— A macro definition ofmath_errhandlingis suppressed or the program defines
an identifier with the namemath_errhandling(7.12).
— An argument to a floating-point classification or comparison macro is not of real
floating type (7.12.3, 7.12.14).
— A macro definition ofsetjmpis suppressed in order to access an actual function, or
the program defines an external identifier with the namesetjmp(7.13).
```
— An inv ocation of the setjmp macro occurs other than in an allowed context
(7.13.2.1).

— Thelongjmpfunction is invoked to restore a nonexistent environment (7.13.2.1).

— After alongjmp, there is an attempt to access the value of an object of automatic
storage class with non-volatile-qualified type, local to the function containing the
invocation of the corresponding setjmp macro, that was changed between the
setjmpinvocation andlongjmpcall (7.13.2.1).

§J.2 Portability issues 497


ISO/IEC 9899:1999 (E) ©ISO/IEC

— The program specifies an invalid pointer to a signal handler function (7.14.1.1).

— A signal handler returns when the signal corresponded to a computational exception
(7.14.1.1).

— A signal occurs as the result of calling theabortorraisefunction, and the signal
handler calls theraisefunction (7.14.1.1).

— A signal occurs other than as the result of calling theabortorraisefunction, and
the signal handler refers to an object with static storage duration other than by
assigning a value to an object declared asvolatile sig_atomic_t, or calls any
function in the standard library other than theabortfunction, the_Exitfunction,
or thesignalfunction (for the same signal number) (7.14.1.1).

— The value oferrnois referred to after a signal occurred other than as the result of
calling theabortorraisefunction and the corresponding signal handler obtained
aSIG_ERRreturn from a call to thesignalfunction (7.14.1.1).

— A signal is generated by an asynchronous signal handler (7.14.1.1).

— A function with a variable number of arguments attempts to access its varying
arguments other than through a properly declared and initializedva_listobject, or
before theva_startmacro is invoked (7.15, 7.15.1.1, 7.15.1.4).

— The macrova_argis invoked using the parameterapthat was passed to a function
that invoked the macrova_argwith the same parameter (7.15).

— A macro definition ofva_start,va_arg,va_copy,orva_endis suppressed in
order to access an actual function, or the program defines an external identifier with
the nameva_copyorva_end(7.15.1).

— Theva_startorva_copymacro is invoked without a corresponding invocation
of theva_endmacro in the same function, or vice versa (7.15.1, 7.15.1.2, 7.15.1.3,
7.15.1.4).

— The type parameter to theva_argmacro is not such that a pointer to an object of
that type can be obtained simply by postfixing a*(7.15.1.1).

— Theva_arg macro is invoked when there is no actual next argument, or with a
specified type that is not compatible with the promoted type of the actual next
argument, with certain exceptions (7.15.1.1).

— The va_copy orva_startmacro is called to initialize a va_list that was
previously initialized by either macro without an intervening invocation of the
va_endmacro for the sameva_list(7.15.1.2, 7.15.1.4).

— The parameter parmN of a va_start macro is declared with the register
storage class, with a function or array type, or with a type that is not compatible with
the type that results after application of the default argument promotions (7.15.1.4).

498 Portability issues §J.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— The member designator parameter of an offsetof macro is an invalid right
operand of the.operator for thetypeparameter, or designates a bit-field (7.17).
```
— The argument in an instance of one of the integer-constant macros is not a decimal,
octal, or hexadecimal constant, or it has a value that exceeds the limits for the
corresponding type (7.18.4).

— A byte input/output function is applied to a wide-oriented stream, or a wide character
input/output function is applied to a byte-oriented stream (7.19.2).

— Use is made of any portion of a file beyond the most recent wide character written to
a wide-oriented stream (7.19.2).

— The value of a pointer to a FILEobject is used after the associated file is closed
(7.19.3).

— The stream for thefflushfunction points to an input stream or to an update stream
in which the most recent operation was input (7.19.5.2).
— The string pointed to by themodeargument in a call to thefopenfunction does not
exactly match one of the specified character sequences (7.19.5.3).
— An output operation on an update stream is followed by an input operation without an
intervening call to thefflushfunction or a file positioning function, or an input
operation on an update stream is followed by an output operation with an intervening
call to a file positioning function (7.19.5.3).

— An attempt is made to use the contents of the array that was supplied in a call to the
setvbuffunction (7.19.5.6).

— There are insufficient arguments for the format in a call to one of the formatted
input/output functions, or an argument does not have an appropriate type (7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2).

— The format in a call to one of the formatted input/output functions or to the
strftimeorwcsftimefunction is not a valid multibyte character sequence that
begins and ends in its initial shift state (7.19.6.1, 7.19.6.2, 7.23.3.5, 7.24.2.1, 7.24.2.2,
7.24.5.1).

— In a call to one of the formatted output functions, a precision appears with a
conversion specifier other than those described (7.19.6.1, 7.24.2.1).

— A conversion specification for a formatted output function uses an asterisk to denote
an argument-supplied field width or precision, but the corresponding argument is not
provided (7.19.6.1, 7.24.2.1).

— A conversion specification for a formatted output function uses a#or 0 flag with a
conversion specifier other than those described (7.19.6.1, 7.24.2.1).

§J.2 Portability issues 499


ISO/IEC 9899:1999 (E) ©ISO/IEC

— A conversion specification for one of the formatted input/output functions uses a
length modifier with a conversion specifier other than those described (7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2).

—Ansconversion specifier is encountered by one of the formatted output functions,
and the argument is missing the null terminator (unless a precision is specified that
does not require null termination) (7.19.6.1, 7.24.2.1).

—Annconversion specification for one of the formatted input/output functions includes
any flags, an assignment-suppressing character, a field width, or a precision (7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2).

—A% conversion specifier is encountered by one of the formatted input/output
functions, but the complete conversion specification is not exactly %% (7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2).

— An inv alid conversion specification is found in the format for one of the formatted
input/output functions, or thestrftimeorwcsftimefunction (7.19.6.1, 7.19.6.2,
7.23.3.5, 7.24.2.1, 7.24.2.2, 7.24.5.1).

— The number of characters transmitted by a formatted output function is greater than
INT_MAX(7.19.6.1, 7.19.6.3, 7.19.6.8, 7.19.6.10).

— The result of a conversion by one of the formatted input functions cannot be
represented in the corresponding object, or the receiving object does not have an
appropriate type (7.19.6.2, 7.24.2.2).

—Ac, s,or[ conversion specifier is encountered by one of the formatted input
functions, and the array pointed to by the corresponding argument is not large enough
to accept the input sequence (and a null terminator if the conversion specifier issor
[) (7.19.6.2, 7.24.2.2).

—Ac,s,or[conversion specifier with anlqualifier is encountered by one of the
formatted input functions, but the input is not a valid multibyte character sequence
that begins in the initial shift state (7.19.6.2, 7.24.2.2).

— The input item for a%pconversion by one of the formatted input functions is not a
value converted earlier during the same program execution (7.19.6.2, 7.24.2.2).

— The vfprintf, vfscanf, vprintf, vscanf, vsnprintf, vsprintf,
vsscanf,vfwprintf, vfwscanf, vswprintf,vswscanf,vwprintf,or
vwscanffunction is called with an improperly initializedva_listargument, or
the argument is used (other than in an invocation ofva_end) after the function
returns (7.19.6.8, 7.19.6.9, 7.19.6.10, 7.19.6.11, 7.19.6.12, 7.19.6.13, 7.19.6.14,
7.24.2.5, 7.24.2.6, 7.24.2.7, 7.24.2.8, 7.24.2.9, 7.24.2.10).

500 Portability issues §J.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— The contents of the array supplied in a call to thefgets,gets,orfgetwsfunction
are used after a read error occurred (7.19.7.2, 7.19.7.7, 7.24.3.2).
— The file position indicator for a binary stream is used after a call to theungetc
function where its value was zero before the call (7.19.7.11).
— The file position indicator for a stream is used after an error occurred during a call to
thefreadorfwritefunction (7.19.8.1, 7.19.8.2).
— A partial element read by a call to thefreadfunction is used (7.19.8.1).
— Thefseekfunction is called for a text stream with a nonzero offset and either the
offset was not returned by a previous successful call to theftellfunction on a
stream associated with the same file orwhenceis notSEEK_SET(7.19.9.2).
— Thefsetposfunction is called to set a position that was not returned by a previous
successful call to thefgetposfunction on a stream associated with the same file
(7.19.9.3).
— A non-null pointer returned by a call to thecalloc,malloc,orreallocfunction
with a zero requested size is used to access an object (7.20.3).
— The value of a pointer that refers to space deallocated by a call to thefreeor
reallocfunction is used (7.20.3).
— The pointer argument to thefreeorreallocfunction does not match a pointer
earlier returned by calloc, malloc,orrealloc, or the space has been
deallocated by a call tofreeorrealloc(7.20.3.2, 7.20.3.4).
— The value of the object allocated by themallocfunction is used (7.20.3.3).
— The value of any bytes in a new object allocated by thereallocfunction beyond
the size of the old object are used (7.20.3.4).
— The program executes more than one call to theexitfunction (7.20.4.3).
— During the call to a function registered with theatexitfunction, a call is made to
the longjmp function that would terminate the call to the registered function
(7.20.4.3).
— The string set up by thegetenvorstrerrorfunction is modified by the program
(7.20.4.5, 7.21.6.2).
```
— A command is executed through thesystemfunction in a way that is documented as
causing termination or some other form of undefined behavior (7.20.4.6).

— A searching or sorting utility function is called with an invalid pointer argument, even
if the number of elements is zero (7.20.5).

§J.2 Portability issues 501


ISO/IEC 9899:1999 (E) ©ISO/IEC

— The comparison function called by a searching or sorting utility function alters the
contents of the array being searched or sorted, or returns ordering values
inconsistently (7.20.5).

— The array being searched by the bsearchfunction does not have its elements in
proper order (7.20.5.1).

— The current conversion state is used by a multibyte/wide character conversion
function after changing theLC_CTYPEcategory (7.20.7).

— A string or wide string utility function is instructed to access an array beyond the end
of an object (7.21.1, 7.24.4).

— A string or wide string utility function is called with an invalid pointer argument, even
if the length is zero (7.21.1, 7.24.4).

— The contents of the destination array are used after a call to the strxfrm,
strftime,wcsxfrm,orwcsftimefunction in which the specified length was
too small to hold the entire null-terminated result (7.21.4.5, 7.23.3.5, 7.24.4.4.4,
7.24.5.1).

— The first argument in the very first call to thestrtokorwcstokis a null pointer
(7.21.5.8, 7.24.4.5.7).

— The type of an argument to a type-generic macro is not compatible with the type of
the corresponding parameter of the selected function (7.22).

— A complex argument is supplied for a generic parameter of a type-generic macro that
has no corresponding complex function (7.22).

— The argument corresponding to ansspecifier without anlqualifier in a call to the
fwprintf function does not point to a valid multibyte character sequence that
begins in the initial shift state (7.24.2.11).

— In a call to thewcstokfunction, the object pointed to byptrdoes not have the
value stored by the previous call for the same wide string (7.24.4.5.7).

—Anmbstate_tobject is used inappropriately (7.24.6).

— The value of an argument of typewint_tto a wide character classification or case
mapping function is neither equal to the value of WEOF nor representable as a
wchar_t(7.25.1).

— Theiswctypefunction is called using a differentLC_CTYPEcategory from the
one in effect for the call to the wctype function that returned the description
(7.25.2.2.1).

— Thetowctransfunction is called using a differentLC_CTYPEcategory from the
one in effect for the call to the wctrans function that returned the description
(7.25.3.2.1).

502 Portability issues §J.2


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### J.3 Implementation-defined behavior

1 A conforming implementation is required to document its choice of behavior in each of
the areas listed in this subclause. The following are implementation-defined:

##### J.3.1 Translation

1 — How a diagnostic is identified (3.10, 5.1.1.3).

```
— Whether each nonempty sequence of white-space characters other than new-line is
retained or replaced by one space character in translation phase 3 (5.1.1.2).
```
##### J.3.2 Environment

1 — The mapping between physical source file multibyte characters and the source
character set in translation phase 1 (5.1.1.2).
— The name and type of the function called at program startup in a freestanding
environment (5.1.2.1).
— The effect of program termination in a freestanding environment (5.1.2.1).
— An alternative manner in which themainfunction may be defined (5.1.2.2.1).
— The values given to the strings pointed to by theargvargument tomain(5.1.2.2.1).
— What constitutes an interactive device (5.1.2.3).
— The set of signals, their semantics, and their default handling (7.14).
— Signal values other than SIGFPE, SIGILL, and SIGSEGV that correspond to a
computational exception (7.14.1.1).
— Signals for which the equivalent of signal(sig, SIG_IGN);is executed at
program startup (7.14.1.1).
— The set of environment names and the method for altering the environment list used
by thegetenvfunction (7.20.4.5).
— The manner of execution of the string by thesystemfunction (7.20.4.6).

##### J.3.3 Identifiers

1 — Which additional multibyte characters may appear in identifiers and their
correspondence to universal character names (6.4.2).
— The number of significant initial characters in an identifier (5.2.4.1, 6.4.2).

```
§J.3.3 Portability issues 503
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### J.3.4 Characters

1 — The number of bits in a byte (3.6).

```
— The values of the members of the execution character set (5.2.1).
— The unique value of the member of the execution character set produced for each of
the standard alphabetic escape sequences (5.2.2).
— The value of acharobject into which has been stored any character other than a
member of the basic execution character set (6.2.5).
— Which ofsigned charorunsigned charhas the same range, representation,
and behavior as ‘‘plain’’char(6.2.5, 6.3.1.1).
— The mapping of members of the source character set (in character constants and string
literals) to members of the execution character set (6.4.4.4, 5.1.1.2).
— The value of an integer character constant containing more than one character or
containing a character or escape sequence that does not map to a single-byte
execution character (6.4.4.4).
— The value of a wide character constant containing more than one multibyte character,
or containing a multibyte character or escape sequence not represented in the
extended execution character set (6.4.4.4).
— The current locale used to convert a wide character constant consisting of a single
multibyte character that maps to a member of the extended execution character set
into a corresponding wide character code (6.4.4.4).
— The current locale used to convert a wide string literal into corresponding wide
character codes (6.4.5).
— The value of a string literal containing a multibyte character or escape sequence not
represented in the execution character set (6.4.5).
```
##### J.3.5 Integers

1 — Any extended integer types that exist in the implementation (6.2.5).

```
— Whether signed integer types are represented using sign and magnitude, two’s
complement, or one’s complement, and whether the extraordinary value is a trap
representation or an ordinary value (6.2.6.2).
— The rank of any extended integer type relative to another extended integer type with
the same precision (6.3.1.1).
— The result of, or the signal raised by, converting an integer to a signed integer type
when the value cannot be represented in an object of that type (6.3.1.3).
```
```
504 Portability issues §J.3.5
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— The results of some bitwise operations on signed integers (6.5).
```
##### J.3.6 Floating point

1 — The accuracy of the floating-point operations and of the library functions in
<math.h>and<complex.h>that return floating-point results (5.2.4.2.2).
— The rounding behaviors characterized by non-standard values of FLT_ROUNDS
(5.2.4.2.2).
— The evaluation methods characterized by non-standard negative values of
FLT_EVAL_METHOD(5.2.4.2.2).
— The direction of rounding when an integer is converted to a floating-point number that
cannot exactly represent the original value (6.3.1.4).
— The direction of rounding when a floating-point number is converted to a narrower
floating-point number (6.3.1.5).
— How the nearest representable value or the larger or smaller representable value
immediately adjacent to the nearest representable value is chosen for certain floating
constants (6.4.4.2).
— Whether and how floating expressions are contracted when not disallowed by the
FP_CONTRACTpragma (6.5).
— The default state for theFENV_ACCESSpragma (7.6.1).
— Additional floating-point exceptions, rounding modes, environments, and
classifications, and their macro names (7.6, 7.12).
— The default state for theFP_CONTRACTpragma (7.12.2).
— Whether the ‘‘inexact’’ floating-point exception can be raised when the rounded result
actually does equal the mathematical result in an IEC 60559 conformant
implementation (F.9).
— Whether the ‘‘underflow’’ (and ‘‘inexact’’) floating-point exception can be raised
when a result is tiny but not inexact in an IEC 60559 conformant implementation
(F.9).

```
§J.3.6 Portability issues 505
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### J.3.7 Arrays and pointers

1 — The result of converting a pointer to an integer or vice versa (6.3.2.3).

```
— The size of the result of subtracting two pointers to elements of the same array
(6.5.6).
```
##### J.3.8 Hints

1 — The extent to which suggestions made by using the register storage-class
specifier are effective (6.7.1).
— The extent to which suggestions made by using theinlinefunction specifier are
effective (6.7.4).

##### J.3.9 Structures, unions, enumerations, and bit-fields

1 — Whether a ‘‘plain’’intbit-field is treated as a signed int bit-field or as an
unsigned intbit-field (6.7.2, 6.7.2.1).
— Allowable bit-field types other than_Bool,signed int, andunsigned int
(6.7.2.1).
— Whether a bit-field can straddle a storage-unit boundary (6.7.2.1).
— The order of allocation of bit-fields within a unit (6.7.2.1).
— The alignment of non-bit-field members of structures (6.7.2.1). This should present
no problem unless binary data written by one implementation is read by another.
— The integer type compatible with each enumerated type (6.7.2.2).

##### J.3.10 Qualifiers

1 — What constitutes an access to an object that has volatile-qualified type (6.7.3).

##### J.3.11 Preprocessing directives

1 — How sequences in both forms of header names are mapped to headers or external
source file names (6.4.7).
— Whether the value of a character constant in a constant expression that controls
conditional inclusion matches the value of the same character constant in the
execution character set (6.10.1).
— Whether the value of a single-character character constant in a constant expression
that controls conditional inclusion may have a neg ative value (6.10.1).
— The places that are searched for an included<>delimited header, and how the places
are specified or the header is identified (6.10.2).

```
506 Portability issues §J.3.11
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— How the named source file is searched for in an included ""delimited header
(6.10.2).
— The method by which preprocessing tokens (possibly resulting from macro
expansion) in a#includedirective are combined into a header name (6.10.2).
— The nesting limit for#includeprocessing (6.10.2).
— Whether the #operator inserts a\ character before the\ character that begins a
universal character name in a character constant or string literal (6.10.3.2).
— The behavior on each recognized non-STDC #pragmadirective (6.10.6).
— The definitions for __DATE_ _and __TIME_ _ when respectively, the date and
time of translation are not available (6.10.8).
```
##### J.3.12 Library functions

1 — Any library facilities available to a freestanding program, other than the minimal set
required by clause 4 (5.1.2.1).
— The format of the diagnostic printed by theassertmacro (7.2.1.1).
— The representation of the floating-point status flags stored by the
fegetexceptflagfunction (7.6.2.2).
— Whether the feraiseexcept function raises the ‘‘inexact’’ floating-point
exception in addition to the ‘‘overflow’’ or ‘‘underflow’’ floating-point exception
(7.6.2.3).
— Strings other than"C"and""that may be passed as the second argument to the
setlocalefunction (7.11.1.1).
— The types defined for float_t and double_t when the value of the
FLT_EVAL_METHODmacro is less than 0 or greater than 2 (7.12).
— Domain errors for the mathematics functions, other than those required by this
International Standard (7.12.1).
— The values returned by the mathematics functions on domain errors (7.12.1).
— The values returned by the mathematics functions on underflow range errors, whether
errno is set to the value of the macro ERANGE when the integer expression
math_errhandling & MATH_ERRNOis nonzero, and whether the ‘‘underflow’’
floating-point exception is raised when the integer expressionmath_errhandling
& MATH_ERREXCEPTis nonzero. (7.12.1).
— Whether a domain error occurs or zero is returned when anfmodfunction has a
second argument of zero (7.12.10.1).

```
§J.3.12 Portability issues 507
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

— The base-2 logarithm of the modulus used by theremquofunctions in reducing the
quotient (7.12.10.3).

— Whether the equivalent ofsignal(sig, SIG_DFL);is executed prior to the call
of a signal handler, and, if not, the blocking of signals that is performed (7.14.1.1).

— The null pointer constant to which the macroNULLexpands (7.17).

— Whether the last line of a text stream requires a terminating new-line character
(7.19.2).

— Whether space characters that are written out to a text stream immediately before a
new-line character appear when read in (7.19.2).

— The number of null characters that may be appended to data written to a binary
stream (7.19.2).

— Whether the file position indicator of an append-mode stream is initially positioned at
the beginning or end of the file (7.19.3).

— Whether a write on a text stream causes the associated file to be truncated beyond that
point (7.19.3).

— The characteristics of file buffering (7.19.3).

— Whether a zero-length file actually exists (7.19.3).

— The rules for composing valid file names (7.19.3).

— Whether the same file can be simultaneously open multiple times (7.19.3).

— The nature and choice of encodings used for multibyte characters in files (7.19.3).

— The effect of theremovefunction on an open file (7.19.4.1).

— The effect if a file with the new name exists prior to a call to therenamefunction
(7.19.4.2).

— Whether an open temporary file is removed upon abnormal program termination
(7.19.4.3).

— Which changes of mode are permitted (if any), and under what circumstances
(7.19.5.4).

— The style used to print an infinity or NaN, and the meaning of any n-char or n-wchar
sequence printed for a NaN (7.19.6.1, 7.24.2.1).

— The output for%p conversion in thefprintfor fwprintffunction (7.19.6.1,
7.24.2.1).

— The interpretation of a-character that is neither the first nor the last character, nor
the second where a^character is the first, in the scanlist for%[conversion in the
fscanforfwscanffunction (7.19.6.2, 7.24.2.1).

508 Portability issues §J.3.12


```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
```
— The set of sequences matched by a %p conversion and the interpretation of the
corresponding input item in thefscanforfwscanffunction (7.19.6.2, 7.24.2.2).
— The value to which the macroerrnois set by thefgetpos,fsetpos,orftell
functions on failure (7.19.9.1, 7.19.9.3, 7.19.9.4).
— The meaning of any n-char or n-wchar sequence in a string representing a NaN that is
converted by thestrtod,strtof,strtold,wcstod,wcstof,orwcstold
function (7.20.1.3, 7.24.4.1.1).
— Whether or not thestrtod,strtof,strtold,wcstod,wcstof,orwcstold
function setserrnotoERANGEwhen underflow occurs (7.20.1.3, 7.24.4.1.1).
— Whether thecalloc,malloc, andreallocfunctions return a null pointer or a
pointer to an allocated object when the size requested is zero (7.20.3).
— Whether open streams with unwritten buffered data are flushed, open streams are
closed, or temporary files are removed when theabortor_Exitfunction is called
(7.20.4.1, 7.20.4.4).
— The termination status returned to the host environment by theabort,exit,or
_Exitfunction (7.20.4.1, 7.20.4.3, 7.20.4.4).
— The value returned by thesystemfunction when its argument is not a null pointer
(7.20.4.6).
— The local time zone and Daylight Saving Time (7.23.1).
— The range and precision of times representable inclock_tandtime_t(7.23).
— The era for theclockfunction (7.23.2.1).
```
— The replacement string for the %Z specifier to the strftime, and wcsftime
functions in the"C"locale (7.23.3.5, 7.24.5.1).

— Whether or when the trigonometric, hyperbolic, base-e exponential, base-e
logarithmic, error, and log gamma functions raise the ‘‘inexact’’ floating-point
exception in an IEC 60559 conformant implementation (F.9).

— Whether the functions in <math.h> honor the rounding direction mode in an
IEC 60559 conformant implementation (F.9).

§J.3.12 Portability issues 509


```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### J.3.13 Architecture

1 — The values or expressions assigned to the macros specified in the headers
<float.h>,<limits.h>, and<stdint.h>(5.2.4.2, 7.18.2, 7.18.3).
— The number, order, and encoding of bytes in any object (when not explicitly specified
in this International Standard) (6.2.6.1).
— The value of the result of thesizeofoperator (6.5.3.4).

##### J.4 Locale-specific behavior

1 The following characteristics of a hosted environment are locale-specific and are required
to be documented by the implementation:
— Additional members of the source and execution character sets beyond the basic
character set (5.2.1).
— The presence, meaning, and representation of additional multibyte characters in the
execution character set beyond the basic character set (5.2.1.2).
— The shift states used for the encoding of multibyte characters (5.2.1.2).
— The direction of writing of successive printing characters (5.2.2).
— The decimal-point character (7.1.1).
— The set of printing characters (7.4, 7.25.2).
— The set of control characters (7.4, 7.25.2).
— The sets of characters tested for by theisalpha,isblank,islower,ispunct ,
isspace, isupper, iswalpha, iswblank, iswlower, iswpunct ,
iswspace,oriswupper functions (7.4.1.2, 7.4.1.3, 7.4.1.7, 7.4.1.9, 7.4.1.10,
7.4.1.11, 7.25.2.1.2, 7.25.2.1.3, 7.25.2.1.7, 7.25.2.1.9, 7.25.2.1.10, 7.25.2.1.11).
— The native environment (7.11.1.1).
— Additional subject sequences accepted by the numeric conversion functions (7.20.1,
7.24.4.1).
— The collation sequence of the execution character set (7.21.4.3, 7.24.4.4.2).
— The contents of the error message strings set up by the strerror function
(7.21.6.2).
— The formats for time and date (7.23.3.5, 7.24.5.1).
— Character mappings that are supported by thetowctransfunction (7.25.1).
— Character classifications that are supported by theiswctypefunction (7.25.1).

```
510 Portability issues §J.4
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### J.5 Common extensions

1 The following extensions are widely used in many systems, but are not portable to all
implementations. The inclusion of any extension that may cause a strictly conforming
program to become invalid renders an implementation nonconforming. Examples of such
extensions are new keywords, extra library functions declared in standard headers, or
predefined macros with names that do not begin with an underscore.

##### J.5.1 Environment arguments

1 In a hosted environment, themainfunction receives a third argument,char *envp[],
that points to a null-terminated array of pointers tochar, each of which points to a string
that provides information about the environment for this execution of the program
(5.1.2.2.1).

##### J.5.2 Specialized identifiers

1 Characters other than the underscore_, letters, and digits, that are not part of the basic
source character set (such as the dollar sign$, or characters in national character sets)
may appear in an identifier (6.4.2).

##### J.5.3 Lengths and cases of identifiers

1 All characters in identifiers (with or without external linkage) are significant (6.4.2).

##### J.5.4 Scopes of identifiers

1 A function identifier, or the identifier of an object the declaration of which contains the
keywordextern, has file scope (6.2.1).

##### J.5.5 Writable string literals

1 String literals are modifiable (in which case, identical string literals should denote distinct
objects) (6.4.5).

##### J.5.6 Other arithmetic types

1 Additional arithmetic types, such as __int128 or double double, and their
appropriate conversions are defined (6.2.5, 6.3.1). Additional floating types may have
more range or precision thanlong double, may be used for evaluating expressions of
other floating types, and may be used to definefloat_tordouble_t.

```
§J.5.6 Portability issues 511
```

```
ISO/IEC 9899:1999 (E) ©ISO/IEC
```
##### J.5.7 Function pointer casts

1 A pointer to an object or tovoidmay be cast to a pointer to a function, allowing data to
be invoked as a function (6.5.4).

2 A pointer to a function may be cast to a pointer to an object or tovoid, allowing a
function to be inspected or modified (for example, by a debugger) (6.5.4).

##### J.5.8 Extended bit-field types

1 A bit-field may be declared with a type other than _Bool, unsigned int,or
signed int, with an appropriate maximum width (6.7.2.1).

##### J.5.9 Thefortrankeyword

1 Thefortranfunction specifier may be used in a function declaration to indicate that
calls suitable for FORTRAN should be generated, or that a different representation for the
external name is to be generated (6.7.4).

##### J.5.10 Theasmkeyword

1 Theasmkeyword may be used to insert assembly language directly into the translator
output (6.8). The most common implementation is via a statement of the form:
asm ( character-string-literal );

##### J.5.11 Multiple external definitions

1 There may be more than one external definition for the identifier of an object, with or
without the explicit use of the keywordextern; if the definitions disagree, or more than
one is initialized, the behavior is undefined (6.9.2).

##### J.5.12 Predefined macro names

1 Macro names that do not begin with an underscore, describing the translation and
execution environments, are defined by the implementation before translation begins
(6.10.8).

##### J.5.13 Floating-point status flags

1 If any floating-point status flags are set on normal termination after all calls to functions
registered by theatexitfunction have been made (see 7.20.4.3), the implementation
writes some diagnostics indicating the fact to thestderrstream, if it is still open,

```
512 Portability issues §J.5.13
```

```
©ISO/IEC ISO/IEC 9899:1999 (E)
```
##### J.5.14 Extra arguments for signal handlers

1 Handlers for specific signals are called with extra arguments in addition to the signal
number (7.14.1.1).

##### J.5.15 Additional stream types and file-opening modes

1 Additional mappings from files to streams are supported (7.19.2).

2 Additional file-opening modes may be specified by characters appended to the mode
argument of thefopenfunction (7.19.5.3).

##### J.5.16 Defined file position indicator

1 The file position indicator is decremented by each successful call to the ungetcor
ungetwcfunction for a text stream, except if its value was zero before a call (7.19.7.11,
7.24.3.10).

##### J.5.17 Math error reporting

1 Functions declared in<complex.h>and <math.h>raiseSIGFPEto report errors
instead of, or in addition to, setting errno or raising floating-point exceptions (7.3,
7.12).

```
§J.5.17 Portability issues 513
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

#### Bibliography

1. ‘‘The C Reference Manual’’ by Dennis M. Ritchie, a version of which was
    published inThe C Programming Languageby Brian W. Kernighan and Dennis
    M. Ritchie, Prentice-Hall, Inc., (1978). Copyright owned by AT&T.
2. 1984 /usr/group Standardby the /usr/group Standards Committee, Santa Clara,
    California, USA, November 1984.
3. ANSI X3/TR−1−82 (1982), American National Dictionary for Information
    Processing Systems, Information Processing Systems Technical Report.
4. ANSI/IEEE 754−1985, American National Standard for Binary Floating-Point
    Arithmetic.
5. ANSI/IEEE 854−1988, American National Standard for Radix-Independent
    Floating-Point Arithmetic.
6. IEC 60559:1989, Binary floating-point arithmetic for microprocessor systems,
    second edition(previously designated IEC 559:1989).
7. ISO 31−11:1992, Quantities and units — Part 11: Mathematical signs and
    symbols for use in the physical sciences and technology.
8. ISO/IEC 646:1991,Information technology —ISO7-bit coded character set for
    information interchange.
9. ISO/IEC 2382−1:1993, Information technology — Vocabulary — Part 1:
    Fundamental terms.
10. ISO 4217:1995,Codes for the representation of currencies and funds.
11. ISO 8601:1988, Data elements and interchange formats — Information
interchange — Representation of dates and times.
12. ISO/IEC 9899:1990,Programming languages — C.
13. ISO/IEC 9899/COR1:1994,Technical Corrigendum 1.
14. ISO/IEC 9899/COR2:1996,Technical Corrigendum 2.
15. ISO/IEC 9899/AMD1:1995,Amendment 1 to ISO/IEC 9899:1990 C Integrity.
16. ISO/IEC 9945−2:1993, Information technology — Portable Operating System
Interface (POSIX) — Part 2: Shell and Utilities.
17. ISO/IEC TR 10176:1998, Information technology — Guidelines for the
preparation of programming language standards.

514 Bibliography


©ISO/IEC ISO/IEC 9899:1999 (E)

18. ISO/IEC 10646-1:1993, Information technology — Universal Multiple-Octet
    Coded Character Set (UCS) — Part 1: Architecture and Basic Multilingual Plane.
19. ISO/IEC 10646-1/COR1:1996, Technical Corrigendum 1 to
    ISO/IEC 10646-1:1993.
20. ISO/IEC 10646-1/COR2:1998, Technical Corrigendum 2 to
    ISO/IEC 10646-1:1993.
21. ISO/IEC 10646-1/AMD1:1996, Amendment 1 to ISO/IEC 10646-1:1993
    Tr ansformation Format for 16 planes of group 00 (UTF-16).
22. ISO/IEC 10646-1/AMD2:1996, Amendment 2 to ISO/IEC 10646-1:1993 UCS
    Tr ansformation Format 8 (UTF-8).
23. ISO/IEC 10646-1/AMD3:1996,Amendment 3 to ISO/IEC 10646-1:1993.
24. ISO/IEC 10646-1/AMD4:1996,Amendment 4 to ISO/IEC 10646-1:1993.
25. ISO/IEC 10646-1/AMD5:1998,Amendment 5 to ISO/IEC 10646-1:1993 Hangul
    syllables.
26. ISO/IEC 10646-1/AMD6:1997,Amendment 6 to ISO/IEC 10646-1:1993 Tibetan.
27. ISO/IEC 10646-1/AMD7:1997, Amendment 7 to ISO/IEC 10646-1:1993 33
    additional characters.
28. ISO/IEC 10646-1/AMD8:1997,Amendment 8 to ISO/IEC 10646-1:1993.
29. ISO/IEC 10646-1/AMD9:1997, Amendment 9 to ISO/IEC 10646-1:1993
    Identifiers for characters.
30. ISO/IEC 10646-1/AMD10:1998, Amendment 10 to ISO/IEC 10646-1:1993
    Ethiopic.
31. ISO/IEC 10646-1/AMD11:1998, Amendment 11 to ISO/IEC 10646-1:1993
    Unified Canadian Aboriginal Syllabics.
32. ISO/IEC 10646-1/AMD12:1998, Amendment 12 to ISO/IEC 10646-1:1993
    Cherokee.
33. ISO/IEC 10967−1:1994, Information technology — Language independent
    arithmetic — Part 1: Integer and floating point arithmetic.

```
Bibliography 515
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

516 Bibliography


©ISO/IEC ISO/IEC 9899:1999 (E)

#### Index

x,3.18
x,3.19
!(logical negation operator),6.5.3.3
!=(inequality operator),6.5.9
#operator,6.10.3.2
#preprocessing directive,6.10.7
#punctuator,6.10
##operator,6.10.3.3
#definepreprocessing directive,6.10.3
#elifpreprocessing directive,6.10.1
#elsepreprocessing directive,6.10.1
#endifpreprocessing directive,6.10.1
#errorpreprocessing directive, 4,6.10.5
#ifpreprocessing directive, 5.2.4.2.1, 5.2.4.2.2,
6.10.1, 7.1.4
#ifdefpreprocessing directive,6.10.1
#ifndefpreprocessing directive,6.10.1
#includepreprocessing directive, 5.1.1.2,
6.10.2
#linepreprocessing directive,6.10.4
#pragmapreprocessing directive,6.10.6
#undefpreprocessing directive,6.10.3.5, 7.1.3,
7.1.4
%(remainder operator),6.5.5
%:(alternative spelling of#),6.4.6
%:%:(alternative spelling of##),6.4.6
%=(remainder assignment operator),6.5.16.2
%>(alternative spelling of}),6.4.6
&(address operator), 6.3.2.1,6.5.3.2
&(bitwiseANDoperator),6.5.10
&&(logicalANDoperator),6.5.13
&=(bitwiseANDassignment operator),6.5.16.2
''(space character), 5.1.1.2,5.2.1, 6.4, 7.4.1.3,
7.4.1.10, 7.25.2.1.3
()(cast operator),6.5.4
()(function-call operator),6.5.2.2
()(parentheses punctuator), 6.7.5.3, 6.8.4, 6.8.5
(){}(compound-literal operator),6.5.2.5
*(asterisk punctuator), 6.7.5.1, 6.7.5.2
*(indirection operator), 6.5.2.1,6.5.3.2
*(multiplication operator),6.5.5, F.3, G.5.1
*=(multiplication assignment operator),6.5.16.2
+(addition operator), 6.5.2.1, 6.5.3.2,6.5.6, F.3,
G.5.2
+(unary plus operator),6.5.3.3
++(postfix increment operator), 6.3.2.1,6.5.2.4
++(prefix increment operator), 6.3.2.1,6.5.3.1
+=(addition assignment operator),6.5.16.2
,(comma operator),6.5.17

```
,(comma punctuator), 6.5.2, 6.7, 6.7.2.1, 6.7.2.2,
6.7.2.3, 6.7.8
−(subtraction operator),6.5.6, F.3, G.5.2
−(unary minus operator),6.5.3.3,F.3
−−(postfix decrement operator), 6.3.2.1,6.5.2.4
−−(prefix decrement operator), 6.3.2.1,6.5.3.1
−=(subtraction assignment operator),6.5.16.2
−>(structure/union pointer operator),6.5.2.3
.(structure/union member operator), 6.3.2.1,
6.5.2.3
.punctuator, 6.7.8
...(ellipsis punctuator), 6.5.2.2,6.7.5.3,6.10.3
/(division operator),6.5.5, F.3, G.5.1
/* */(comment delimiters),6.4.9
//(comment delimiter),6.4.9
/=(division assignment operator),6.5.16.2
:(colon punctuator), 6.7.2.1
:>(alternative spelling of]),6.4.6
;(semicolon punctuator), 6.7, 6.7.2.1, 6.8.3,
6.8.5, 6.8.6
<(less-than operator),6.5.8
<%(alternative spelling of{),6.4.6
<:(alternative spelling of[),6.4.6
<<(left-shift operator),6.5.7
<<=(left-shift assignment operator),6.5.16.2
<=(less-than-or-equal-to operator),6.5.8
<assert.h>header,7.2, B.1
<complex.h>header, 5.2.4.2.2,7.3, 7.22,
7.26.1,G.6, J.5.17
<ctype.h>header,7.4, 7.26.2
<errno.h>header,7.5, 7.26.3
<fenv.h>header, 5.1.2.3, 5.2.4.2.2,7.6, 7.12, F,
H
<float.h>header, 4,5.2.4.2.2,7.7, 7.20.1.3,
7.24.4.1.1
<inttypes.h>header,7.8, 7.26.4
<iso646.h>header, 4,7.9
<limits.h>header, 4,5.2.4.2.1, 6.2.5,7.10
<locale.h>header,7.11, 7.26.5
<math.h>header, 5.2.4.2.2, 6.5,7.12, 7.22, F,
F. 9, J.5.17
<setjmp.h>header,7.13
<signal.h>header,7.14, 7.26.6
<stdarg.h>header, 4, 6.7.5.3,7.15
<stdbool.h>header, 4,7.16, 7.26.7, H
<stddef.h>header, 4, 6.3.2.1, 6.3.2.3, 6.4.4.4,
6.4.5, 6.5.3.4, 6.5.6,7.17
<stdint.h>header, 4, 5.2.4.2, 6.10.1, 7.8,
7.18, 7.26.8
```
```
Index 517
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

<stdio.h>header,7.19, 7.26.9, F
<stdlib.h>header,7.20, 7.26.10, F
<string.h>header,7.21, 7.26.11
<tgmath.h>header,7.22,G.7
<time.h>header,7.23
<wchar.h>header, 7.19.1,7.24, 7.26.12, F
<wctype.h>header,7.25, 7.26.13
=(equal-sign punctuator), 6.7, 6.7.2.2, 6.7.8
=(simple assignment operator),6.5.16.1
==(equality operator),6.5.9
>(greater-than operator),6.5.8
>=(greater-than-or-equal-to operator),6.5.8
>>(right-shift operator),6.5.7
>>=(right-shift assignment operator),6.5.16.2
?:(conditional operator),6.5.15
??(trigraph sequences),5.2.1.1
[](array subscript operator),6.5.2.1, 6.5.3.2
[](brackets punctuator), 6.7.5.2, 6.7.8
\(backslash character), 5.1.1.2,5.2.1, 6.4.4.4
\(escape character),6.4.4.4
\"(double-quote escape sequence),6.4.4.4,
6.4.5, 6.10.9
\\(backslash escape sequence),6.4.4.4, 6.10.9
\'(single-quote escape sequence),6.4.4.4,6.4.5
\0(null character),5.2.1, 6.4.4.4, 6.4.5
padding of binary stream,7.19.2
\?(question-mark escape sequence),6.4.4.4
\a(alert escape sequence),5.2.2, 6.4.4.4
\b(backspace escape sequence),5.2.2, 6.4.4.4
\f(form-feed escape sequence),5.2.2, 6.4.4.4,
7.4.1.10
\n(new-line escape sequence),5.2.2, 6.4.4.4,
7.4.1.10
\octal digits(octal-character escape sequence),
6.4.4.4
\r(carriage-return escape sequence),5.2.2,
6.4.4.4, 7.4.1.10
\t(horizontal-tab escape sequence),5.2.2,
6.4.4.4, 7.4.1.3, 7.4.1.10, 7.25.2.1.3
\U(universal character names),6.4.3
\u(universal character names),6.4.3
\v(vertical-tab escape sequence),5.2.2, 6.4.4.4,
7.4.1.10
\xhexadecimal digits(hexadecimal-character
escape sequence),6.4.4.4
^(bitwise exclusiveORoperator),6.5.11
^=(bitwise exclusiveORassignment operator),
6.5.16.2
__bool_true_false_are_defined
macro,7.16
__cplusplusmacro,6.10.8

```
__DATE_ _macro,6.10.8
__FILE_ _macro,6.10.8, 7.2.1.1
__func_ _identifier,6.4.2.2, 7.2.1.1
__LINE_ _macro,6.10.8, 7.2.1.1
__STDC_, 6.11.9
__STDC_ _macro,6.10.8
__STDC_CONSTANT_MACROSmacro,7.18.4
__STDC_FORMAT_MACROSmacro,7.8.1
__STDC_HOSTED_ _macro,6.10.8
__STDC_IEC_559_ _macro,6.10.8,F. 1
__STDC_IEC_559_COMPLEX_ _macro,
6.10.8,G.1
__STDC_ISO_10646_ _macro,6.10.8
__STDC_LIMIT_MACROSmacro,7.18.2,
7.18.3
__STDC_VERSION_ _macro,6.10.8
__TIME_ _macro,6.10.8
__VA_ARGS_ _identifier,6.10.3,6.10.3.1
_Booltype,6.2.5, 6.3.1.1, 6.3.1.2, 6.7.2
_Booltype conversions,6.3.1.2
_Complextypes,6.2.5, 6.7.2, 7.3.1,G
_Complex_Imacro,7.3.1
_Exitfunction,7.20.4.4
_Imaginarytypes, 6.7.2, 7.3.1,G
_Imaginary_Imacro,7.3.1,G.6
_IOFBFmacro,7.19.1, 7.19.5.5,7.19.5.6
_IOLBFmacro,7.19.1,7.19.5.6
_IONBFmacro,7.19.1, 7.19.5.5,7.19.5.6
_Pragmaoperator, 5.1.1.2,6.10.9
{}(braces punctuator), 6.7.2.2, 6.7.2.3, 6.7.8,
6.8.2
{}(compound-literal operator),6.5.2.5
|(bitwise inclusiveORoperator),6.5.12
|=(bitwise inclusiveORassignment operator),
6.5.16.2
||(logicalORoperator),6.5.14
~(bitwise complement operator),6.5.3.3
```
```
abortfunction, 7.2.1.1, 7.14.1.1, 7.19.3,
7.20.4.1
absfunction,7.20.6.1
absolute-value functions
complex,7.3.8,G.6.4
integer,7.8.2.1,7.20.6.1
real,7.12.7,F.9.4
abstract declarator,6.7.6
abstract machine,5.1.2.3
access,3.1,6.7.3
accuracy,seefloating-point accuracy
acosfunctions,7.12.4.1,F.9.1.1
acostype-generic macro,7.22
```
518 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

acoshfunctions,7.12.5.1,F.9.2.1
acoshtype-generic macro,7.22
active position,5.2.2
actual argument,3.3
actual parameter (deprecated),3.3
addition assignment operator (+=),6.5.16.2
addition operator (+), 6.5.2.1, 6.5.3.2,6.5.6, F.3,
G.5.2
additive expressions,6.5.6, G.5.2
address constant,6.6
address operator (&), 6.3.2.1,6.5.3.2
aggregate initialization,6.7.8
aggregate types,6.2.5
alert escape sequence (\a),5.2.2, 6.4.4.4
aliasing,6.5
alignment,3.2
pointer,6.2.5, 6.3.2.3
structure/union member,6.7.2.1
allocated storage, order and contiguity,7.20.3
andmacro,7.9
ANDoperators
bitwise (&),6.5.10
bitwise assignment (&=),6.5.16.2
logical (&&),6.5.13
and_eqmacro,7.9
ANSI/IEEE 754,F. 1
ANSI/IEEE 854,F. 1
argc(mainfunction parameter),5.1.2.2.1
argument,3.3
array,6.9.1
default promotions,6.5.2.2
function,6.5.2.2, 6.9.1
macro, substitution,6.10.3.1
argument, complex, 7.3.9.1
argv(mainfunction parameter),5.1.2.2.1
arithmetic constant expression,6.6
arithmetic conversions, usual,seeusual arithmetic
conversions
arithmetic operators
additive,6.5.6, G.5.2
bitwise,6.5.10,6.5.11,6.5.12
increment and decrement,6.5.2.4,6.5.3.1
multiplicative,6.5.5, G.5.1
shift,6.5.7
unary,6.5.3.3
arithmetic types,6.2.5
arithmetic, pointer,6.5.6
array
argument,6.9.1
declarator,6.7.5.2
initialization,6.7.8

```
multidimensional,6.5.2.1
parameter,6.9.1
storage order,6.5.2.1
subscript operator ([]),6.5.2.1, 6.5.3.2
subscripting,6.5.2.1
type,6.2.5
type conversion,6.3.2.1
arrow operator (−>),6.5.2.3
as−if rule,5.1.2.3
ASCII code set,5.2.1.1
asctimefunction,7.23.3.1
asinfunctions,7.12.4.2,F.9.1.2
asintype-generic macro,7.22,G.7
asinhfunctions,7.12.5.2,F.9.2.2
asinhtype-generic macro,7.22,G.7
asmkeyword,J.5.10
assertmacro,7.2.1.1
assert.hheader,7.2, B.1
assignment
compound,6.5.16.2
conversion,6.5.16.1
expression,6.5.16
operators, 6.3.2.1,6.5.16
simple,6.5.16.1
associativity of operators,6.5
asterisk punctuator (*), 6.7.5.1, 6.7.5.2
atanfunctions,7.12.4.3,F.9.1.3
atantype-generic macro,7.22,G.7
atan2functions,7.12.4.4,F.9.1.4
atan2type-generic macro,7.22
atanhfunctions,7.12.5.3,F.9.2.3
atanhtype-generic macro,7.22,G.7
atexitfunction,7.20.4.2, 7.20.4.3, 7.20.4.4,
J.5.13
atoffunction, 7.20.1,7.20.1.1
atoifunction, 7.20.1,7.20.1.2
atolfunction, 7.20.1,7.20.1.2
atollfunction, 7.20.1,7.20.1.2
autostorage-class specifier,6.7.1, 6.9
automatic storage duration, 5.2.3,6.2.4
```
```
backslash character (\), 5.1.1.2,5.2.1, 6.4.4.4
backslash escape sequence (\\),6.4.4.4, 6.10.9
backspace escape sequence (\b),5.2.2, 6.4.4.4
basic character set, 3.6, 3.7.2,5.2.1
basic types,6.2.5
behavior,3.4
binary streams,7.19.2, 7.19.7.11, 7.19.9.2,
7.19.9.4
bit,3.5
high order,3.6
```
```
Index 519
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

low order,3.6
bit-field,6.7.2.1
bitandmacro,7.9
bitormacro,7.9
bitwise operators,6.5
AND,6.5.10
ANDassignment (&=),6.5.16.2
complement (~),6.5.3.3
exclusiveOR,6.5.11
exclusiveORassignment (^=),6.5.16.2
inclusiveOR,6.5.12
inclusiveORassignment (|=),6.5.16.2
shift,6.5.7
blank character,7.4.1.3
block,6.8, 6.8.2, 6.8.4, 6.8.5
block scope,6.2.1
block structure,6.2.1
bold typeconvention,6.1
boolmacro,7.16
boolean type, 6.3.1.2
boolean type conversion,6.3.1.1, 6.3.1.2
braces punctuator ({}), 6.7.2.2, 6.7.2.3, 6.7.8,
6.8.2
brackets operator ([]),6.5.2.1, 6.5.3.2
brackets punctuator ([]), 6.7.5.2, 6.7.8
branch cuts,7.3.3
breakstatement,6.8.6.3
broken-down time,7.23.1, 7.23.2.3, 7.23.3,
7.23.3.1, 7.23.3.3, 7.23.3.4, 7.23.3.5
bsearchfunction, 7.20.5,7.20.5.1
btowcfunction,7.24.6.1.1
BUFSIZmacro,7.19.1, 7.19.2, 7.19.5.5
byte,3.6, 6.5.3.4
byte input/output functions,7.19.1
byte-oriented stream,7.19.2

C program,5.1.1.1
C++, 7.8.1, 7.18.2, 7.18.3, 7.18.4
cabsfunctions,7.3.8.1,G.6
type-generic macro for,7.22
cacosfunctions,7.3.5.1,G.6.1.1
type-generic macro for,7.22
cacoshfunctions,7.3.6.1,G.6.2.1
type-generic macro for,7.22
calendar time,7.23.1, 7.23.2.2, 7.23.2.3, 7.23.2.4,
7.23.3.2, 7.23.3.3, 7.23.3.4
call by value,6.5.2.2
callocfunction, 7.20.3,7.20.3.1, 7.20.3.2,
7.20.3.4
cargfunctions,7.3.9.1,G.6
cargtype-generic macro,7.22,G.7

```
carriage-return escape sequence (\r),5.2.2,
6.4.4.4, 7.4.1.10
caselabel, 6.8.1,6.8.4.2
case mapping functions
character,7.4.2
wide character,7.25.3.1
extensible,7.25.3.2
casinfunctions,7.3.5.2,G.6
type-generic macro for,7.22
casinhfunctions,7.3.6.2,G.6.2.2
type-generic macro for,7.22
cast expression,6.5.4
cast operator (()),6.5.4
catanfunctions,7.3.5.3,G.6
type-generic macro for,7.22
catanhfunctions,7.3.6.3,G.6.2.3
type-generic macro for,7.22
cbrtfunctions,7.12.7.1,F.9.4.1
cbrttype-generic macro,7.22
ccosfunctions,7.3.5.4,G.6
type-generic macro for,7.22
ccoshfunctions,7.3.6.4,G.6.2.4
type-generic macro for,7.22
ceilfunctions,7.12.9.1,F.9.6.1
ceiltype-generic macro,7.22
cerffunction,7.26.1
cerfcfunction,7.26.1
cexpfunctions,7.3.7.1,G.6.3.1
type-generic macro for,7.22
cexp2function,7.26.1
cexpm1function,7.26.1
chartype,6.2.5, 6.3.1.1, 6.7.2
chartype conversion,6.3.1.1,6.3.1.3,6.3.1.4,
6.3.1.8
CHAR_BITmacro,5.2.4.2.1
CHAR_MAXmacro,5.2.4.2.1, 7.11.2.1
CHAR_MINmacro,5.2.4.2.1
character,3.7,3.7.1
character array initialization,6.7.8
character case mapping functions,7.4.2
wide character,7.25.3.1
extensible,7.25.3.2
character classification functions,7.4.1
wide character,7.25.2.1
extensible,7.25.2.2
character constant, 5.1.1.2, 5.2.1,6.4.4.4
character display semantics,5.2.2
character handling header,7.4, 7.11.1.1
character input/output functions,7.19.7
wide character,7.24.3
character sets,5.2.1
```
520 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

character string literal,seestring literal
character type conversion,6.3.1.1
character types,6.2.5, 6.7.8
cimagfunctions,7.3.9.2, 7.3.9.4,G.6
cimagtype-generic macro,7.22,G.7
cis function,G.6
classification functions
character,7.4.1
wide character,7.25.2.1
extensible,7.25.2.2
clearerrfunction,7.19.10.1
clgammafunction,7.26.1
clockfunction,7.23.2.1
clock_ttype,7.23.1, 7.23.2.1
CLOCKS_PER_SECmacro,7.23.1, 7.23.2.1
clogfunctions,7.3.7.2,G.6.3.2
type-generic macro for,7.22
clog10function,7.26.1
clog1pfunction,7.26.1
clog2function,7.26.1
collating sequences,5.2.1
colon punctuator (:), 6.7.2.1
comma operator (,),6.5.17
comma punctuator (,), 6.5.2, 6.7, 6.7.2.1, 6.7.2.2,
6.7.2.3, 6.7.8
command processor,7.20.4.6
comment delimiters (/* */and//),6.4.9
comments, 5.1.1.2, 6.4,6.4.9
common extensions,J.5
common initial sequence,6.5.2.3
common real type,6.3.1.8
common warnings,I
comparison functions,7.20.5, 7.20.5.1, 7.20.5.2
string,7.21.4
wide string,7.24.4.4
comparison macros,7.12.14
comparison, pointer,6.5.8
compatible type,6.2.7, 6.7.2, 6.7.3, 6.7.5
complmacro,7.9
complement operator (~),6.5.3.3
complexmacro,7.3.1
complex numbers,6.2.5,G
complex type conversion,6.3.1.6, 6.3.1.7
complex type domain,6.2.5
complex types,6.2.5, 6.7.2,G
complex.hheader, 5.2.4.2.2,7.3, 7.22, 7.26.1,
G.6, J.5.17
compliance,seeconformance
components of time,7.23.1
composite type,6.2.7
compound assignment,6.5.16.2

```
compound literals,6.5.2.5
compound statement,6.8.2
compound-literal operator ((){}),6.5.2.5
concatenation functions
string,7.21.3
wide string,7.24.4.3
concatenation, preprocessing,seepreprocessing
concatenation
conceptual models,5.1
conditional inclusion,6.10.1
conditional operator (?:),6.5.15
conformance, 4
conjfunctions,7.3.9.3,G.6
conjtype-generic macro,7.22
consttype qualifier,6.7.3
const-qualified type,6.2.5, 6.3.2.1, 6.7.3
constant expression,6.6, F.7.4
constants,6.4.4
as primary expression,6.5.1
character,6.4.4.4
enumeration,6.2.1,6.4.4.3
floating,6.4.4.2
hexadecimal,6.4.4.1
integer,6.4.4.1
octal,6.4.4.1
constraint,3.8,4
content of structure/union/enumeration,6.7.2.3
contiguity of allocated storage,7.20.3
continuestatement,6.8.6.2
contracted expression,6.5, 7.12.2,F. 6
control character, 5.2.1,7.4
control wide character,7.25.2
conversion,6.3
arithmetic operands,6.3.1
array,6.3.2.1
array argument,6.9.1
array parameter,6.9.1
arrays,6.3.2.1
boolean,6.3.1.2
boolean, characters, and integers,6.3.1.1
by assignment,6.5.16.1
byreturnstatement,6.8.6.4
complex types,6.3.1.6
explicit,6.3
function,6.3.2.1
function argument, 6.5.2.2,6.9.1
function designators,6.3.2.1
function parameter,6.9.1
imaginary,G.4.1
imaginary and complex,G.4.3
implicit,6.3
```
```
Index 521
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

lvalues,6.3.2.1
pointer, 6.3.2.1,6.3.2.3
real and complex,6.3.1.7
real and imaginary,G.4.2
real floating and integer,6.3.1.4, F.3, F.4
real floating types,6.3.1.5,F.3
signed and unsigned integers,6.3.1.3
usual arithmetic,seeusual arithmetic
conversions
voidtype,6.3.2.2
conversion functions
multibyte/wide character,7.20.7
extended,7.24.6
restartable,7.24.6.3
multibyte/wide string,7.20.8
restartable,7.24.6.4
numeric,7.8.2.3,7.20.1
wide string,7.8.2.4,7.24.4.1
single byte/wide character,7.24.6.1
time,7.23.3
wide character,7.24.5
conversion specifier,7.19.6.1,7.19.6.2,7.24.2.1,
7.24.2.2
conversion state, 7.20.7,7.24.6, 7.24.6.2.1,
7.24.6.3, 7.24.6.3.2, 7.24.6.3.3, 7.24.6.4,
7.24.6.4.1, 7.24.6.4.2
conversion state functions,7.24.6.2
copying functions
string,7.21.2
wide string,7.24.4.2
copysignfunctions, 7.3.9.4,7.12.11.1, F.3,
F.9.8.1
copysigntype-generic macro,7.22
correctly rounded result,3.9
corresponding real type,6.2.5
cosfunctions,7.12.4.5,F.9.1.5
costype-generic macro,7.22,G.7
coshfunctions,7.12.5.4,F.9.2.4
coshtype-generic macro,7.22,G.7
cpowfunctions,7.3.8.2,G.6.4.1
type-generic macro for,7.22
cprojfunctions,7.3.9.4,G.6
cprojtype-generic macro,7.22
crealfunctions,7.3.9.5,G.6
crealtype-generic macro,7.22,G.7
csinfunctions,7.3.5.5,G.6
type-generic macro for,7.22
csinhfunctions,7.3.6.5,G.6.2.5
type-generic macro for,7.22
csqrtfunctions,7.3.8.3,G.6.4.2
type-generic macro for,7.22

```
ctanfunctions,7.3.5.6,G.6
type-generic macro for,7.22
ctanhfunctions,7.3.6.6,G.6.2.6
type-generic macro for,7.22
ctgammafunction,7.26.1
ctimefunction,7.23.3.2
ctype.hheader,7.4, 7.26.2
current object,6.7.8
CX_LIMITED_RANGEpragma, 6.10.6,7.3.4
```
```
data stream,seestreams
date and time header,7.23
Daylight Saving Time,7.23.1
DBL_DIGmacro,5.2.4.2.2
DBL_EPSILONmacro,5.2.4.2.2
DBL_MANT_DIGmacro,5.2.4.2.2
DBL_MAXmacro,5.2.4.2.2
DBL_MAX_10_EXPmacro,5.2.4.2.2
DBL_MAX_EXPmacro,5.2.4.2.2
DBL_MINmacro,5.2.4.2.2
DBL_MIN_10_EXPmacro,5.2.4.2.2
DBL_MIN_EXPmacro,5.2.4.2.2
decimal constant,6.4.4.1
decimal digit,5.2.1
decimal-point character,7.1.1, 7.11.2.1
DECIMAL_DIGmacro,5.2.4.2.2, 7.19.6.1,
7.20.1.3, 7.24.2.1, 7.24.4.1.1, F.5
declaration specifiers,6.7
declarations,6.7
function,6.7.5.3
pointer,6.7.5.1
structure/union,6.7.2.1
typedef,6.7.7
declarator,6.7.5
abstract,6.7.6
declarator type derivation,6.2.5, 6.7.5
decrement operators,seearithmetic operators,
increment and decrement
default argument promotions,6.5.2.2
default initialization,6.7.8
defaultlabel, 6.8.1,6.8.4.2
definepreprocessing directive,6.10.3
definedoperator,6.10.1, 6.10.8
definition,6.7
function,6.9.1
derived declarator types,6.2.5
derived types,6.2.5
designated initializer,6.7.8
destringizing,6.10.9
device input/output,5.1.2.3
diagnostic message,3.10, 5.1.1.3
```
522 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

diagnostics,5.1.1.3
diagnostics header,7.2
difftimefunction,7.23.2.2
digit,5.2.1, 7.4
digraphs,6.4.6
direct input/output functions,7.19.8
display device,5.2.2
divfunction,7.20.6.2
div_ttype,7.20
division assignment operator (/=),6.5.16.2
division operator (/),6.5.5, F.3, G.5.1
dostatement,6.8.5.2
documentation of implementation, 4
domain error,7.12.1, 7.12.4.1, 7.12.4.2, 7.12.4.4,
7.12.5.1, 7.12.5.3, 7.12.6.7, 7.12.6.8,
7.12.6.9, 7.12.6.10, 7.12.6.11, 7.12.7.4,
7.12.7.5, 7.12.8.4, 7.12.10.1
dot operator (.),6.5.2.3
double _Complextype,6.2.5
double _Complextype conversion,6.3.1.6,
6.3.1.7,6.3.1.8
double _Imaginarytype,G.2
doubletype,6.2.5, 6.4.4.2, 6.7.2, 7.19.6.2,
7.24.2.2, F.2
doubletype conversion,6.3.1.4,6.3.1.5,6.3.1.7,
6.3.1.8
double-precision arithmetic,5.1.2.3
double-quote escape sequence (\"),6.4.4.4,
6.4.5, 6.10.9
double_ttype,7.12, J.5.6

```
EDOMmacro,7.5, 7.12.1,see alsodomain error
effective type,6.5
EILSEQmacro,7.5, 7.19.3, 7.24.3.1, 7.24.3.3,
7.24.6.3.2, 7.24.6.3.3, 7.24.6.4.1, 7.24.6.4.2,
see alsoencoding error
element type,6.2.5
elifpreprocessing directive,6.10.1
ellipsis punctuator (...), 6.5.2.2,6.7.5.3,6.10.3
elsepreprocessing directive,6.10.1
elsestatement,6.8.4.1
empty statement,6.8.3
encoding error,7.19.3, 7.24.3.1, 7.24.3.3,
7.24.6.3.2, 7.24.6.3.3, 7.24.6.4.1, 7.24.6.4.2
end-of-file,7.24.1
end-of-file indicator,7.19.1, 7.19.5.3, 7.19.7.1,
7.19.7.5, 7.19.7.6, 7.19.7.11, 7.19.9.2,
7.19.9.3, 7.19.10.1, 7.19.10.2, 7.24.3.1,
7.24.3.10
end-of-file macro,seeEOFmacro
end-of-line indicator,5.2.1
```
```
endifpreprocessing directive,6.10.1
enumtype,6.2.5, 6.7.2,6.7.2.2
enumerated type,6.2.5
enumeration,6.2.5, 6.7.2.2
enumeration constant,6.2.1,6.4.4.3
enumeration content,6.7.2.3
enumeration members,6.7.2.2
enumeration specifiers,6.7.2.2
enumeration tag, 6.2.3,6.7.2.3
enumerator,6.7.2.2
environment, 5
environment functions,7.20.4
environment list,7.20.4.5
environmental considerations,5.2
environmental limits,5.2.4, 7.13.1.1, 7.19.2,
7.19.3, 7.19.4.4, 7.19.6.1, 7.20.2.1, 7.20.4.2,
7.24.2.1
EOFmacro, 7.4,7.19.1, 7.19.5.1, 7.19.5.2,
7.19.6.2, 7.19.6.7, 7.19.6.9, 7.19.6.11,
7.19.6.14, 7.19.7.1, 7.19.7.3, 7.19.7.4,
7.19.7.5, 7.19.7.6, 7.19.7.9, 7.19.7.10,
7.19.7.11, 7.24.1, 7.24.2.2, 7.24.2.4,
7.24.2.6, 7.24.2.8, 7.24.2.10, 7.24.2.12,
7.24.3.4, 7.24.6.1.1, 7.24.6.1.2
equal-sign punctuator (=), 6.7, 6.7.2.2, 6.7.8
equal-to operator,seeequality operator
equality expressions,6.5.9
equality operator (==),6.5.9
ERANGEmacro,7.5, 7.8.2.3, 7.8.2.4, 7.12.1,
7.20.1.3, 7.20.1.4, 7.24.4.1.1, 7.24.4.1.2,see
alsorange error
erffunctions,7.12.8.1,F.9.5.1
erftype-generic macro,7.22
erfcfunctions,7.12.8.2,F.9.5.2
erfctype-generic macro,7.22
errnomacro, 7.1.3, 7.3.2,7.5, 7.8.2.3, 7.8.2.4,
7.12.1, 7.14.1.1, 7.19.3, 7.19.9.3, 7.19.10.4,
7.20.1, 7.20.1.3, 7.20.1.4, 7.21.6.2, 7.24.3.1,
7.24.3.3, 7.24.4.1.1, 7.24.4.1.2, 7.24.6.3.2,
7.24.6.3.3, 7.24.6.4.1, 7.24.6.4.2, J.5.17
errno.hheader,7.5, 7.26.3
error
domain,seedomain error
encoding,seeencoding error
range,seerange error
error conditions,7.12.1
error functions,7.12.8,F.9.5
error indicator,7.19.1, 7.19.5.3, 7.19.7.1,
7.19.7.3, 7.19.7.5, 7.19.7.6, 7.19.7.8,
7.19.7.9, 7.19.9.2, 7.19.10.1, 7.19.10.3,
7.24.3.1, 7.24.3.3
```
```
Index 523
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

errorpreprocessing directive, 4 ,6.10.5
error-handling functions,7.19.10, 7.21.6.2
escape character (\),6.4.4.4
escape sequences,5.2.1,5.2.2,6.4.4.4, 6.11.4
evaluation order,6.5
exceptional condition,6.5, 7.12.1
exclusiveORoperators
bitwise (^),6.5.11
bitwise assignment (^=),6.5.16.2
executable program,5.1.1.1
execution character set,5.2.1
execution environment, 5 ,5.1.2,see also
environmental limits
execution sequence,5.1.2.3, 6.8
exitfunction, 5.1.2.2.3, 7.19.3, 7.20,7.20.4.3,
7.20.4.4
EXIT_FAILUREmacro,7.20, 7.20.4.3
EXIT_SUCCESSmacro,7.20, 7.20.4.3
expfunctions,7.12.6.1,F.9.3.1
exptype-generic macro,7.22
exp2functions,7.12.6.2,F.9.3.2
exp2type-generic macro,7.22
explicit conversion,6.3
expm1functions,7.12.6.3,F.9.3.3
expm1type-generic macro,7.22
exponent part,6.4.4.2
exponential functions
complex,7.3.7,G.6.3
real,7.12.6,F.9.3
expression,6.5
assignment,6.5.16
cast,6.5.4
constant,6.6
full,6.8
order of evaluation,6.5
parenthesized,6.5.1
primary,6.5.1
unary,6.5.3
expression statement,6.8.3
extended character set, 3.7.2,5.2.1, 5.2.1.2
extended characters,5.2.1
extended integer types,6.2.5, 6.3.1.1, 6.4.4.1,
7.18
extended multibyte/wide character conversion
utilities,7.24.6
extensible wide character case mapping functions,
7.25.3.2
extensible wide character classification functions,
7.25.2.2
externstorage-class specifier, 6.2.2,6.7.1
external definition,6.9

```
external identifiers, underscore,7.1.3
external linkage,6.2.2
external name,6.4.2.1
external object definitions,6.9.2
```
```
fabsfunctions,7.12.7.2,F.9.4.2
fabstype-generic macro,7.22,G.7
falsemacro,7.16
fclosefunction,7.19.5.1
fdimfunctions,7.12.12.1,F.9.9.1
fdimtype-generic macro,7.22
FE_ALL_EXCEPTmacro,7.6
FE_DFL_ENVmacro,7.6
FE_DIVBYZEROmacro,7.6, 7.12, F.3
FE_DOWNWARDmacro,7.6,F.3
FE_INEXACTmacro,7.6,F.3
FE_INVALIDmacro,7.6, 7.12, F.3
FE_OVERFLOWmacro,7.6, 7.12, F.3
FE_TONEARESTmacro,7.6,F.3
FE_TOWARDZEROmacro,7.6,F.3
FE_UNDERFLOWmacro,7.6,F.3
FE_UPWARDmacro,7.6,F.3
feclearexceptfunction, 7.6.2,7.6.2.1,F.3
fegetenvfunction,7.6.4.1, 7.6.4.3, 7.6.4.4, F.3
fegetexceptflagfunction, 7.6.2,7.6.2.2,F.3
fegetroundfunction, 7.6,7.6.3.1,F.3
feholdexceptfunction,7.6.4.2, 7.6.4.3,
7.6.4.4, F.3
fenv.hheader, 5.1.2.3, 5.2.4.2.2,7.6, 7.12, F, H
FENV_ACCESSpragma, 6.10.6,7.6.1, F.7, F.8,
F. 9
fenv_ttype,7.6
feoffunction,7.19.10.2
feraiseexceptfunction, 7.6.2,7.6.2.3,F.3
ferrorfunction,7.19.10.3
fesetenvfunction,7.6.4.3,F.3
fesetexceptflagfunction, 7.6.2,7.6.2.4,F.3
fesetroundfunction, 7.6,7.6.3.2,F.3
fetestexceptfunction, 7.6.2,7.6.2.5,F.3
feupdateenvfunction, 7.6.4.2,7.6.4.4,F.3
fexcept_ttype,7.6,F.3
fflushfunction,7.19.5.2, 7.19.5.3
fgetcfunction, 7.19.1, 7.19.3,7.19.7.1,
7.19.7.5, 7.19.8.1
fgetposfunction, 7.19.2,7.19.9.1, 7.19.9.3
fgetsfunction, 7.19.1,7.19.7.2
fgetwcfunction, 7.19.1, 7.19.3,7.24.3.1,
7.24.3.6
fgetwsfunction, 7.19.1,7.24.3.2
field width,7.19.6.1,7.24.2.1
file,7.19.3
```
524 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

access functions,7.19.5
name,7.19.3
operations,7.19.4
position indicator, 7.19.1, 7.19.2,7.19.3,
7.19.5.3, 7.19.7.1, 7.19.7.3, 7.19.7.11,
7.19.8.1, 7.19.8.2, 7.19.9.1, 7.19.9.2,
7.19.9.3, 7.19.9.4, 7.19.9.5, 7.24.3.1,
7.24.3.3, 7.24.3.10
positioning functions,7.19.9
file scope,6.2.1, 6.9
FILEtype,7.19.1, 7.19.3
FILENAME_MAXmacro,7.19.1
flags,7.19.6.1,7.24.2.1
floating-point status,seefloating-point status
flag
flexible array member,6.7.2.1
float _Complextype,6.2.5
float _Complextype conversion,6.3.1.6,
6.3.1.7,6.3.1.8
float _Imaginarytype,G.2
floattype,6.2.5, 6.4.4.2, 6.7.2, F.2
floattype conversion,6.3.1.4,6.3.1.5,6.3.1.7,
6.3.1.8
float.hheader, 4,5.2.4.2.2,7.7, 7.20.1.3,
7.24.4.1.1
float_ttype,7.12, J.5.6
floating constant,6.4.4.2
floating suffix,forF,6.4.4.2
floating type conversion, 6.3.1.4, 6.3.1.5, 6.3.1.7,
F.3, F.4
floating types,6.2.5, 6.11.1
floating-point accuracy, 5.2.4.2.2, 6.4.4.2, 6.5,
7.20.1.3, F.5,see alsocontracted expression
floating-point arithmetic functions,7.12,F. 9
floating-point control mode,7.6, F.7.6
floating-point environment,7.6, F.7, F.7.6
floating-point exception,7.6,7.6.2,F. 9
floating-point number,5.2.4.2.2,6.2.5
floating-point rounding mode,5.2.4.2.2
floating-point status flag,7.6, F.7.6
floorfunctions,7.12.9.2,F.9.6.2
floortype-generic macro,7.22
FLT_DIGmacro,5.2.4.2.2
FLT_EPSILONmacro,5.2.4.2.2
FLT_EVAL_METHODmacro,5.2.4.2.2, 7.12
FLT_MANT_DIGmacro,5.2.4.2.2
FLT_MAXmacro,5.2.4.2.2
FLT_MAX_10_EXPmacro,5.2.4.2.2
FLT_MAX_EXPmacro,5.2.4.2.2
FLT_MINmacro,5.2.4.2.2
FLT_MIN_10_EXPmacro,5.2.4.2.2

```
FLT_MIN_EXPmacro,5.2.4.2.2
FLT_RADIXmacro,5.2.4.2.2, 7.19.6.1, 7.20.1.3,
7.24.2.1, 7.24.4.1.1
FLT_ROUNDSmacro,5.2.4.2.2, 7.6, 7.12.13.1,
F. 3
fmafunctions, 7.12,7.12.13.1,F.9.10.1
fmatype-generic macro,7.22
fmaxfunctions,7.12.12.2,F.9.9.2
fmaxtype-generic macro,7.22
fminfunctions,7.12.12.3,F.9.9.3
fmintype-generic macro,7.22
fmodfunctions,7.12.10.1,F.9.7.1
fmodtype-generic macro,7.22
fopenfunction,7.19.5.3, 7.19.5.4
FOPEN_MAXmacro,7.19.1, 7.19.3, 7.19.4.3
forstatement, 6.8.5,6.8.5.3
form-feed character, 5.2.1,6.4
form-feed escape sequence (\f),5.2.2, 6.4.4.4,
7.4.1.10
formal argument (deprecated),3.15
formal parameter,3.15
formatted input/output functions, 7.11.1.1,7.19.6
wide character,7.24.2
fortrankeyword,J.5.9
forward reference,3.11
FP_CONTRACTpragma, 6.5, 6.10.6,7.12.2,see
alsocontracted expression
FP_FAST_FMAmacro,7.12
FP_FAST_FMAFmacro,7.12
FP_FAST_FMALmacro,7.12
FP_ILOGB0macro,7.12, 7.12.6.5
FP_ILOGBNANmacro,7.12, 7.12.6.5
FP_INFINITEmacro,7.12,F.3
FP_NANmacro,7.12,F.3
FP_NORMALmacro,7.12,F.3
FP_SUBNORMALmacro,7.12,F.3
FP_ZEROmacro,7.12,F.3
fpclassifymacro,7.12.3.1,F.3
fpos_ttype,7.19.1, 7.19.2
fprintffunction, 7.8.1, 7.19.1,7.19.6.1,
7.19.6.2, 7.19.6.3, 7.19.6.5, 7.19.6.6,
7.19.6.8, 7.24.2.2, F.3
fputcfunction, 5.2.2, 7.19.1, 7.19.3,7.19.7.3,
7.19.7.8, 7.19.8.2
fputsfunction, 7.19.1,7.19.7.4
fputwcfunction, 7.19.1, 7.19.3,7.24.3.3,
7.24.3.8
fputwsfunction, 7.19.1,7.24.3.4
freadfunction, 7.19.1,7.19.8.1
freefunction,7.20.3.2, 7.20.3.4
freestanding execution environment, 4 , 5.1.2,
```
```
Index 525
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

5.1.2.1
freopenfunction, 7.19.2,7.19.5.4
frexpfunctions,7.12.6.4,F.9.3.4
frexptype-generic macro,7.22
fscanffunction, 7.8.1, 7.19.1,7.19.6.2,
7.19.6.4, 7.19.6.7, 7.19.6.9, F.3
fseekfunction, 7.19.1, 7.19.5.3, 7.19.7.11,
7.19.9.2, 7.19.9.4, 7.19.9.5, 7.24.3.10
fsetposfunction, 7.19.2, 7.19.5.3, 7.19.7.11,
7.19.9.1,7.19.9.3, 7.24.3.10
ftellfunction, 7.19.9.2,7.19.9.4
full declarator,6.7.5
full expression,6.8
fully buffered stream,7.19.3
function
argument,6.5.2.2, 6.9.1
body,6.9.1
call,6.5.2.2
library,7.1.4
declarator,6.7.5.3, 6.11.6
definition, 6.7.5.3,6.9.1, 6.11.7
designator,6.3.2.1
image,5.2.3
library, 5.1.1.1,7.1.4
name length,5.2.4.1,6.4.2.1,6.11.3
parameter, 5.1.2.2.1,6.5.2.2, 6.9.1
prototype,6.2.1, 6.5.2.2,6.7.5.3, 6.9.1
prototype scope,6.2.1
recursive call,6.5.2.2
return,6.8.6.4
scope,6.2.1
type,6.2.5
type conversion,6.3.2.1
function specifiers,6.7.4
function type,6.2.5
function-call operator (()),6.5.2.2
function-like macro,6.10.3
future directions
language,6.11
library,7.26
fwidefunction, 7.19.2,7.24.3.5
fwprintffunction, 7.8.1, 7.19.1, 7.19.6.2,
7.24.2.1, 7.24.2.2, 7.24.2.3, 7.24.2.5,
7.24.2.11
fwritefunction, 7.19.1,7.19.8.2
fwscanffunction, 7.8.1, 7.19.1,7.24.2.2,
7.24.2.4, 7.24.2.6, 7.24.2.12, 7.24.3.10

gamma functions,7.12.8,F.9.5
general utilities,7.20
wide string,7.24.4

```
general wide string utilities,7.24.4
generic parameters,7.22
getcfunction, 7.19.1,7.19.7.5, 7.19.7.6
getcharfunction, 7.19.1,7.19.7.6
getenvfunction,7.20.4.5
getsfunction, 7.19.1,7.19.7.7
getwcfunction, 7.19.1,7.24.3.6, 7.24.3.7
getwcharfunction, 7.19.1,7.24.3.7
gmtimefunction,7.23.3.3
gotostatement, 6.2.1, 6.8.1,6.8.6.1
graphic characters,5.2.1
greater-than operator (>),6.5.8
greater-than-or-equal-to operator (>=),6.5.8
```
```
header, 5.1.1.1,7.1.2,see alsostandard headers
header names, 6.4,6.4.7, 6.10.2
hexadecimal constant,6.4.4.1
hexadecimal digit,6.4.4.1, 6.4.4.2, 6.4.4.4
hexadecimal prefix,6.4.4.1
hexadecimal-character escape sequence
(\xhexadecimal digits),6.4.4.4
high-order bit,3.6
horizontal-tab character, 5.2.1,6.4
horizontal-tab escape sequence (\r), 7.25.2.1.3
horizontal-tab escape sequence (\t),5.2.2 ,
6.4.4.4, 7.4.1.3, 7.4.1.10
hosted execution environment, 4 , 5.1.2,5.1.2.2
HUGE_VALmacro,7.12, 7.12.1, 7.20.1.3,
7.24.4.1.1, F.9
HUGE_VALFmacro,7.12, 7.12.1, 7.20.1.3,
7.24.4.1.1, F.9
HUGE_VALLmacro,7.12, 7.12.1, 7.20.1.3,
7.24.4.1.1, F.9
hyperbolic functions
complex,7.3.6,G.6.2
real,7.12.5,F.9.2
hypotfunctions,7.12.7.3,F.9.4.3
hypottype-generic macro,7.22
```
```
Imacro,7.3.1, 7.3.9.4,G.6
identifier,6.4.2.1, 6.5.1
linkage,seelinkage
maximum length,6.4.2.1
name spaces,6.2.3
reserved,6.4.1,7.1.3
scope,6.2.1
type,6.2.5
identifier list,6.7.5
identifier nondigit,6.4.2.1
IEC 559,F. 1
IEC 60559, 2, 5.1.2.3,5.2.4.2.2, 6.10.8, 7.3.3, 7.6,
```
526 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

7.6.4.2, 7.12.1, 7.12.10.2, 7.12.14,F,G, H.1
IEEE 754,F. 1
IEEE 854,F. 1
IEEE floating-point arithmetic standard,see
IEC 60559, ANSI/IEEE 754,
ANSI/IEEE 854
ifpreprocessing directive, 5.2.4.2.1, 5.2.4.2.2,
6.10.1, 7.1.4
ifstatement,6.8.4.1
ifdefpreprocessing directive,6.10.1
ifndefpreprocessing directive,6.10.1
ilogbfunctions, 7.12,7.12.6.5,F.9.3.5
ilogbtype-generic macro,7.22
imaginarymacro,7.3.1,G.6
imaginary numbers,G
imaginary type domain,G.2
imaginary types, 6.7.2,G
imaxabsfunction,7.8.2.1
imaxdivfunction, 7.8,7.8.2.2
imaxdiv_ttype,7.8
implementation,3.12
implementation limit,3.13, 4, 5.2.4.2, 6.4.2.1,
6.7.5, 6.8.4.2, E,see alsoenvironmental
limits
implementation-defined behavior,3.4.1,4,J.3
implementation-defined value,3.17.1
implicit conversion,6.3
implicit initialization,6.7.8
includepreprocessing directive, 5.1.1.2,6.10.2
inclusiveORoperators
bitwise (|),6.5.12
bitwise assignment (|=),6.5.16.2
incomplete type,6.2.5
increment operators,seearithmetic operators,
increment and decrement
indeterminate value,3.17.2
indirection operator (*), 6.5.2.1,6.5.3.2
inequality operator (!=),6.5.9
INFINITYmacro, 7.3.9.4,7.12, F.2.1
initial position, 5.2.2
initial shift state,5.2.1.2
initialization, 5.1.2, 6.2.4, 6.3.2.1, 6.5.2.5,6.7.8,
F.7.5
in blocks, 6.8
initializer,6.7.8
permitted form,6.6
string literal, 6.3.2.1
inline,6.7.4
inner scope,6.2.1
input failure, 7.24.2.6, 7.24.2.8, 7.24.2.10
input/output functions

```
character,7.19.7
direct,7.19.8
formatted,7.19.6
wide character,7.24.2
wide character,7.24.3
formatted,7.24.2
input/output header,7.19
input/output, device,5.1.2.3
inttype,6.2.5, 6.3.1.1, 6.3.1.3, 6.4.4.1, 6.7.2
inttype conversion,6.3.1.1,6.3.1.3,6.3.1.4,
6.3.1.8
INT_FASTN_MAXmacros,7.18.2.3
INT_FASTN_MINmacros,7.18.2.3
int_fastN_ttypes,7.18.1.3
INT_LEASTN_MAXmacros,7.18.2.2
INT_LEASTN_MINmacros,7.18.2.2
int_leastN_ttypes,7.18.1.2
INT_MAXmacro,5.2.4.2.1, 7.12, 7.12.6.5
INT_MINmacro,5.2.4.2.1, 7.12
integer arithmetic functions,7.8.2.1,7.8.2.2,
7.20.6
integer character constant,6.4.4.4
integer constant,6.4.4.1
integer constant expression,6.6
integer conversion rank,6.3.1.1
integer promotions, 5.1.2.3, 5.2.4.2.1,6.3.1.1,
6.5.2.2, 6.5.3.3, 6.5.7, 6.8.4.2, 7.18.2, 7.18.3,
7.19.6.1, 7.24.2.1
integer suffix,6.4.4.1
integer type conversion,6.3.1.1, 6.3.1.3, 6.3.1.4,
F.3, F.4
integer types,6.2.5, 7.18
extended,6.2.5, 6.3.1.1, 6.4.4.1,7.18
interactive device,5.1.2.3, 7.19.3, 7.19.5.3
internal linkage,6.2.2
internal name,6.4.2.1
interrupt,5.2.3
INTMAX_Cmacro,7.18.4.2
INTMAX_MAXmacro, 7.8.2.3, 7.8.2.4,7.18.2.5
INTMAX_MINmacro, 7.8.2.3, 7.8.2.4,7.18.2.5
intmax_ttype,7.18.1.5, 7.19.6.1, 7.19.6.2,
7.24.2.1, 7.24.2.2
INTN_Cmacros,7.18.4.1
INTN_MAXmacros,7.18.2.1
INTN_MINmacros,7.18.2.1
intN_ttypes,7.18.1.1
INTPTR_MAXmacro,7.18.2.4
INTPTR_MINmacro,7.18.2.4
intptr_ttype,7.18.1.4
inttypes.hheader,7.8, 7.26.4
isalnumfunction,7.4.1.1, 7.4.1.9, 7.4.1.10
```
```
Index 527
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

isalphafunction, 7.4.1.1,7.4.1.2
isblankfunction,7.4.1.3
iscntrlfunction, 7.4.1.2,7.4.1.4, 7.4.1.7,
7.4.1.11
isdigitfunction, 7.4.1.1, 7.4.1.2,7.4.1.5,
7.4.1.7, 7.4.1.11, 7.11.1.1
isfinitemacro,7.12.3.2,F.3
isgraphfunction,7.4.1.6
isgreatermacro,7.12.14.1,F.3
isgreaterequalmacro,7.12.14.2,F.3
isinfmacro,7.12.3.3
islessmacro,7.12.14.3,F.3
islessequalmacro,7.12.14.4,F.3
islessgreatermacro,7.12.14.5,F.3
islowerfunction, 7.4.1.2,7.4.1.7, 7.4.2.1,
7.4.2.2
isnanmacro,7.12.3.4,F.3
isnormalmacro,7.12.3.5
ISO 31−11, 2, 3
ISO 4217, 2, 7.11.2.1
ISO 8601, 2,7.23.3.5
ISO/IEC 10646, 2, 6.4.2.1,6.4.3, 6.10.8
ISO/IEC 10976−1, H.1
ISO/IEC 2382−1, 2, 3
ISO/IEC 646, 2,5.2.1.1
ISO/IEC 9945−2, 7.11
ISO/IEC TR 10176,D
iso646.hheader, 4,7.9
isprintfunction, 5.2.2,7.4.1.8
ispunctfunction, 7.4.1.2, 7.4.1.7,7.4.1.9,
7.4.1.11
isspacefunction, 7.4.1.2, 7.4.1.7, 7.4.1.9,
7.4.1.10, 7.4.1.11, 7.19.6.2, 7.20.1.3,
7.20.1.4, 7.24.2.2
isunorderedmacro,7.12.14.6,F.3
isupperfunction, 7.4.1.2,7.4.1.11, 7.4.2.1,
7.4.2.2
iswalnumfunction,7.25.2.1.1, 7.25.2.1.9,
7.25.2.1.10, 7.25.2.2.1
iswalphafunction, 7.25.2.1.1,7.25.2.1.2,
7.25.2.2.1
iswblankfunction,7.25.2.1.3, 7.25.2.2.1
iswcntrlfunction, 7.25.2.1.2,7.25.2.1.4,
7.25.2.1.7, 7.25.2.1.11, 7.25.2.2.1
iswctypefunction,7.25.2.2.1, 7.25.2.2.2
iswdigitfunction, 7.25.2.1.1, 7.25.2.1.2,
7.25.2.1.5, 7.25.2.1.7, 7.25.2.1.11, 7.25.2.2.1
iswgraphfunction, 7.25.2.1,7.25.2.1.6,
7.25.2.1.10, 7.25.2.2.1
iswlowerfunction, 7.25.2.1.2,7.25.2.1.7,
7.25.2.2.1, 7.25.3.1.1, 7.25.3.1.2

```
iswprintfunction, 7.25.2.1.6,7.25.2.1.8,
7.25.2.2.1
iswpunctfunction, 7.25.2.1, 7.25.2.1.2,
7.25.2.1.7,7.25.2.1.9, 7.25.2.1.10,
7.25.2.1.11, 7.25.2.2.1
iswspacefunction, 7.19.6.2, 7.24.2.2,
7.24.4.1.1, 7.24.4.1.2, 7.25.2.1.2, 7.25.2.1.6,
7.25.2.1.7, 7.25.2.1.9,7.25.2.1.10,
7.25.2.1.11, 7.25.2.2.1
iswupperfunction, 7.25.2.1.2,7.25.2.1.11,
7.25.2.2.1, 7.25.3.1.1, 7.25.3.1.2
iswxdigitfunction,7.25.2.1.12, 7.25.2.2.1
isxdigitfunction,7.4.1.12, 7.11.1.1
italic typeconvention, 3 ,6.1
iteration statements,6.8.5
```
```
jmp_buftype,7.13
jump statements,6.8.6
```
```
keywords,6.4.1
```
```
L_tmpnammacro,7.19.1, 7.19.4.4
label name, 6.2.1,6.2.3
labeled statement,6.8.1
labsfunction,7.20.6.1
language, 6
future directions,6.11
syntax summary,A
Latin alphabet,5.2.1, 6.4.2.1
LC_ALLmacro,7.11,7.11.1.1, 7.11.2.1
LC_COLLATEmacro,7.11,7.11.1.1, 7.21.4.3,
7.24.4.4.2
LC_CTYPEmacro,7.11,7.11.1.1, 7.20, 7.20.7,
7.20.8, 7.24.6, 7.25.1, 7.25.2.2.1, 7.25.2.2.2,
7.25.3.2.1, 7.25.3.2.2
LC_MONETARYmacro,7.11,7.11.1.1, 7.11.2.1
LC_NUMERICmacro,7.11,7.11.1.1, 7.11.2.1
LC_TIMEmacro,7.11,7.11.1.1, 7.23.3.5
lconvstructure type,7.11
LDBL_DIGmacro,5.2.4.2.2
LDBL_EPSILONmacro,5.2.4.2.2
LDBL_MANT_DIGmacro,5.2.4.2.2
LDBL_MAXmacro,5.2.4.2.2
LDBL_MAX_10_EXPmacro,5.2.4.2.2
LDBL_MAX_EXPmacro,5.2.4.2.2
LDBL_MINmacro,5.2.4.2.2
LDBL_MIN_10_EXPmacro,5.2.4.2.2
LDBL_MIN_EXPmacro,5.2.4.2.2
ldexpfunctions,7.12.6.6,F.9.3.6
ldexptype-generic macro,7.22
ldivfunction,7.20.6.2
```
528 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

ldiv_ttype,7.20
leading underscore in identifiers,7.1.3
left-shift assignment operator (<<=),6.5.16.2
left-shift operator (<<),6.5.7
length
external name,5.2.4.1,6.4.2.1,6.11.3
function name,5.2.4.1,6.4.2.1,6.11.3
identifier,6.4.2.1
internal name,5.2.4.1,6.4.2.1
length function, 7.20.7.1, 7.21.6.3, 7.24.4.6.1,
7.24.6.3.1
length modifier,7.19.6.1,7.19.6.2,7.24.2.1,
7.24.2.2
less-than operator (<),6.5.8
less-than-or-equal-to operator (<=),6.5.8
letter,5.2.1, 7.4
lexical elements, 5.1.1.2,6.4
lgammafunctions,7.12.8.3,F.9.5.3
lgammatype-generic macro,7.22
library, 5.1.1.1, 7
future directions,7.26
summary,B
terms,7.1.1
use of functions,7.1.4
lifetime,6.2.4
limits
environmental,seeenvironmental limits
implementation,seeimplementation limits
numerical,seenumerical limits
translation,seetranslation limits
limits.hheader, 4,5.2.4.2.1, 6.2.5,7.10
line buffered stream,7.19.3
line number,6.10.4, 6.10.8
linepreprocessing directive,6.10.4
lines,5.1.1.2,7.19.2
preprocessing directive,6.10
linkage,6.2.2, 6.7, 6.7.4, 6.7.5.2, 6.9, 6.9.2,
6.11.2
llabsfunction,7.20.6.1
lldivfunction,7.20.6.2
lldiv_ttype,7.20
LLONG_MAXmacro,5.2.4.2.1, 7.20.1.4,
7.24.4.1.2
LLONG_MINmacro,5.2.4.2.1, 7.20.1.4,
7.24.4.1.2
llrintfunctions,7.12.9.5, F.3, F.9.6.5
llrinttype-generic macro,7.22
llroundfunctions,7.12.9.7, F.9.6.7
llroundtype-generic macro,7.22
local time,7.23.1
locale,3.4.2

```
locale-specific behavior,3.4.2, J.4
locale.hheader,7.11, 7.26.5
localeconvfunction, 7.11.1.1,7.11.2.1
localization,7.11
localtimefunction,7.23.3.4
logfunctions,7.12.6.7,F.9.3.7
logtype-generic macro,7.22
log10functions,7.12.6.8,F.9.3.8
log10type-generic macro,7.22
log1pfunctions,7.12.6.9,F.9.3.9
log1ptype-generic macro,7.22
log2functions,7.12.6.10,F.9.3.10
log2type-generic macro,7.22
logarithmic functions
complex,7.3.7,G.6.3
real,7.12.6,F.9.3
logbfunctions,7.12.6.11, F.3,F.9.3.11
logbtype-generic macro,7.22
logical operators
AND(&&),6.5.13
negation (!),6.5.3.3
OR(||),6.5.14
logical source lines,5.1.1.2
long double _Complextype,6.2.5
long double _Complextype conversion,
6.3.1.6,6.3.1.7,6.3.1.8
long double _Imaginarytype,G.2
long double suffix,lorL,6.4.4.2
long doubletype,6.2.5, 6.4.4.2, 6.7.2,
7.19.6.1, 7.19.6.2, 7.24.2.1, 7.24.2.2, F.2
long doubletype conversion,6.3.1.4,,6.3.1.5
6.3.1.7,6.3.1.8
long inttype,6.2.5, 6.3.1.1, 6.7.2, 7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2
long inttype conversion,6.3.1.1,6.3.1.3,
6.3.1.4,6.3.1.8
long integer suffix,lorL,6.4.4.1
long long inttype,6.2.5, 6.3.1.1, 6.7.2,
7.19.6.1, 7.19.6.2, 7.24.2.1, 7.24.2.2
long long inttype conversion,6.3.1.1,
6.3.1.3,6.3.1.4,6.3.1.8
long long integer suffix,llorLL,6.4.4.1
LONG_MAXmacro,5.2.4.2.1, 7.20.1.4, 7.24.4.1.2
LONG_MINmacro,5.2.4.2.1, 7.20.1.4, 7.24.4.1.2
longjmpfunction, 7.13.1.1,7.13.2.1, 7.20.4.3
loop body,6.8.5
low-order bit,3.6
lowercase letter,5.2.1
lrintfunctions,7.12.9.5, F.3, F.9.6.5
lrinttype-generic macro,7.22
lroundfunctions,7.12.9.7, F.9.6.7
```
```
Index 529
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

lroundtype-generic macro,7.22
lvalue,6.3.2.1, 6.5.1, 6.5.2.4, 6.5.3.1, 6.5.16

macro argument substitution,6.10.3.1
macro definition
library function,7.1.4
macro invocation, 6.10.3
macro name,6.10.3
length,5.2.4.1
predefined,6.10.8, 6.11.9
redefinition,6.10.3
scope,6.10.3.5
macro parameter,6.10.3
macro preprocessor,6.10
macro replacement,6.10.3
magnitude, complex, 7.3.8.1
mainfunction,5.1.2.2.1, 5.1.2.2.3, 6.7.3.1, 6.7.4,
7.19.3
mallocfunction, 7.20.3, 7.20.3.2,7.20.3.3,
7.20.3.4
manipulation functions
complex,7.3.9
real,7.12.11,F.9.8
matching failure, 7.24.2.6, 7.24.2.8, 7.24.2.10
math.hheader, 5.2.4.2.2, 6.5,7.12, 7.22, F,F. 9,
J.5.17
MATH_ERREXCEPTmacro,7.12,F.9
math_errhandlingmacro, 7.1.3,7.12,F.9
MATH_ERRNOmacro,7.12
maximum functions,7.12.12,F.9.9
MB_CUR_MAXmacro, 7.1.1,7.20, 7.20.7.2,
7.20.7.3, 7.24.6.3.3
MB_LEN_MAXmacro,5.2.4.2.1, 7.1.1, 7.20
mblenfunction,7.20.7.1, 7.24.6.3
mbrlenfunction,7.24.6.3.1
mbrtowcfunction, 7.19.3, 7.19.6.1, 7.19.6.2,
7.24.2.1, 7.24.2.2, 7.24.6.3.1,7.24.6.3.2,
7.24.6.4.1
mbsinitfunction,7.24.6.2.1
mbsrtowcsfunction,7.24.6.4.1
mbstate_ttype, 7.19.2, 7.19.3, 7.19.6.1,
7.19.6.2,7.24.1, 7.24.2.1, 7.24.2.2, 7.24.6,
7.24.6.2.1, 7.24.6.3, 7.24.6.3.1, 7.24.6.4
mbstowcsfunction, 6.4.5,7.20.8.1, 7.24.6.4
mbtowcfunction, 7.20.7.1,7.20.7.2, 7.20.8.1,
7.24.6.3
member access operators (.and->),6.5.2.3
member alignment,6.7.2.1
memchrfunction,7.21.5.1
memcmpfunction, 7.21.4,7.21.4.1
memcpyfunction,7.21.2.1

```
memmovefunction,7.21.2.2
memory management functions,7.20.3
memsetfunction,7.21.6.1
minimum functions,7.12.12,F.9.9
minus operator, unary,6.5.3.3
miscellaneous functions
string,7.21.6
wide string,7.24.4.6
mktimefunction,7.23.2.3
modffunctions,7.12.6.12,F.9.3.12
modifiable lvalue,6.3.2.1
modulus functions,7.12.6.12
modulus, complex, 7.3.8.1
multibyte character,3.7.2,5.2.1.2, 6.4.4.4
multibyte conversion functions
wide character,7.20.7
extended,7.24.6
restartable,7.24.6.3
wide string,7.20.8
restartable,7.24.6.4
multibyte string,7.1.1
multibyte/wide character conversion functions,
7.20.7
extended,7.24.6
restartable,7.24.6.3
multibyte/wide string conversion functions,7.20.8
restartable,7.24.6.4
multidimensional array, 6.5.2.1
multiplication assignment operator (*=),6.5.16.2
multiplication operator (*),6.5.5, F.3, G.5.1
multiplicative expressions,6.5.5, G.5.1
```
```
n-char sequence,7.20.1.3
n-wchar sequence,7.24.4.1.1
name
external, 5.2.4.1,6.4.2.1,6.11.3
file,7.19.3
internal, 5.2.4.1,6.4.2.1
label,6.2.3
structure/union member,6.2.3
name spaces,6.2.3
named label,6.8.1
NaN,5.2.4.2.2
nanfunctions,7.12.11.2, F.2.1,F.9.8.2
NANmacro,7.12, F.2.1
NDEBUGmacro,7.2
nearbyintfunctions,7.12.9.3, 7.12.9.4, F.3,
F.9.6.3
nearbyinttype-generic macro,7.22
nearest integer functions,7.12.9,F.9.6
negation operator (!),6.5.3.3
```
530 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

negative zero,6.2.6.2
new-line character, 5.1.1.2,5.2.1, 6.4, 6.10, 6.10.4
new-line escape sequence (\n),5.2.2, 6.4.4.4,
7.4.1.10
nextafterfunctions,7.12.11.3, 7.12.11.4, F.3,
F.9.8.3
nextaftertype-generic macro,7.22
nexttowardfunctions,7.12.11.4, F.3,F.9.8.4
nexttowardtype-generic macro,7.22
no linkage,6.2.2
non-stop floating-point control mode,7.6.4.2
nongraphic characters,5.2.2, 6.4.4.4
nonlocal jumps header,7.13
norm, complex, 7.3.8.1
notmacro,7.9
not-equal-to operator,seeinequality operator
not_eqmacro,7.9
null character (\0),5.2.1, 6.4.4.4, 6.4.5
padding of binary stream,7.19.2
NULLmacro, 7.11,7.17,7.19.1,7.20,7.21.1,
7.23.1,7.24.1
null pointer,6.3.2.3
null pointer constant,6.3.2.3
null preprocessing directive,6.10.7
null statement,6.8.3
null wide character,7.1.1
numeric conversion functions,7.8.2.3,7.20.1
wide string,7.8.2.4,7.24.4.1
numerical limits,5.2.4.2

```
object,3.14
object representation,6.2.6.1
object type,6.2.5
object-like macro,6.10.3
obsolescence,6.11,7.26
octal constant,6.4.4.1
octal digit,6.4.4.1, 6.4.4.4
octal-character escape sequence (\octal digits),
6.4.4.4
offsetofmacro,7.17
on-off switch,6.10.6
one’s complement,6.2.6.2
operand,6.4.6, 6.5
operating system,5.1.2.1, 7.20.4.6
operations on files, 7.19.4
operator,6.4.6
operators, 6.5
assignment,6.5.16
associativity,6.5
equality,6.5.9
multiplicative,6.5.5, G.5.1
```
```
postfix,6.5.2
precedence,6.5
preprocessing,6.10.1,6.10.3.2,6.10.3.3,6.10.9
relational,6.5.8
shift,6.5.7
unary,6.5.3
unary arithmetic,6.5.3.3
ormacro,7.9
ORoperators
bitwise exclusive (^),6.5.11
bitwise exclusive assignment (^=),6.5.16.2
bitwise inclusive (|),6.5.12
bitwise inclusive assignment (|=),6.5.16.2
logical (||),6.5.14
or_eqmacro,7.9
order of allocated storage,7.20.3
order of evaluation,6.5
ordinary identifier name space,6.2.3
orientation of stream,7.19.2, 7.24.3.5
outer scope,6.2.1
```
```
padding
binary stream,7.19.2
structure/union,6.7.2.1
padding bits,6.2.6.2, 7.18.1.1
parameter,3.15
array,6.9.1
ellipsis,6.7.5.3,6.10.3
function,6.5.2.2, 6.9.1
macro,6.10.3
mainfunction,5.1.2.2.1
program,5.1.2.2.1
parameter type list,6.7.5.3
parentheses punctuator (()), 6.7.5.3, 6.8.4, 6.8.5
parenthesized expression,6.5.1
parse state, 7.19.2
permitted form of initializer,6.6
perrorfunction,7.19.10.4
phase angle, complex, 7.3.9.1
physical source lines,5.1.1.2
placemarker,6.10.3.3
plus operator, unary,6.5.3.3
pointer arithmetic,6.5.6
pointer comparison,6.5.8
pointer declarator,6.7.5.1
pointer operator (−>),6.5.2.3
pointer to function,6.5.2.2
pointer type,6.2.5
pointer type conversion, 6.3.2.1,6.3.2.3
pointer, null,6.3.2.3
portability, 4,J
```
```
Index 531
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

position indicator, file,seefile position indicator
positive difference,7.12.12.1
positive difference functions,7.12.12,F.9.9
postfix decrement operator (−−), 6.3.2.1,6.5.2.4
postfix expressions,6.5.2
postfix increment operator (++), 6.3.2.1,6.5.2.4
powfunctions,7.12.7.4,F.9.4.4
powtype-generic macro,7.22
power functions
complex,7.3.8,G.6.4
real,7.12.7,F.9.4
pp-number, 6.4.8
pragma operator,6.10.9
pragmapreprocessing directive,6.10.6, 6.11.8
precedence of operators,6.5
precedence of syntax rules,5.1.1.2
precision,6.2.6.2, 6.3.1.1, 6.3.1.8,7.19.6.1,
7.24.2.1
predefined macro names,6.10.8, 6.11.9
prefix decrement operator (−−), 6.3.2.1,6.5.3.1
prefix increment operator (++), 6.3.2.1,6.5.3.1
preprocessing concatenation,6.10.3.3
preprocessing directives, 5.1.1.2,6.10
preprocessing file,5.1.1.1,6.10
preprocessing numbers, 6.4,6.4.8
preprocessing operators
#,6.10.3.2
##,6.10.3.3
_Pragma, 5.1.1.2,6.10.9
defined,6.10.1
preprocessing tokens, 5.1.1.2,6.4, 6.10
preprocessing translation unit,5.1.1.1
preprocessor,6.10
PRIcFASTNmacros,7.8.1
PRIcLEASTNmacros,7.8.1
PRIcMAXmacros,7.8.1
PRIcNmacros,7.8.1
PRIcPTRmacros,7.8.1
primary expression,6.5.1
printffunction, 7.19.1,7.19.6.3, 7.19.6.10
printing character, 5.2.2,7.4, 7.4.1.8
printing wide character,7.25.2
program diagnostics,7.2.1
program execution, 5.1.2.2.2,5.1.2.3
program file,5.1.1.1
program image,5.1.1.2
program name (argv[0]),5.1.2.2.1
program parameters,5.1.2.2.1
program startup,5.1.2, 5.1.2.1, 5.1.2.2.1
program structure,5.1.1.1
program termination,5.1.2, 5.1.2.1, 5.1.2.2.3,

```
5.1.2.3
program, conforming, 4
program, strictly conforming, 4
promotions
default argument,6.5.2.2
integer, 5.1.2.3,6.3.1.1
prototype,seefunction prototype
pseudo-random sequence functions,7.20.2
PTRDIFF_MAXmacro,7.18.3
PTRDIFF_MINmacro,7.18.3
ptrdiff_ttype,7.17, 7.18.3, 7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2
punctuators,6.4.6
putcfunction, 7.19.1,7.19.7.8, 7.19.7.9
putcharfunction, 7.19.1,7.19.7.9
putsfunction, 7.19.1,7.19.7.10
putwcfunction, 7.19.1,7.24.3.8, 7.24.3.9
putwcharfunction, 7.19.1,7.24.3.9
```
```
qsortfunction, 7.20.5,7.20.5.2
qualified types,6.2.5
qualified version of type,6.2.5
question-mark escape sequence (\?),6.4.4.4
quiet NaN,5.2.4.2.2
```
```
raisefunction, 7.14, 7.14.1.1,7.14.2.1, 7.20.4.1
randfunction, 7.20,7.20.2.1, 7.20.2.2
RAND_MAXmacro,7.20, 7.20.2.1
range error,7.12.1, 7.12.5.3, 7.12.5.4, 7.12.5.5,
7.12.6.1, 7.12.6.2, 7.12.6.3, 7.12.6.5,
7.12.6.6, 7.12.6.7, 7.12.6.8, 7.12.6.9,
7.12.6.10, 7.12.6.13, 7.12.7.3, 7.12.7.4,
7.12.8.2, 7.12.8.3, 7.12.8.4, 7.12.9.5,
7.12.11.3, 7.12.12.1
rank,seeinteger conversion rank
real floating type conversion, 6.3.1.4, 6.3.1.5,
6.3.1.7, F.3, F.4
real floating types,6.2.5
real type domain,6.2.5
real types,6.2.5
real-floating,7.12.3
reallocfunction, 7.20.3, 7.20.3.2,7.20.3.4
recommended practice,3.16
recursion, 6.5.2.2
recursive function call,6.5.2.2
redefinition of macro,6.10.3
reentrancy, 5.1.2.3,5.2.3
library functions,7.1.4
referenced type,6.2.5
registerstorage-class specifier,6.7.1, 6.9
relational expressions,6.5.8
```
532 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

reliability of data, interrupted,5.1.2.3
remainder assignment operator (%=),6.5.16.2
remainder functions,7.12.10,F.9.7
remainderfunctions,7.12.10.2, 7.12.10.3, F.3,
F.9.7.2
remainder operator (%),6.5.5
remaindertype-generic macro,7.22
removefunction,7.19.4.1, 7.19.4.4
remquofunctions,7.12.10.3, F.3,F.9.7.3
remquotype-generic macro,7.22
renamefunction,7.19.4.2
representations of types,6.2.6
pointer,6.2.5
rescanning and replacement, 6.10.3.4
reserved identifiers,6.4.1,7.1.3
restartable multibyte/wide character conversion
functions,7.24.6.3
restartable multibyte/wide string conversion
functions,7.24.6.4
restore calling environment function,7.13.2
restricttype qualifier,6.7.3,6.7.3.1
restrict-qualified type,6.2.5, 6.7.3
returnstatement,6.8.6.4
rewindfunction, 7.19.5.3, 7.19.7.11,7.19.9.5,
7.24.3.10
right-shift assignment operator (>>=),6.5.16.2
right-shift operator (>>),6.5.7
rintfunctions,7.12.9.4, F.3,F.9.6.4
rinttype-generic macro,7.22
roundfunctions,7.12.9.6,F.9.6.6
roundtype-generic macro,7.22
rounding mode, floating point, 5.2.4.2.2
rvalue,6.3.2.1

```
same scope,6.2.1
save calling environment function,7.13.1
scalar types,6.2.5
scalblnfunction,7.12.6.13, F.3,F.9.3.13
scalblntype-generic macro,7.22
scalbnfunction,7.12.6.13, F.3,F.9.3.13
scalbntype-generic macro,7.22
scanffunction, 7.19.1,7.19.6.4, 7.19.6.11
scanlist,7.19.6.2,7.24.2.2
scanset,7.19.6.2,7.24.2.2
SCHAR_MAXmacro,5.2.4.2.1
SCHAR_MINmacro,5.2.4.2.1
SCNcFASTNmacros,7.8.1
SCNcLEASTNmacros,7.8.1
SCNcMAXmacros,7.8.1
SCNcNmacros,7.8.1
SCNcPTRmacros,7.8.1
```
```
scope of identifier,6.2.1, 6.9.2
search functions
string,7.21.5
utility,7.20.5
wide string,7.24.4.5
SEEK_CURmacro,7.19.1, 7.19.9.2
SEEK_ENDmacro,7.19.1, 7.19.9.2
SEEK_SETmacro,7.19.1, 7.19.9.2
selection statements,6.8.4
self-referential structure,6.7.2.3
semicolon punctuator (;), 6.7, 6.7.2.1, 6.8.3,
6.8.5, 6.8.6
separate compilation,5.1.1.1
separate translation,5.1.1.1
sequence points,5.1.2.3, 6.5, 6.8, 7.1.4, 7.19.6,
7.20.5, 7.24.2, C
sequencing of statements,6.8
setbuffunction, 7.19.3, 7.19.5.1,7.19.5.5
setjmpmacro, 7.1.3,7.13.1.1, 7.13.2.1
setjmp.hheader,7.13
setlocalefunction,7.11.1.1, 7.11.2.1
setvbuffunction, 7.19.1, 7.19.3, 7.19.5.1,
7.19.5.5,7.19.5.6
shall, 4
shift expressions,6.5.7
shift sequence,7.1.1
shift states,5.2.1.2
short identifier, character, 5.2.4.1,6.4.3
short inttype,6.2.5, 6.3.1.1, 6.7.2, 7.19.6.1,
7.19.6.2, 7.24.2.1, 7.24.2.2
short inttype conversion,6.3.1.1,6.3.1.3,
6.3.1.4,6.3.1.8
SHRT_MAXmacro,5.2.4.2.1
SHRT_MINmacro,5.2.4.2.1
side effects,5.1.2.3, 6.5
SIG_ATOMIC_MAXmacro,7.18.3
SIG_ATOMIC_MINmacro,7.18.3
sig_atomic_ttype,7.14, 7.14.1.1, 7.18.3
SIG_DFLmacro,7.14, 7.14.1.1
SIG_ERRmacro,7.14, 7.14.1.1
SIG_IGNmacro,7.14, 7.14.1.1
SIGABRTmacro,7.14, 7.20.4.1
SIGFPEmacro,7.14, 7.14.1.1, J.5.17
SIGILLmacro,7.14, 7.14.1.1
SIGINTmacro,7.14
sign and magnitude,6.2.6.2
sign bit,6.2.6.2
signalfunction,7.14.1.1, 7.20.4.4
signal handler, 5.1.2.3, 5.2.3,7.14.1.1, 7.14.2.1
signal handling functions,7.14.1
signal.hheader,7.14, 7.26.6
```
```
Index 533
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

signaling NaN,5.2.4.2.2
signals, 5.1.2.3, 5.2.3,7.14.1
signbitmacro,7.12.3.6,F.3
signed chartype,6.2.5, 7.19.6.1, 7.19.6.2,
7.24.2.1, 7.24.2.2
signed character, 6.3.1.1
signed integer types,6.2.5, 6.3.1.3, 6.4.4.1
signedtype conversion,6.3.1.1,6.3.1.3,6.3.1.4,
6.3.1.8
signedtypes,6.2.5, 6.7.2
significand part,6.4.4.2
SIGSEGVmacro,7.14, 7.14.1.1
SIGTERMmacro,7.14
simple assignment operator (=),6.5.16.1
sinfunctions,7.12.4.6,F.9.1.6
sintype-generic macro,7.22,G.7
single-byte character,3.7.1, 5.2.1.2
single-byte/wide character conversion functions,
7.24.6.1
single-precision arithmetic,5.1.2.3
single-quote escape sequence (\'),6.4.4.4,6.4.5
sinhfunctions,7.12.5.5,F.9.2.5
sinhtype-generic macro,7.22,G.7
SIZE_MAXmacro,7.18.3
size_ttype, 6.5.3.4,7.17, 7.18.3,7.19.1,
7.19.6.1, 7.19.6.2,7.20,7.21.1,7.23.1,
7.24.1, 7.24.2.1, 7.24.2.2
sizeofoperator, 6.3.2.1, 6.5.3,6.5.3.4
snprintffunction,7.19.6.5, 7.19.6.12
sorting utility functions,7.20.5
source character set, 5.1.1.2,5.2.1
source file,5.1.1.1
name,6.10.4, 6.10.8
source file inclusion,6.10.2
source lines,5.1.1.2
source text,5.1.1.2
space character (''), 5.1.1.2,5.2.1, 6.4, 7.4.1.3,
7.4.1.10, 7.25.2.1.3
sprintffunction,7.19.6.6, 7.19.6.13
sqrtfunctions,7.12.7.5, F.3,F.9.4.5
sqrttype-generic macro,7.22
srandfunction,7.20.2.2
sscanffunction,7.19.6.7, 7.19.6.14
standard error stream, 7.19.1,7.19.3, 7.19.10.4
standard headers, 4,7.1.2
<assert.h>,7.2, B.1
<complex.h>, 5.2.4.2.2,7.3, 7.22, 7.26.1,
G.6, J.5.17
<ctype.h>,7.4, 7.26.2
<errno.h>,7.5, 7.26.3
<fenv.h>, 5.1.2.3, 5.2.4.2.2,7.6, 7.12, F, H

```
<float.h>,4,5.2.4.2.2,7.7, 7.20.1.3,
7.24.4.1.1
<inttypes.h>,7.8, 7.26.4
<iso646.h>,4,7.9
<limits.h>,4,5.2.4.2.1, 6.2.5,7.10
<locale.h>,7.11, 7.26.5
<math.h>, 5.2.4.2.2, 6.5,7.12, 7.22, F,F. 9,
J.5.17
<setjmp.h>,7.13
<signal.h>,7.14, 7.26.6
<stdarg.h>, 4, 6.7.5.3,7.15
<stdbool.h>,4,7.16, 7.26.7, H
<stddef.h>, 4, 6.3.2.1, 6.3.2.3, 6.4.4.4,
6.4.5, 6.5.3.4, 6.5.6,7.17
<stdint.h>, 4, 5.2.4.2, 6.10.1, 7.8,7.18,
7.26.8
<stdio.h>,7.19, 7.26.9, F
<stdlib.h>,7.20, 7.26.10, F
<string.h>,7.21, 7.26.11
<tgmath.h>,7.22,G.7
<time.h>,7.23
<wchar.h>, 7.19.1,7.24, 7.26.12, F
<wctype.h>,7.25, 7.26.13
standard input stream, 7.19.1,7.19.3
standard integer types,6.2.5
standard output stream, 7.19.1,7.19.3
standard signed integer types,6.2.5
state-dependent encoding,5.2.1.2, 7.20.7
statements,6.8
break,6.8.6.3
compound,6.8.2
continue,6.8.6.2
do,6.8.5.2
else,6.8.4.1
expression,6.8.3
for,6.8.5.3
goto,6.8.6.1
if,6.8.4.1
iteration,6.8.5
jump,6.8.6
labeled,6.8.1
null,6.8.3
return,6.8.6.4
selection,6.8.4
sequencing,6.8
switch,6.8.4.2
while,6.8.5.1
static storage duration,6.2.4
staticstorage-class specifier, 6.2.2, 6.2.4,6.7.1
static, in array declarators, 6.7.5.2,6.7.5.3
stdarg.hheader, 4, 6.7.5.3,7.15
```
534 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

stdbool.hheader, 4,7.16, 7.26.7, H
STDC,6.10.6, 6.11.8
stddef.hheader, 4, 6.3.2.1, 6.3.2.3, 6.4.4.4,
6.4.5, 6.5.3.4, 6.5.6,7.17
stderrmacro,7.19.1, 7.19.2, 7.19.3
stdinmacro,7.19.1, 7.19.2, 7.19.3, 7.19.6.4,
7.19.7.6, 7.19.7.7, 7.24.2.12, 7.24.3.7
stdint.hheader, 4, 5.2.4.2, 6.10.1, 7.8,7.18,
7.26.8
stdio.hheader,7.19, 7.26.9, F
stdlib.hheader,7.20, 7.26.10, F
stdoutmacro,7.19.1, 7.19.2, 7.19.3, 7.19.6.3,
7.19.7.9, 7.19.7.10, 7.24.2.11, 7.24.3.9
storage duration,6.2.4
storage order of array,6.5.2.1
storage-class specifiers,6.7.1, 6.11.5
strcatfunction,7.21.3.1
strchrfunction,7.21.5.2
strcmpfunction, 7.21.4,7.21.4.2
strcollfunction, 7.11.1.1,7.21.4.3, 7.21.4.5
strcpyfunction,7.21.2.3
strcspnfunction,7.21.5.3
streams,7.19.2, 7.20.4.3
fully buffered,7.19.3
line buffered,7.19.3
orientation,7.19.2
standard error, 7.19.1,7.19.3
standard input, 7.19.1,7.19.3
standard output, 7.19.1,7.19.3
unbuffered,7.19.3
strerrorfunction, 7.19.10.4,7.21.6.2
strftimefunction, 7.11.1.1, 7.23.3,7.23.3.5,
7.24.5.1
strictly conforming program, 4
string,7.1.1
comparison functions,7.21.4
concatenation functions,7.21.3
conversion functions, 7.11.1.1
copying functions,7.21.2
library function conventions,7.21.1
literal, 5.1.1.2, 5.2.1, 6.3.2.1,6.4.5, 6.5.1, 6.7.8
miscellaneous functions,7.21.6
numeric conversion functions,7.8.2.3,7.20.1
search functions,7.21.5
string handling header,7.21
string.hheader,7.21, 7.26.11
stringizing,6.10.3.2, 6.10.9
strlenfunction,7.21.6.3
strncatfunction,7.21.3.2
strncmpfunction, 7.21.4,7.21.4.4
strncpyfunction,7.21.2.4

```
strpbrkfunction,7.21.5.4
strrchrfunction,7.21.5.5
strspnfunction,7.21.5.6
strstrfunction,7.21.5.7
strtodfunction, 7.12.11.2, 7.19.6.2,7.20.1.3,
7.24.2.2, F.3
strtoffunction, 7.12.11.2,7.20.1.3,F.3
strtoimaxfunction,7.8.2.3
strtokfunction,7.21.5.8
strtolfunction, 7.8.2.3, 7.19.6.2, 7.20.1.2,
7.20.1.4, 7.24.2.2
strtoldfunction, 7.12.11.2,7.20.1.3,F.3
strtollfunction, 7.8.2.3, 7.20.1.2,7.20.1.4
strtoulfunction, 7.8.2.3, 7.19.6.2, 7.20.1.2,
7.20.1.4, 7.24.2.2
strtoullfunction, 7.8.2.3, 7.20.1.2,7.20.1.4
strtoumaxfunction,7.8.2.3
struct hack,seeflexible array member
structure
arrow operator (−>),6.5.2.3
content,6.7.2.3
dot operator (.),6.5.2.3
initialization,6.7.8
member alignment,6.7.2.1
member name space,6.2.3
member operator (.), 6.3.2.1,6.5.2.3
pointer operator (−>),6.5.2.3
specifier,6.7.2.1
tag, 6.2.3,6.7.2.3
type,6.2.5, 6.7.2.1
strxfrmfunction, 7.11.1.1,7.21.4.5
subscripting,6.5.2.1
subtraction assignment operator (−=),6.5.16.2
subtraction operator (−),6.5.6, F.3, G.5.2
suffix
floating constant,6.4.4.2
integer constant,6.4.4.1
switch body,6.8.4.2
switchcaselabel, 6.8.1,6.8.4.2
switchdefaultlabel, 6.8.1,6.8.4.2
switchstatement, 6.8.1,6.8.4.2
swprintffunction,7.24.2.3, 7.24.2.7
swscanffunction,7.24.2.4, 7.24.2.8
symbols, 3
syntactic categories,6.1
syntax notation,6.1
syntax rule precedence,5.1.1.2
syntax summary, language,A
systemfunction,7.20.4.6
```
```
tab characters,5.2.1, 6.4
```
```
Index 535
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

tag name space,6.2.3
tags,6.7.2.3
tanfunctions,7.12.4.7,F.9.1.7
tantype-generic macro,7.22,G.7
tanhfunctions,7.12.5.6,F.9.2.6
tanhtype-generic macro,7.22,G.7
tentative definition,6.9.2
terms, 3
text streams,7.19.2, 7.19.7.11, 7.19.9.2, 7.19.9.4
tgammafunctions,7.12.8.4,F.9.5.4
tgammatype-generic macro,7.22
tgmath.hheader,7.22,G.7
time
broken down,7.23.1, 7.23.2.3, 7.23.3, 7.23.3.1,
7.23.3.3, 7.23.3.4, 7.23.3.5
calendar,7.23.1, 7.23.2.2, 7.23.2.3, 7.23.2.4,
7.23.3.2, 7.23.3.3, 7.23.3.4
components,7.23.1
conversion functions,7.23.3
wide character,7.24.5
local,7.23.1
manipulation functions,7.23.2
timefunction,7.23.2.4
time.hheader,7.23
time_ttype,7.23.1
tmstructure type,7.23.1, 7.24.1
TMP_MAXmacro,7.19.1, 7.19.4.3, 7.19.4.4
tmpfilefunction,7.19.4.3, 7.20.4.3
tmpnamfunction, 7.19.1, 7.19.4.3,7.19.4.4
token, 5.1.1.2,6.4,see alsopreprocessing tokens
token concatenation,6.10.3.3
token pasting,6.10.3.3
tolowerfunction,7.4.2.1
toupperfunction,7.4.2.2
towctransfunction,7.25.3.2.1, 7.25.3.2.2
towlowerfunction,7.25.3.1.1, 7.25.3.2.1
towupperfunction,7.25.3.1.2, 7.25.3.2.1
translation environment, 5 ,5.1.1
translation limits,5.2.4.1
translation phases,5.1.1.2
translation unit,5.1.1.1, 6.9
trap representation,6.2.6.1
trigonometric functions
complex,7.3.5,G.6.1
real,7.12.4,F.9.1
trigraph sequences, 5.1.1.2,5.2.1.1
truemacro,7.16
truncfunctions,7.12.9.8,F.9.6.8
trunctype-generic macro,7.22
truncation toward zero,6.5.5
two’s complement,6.2.6.2, 7.18.1.1

```
type category,6.2.5
type conversion,6.3
type definitions,6.7.7
type domain,6.2.5,G.2
type names,6.7.6
type qualifiers,6.7.3
type specifiers,6.7.2
type-generic macro,7.22, G.7
typedefdeclaration,6.7.7
typedefstorage-class specifier, 6.7.1,6.7.7
types,6.2.5
character, 6.7.8
compatible,6.2.7, 6.7.2, 6.7.3, 6.7.5
complex,6.2.5,G
composite,6.2.7
const qualified, 6.7.3
conversions,6.3
imaginary,G
restrict qualified, 6.7.3
volatile qualified, 6.7.3
```
```
UCHAR_MAXmacro,5.2.4.2.1
UINT_FASTN_MAXmacros,7.18.2.3
uint_fastN_ttypes,7.18.1.3
UINT_LEASTN_MAXmacros,7.18.2.2
uint_leastN_ttypes,7.18.1.2
UINT_MAXmacro,5.2.4.2.1
UINTMAX_Cmacro,7.18.4.2
UINTMAX_MAXmacro, 7.8.2.3, 7.8.2.4,7.18.2.5
uintmax_ttype,7.18.1.5, 7.19.6.1, 7.19.6.2,
7.24.2.1, 7.24.2.2
UINTN_Cmacros,7.18.4.1
UINTN_MAXmacros,7.18.2.1
uintN_ttypes,7.18.1.1
UINTPTR_MAXmacro,7.18.2.4
uintptr_ttype,7.18.1.4
ULLONG_MAXmacro,5.2.4.2.1, 7.20.1.4,
7.24.4.1.2
ULONG_MAXmacro,5.2.4.2.1, 7.20.1.4,
7.24.4.1.2
unary arithmetic operators,6.5.3.3
unary expression,6.5.3
unary minus operator (−),6.5.3.3,F.3
unary operators,6.5.3
unary plus operator (+),6.5.3.3
unbuffered stream,7.19.3
undefpreprocessing directive,6.10.3.5, 7.1.3,
7.1.4
undefined behavior,3.4.3,4,J.2
underscore character,6.4.2.1
underscore, leading, in identifier,7.1.3
```
536 Index


©ISO/IEC ISO/IEC 9899:1999 (E)

ungetcfunction, 7.19.1,7.19.7.11, 7.19.9.2,
7.19.9.3
ungetwcfunction, 7.19.1,7.24.3.10
union
arrow operator (−>),6.5.2.3
content,6.7.2.3
dot operator (.),6.5.2.3
initialization,6.7.8
member alignment,6.7.2.1
member name space,6.2.3
member operator (.), 6.3.2.1,6.5.2.3
pointer operator (−>),6.5.2.3
specifier,6.7.2.1
tag, 6.2.3,6.7.2.3
type,6.2.5, 6.7.2.1
universal character name,6.4.3
unqualified type,6.2.5
unqualified version of type,6.2.5
unsigned integer suffix,uorU,6.4.4.1
unsigned integer types,6.2.5, 6.3.1.3, 6.4.4.1
unsignedtype conversion,6.3.1.1,6.3.1.3,
6.3.1.4,6.3.1.8
unsignedtypes,6.2.5, 6.7.2, 7.19.6.1, 7.19.6.2,
7.24.2.1, 7.24.2.2
unspecified behavior,3.4.4,4,J.1
unspecified value,3.17.3
uppercase letter,5.2.1
use of library functions,7.1.4
USHRT_MAXmacro,5.2.4.2.1
usual arithmetic conversions,6.3.1.8, 6.5.5, 6.5.6,
6.5.8, 6.5.9, 6.5.10, 6.5.11, 6.5.12, 6.5.15
utilities, general,7.20
wide string,7.24.4

```
va_argmacro, 7.15, 7.15.1,7.15.1.1, 7.15.1.2,
7.15.1.4, 7.19.6.8, 7.19.6.9, 7.19.6.10,
7.19.6.11, 7.19.6.12, 7.19.6.13, 7.19.6.14,
7.24.2.5, 7.24.2.6, 7.24.2.7, 7.24.2.8,
7.24.2.9, 7.24.2.10
va_copymacro, 7.15, 7.15.1, 7.15.1.1,7.15.1.2,
7.15.1.3
va_endmacro, 7.1.3, 7.15, 7.15.1,7.15.1.3,
7.15.1.4, 7.19.6.8, 7.19.6.9, 7.19.6.10,
7.19.6.11, 7.19.6.12, 7.19.6.13, 7.19.6.14,
7.24.2.5, 7.24.2.6, 7.24.2.7, 7.24.2.8,
7.24.2.9, 7.24.2.10
va_listtype,7.15, 7.15.1.3
va_startmacro, 7.15, 7.15.1, 7.15.1.1,
7.15.1.2, 7.15.1.3,7.15.1.4, 7.19.6.8,
7.19.6.9, 7.19.6.10, 7.19.6.11, 7.19.6.12,
7.19.6.13, 7.19.6.14, 7.24.2.5, 7.24.2.6,
```
```
7.24.2.7, 7.24.2.8, 7.24.2.9, 7.24.2.10
value,3.17
value bits,6.2.6.2
variable arguments,6.10.3, 7.15
variable arguments header,7.15
variable length array, 6.7.5,6.7.5.2
variably modified type,6.7.5, 6.7.5.2
vertical-tab character,5.2.1, 6.4
vertical-tab escape sequence (\v),5.2.2, 6.4.4.4,
7.4.1.10
vfprintffunction, 7.19.1,7.19.6.8
vfscanffunction, 7.19.1, 7.19.6.8,7.19.6.9
vfwprintffunction, 7.19.1,7.24.2.5
vfwscanffunction, 7.19.1,7.24.2.6, 7.24.3.10
visibility of identifier,6.2.1
void expression,6.3.2.2
voidfunction parameter,6.7.5.3
voidtype,6.2.5, 6.3.2.2, 6.7.2
voidtype conversion,6.3.2.2
volatile storage,5.1.2.3
volatiletype qualifier,6.7.3
volatile-qualified type,6.2.5, 6.7.3
vprintffunction, 7.19.1, 7.19.6.8,7.19.6.10
vscanffunction, 7.19.1, 7.19.6.8,7.19.6.11
vsnprintffunction, 7.19.6.8,7.19.6.12
vsprintffunction, 7.19.6.8,7.19.6.13
vsscanffunction, 7.19.6.8,7.19.6.14
vswprintffunction,7.24.2.7
vswscanffunction,7.24.2.8
vwprintffunction, 7.19.1,7.24.2.9
vwscanffunction, 7.19.1,7.24.2.10, 7.24.3.10
```
```
warnings, I
wchar.hheader, 7.19.1,7.24, 7.26.12, F
WCHAR_MAXmacro,7.18.3,7.24.1
WCHAR_MINmacro,7.18.3,7.24.1
wchar_ttype, 3.7.3, 6.4.4.4, 6.4.5, 6.7.8,
6.10.8,7.17, 7.18.3, 7.19.6.1, 7.19.6.2,7.20,
7.24.1, 7.24.2.1, 7.24.2.2
wcrtombfunction, 7.19.3, 7.19.6.2, 7.24.2.2,
7.24.6.3.3, 7.24.6.4.2
wcscatfunction,7.24.4.3.1
wcschrfunction,7.24.4.5.1
wcscmpfunction,7.24.4.4.1, 7.24.4.4.4
wcscollfunction,7.24.4.4.2, 7.24.4.4.4
wcscpyfunction,7.24.4.2.1
wcscspnfunction,7.24.4.5.2
wcsftimefunction, 7.11.1.1,7.24.5.1
wcslenfunction,7.24.4.6.1
wcsncatfunction,7.24.4.3.2
wcsncmpfunction,7.24.4.4.3
```
```
Index 537
```

ISO/IEC 9899:1999 (E) ©ISO/IEC

wcsncpyfunction,7.24.4.2.2
wcspbrkfunction,7.24.4.5.3
wcsrchrfunction,7.24.4.5.4
wcsrtombsfunction,7.24.6.4.2
wcsspnfunction,7.24.4.5.5
wcsstrfunction,7.24.4.5.6
wcstodfunction, 7.19.6.2, 7.24.2.2
wcstodfunction,7.24.4.1.1
wcstoffunction,7.24.4.1.1
wcstoimaxfunction,7.8.2.4
wcstokfunction,7.24.4.5.7
wcstolfunction, 7.8.2.4, 7.19.6.2, 7.24.2.2,
7.24.4.1.2
wcstoldfunction,7.24.4.1.1
wcstollfunction, 7.8.2.4,7.24.4.1.2
wcstombsfunction,7.20.8.2, 7.24.6.4
wcstoulfunction, 7.8.2.4, 7.19.6.2, 7.24.2.2,
7.24.4.1.2
wcstoullfunction, 7.8.2.4,7.24.4.1.2
wcstoumaxfunction,7.8.2.4
wcsxfrmfunction,7.24.4.4.4
wctobfunction,7.24.6.1.2, 7.25.2.1
wctombfunction,7.20.7.3, 7.20.8.2, 7.24.6.3
wctransfunction, 7.25.3.2.1,7.25.3.2.2
wctrans_ttype,7.25.1, 7.25.3.2.2
wctypefunction, 7.25.2.2.1,7.25.2.2.2
wctype.hheader,7.25, 7.26.13
wctype_ttype,7.25.1, 7.25.2.2.2
WEOFmacro,7.24.1, 7.24.3.1, 7.24.3.3, 7.24.3.6,
7.24.3.7, 7.24.3.8, 7.24.3.9, 7.24.3.10,
7.24.6.1.1,7.25.1
whilestatement,6.8.5.1
white space, 5.1.1.2,6.4, 6.10, 7.4.1.10,
7.25.2.1.10
white-space characters,6.4
wide character,3.7.3
case mapping functions,7.25.3.1
extensible,7.25.3.2
classification functions,7.25.2.1
extensible,7.25.2.2
constant,6.4.4.4
formatted input/output functions,7.24.2
input functions,7.19.1
input/output functions,7.19.1,7.24.3
output functions,7.19.1
single-byte conversion functions,7.24.6.1
wide string,7.1.1
wide string comparison functions,7.24.4.4
wide string concatenation functions,7.24.4.3
wide string copying functions,7.24.4.2
wide string literal,seestring literal

```
wide string miscellaneous functions,7.24.4.6
wide string numeric conversion functions,7.8.2.4,
7.24.4.1
wide string search functions,7.24.4.5
wide-oriented stream,7.19.2
width,6.2.6.2
WINT_MAXmacro,7.18.3
WINT_MINmacro,7.18.3
wint_ttype, 7.18.3, 7.19.6.1,7.24.1, 7.24.2.1,
7.25.1
wmemchrfunction,7.24.4.5.8
wmemcmpfunction,7.24.4.4.5
wmemcpyfunction,7.24.4.2.3
wmemmovefunction,7.24.4.2.4
wmemsetfunction,7.24.4.6.2
wprintffunction, 7.19.1, 7.24.2.9,7.24.2.11
wscanffunction, 7.19.1, 7.24.2.10,7.24.2.12,
7.24.3.10
```
```
xormacro,7.9
xor_eqmacro,7.9
```
538 Index



ISO/IEC 9899:1999(E)

ICS 35.060
Price based on 537 pages

© ISO/IEC 1999 – All rights reserved


