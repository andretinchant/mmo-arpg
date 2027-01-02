# ECO-PROT-01 — Laboratório portátil da sede

**Recorte executável de lógica C++20, não gameplay Unreal.** Issue [#24](https://github.com/andretinchant/mmo-arpg/issues/24), base conceitual [conceito](../../docs/CONCEITO.md), [UX](../../docs/ux-design/ENTRADA-E-HUB.md) e [economia](../../docs/economy-design/CASA-E-ECONOMIA.md). Nenhum componente do UE, combate, rede ou site alterado. Dados e números fictícios, sem conta real, relógio, banco, pagamento, salário, coleta pós-boss ou serviço publicado. A evolução para UE depende de build/controles #1 e aprovação de André.

## Executar

Requer G++ com C++20 e Bash (Linux/WSL). Na raiz do checkout:

```bash
bash prototipos/sede/executar.sh test        # assertivas de domínio, demo e ensaio do CLI
bash prototipos/sede/executar.sh demo        # sequência automática e estado após ações
bash prototipos/sede/executar.sh interativo  # comandos de ensaio; tudo começa do zero
```

O runner compila em diretório temporário, remove binários ao sair e não instala nada. Nenhum acesso à rede. Para compilador C++20 nativo compatível sem Bash, compilar `cli.cpp` e `teste.cpp` separadamente (por exemplo, `g++ -std=c++20 -Wall -Wextra -Werror cli.cpp -o sede` neste diretório; executar `./sede interativo`). Apenas G++/Linux foi verificado nesta entrega, não MSVC ou Unreal.

## O que o protótipo faz

Uma guilda pessoal canônica por conta de teste. A1 e A2 são personagens da mesma conta/guilda, B1 pertence a outra guilda. Um ferreiro fictício já contratado e duas estações ilustrativas (forja compatível, bancada incompatível com **esta** receita) em cada laboratório. A contratação, salários, manutenção e outras funções não são implementados. A forja inicial aceita uma receita de equipamento que reserva insumo; o evento interno de trabalho converte a reserva em um resultado pronto; receber o resultado adiciona exatamente uma saída ao estoque aplicável da guilda. Melhorar a forja requer insumo e preserva perfil do trabalhador, resultados anteriores e histórico. A demonstração compara:

| Controle | Perfil fictício | Forja | Saída | Interpretação |
|---|---:|---:|---:|---|
| A: base | 2 | 1 | pontuação 3 | ferreiro na instalação inicial |
| B: mesma guilda, melhoria | 2 | 2 | pontuação 4 | somente a estação mudou |
| C: novo laboratório independente | 4 | 1 | pontuação 5 | somente o perfil fictício mudou |

**Não são números de balanceamento.** A receita usa 3 unidades, a melhoria usa 4, o estoque inicial é 12. A soma perfil + nível é uma régua de observação, não raridade, fórmula aprovada de qualidade, dano, tempo, preço ou lucratividade. Alterar as fixtures em `Parametros` (teste também demonstra mudança do perfil) permite outros valores. A hipótese de uma única ordem ativa até receber, melhoria bloqueada durante ordem e uma única melhoria também é específica deste ensaio; não é limite final da sede. O avanço do trabalho é explícito pelo harness, sem tempo real ou cobrança automática durante ausência; não representa comportamento offline.

### Invariantes

- O contexto sintético de sessão é verificado contra a conta/titularidade de personagem e guilda alvo; saber o ID da guilda não concede acesso. A consulta devolve snapshot, não referência mutável ao estado. A1/A2 observam o mesmo estado; B1 não lê nem opera a guilda A, nem alguém pode usar contexto de conta/personagem incompatível.
- Atribuir valida estação, estoque e inexistência de ordem ativa. Reserva imediatamente material disponível; confirmação interna consome a reserva uma vez; receber entrega uma vez. Recusar estação, falta de material ou ordem em curso não altera insumos/estoque.
- Chaves de pedido são únicas na guilda e ligadas à intenção (tipo, estação, ordem). Repetir intenção na mesma chave, inclusive ao trocar avatar, retorna o resultado registrado; conflito de parâmetros rejeita. Erro terminal de um pedido também é registrado; corrigida a condição, emitir uma nova intenção/chave. A ordem, separadamente, possui identidade e fase; recebimento repetido com outra chave não duplica saída. Melhorar de novo não debita novamente. Conclusão interna é ligada à guilda+ordem e não recompõe material.
- Um único executor sequencial mantém cópia local do estado e registro de pedido, comprometidos juntos na memória. **Não prova transação durável, recuperação de processo, concorrência real ou autenticação de produção**. Requisições intercaladas sobre a mesma ordem são verificadas como conflitos sequenciais. Um futuro servidor deve receber identidade de sessão autenticada, autorizar titularidade, separar comandos do cliente de eventos de trabalho internos, aplicar disciplina transacional/versionamento e persistir/reconciliar efeitos. Não reutilizar a classe como serviço exposto. IDs e chaves locais não são credenciais.

## Ensaio de André (sem instrução de solução antes da observação)

Comece pelo modo `interativo` e, sem conferir antes a sequência automática, tente:
1. Descobrir que estado tem a sede, o que o ferreiro pode produzir e de que insumo precisa.
2. Produzir um equipamento e conferir como saber que está pronto para receber. Onde ficaria mais natural mostrar essa informação na sede real?
3. Alternar avatar e explicar por que vê a mesma equipe, ordem e progresso. O que espera que continue quando volta ao outro personagem?
4. Melhorar a infraestrutura e repetir a mesma receita. A decisão ficou compreensível? Qual diferença concreta espera de uma estação melhor em comparação com um ferreiro melhor (tempo, quantidade, qualidade, acesso a receita)?
5. Testar uma opção incompatível ou sem material. O motivo da rejeição e a próxima ação ficaram claros? O loop parece estratégia ou obrigação administrativa?

Se precisar de ajuda no CLI, digite `ajuda`. `concluir 1` no laboratório é o evento interno fingindo que o trabalhador terminou; cliente real não pode decidir o momento da conclusão. `alvo guilda-b` enquanto em A1 demonstra a rejeição de acesso; `avatar b1` muda para o outro contexto **sintético**. Reiniciar o programa apaga a sessão de prova. Este teste avalia compreensão do ciclo em texto, não diversão, navegação, fidelidade visual ou economia final.

## Evidências e testes

`teste.cpp`: sete grupos E01–E07 **deste recorte** (não equivalentes à matriz completa E01–E20 do desenho). Verifica titularidade, identidade de avatar, isolamento, incompatibilidade, reserva, conflitos, falta de insumo, conclusão repetida, entrega repetida com mesma e nova chave, melhoria repetida, contraste controlado do perfil, conservação de insumo e contagem de resultados, parâmetros inválidos e snapshots. O runner também executa a demo e comandos do CLI. Na prova local: G++ 14.2.0 (Debian 14.2.0-19), C++20, `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`; saída 0. O estoque demonstra 12 = 2 livres + 6 consumidos em duas ordens + 4 consumidos na melhoria, nenhuma reserva pendente, exatamente dois equipamentos recebidos de pontuações distintas. Conta B conserva estoque e estado próprios. Os testes base de duelo, rota e tempo 24–240 FPS do commit 57dde5c também passaram em conjunto de arquivos fonte isolado. Não foi realizado build da engine nesta tarefa.

Fora de escopo: recrutamento, manutenção/salário, preços, mercado, produção/receitas definitivas, fornecedor real, moedas, regras de qualidade, múltiplas estações de fato, instalações por ativos UE, buffs, coleta de incursões, inventário/equipamento geral, duração de trabalho, funcionamento durante ausência, paralelismo, persistência, autenticação, cliente/servidor e interface final. A próxima tarefa poderá levar as decisões validadas deste núcleo a um recorte local Unreal, sem transplantar fixtures como regras definitivas. Revisão cruzada e André antes de integrar. Reversão: remover apenas `prototipos/sede/`.
