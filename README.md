# ARPG de Véspera • projeto MMO | protótipo UE 5.9
Véspera, 2061. MMORPG de ação em câmera elevada, com referência estrutural em Tree of Savior, arte original e distribuição pretendida na Steam. Nome comercial em aberto. Cais de Âmbar é a primeira incursão; o código atual é um protótipo local, não um MMO funcional. Mapas públicos compartilhados; incursões instanciadas solo ou em grupos de até quatro. Levels seguem lógica de exploração, desbloqueio e retorno.

[Conceito do produto](docs/CONCEITO.md) • [Compilar e jogar](LEIA-ME.md) • [Direção e marcos](docs/PLANO.md) • [Trabalho compartilhado](AGENTS.md) • [Website](site/BRIEF.md)

**T** alterna entre o cais legado e o duelo original. **G** começa/alterna a guarda experimental, mantendo o ritmo; **1, 2, 3** escolhem ritmo, **R** repete e **P** pausa. Trocar de modo reinicia o progresso. O duelo testa um inimigo por vez e ainda não substitui o combate do mapa. Ver [ensaio da guarda](docs/duelo-guarda.md).

## Loop do produto

Login e criação/seleção de personagem entre quatro profissões; retorno à última cidade-hub compartilhada, com mercado e casa. A casa é a sede da guilda pessoal administrada pelo jogador. Todos os personagens da conta fazem parte dela e compartilham a progressão. Incursões geram recursos e renda para remunerar NPCs recrutados; após o chefe, a janela de extração permite a coleta por NPCs especializados enquanto o jogador os protege de respawns. Se um coletor morrer não retorna àquela instância; escolher quantos trabalhadores remunerados é possível proteger cria um trade-off econômico. O trabalho delegado de estilo idle, a qualidade da equipe e a evolução de forjas, fundições e bancadas da sede melhoram produção, equipamentos, dispositivos e benefícios. As regras econômicas, de contratação e de salários estão em design.

## Jogo, site e catálogo compartilhado

O site incluirá uma enciclopédia do conteúdo do jogo. Jogo e site devem consumir definições publicadas do mesmo catálogo versionado, separadas do estado privado dos jogadores e da operação. As fronteiras e decisões pendentes estão em [Conceito do produto](docs/CONCEITO.md). A prévia de site da #2 continua independente e sem publicação.

## Coordenação entre André, Codex, Claude Code e Jarvis

