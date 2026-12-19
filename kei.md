```
unti = { top_decl } ;
top_decl = function_decl
           | function_prototype
           | var_decl ;
function_decl = "fn" IDENT "(" [ param_list ] ")" [ "->" type ] ":" block ;
function_prototype = "def" IDENT "(" [ param_list ] ")" [ "->" type ] terminator ;
param_list = param { "," param} ;
param = [param_label] IDENT ":" type ;
param_label = "_" | IDENT ;
block = inline_block | normal_block ;
inline_block = statement terminator ;
normal_block = "{" {statement} "}" ;
var_decl = "let" ["const"] IDENT [":" type] ["=" expr] terminator ;
terminator = ";" ;
type = primitive_type ;
primitive_type = "i8" | "u8" | "i16" | "u16" | "i32" | "u32" | "i64" | "u64" ;
statement = return_stmt ;
return_stmt = "return" [expr] ;

expr = logic_or ;
logic_or = logic_and {"or" logic_and} ;
logic_and = logic_not {"and" logic_not} ;
logic_not = "not" logic_not | bit_or ;
bit_or = bit_xor {"|" xor_and} ;
bit_xor = bit_and {"^" bit_and} ;
bit_and = equality {"&" equality} ;
equality = relational { ("==" | "!=") relational} ;
relational = shift {("<" | "<=" | ">=" | ">") shift} ;
shift = term {("<<" | ">>") term} ;
term = factor {("+" | "-") factor} ;
factor = unary {("*" | "/" | "%") unary} ;
unary = ("-" | "~" | "&" | "@") unary | postfix ;
postfix = primary {index | call | cast} ;
index = "[" expr "]" ;
call = "(" [arg_list] ")" ;
arg_list = arg {"," arg} ;
arg = IDENT ":" expr ;
cast = "as" type ;
```

precedence:
1) primary, grouping, calls, indexing, field access, `as`
2) `- ~ & @`
3) `* / %`
4) `+ -`
5) `<< >>`
6) `< <= > >=`
7) `== !=`
8) `&`
9) `^`
10) `|`
11) `not`
12) `and`
13) `or`


function parameter labels:
When ommited, call site argument requires parameter name as label, position doesn't matter;
When provided and not "_", call site argument requires label name, position doesn't matter.
When label is "_", call site argument does not require a label and is treated as positional.


```kei
fn main() -> i32 {
  return 67
}
```

module "main"
  function_decl "main", ret_type "i32"
    return_stmt
      expr
        int_literal 67
