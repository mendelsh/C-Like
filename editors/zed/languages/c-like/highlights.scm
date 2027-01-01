; Colors. The last rule that fits a name gives its color. (Of two names for
; one color, Zed takes the last its theme has.)

(identifier) @variable

((identifier) @type
 (#match? @type "^[A-Z]$|^[A-Z][a-z0-9]"))

((identifier) @constant
 (#match? @constant "^_*[A-Z][A-Z0-9_]+$"))

[
  "typedef" "struct" "union" "enum" "sizeof" "typeof" "__typeof__" "offsetof"
  "return" "break" "continue" "goto" "if" "else" "switch" "case" "default"
  "for" "while" "do" "defer" "as" "_Generic" "asm" "__asm__" "__asm"
  "__attribute__" "__declspec" "static" "extern"
] @keyword

(storage_class_specifier) @keyword
(type_qualifier) @keyword
(alignof_expression
  ["alignof" "_Alignof" "__alignof__" "__alignof" "_alignof"] @keyword)

[
  "#module" "#import" "#generic" "#macro" "#endmacro"
  "#define" "#include" "#if" "#ifdef" "#ifndef" "#elif" "#elifdef" "#elifndef"
  "#else" "#endif" "defined"
  (preproc_directive)
] @preproc

[
  "+" "-" "*" "/" "%" "~" "&" "|" "^" "<<" ">>" "<<<" ">>>" "^^" "@"
  "=" "+=" "-=" "*=" "/=" "%=" "&=" "|=" "^=" "<<=" ">>=" "<<<=" ">>>=" "^^=" "@="
  "==" "!=" "<" ">" "<=" ">=" "!" "&&" "||" "++" "--" "->" "?" ".."
] @operator

["." ";" "," ":"] @punctuation.delimiter
["{" "}" "(" ")" "[" "]"] @punctuation.bracket

(string_literal) @string
(system_lib_string) @string
(char_literal) @string
(escape_sequence) @string.escape

(number_literal) @number
[(true) (false)] @boolean
(null) @constant

(comment) @comment

; --- types ---

(type_identifier) @type
(primitive_type) @type
(sized_type_specifier) @type
(generic_parameter name: (identifier) @type)
((generic_parameter name: (identifier) @constant)
 (#match? @constant "^[a-z]|^[A-Z][A-Z0-9_]+$"))
(qualified_type module: (identifier) @variable.special @namespace)

; --- names ---

(field_identifier) @property
(field_designator (field_identifier) @property)
(statement_identifier) @label
(enumerator name: (identifier) @constant)
(named_argument name: (identifier) @property)

((field_identifier) @constant
 (#match? @constant "^[A-Z][A-Z0-9_]+$"))

(qualified_identifier module: (identifier) @variable.special @namespace)
((qualified_identifier name: (identifier) @constant)
 (#match? @constant "^[A-Z][A-Z0-9_]+$"))

(import path: (module_path (identifier) @variable.special @namespace))
(import alias: (identifier) @variable.special @namespace)
(module_directive name: (module_path (identifier) @variable.special @namespace))

; --- functions ---

(call_expression function: (identifier) @function)
(call_expression
  function: (field_expression field: (field_identifier) @function))
(generic_function function: (identifier) @function)
(generic_function (field_identifier) @function)
(generic_function module: (identifier) @variable.special @namespace)
(operator_name) @function

(function_declarator declarator: (identifier) @function)
(function_declarator
  declarator: (qualified_identifier name: (identifier) @function))

(macro_statement function: (identifier) @function)
(macro_statement
  function: (qualified_identifier name: (identifier) @function))
(macro_definition name: (identifier) @function)
(preproc_function_def name: (identifier) @function)
(preproc_def name: (identifier) @constant)
(function_definition macro: (identifier) @attribute)

; (a macro's call, written in capitals)
((call_expression function: (identifier) @constant)
 (#match? @constant "^[A-Z][A-Z0-9_]+$"))
