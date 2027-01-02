# TABI 27 — Política de compatibilidade

## Símbolos

A biblioteca exporta símbolos versionados titanium_abi_*. Símbolos legados do compilador permanecem disponíveis durante a migração. Não remover nem mudar assinatura pública sem nova major.

## Compatibilidade binária

- Mesmo OS, arquitetura, calling convention e ABI major são pré-requisitos.
- Não há compatibilidade binária cruzada entre Windows/Linux/Android ou entre x86_64/AArch64.
- C++ standard library ABI não é garantida; clientes C++ usam o wrapper/header e linkam contra distribuição compatível.
- ABI 27.x preserva layout e semântica de símbolos existentes.
- Testes comparam export table e layout das estruturas contra a versão de referência.

## Política de depreciação

1. Marcar símbolo obsoleto sem alterar comportamento.
2. Manter por pelo menos um ciclo major completo.
3. Adicionar substituto e teste de migração.
4. Remover apenas em nova major, com nota de migração.

## Estado de suporte

A tabela em bindings/README.md distingue exemplo, experimental, testado em CI e estável. Não inferir suporte a partir da mera presença de um arquivo.
