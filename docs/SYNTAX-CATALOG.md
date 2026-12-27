# Catálogo completo de sintaxe da Titanium

> **Escopo e precisão:** este catálogo descreve a sintaxe que o lexer e o parser do repositório implementam atualmente na branch `main`. Recursos listados como não implementados não devem ser tratados como sintaxe válida. A linguagem está em desenvolvimento.

## 1. Visão geral

Um programa Titanium é uma sequência de instruções. Cada instrução precisa terminar com ponto e vírgula (`;`). Linhas em branco são aceitas entre instruções.

```ti
# Programa de exemplo
print("Olá, Titanium!");
let idade: i64 = 11;
const limite: i64 = 100;
print{"idade + limite="};
```

## 2. Comentários

O caractere `#` inicia um comentário que vai até o fim da linha. Comentários podem ocupar uma linha inteira ou aparecer depois de uma instrução.

```ti
# Comentário de linha
print("Olá"); # comentário depois do código
```

Não há, nesta versão, sintaxe de comentário de bloco.

## 3. Literais de texto e strings

Strings são delimitadas por aspas duplas (`"`). Nesta versão, uma string não pode atravessar uma quebra de linha.

```ti
print("Olá, mundo!");
print("Texto com espaços preservados");
print("Linha 1\nLinha 2");
print("Coluna 1\tColuna 2");
print("Aspas: \"Titanium\"");
print("Barra invertida: \\");
```

Sequências de escape reconhecidas:

| Sequência | Significado |
|---|---|
| `\n` | Nova linha no texto emitido |
| `\t` | Tabulação |
| `\"` | Aspa dupla literal |
| `\\` | Barra invertida literal |

Outras sequências de escape são rejeitadas. Strings em `print("...")` são texto literal; cálculos usam obrigatoriamente `print{"expressão="}` com aspas duplas dentro das chaves.

## 4. Saída com `print`

Há duas formas de saída, com semânticas distintas.

### 4.1 Texto literal: `print("...");`

Recebe exatamente uma string entre parênteses. O conteúdo não é interpretado como expressão matemática.

```ti
print("8+7=");
print("Resultado:");
```

Saída:

```text
8+7=
Resultado:
```

### 4.2 Expressão calculada: `print{"...="};`

Recebe uma string entre aspas duplas dentro das chaves. O conteúdo da string deve terminar em `=`; o compilador analisa o trecho anterior como expressão e exibe a expressão e seu resultado. Aspas duplas são obrigatórias.

```ti
print{"8 + 7="};
print{"2 + 3 * 4="};
print{"(2 + 3) * 4="};
```

Saída:

```text
8+7=15
2+3*4=14
(2+3)*4=20
```

O sinal `=` final, dentro da string, marca o fim da expressão a ser exibida; não é um operador de atribuição ou comparação.

## 5. Variáveis e constantes

As declarações usam `let` ou `const`, seguidos por nome, dois-pontos, tipo, sinal de igual e expressão inicializadora.

```ti
let idade: i64 = 11;
const ano: i64 = 2026;
print{"idade + ano="};
```

Regras atuais:

- O tipo explícito obrigatório é `i64`.
- Toda declaração precisa de inicializador.
- O nome deve ser um identificador válido e ainda não declarado no programa.
- Uma variável precisa ser declarada antes de ser usada.
- Declarações duplicadas são rejeitadas.
- Atribuição posterior à declaração ainda não é suportada.
- Embora `let` e `const` sejam reconhecidos, não existe ainda uma sintaxe de reatribuição para `let`.

## 6. Tipos e literais numéricos

O único tipo de variável atualmente aceito pelo parser é:

| Tipo | Descrição |
|---|---|
| `i64` | Inteiro com sinal de 64 bits |

Números são escritos como dígitos decimais, sem separador de milhar ou sufixo de tipo.

```ti
let quantidade: i64 = 42;
const temperatura: i64 = -5;
print{"quantidade + temperatura="};
```

Valores fora do intervalo aceito pelo inteiro de 64 bits são rejeitados. Números decimais, notação científica e sufixos numéricos não fazem parte da sintaxe atual.

