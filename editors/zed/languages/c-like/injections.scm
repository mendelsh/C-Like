; a macro's body is C-Like
((macro_body) @injection.content
 (#set! injection.language "C-Like"))

((preproc_arg) @injection.content
 (#set! injection.language "C-Like"))
