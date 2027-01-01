(module_directive
  "#module" @context
  name: (_) @name) @item

(preproc_def
  "#define" @context
  name: (_) @name) @item

(preproc_function_def
  "#define" @context
  name: (_) @name
  parameters: (preproc_params "(" @context ")" @context)) @item

(macro_definition
  "#macro" @context
  name: (_) @name) @item

(type_definition
  "typedef" @context
  declarator: (_) @name) @item

(struct_specifier
  "struct" @context
  name: (_) @name
  body: (_)) @item

(union_specifier
  "union" @context
  name: (_) @name
  body: (_)) @item

(enum_specifier
  "enum" @context
  name: (_) @name
  body: (_)) @item

(enumerator
  name: (_) @name) @item

(field_declaration
  declarator: (field_identifier) @name) @item

(function_definition
  type: (_) @context
  declarator: [
    (function_declarator
      declarator: (_) @name
      parameters: (parameter_list "(" @context ")" @context))
    (pointer_declarator
      "*" @context
      declarator: (function_declarator
        declarator: (_) @name
        parameters: (parameter_list "(" @context ")" @context)))
  ]) @item