## 7. Expressões e operadores

As expressões aceitam números inteiros, variáveis já declaradas, parênteses, operadores unários e operadores binários.

| Operador | Operação | Categoria |
|---|---|---|
| `+` | Adição ou sinal positivo | Binário / unário |
| `-` | Subtração ou sinal negativo | Binário / unário |
| `*` | Multiplicação | Binário |
| `/` | Divisão inteira | Binário |
| `(...)` | Agrupamento | Delimitador |

Exemplos:

```ti
print{"10 + 5="};
print{"10 - 5="};
print{"10 * 5="};
print{"10 / 5="};
print{"-10 + +5="};
print{"(10 + 5) * 2="};
```

### 7.1 Precedência

Da maior para a menor:

1. Parênteses e expressões primárias.
2. Sinais unários `+` e `-`.
3. Multiplicação e divisão (`*`, `/`).
4. Adição e subtração (`+`, `-`).

Operadores binários de mesma precedência são analisados da esquerda para a direita.

Exemplo: `2 + 3 * 4` é interpretado como `2 + (3 * 4)`.

### 7.2 Divisão

A divisão entre inteiros é uma divisão inteira. Uma divisão cujo divisor literal direto seja zero é rejeitada pelo parser. A verificação geral de divisão por zero em tempo de execução e a detecção de overflow aritmético ainda não estão implementadas.

## 8. Identificadores e palavras reservadas

Identificadores começam com uma letra ASCII (`A-Z`, `a-z`) ou sublinhado (`_`). Os caracteres seguintes podem incluir letras ASCII, dígitos (`0-9`) e sublinhado.

Exemplos válidos: `idade`, `_contador`, `valor2`, `MinhaVariavel`.

Palavras reservadas reconhecidas:

| Palavra | Uso |
|---|---|
| `print` | Instrução de saída |
| `let` | Declaração de variável |
| `const` | Declaração de constante |
| `import` | Importação de módulo `.ti` |

Os nomes de tipo, como `i64`, são tokens identificadores comuns; o parser valida o tipo permitido no contexto da declaração.

## 9. Pontuação e delimitadores

| Símbolo | Função |
|---|---|
| `(` e `)` | String de `print(...)` e agrupamento de expressões |
| `{` e `}` | Expressão calculada em `print{"...="}` |
| `:` | Separação entre nome e tipo |
| `=` | Inicializador de declaração ou marcador final dentro da string de cálculo |
| `;` | Fim obrigatório de cada instrução |
| `#` | Início de comentário até o fim da linha |

Espaços, tabulações e retornos de carro fora de strings são ignorados. Quebras de linha são reconhecidas como separadores entre instruções, mas não substituem o ponto e vírgula obrigatório.

## 10. Gramática resumida (EBNF)

A gramática abaixo representa a estrutura aceita pelo parser atual. As restrições semânticas (por exemplo, tipo `i64`, declaração prévia de variáveis e nomes únicos) são descritas nas seções anteriores.

```ebnf
program          = { newline }, { statement, ";", { newline } }, EOF ;

statement        = import_statement
                 | print_statement
                 | variable_declaration ;

import_statement = "import", string ;

print_statement  = "print", ( "(" , string , ")"
                             | "{" , string_ending_in_equal , "}" ) ;

variable_declaration
                 = ( "let" | "const" ),
                   identifier, ":", identifier, "=", expression ;

expression       = term, { ("+" | "-"), term } ;
term             = unary, { ("*" | "/"), unary } ;
unary            = ( "+" | "-" ), unary
                 | primary ;
primary          = integer
                 | identifier
                 | "(", expression, ")" ;

identifier       = ( letter | "_" ),
                   { letter | digit | "_" } ;
integer          = digit, { digit } ;
string           = '"', { string_character | escape }, '"' ;
string_ending_in_equal = '"', expression, '=', '"' ;
escape           = "\\n" | "\\t" | "\\\"" | "\\\\" ;
```

Comentários e espaços em branco são tratados pelo lexer e, por isso, não aparecem como produções da gramática. A gramática não substitui as validações semânticas do parser.