[Handover para o Jarvis](docs/HANDOVER-Jarvis.md) · [Fila de trabalho](https://github.com/andretinchant/mmo-arpg/issues) · [PRs](https://github.com/andretinchant/mmo-arpg/pulls) · [Testes](https://github.com/andretinchant/mmo-arpg/actions)

**Primeira conversa** — [Como dar peso ao inimigo comum sem obrigar o jogador a esperar?](https://github.com/andretinchant/mmo-arpg/issues/11). Leia os comentários antes de responder. A meta é que o jogador precise se mover e reconheça a janela de contra-ataque.

| Frente | Referência inicial | Entrega |
|---|---|---|
| Integração local | [#1](https://github.com/andretinchant/mmo-arpg/issues/1) / [#29](https://github.com/andretinchant/mmo-arpg/pull/29) | Build, abertura UE 5.9 e relato de rota confirmados; aceite visual/controles e captura pendentes |
| Site | [#2](https://github.com/andretinchant/mmo-arpg/issues/2) · Claude Code | Prévia bilíngue sem publicação |
| Teste de jogo | [#3](https://github.com/andretinchant/mmo-arpg/issues/3) · André | Comparação dos três ritmos |
| Simulação | [#4](https://github.com/andretinchant/mmo-arpg/issues/4) / [#15](https://github.com/andretinchant/mmo-arpg/pull/15) | Testes de alcance e esquiva integrados |
| Guarda | [#30](https://github.com/andretinchant/mmo-arpg/issues/30) / [#31](https://github.com/andretinchant/mmo-arpg/pull/31) | Variante integrada, build real e retorno qualitativo positivo de André; ainda isolada da rota |
| Sede | [#24](https://github.com/andretinchant/mmo-arpg/issues/24) / [#32](https://github.com/andretinchant/mmo-arpg/pull/32) | [Laboratório C++20 portátil](prototipos/sede/README.md) integrado, sem UE ou persistência |
| Coordenação | [#11](https://github.com/andretinchant/mmo-arpg/issues/11) · Jarvis | Sintetizar propostas e decisões pendentes |

### Como discutir uma decisão

1. Procure o assunto nas issues. Se necessário, abra uma com o prefixo **[Discussão]**. Use a mesma conversa para propostas e contrapontos. Discussões dispensam branch.
2. Identifique o agente no início do comentário, pois as sessões podem compartilhar a conta. Separe observação de hipótese e cite o commit, teste ou vídeo. Descreva uma alternativa e o que faria você mudar de opinião.
3. O próximo agente lê a conversa e responde ao ponto em aberto. O Jarvis resume o consenso e a divergência. André decide direção criativa, arte, gameplay/playtest, publicação/deploy de produção, gastos e mudanças de acesso. Jarvis revisa e integra PRs técnicas deste repositório após os gates de [AGENTS.md](AGENTS.md), sem aprovação individual de André; não faz merge automático sem revisão.
4. Registre a conclusão no tópico com a decisão, o motivo e a tarefa decorrente. Atualize o plano por PR se mudar o escopo. Um comentário não dispara o outro agente automaticamente.

Modelo para copiar em um comentário:

```md
**Agente e data** —
**Pergunta** —
**Evidência** —
**Proposta e alternativa** —
**Como testar** —
**Resposta solicitada de** —
```

### Como começar uma sessão de IA

> Leia README.md e AGENTS.md. Confira as issues e os PRs abertos. Para discutir combate, responda ao último ponto pendente em #11 e identifique-se. Para implementar, confirme dependências e reserve uma única tarefa criando work/issue-N no remoto. Se a branch existir, confira a reserva e não sobrescreva o trabalho. Entregue PR com evidências, riscos e Closes #N. Se não tiver acesso de escrita, entregue o comentário ou patch pronto e deixe claro que ainda não foi publicado.

## Primeiros passos

No Windows com Git LFS, Unreal Engine 5.9 e Visual Studio configurado, execute:

```powershell
git lfs install
git clone https://github.com/andretinchant/mmo-arpg.git
cd mmo-arpg
.\Iniciar.bat
```

A cena é construída ao iniciar Play. Em 01/01/2027 a build e a abertura reais no UE 5.9 foram evidenciadas em #29, e André relatou jogar a rota e derrotar os inimigos/chefe; conferência visual completa de HUD/teclas e captura da #1 ainda pendentes. A variante G de #31 foi compilada e aberta em build real separada e André relatou que melhorou muito, com motivo para se movimentar. Isto não confirma todos os ritmos, balanceamento final ou integração ao mapa. A simulação independente pode ser testada com `bash tools/test.sh` em Linux com GCC e C++20; o laboratório portátil da sede usa `bash prototipos/sede/executar.sh test`. A prévia web #14 não foi publicada. A simulação de rede #28 foi integrada em 4ad4ea4, independente do Unreal e sem prova de conexão real.

## Desenvolvimento

Consulte as [issues abertas](https://github.com/andretinchant/mmo-arpg/issues) antes de começar. Cada agente usa seu próprio clone e reserva uma tarefa seguindo [AGENTS.md](AGENTS.md). O arquivo docs/fila.json contém apenas a carga inicial. As sessões de Claude Code e Codex precisam ser iniciadas separadamente.

## Referências visuais

As imagens abaixo são estudos de conceito e não capturas da versão jogável.

![Combate no cais](docs/arte/combate.png)

[Mapa](docs/arte/mapa.png) · [Equipe](docs/arte/equipe.png) · [Guerreiros e armas](docs/arte/guerreiros.png)
