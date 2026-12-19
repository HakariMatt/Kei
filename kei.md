
- minimal
- manual
- no hidden allocations

grammar
```
unti = { top_decl } ;
top_decl = function_decl
           | function_prototype
           | var_decl ;
function_decl = "fn" IDENT "(" [ param_list ] ")" [ "->" type ] ":" block ;
function_prototype = "def" IDENT "(" [ param_list ] ")" [ "->" type ] terminator ;
param_list = param { "," param} ;
param = IDENT ":" type ;
block = inline_block | normal_block ;
inline_block = statement terminator ;
normal_block = "{" {statement} "}" ;
var_decl = "let" ["const"] IDENT [":" type] ["=" expr] terminator ;
terminator = ";" ;
type = primitive_type ;
primitive_type = "i8" | "u8" | "i16" | "u16" | "i32" | "u32" | "i64" | "u64" ;

```

```kei
fn main() -> i32 {
  return 67
}
```

module "main"
  function_decl "main", ret_type "i32"
    return_statement
      expr
        int_literal 67