## 11. Tokens reconhecidos pelo lexer

| Token | Representação |
|---|---|
| `Identifier` | Nome de variável ou tipo |
| `Print` | Palavra `print` |
| `Let` | Palavra `let` |
| `Const` | Palavra `const` |
| `Import` | Palavra `import` |
| `String` | Texto entre aspas |
| `Number` | Literal inteiro decimal |
| `LeftParen`, `RightParen` | `(`, `)` |
| `LeftBrace`, `RightBrace` | `{`, `}` |
| `Colon` | `:` |
| `Plus`, `Minus` | `+`, `-` |
| `Star`, `Slash` | `*`, `/` |
| `Equal` | `=` |
| `Semicolon` | `;` |
| `Newline` | Quebra de linha |
| `EndOfFile` | Fim do arquivo |

## 12. Exemplo completo válido

```ti
# Demonstração dos recursos disponíveis
print("Calculadora Titanium");

let base: i64 = 8;
const fator: i64 = 7;

print{"base + fator="};
print{"base * fator="};
print{"(base + fator) / 3="};
```

## 13. Importação de módulos

As importações devem aparecer antes de qualquer declaração ou instrução do arquivo. O caminho precisa estar entre aspas e apontar para um arquivo `.ti`.

```ti
import "biblioteca.ti";

print{"TIME_SECONDS_PER_MINUTE="};
```

A resolução procura primeiro no diretório do arquivo importador e, depois, nos diretórios da biblioteca padrão. Caminhos absolutos não são aceitos. Módulos importados são processados antes do módulo importador. Importações repetidas são deduplicadas e ciclos são rejeitados. Nesta versão, os símbolos importados entram no mesmo escopo global; colisões de nomes são erros.

## 14. Sintaxe ainda não implementada

Os itens abaixo são ideias ou etapas futuras, **não são sintaxe suportada nesta versão**:

- Atribuição e atualização de variáveis após a declaração.
- Inferência de tipos.
- Tipos `f64`, `bool`, `string` como tipos de variável e seus literais.
- Operadores relacionais, igualdade lógica, booleanos e operadores lógicos.
- Condicionais (`if`, `else`, `match`).
- Laços (`for`, `while`, `loop`).
- Declaração e chamada de funções, parâmetros e retorno.
- Escopos e blocos definidos por indentação ou chaves.
- Arrays, tuplas, estruturas, enums e generics.
- Importação, módulos e sistema de pacotes.
- Interpolação geral de strings fora da forma explícita `print{"expressão="};`.
- Comentários de bloco.
- Ponteiros, referências e sintaxe de ownership/borrowing na linguagem.
- Macros, atributos, decorators e metaprogramação.

O repositório contém componentes internos de análise de memória, mas isso não significa que a sintaxe de ownership esteja disponível em arquivos `.ti`.

## 15. Diagnósticos comuns

| Situação | Resultado esperado |
|---|---|
| Instrução sem `;` | Erro: ponto e vírgula esperado |
| Tipo diferente de `i64` | Erro: tipo ainda não suportado |
| Variável usada antes da declaração | Erro: variável não declarada |
| Nome declarado mais de uma vez | Erro: variável já declarada |
| String sem aspas de fechamento | Erro léxico |
| Quebra de linha dentro de string | Erro léxico |
| Escape desconhecido | Erro léxico |
| Caractere não reconhecido | Erro léxico |
| Expressão de cálculo sem `=` antes de `}` | Erro sintático |
| Divisor literal direto igual a zero | Erro de divisão por zero |

## 16. Relação com o compilador

O catálogo documenta a linguagem de entrada `.ti`, não a API C, o LLVM IR, o Assembly ou as opções de linha de comando do compilador. Para comandos como `check`, `emit-ir`, `emit-asm` e `build`, consulte o README principal.

Ao adicionar uma nova construção à linguagem, atualize em conjunto o lexer, o parser, a AST, a geração LLVM, os testes e este catálogo. Só marque uma construção como implementada depois de existir cobertura de testes correspondente.
