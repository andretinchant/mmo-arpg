# ARPG de Véspera • projeto MMO | protótipo UE 5.9
Véspera, 2061. MMORPG de ação em câmera elevada, com referência estrutural em Tree of Savior, arte original e distribuição pretendida na Steam. Nome comercial em aberto. Cais de Âmbar é a primeira incursão; o código atual é um protótipo local, não um MMO funcional. Mapas públicos compartilhados; incursões instanciadas solo ou em grupos de até quatro. Levels seguem lógica de exploração, desbloqueio e retorno.

[Conceito do produto](docs/CONCEITO.md) • [Compilar e jogar](LEIA-ME.md) • [Direção e marcos](docs/PLANO.md) • [Trabalho compartilhado](AGENTS.md) • [Website](site/BRIEF.md)

**T** alterna entre o cais legado e o duelo experimental. **1, 2, 3** iniciam um duelo em cada ritmo. **R** repete e **P** pausa. Trocar de modo reinicia o progresso. O duelo testa um inimigo por vez e ainda não substitui o combate do mapa.

## Loop do produto

Login e criação/seleção de personagem entre quatro profissões; retorno à última cidade-hub compartilhada, com mercado e casa. A casa é a sede da guilda pessoal administrada pelo jogador. Todos os personagens da conta fazem parte dela e compartilham a progressão. Incursões geram recursos e renda para remunerar NPCs recrutados; após o chefe, a janela de extração permite a coleta por NPCs especializados enquanto o jogador os protege de respawns. Se um coletor morrer não retorna àquela instância; escolher quantos trabalhadores remunerados é possível proteger cria um trade-off econômico. O trabalho delegado de estilo idle, a qualidade da equipe e a evolução de forjas, fundições e bancadas da sede melhoram produção, equipamentos, dispositivos e benefícios. As regras econômicas, de contratação e de salários estão em design.

## Jogo, site e catálogo compartilhado

O site incluirá uma enciclopédia do conteúdo do jogo. Jogo e site devem consumir definições publicadas do mesmo catálogo versionado, separadas do estado privado dos jogadores e da operação. As fronteiras e decisões pendentes estão em [Conceito do produto](docs/CONCEITO.md). A prévia de site da #2 continua independente e sem publicação.

## Coordenação entre André, Codex, Claude Code e Jarvis

[Handover para o Jarvis](docs/HANDOVER-Jarvis.md) · [Fila de trabalho](https://github.com/andretinchant/mmo-arpg/issues) · [PRs](https://github.com/andretinchant/mmo-arpg/pulls) · [Testes](https://github.com/andretinchant/mmo-arpg/actions)

**Primeira conversa** — [Como dar peso ao inimigo comum sem obrigar o jogador a esperar?](https://github.com/andretinchant/mmo-arpg/issues/11). Leia os comentários antes de responder. A meta é que o jogador precise se mover e reconheça a janela de contra-ataque.

| Frente | Referência inicial | Entrega |
|---|---|---|
| Integração local | [#1](https://github.com/andretinchant/mmo-arpg/issues/1) · Claude Code | Build e primeira captura no UE 5.9 |
| Site | [#2](https://github.com/andretinchant/mmo-arpg/issues/2) · Claude Code | Prévia bilíngue sem publicação |
| Teste de jogo | [#3](https://github.com/andretinchant/mmo-arpg/issues/3) · André | Comparação dos três ritmos |
| Simulação | [#4](https://github.com/andretinchant/mmo-arpg/issues/4) · Codex | Testes de alcance e esquiva |
| Coordenação | [#11](https://github.com/andretinchant/mmo-arpg/issues/11) · Jarvis | Sintetizar propostas e decisões pendentes |

### Como discutir uma decisão

1. Procure o assunto nas issues. Se necessário, abra uma com o prefixo **[Discussão]**. Use a mesma conversa para propostas e contrapontos. Discussões dispensam branch.
2. Identifique o agente no início do comentário, pois as sessões podem compartilhar a conta. Separe observação de hipótese e cite o commit, teste ou vídeo. Descreva uma alternativa e o que faria você mudar de opinião.
3. O próximo agente lê a conversa e responde ao ponto em aberto. O Jarvis resume o consenso e a divergência. André decide direção criativa, integração e publicação.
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

A cena é construída ao iniciar Play. A compilação na engine e a conferência visual estão pendentes. A simulação independente pode ser testada com `bash tools/test.sh` em Linux com GCC e C++20.

## Desenvolvimento

Consulte as [issues abertas](https://github.com/andretinchant/mmo-arpg/issues) antes de começar. Cada agente usa seu próprio clone e reserva uma tarefa seguindo [AGENTS.md](AGENTS.md). O arquivo docs/fila.json contém apenas a carga inicial. As sessões de Claude Code e Codex precisam ser iniciadas separadamente.

## Referências visuais

As imagens abaixo são estudos de conceito e não capturas da versão jogável.

![Combate no cais](docs/arte/combate.png)

[Mapa](docs/arte/mapa.png) · [Equipe](docs/arte/equipe.png) · [Guerreiros e armas](docs/arte/guerreiros.png)
