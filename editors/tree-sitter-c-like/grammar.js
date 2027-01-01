// The grammar of C-Like (.c-l files) for tree-sitter: C's own grammar
// (tree-sitter-c) and what C-Like adds to it. Editors color a file with it.
// `tree-sitter generate` makes src/parser.c from this file (README.md).

const C = require('tree-sitter-c/grammar');
const PREC = C.PREC;

const commaSep1 = rule => seq(rule, repeat(seq(',', rule)));
// (before C's preproc_directive, any # word)
const directive = word => alias(token(prec(1, new RegExp('#[ \t]*' + word))), '#' + word);
const END_OF_LINE = /\r?\n/;

// C's operators with more of them: [sign, level].
const MORE_BINARY = [
  ['<<<', PREC.SHIFT],
  ['>>>', PREC.SHIFT],
  ['@', PREC.MULTIPLY],
];

// The signs a macro is given by themselves.
const SIGNS = ['+', '-', '*', '/', '%', '&', '|', '^', '<<', '>>', '<<<', '>>>',
               '<', '<=', '>', '>=', '==', '!=', '^^', '@'];

module.exports = grammar(C, {
  name: 'c_like',

  conflicts: ($, old) => old.concat([
    [$.argument_list, $.macro_type_specifier],
    [$.qualified_type, $.qualified_identifier],
    [$.qualified_identifier, $._string_part],
    [$.expression, $.qualified_identifier],
    [$.expression, $.macro_statement],
    [$.expression, $.qualified_type, $.qualified_identifier],
    [$.type_specifier, $.expression, $.macro_type_specifier, $.macro_statement],
    [$.function_definition, $._declaration_modifiers],
    [$.function_definition, $.type_specifier, $.expression],
    [$.function_definition, $.type_specifier],
    [$.comma_expression, $.initializer_list],
    [$.comma_expression, $.initializer_pair],
    [$.abstract_array_declarator, $.type_descriptor],
    [$.compound_statement, $.initializer_list],
    [$.subscript_designator, $._type_or_value],
    [$.generic_parameter, $.named_argument],
    [$.generic_function],
    [$.qualified_type, $.generic_function],
    [$.generic_type, $.generic_function],
    [$.type_specifier, $.expression, $.generic_parameter],
  ]),

  rules: {
    _top_level_item: ($, old) => choice(old, $._c_like_item),
    _block_item: ($, old) => choice(old, $._c_like_item),

    _c_like_item: $ => choice(
      $.module_directive,
      $.import_directive,
      $.generic_directive,
      $.macro_definition,
      $.generic_definition,
      $.private_block,
    ),

    // --- modules ---

    // #module list
    module_directive: $ => seq(directive('module'), field('name', $.module_path)),

    // #import std/list as l    #import ( ... )    #import "x.h" (C's)
    import_directive: $ => seq(
      directive('import'),
      choice(
        $.import,
        seq('(', repeat($.import), ')'),
        $.string_literal,
        $.system_lib_string,
      ),
    ),
    import: $ => seq(
      field('path', $.module_path),
      optional(seq('as', field('alias', $.identifier))),
    ),
    module_path: $ => seq(
      $.identifier,
      repeat(seq(token.immediate('/'), $.identifier)),
    ),

    // static { ... }: private to the module
    private_block: $ => seq('static', $.declaration_list),

    // #macro SWAP(T, a, b) ... #endmacro
    macro_definition: $ => seq(
      optional('static'),
      directive('macro'),
      field('name', $.identifier),
      optional(field('parameters', $.preproc_params)),
      END_OF_LINE,
      optional(field('body', $.macro_body)),
      directive('endmacro'),
    ),
    macro_body: _ => repeat1(token(prec(-1, choice(
      /[^#\s][^\n]*/,
      /#([^e\n]|e[^n\n]|en[^d\n]|end[^m\n])[^\n]*/,
    )))),

    // #if defined(simd.SSE2)
    _preproc_expression: ($, old) => choice(old, $.qualified_identifier),
    preproc_defined: ($, old) => choice(
      old,
      prec(PREC.CALL, seq('defined', '(', $.qualified_identifier, ')')),
    ),

    // --- generics ---

    // #generic T, SHRINK = 0
    generic_directive: $ => seq(
      directive('generic'),
      commaSep1($.generic_parameter),
      END_OF_LINE,
    ),

    // [T, n = 4] before a function, a struct or a typedef
    generic_definition: $ => prec.dynamic(3, seq(
      field('parameters', $.generic_parameters),
      choice($.function_definition, $.type_definition, $._empty_declaration),
    )),
    generic_parameters: $ => seq('[', commaSep1($.generic_parameter), ']'),
    generic_parameter: $ => seq(
      field('name', $.identifier),
      optional(seq('=', field('default', $._type_or_value))),
    ),

    // [int, 4, SHRINK = 2]
    generic_arguments: $ => seq(
      '[',
      commaSep1(choice($._type_or_value, $.named_argument)),
      ']',
    ),
    named_argument: $ => seq(
      field('name', $.identifier), '=', field('value', $._type_or_value),
    ),
    _type_or_value: $ => choice(prec.dynamic(1, $.type_descriptor), $.expression),

    // --- types ---

    type_specifier: ($, old) => choice(
      old,
      $.qualified_type,
      $.generic_type,
      $.typeof_type,
      $.array_type,
    ),

    // list.List
    qualified_type: $ => prec.dynamic(-1, seq(
      field('module', $.identifier), '.', field('name', $._type_identifier),
    )),

    // [int]list.List
    generic_type: $ => seq(
      field('arguments', $.generic_arguments),
      field('type', choice($._type_identifier, $.qualified_type)),
    ),

    typeof_type: $ => seq(
      choice('typeof', '__typeof__'), '(', $._type_or_value, ')',
    ),

    // int[4], int[..]
    array_type: $ => prec.dynamic(-1, prec.left(seq(
      field('element', $.type_specifier),
      '[',
      optional(field('size', choice('..', $.expression))),
      ']',
    ))),

    // int v[..]
    array_declarator: $ => sized($._declarator, $),
    array_field_declarator: $ => sized($._field_declarator, $),
    array_type_declarator: $ => sized($._type_declarator, $),
    abstract_array_declarator: $ => sized(optional($._abstract_declarator), $),

    // c.b3_twice: C's own name, declared in a module
    _declarator: ($, old) => choice(old, $.qualified_identifier),
    _declaration_declarator: ($, old) => choice(old, $.qualified_identifier),
    _type_declarator: ($, old) => choice(old, $.qualified_type),
    qualified_identifier: $ => seq(
      field('module', $.identifier), '.', field('name', $.identifier),
    ),

    // int : 4; in a struct
    field_declaration: ($, old) => choice(
      old,
      seq($._declaration_specifiers, $.bitfield_clause, ';'),
    ),

    // COLD int f(...): a macro that gives attributes
    function_definition: ($, old) => choice(
      old,
      prec.dynamic(-5, seq(
        optional($.storage_class_specifier),
        field('macro', $.identifier),
        optional($.storage_class_specifier),
        field('type', $.type_specifier),
        field('declarator', $._declarator),
        field('body', $.compound_statement),
      )),
    ),

    // [[maybe_unused]] ([[T]Pair]list.List is a type)
    attribute_declaration: _ => token(
      /\[\[\s*(nodiscard|deprecated|fallthrough|maybe_unused|noreturn|reproducible|unsequenced|gnu::|clang::)[^\]\n]*\]\]/,
    ),

    // size_t cap = 8
    parameter_declaration: ($, old) => seq(
      old,
      optional(seq('=', field('default', $._value))),
    ),

    // --- statements ---

    statement: ($, old) => choice(old, $.defer_statement, $.macro_statement),

    _top_level_statement: ($, old) => choice(old, $.defer_statement, $.macro_statement),

    storage_class_specifier: (_, old) => choice(old, '_Thread_local'),

    // EACH(list, i, { ... }): a macro's call with no ;
    macro_statement: $ => prec.dynamic(-20, seq(
      field('function', choice($.identifier, $.qualified_identifier)),
      field('arguments', $.argument_list),
    )),

    goto_statement: ($, old) => choice(old, seq('goto', '*', $.expression, ';')),

    defer_statement: $ => seq('defer', $.statement),

    return_statement: ($, old) => choice(old, seq('return', $.initializer_list, ';')),

    // --- expressions ---

    _value: $ => choice($.expression, $.initializer_list),

    _expression_not_binary: ($, old) => choice(
      old,
      $.slice_expression,
      $.generic_function,
      $.operator_call,
      $.text_of,
    ),

    // s[1..3], s[2..], s[..n]
    slice_expression: $ => prec(PREC.SUBSCRIPT, seq(
      field('argument', $.expression),
      '[',
      choice(
        seq(field('start', $.expression), '..', optional(field('end', $.expression))),
        seq('..', optional(field('end', $.expression))),
      ),
      ']',
    )),

    // [long]max(i, j)
    generic_function: $ => seq(
      field('arguments', $.generic_arguments),
      field('function', choice(
        $.identifier,
        seq(field('module', $.identifier), '.', $._field_identifier),
      )),
    ),

    // b $with 3, $lsb b
    operator_call: $ => choice(
      prec.left(PREC.ADD, seq(
        field('left', $.expression),
        field('function', $.operator_name),
        field('right', $._value),
      )),
      prec.right(PREC.UNARY, seq(
        field('function', $.operator_name),
        field('argument', $.expression),
      )),
    ),
    operator_name: _ => /\$[A-Za-z_][A-Za-z0-9_]*/,

    binary_expression: ($, old) => choice(
      old,
      ...MORE_BINARY.map(([sign, level]) => prec.left(level, seq(
        field('left', $.expression),
        field('operator', sign),
        field('right', $.expression),
      ))),
      prec.right(PREC.CALL, seq(             // (tighter than -x and a cast)
        field('left', $.expression),
        field('operator', '^^'),
        field('right', $.expression),
      )),
    ),

    assignment_expression: ($, old) => choice(
      old,
      prec.right(PREC.ASSIGNMENT, seq(
        field('left', $._assignment_left_expression),
        field('operator', choice('<<<=', '>>>=', '^^=', '@=')),
        field('right', $.expression),
      )),
      prec.right(PREC.ASSIGNMENT, seq(
        field('left', $._assignment_left_expression),
        field('operator', '='),
        field('right', $.initializer_list),
      )),
    ),

    argument_list: $ => seq(
      '(',
      optional(commaSep1(choice(
        $.expression,
        prec.dynamic(1, $.initializer_list),
        $.compound_statement,
        prec.dynamic(-1, $.type_descriptor),          // (a macro's)
        'struct', 'union', 'enum',                    // (std/type's kinds)
        ...SIGNS,                                     // (OPERATOR(add, +))
        seq('[', optional('..'), ']'),
      ))),
      ')',
    ),

    // C's numbers, but 1.. is 1 and a range's sign: the . of 1. is a sign of
    // its own, so that the longer .. is read where there are two.
    number_literal: _ => {
      const digits = /[0-9]+('[0-9]+)*/, hex = /[0-9a-fA-F]+('[0-9a-fA-F]+)*/;
      const power = /[eE][-+]?[0-9]+/, hex_power = /[pP][-+]?[0-9]+/;
      const ending = /[uUlLwWfFdDzZbB]*/;
      return choice(
        token(choice(
          seq(/0[bB][01]+('[01]+)*/, ending),
          seq(/0[xX]/, hex, optional(seq('.', optional(hex))), optional(hex_power), ending),
          seq(digits, optional(power), ending),
          seq(optional(digits), '.', digits, optional(power), ending),
          seq(digits, '.', choice(power, /[fFlL]/), ending),
        )),
        seq(token(digits), token.immediate(prec(1, '.'))),
      );
    },

    // "a" PREFIX "b": names and calls of macros between the strings
    concatenated_string: $ => prec.right(choice(
      seq($.string_literal, repeat1($._string_part)),
      seq(choice($.identifier, $.qualified_identifier), $.string_literal, repeat($._string_part)),
    )),
    _string_part: $ => choice(
      $.string_literal,
      $.identifier,
      $.qualified_identifier,
      alias($.string_call, $.call_expression),
    ),
    string_call: $ => prec(PREC.CALL, seq(
      field('function', $.identifier), field('arguments', $.argument_list),
    )),

    // #name in a macro: its text
    text_of: $ => seq('#', $.identifier),

    // ($ can't be part of a name)
    identifier: _ =>
      /(\p{XID_Start}|_|\\u[0-9A-Fa-f]{4}|\\U[0-9A-Fa-f]{8})(\p{XID_Continue}|\\u[0-9A-Fa-f]{4}|\\U[0-9A-Fa-f]{8})*/,
  },
});

// A declarator with its [ ]: C's, and [..] of a slice.
function sized(declarator, $) {
  return prec(1, seq(
    field('declarator', declarator),
    '[',
    repeat(choice($.type_qualifier, 'static')),
    field('size', optional(choice($.expression, '*', '..'))),
    ']',
  ));
}
