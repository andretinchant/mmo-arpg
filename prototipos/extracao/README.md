# LVL-PROT-03 · Laboratório de ocorrências de extração

Prova portátil C++20 de domínio, **sem Unreal/visual**, transporte real, concorrência ou persistência. Issue [#40](https://github.com/andretinchant/mmo-arpg/issues/40), prepara [#25](https://github.com/andretinchant/mmo-arpg/issues/25), não a entrega. A direção de André é preservar cadáveres recém-derrotados no cenário e permitir que ocorrências ambientais (conchas, veios minerais e objetos como estantes) sejam aproveitadas. Nem toda decoração é recurso. A representação dos objetos/corpos é outra frente ([#39](https://github.com/andretinchant/mmo-arpg/issues/39)). Não modifica Cais, `Porto.h`, sede, catálogo, site ou arte.

## Executar

Na raiz do repositório, em Linux/WSL com Bash e G++ C++20:

```bash
bash prototipos/extracao/executar.sh test
bash prototipos/extracao/executar.sh demo
```

O runner compila em diretório temporário e remove os binários ao sair. Sem dependências externas ou instalação. Em outro compilador C++20, compilar `teste.cpp` e `demo.cpp` separadamente; somente G++/Linux foi verificado. A demo é um roteiro de texto determinístico, não experiência jogável.

## Contrato ilustrativo

- Três instâncias fictícias: inc-a1 e inc-a2 pertencem à guilda A (personagens A1/A2 da mesma conta); inc-b1 pertence à guilda B. Cada ocorrência tem identidade composta **(instância, ID local)**. O mesmo ID local em instâncias diferentes não é o mesmo objeto. Recursos e reserva/despacho são isolados; só resultados confirmados chegam ao ledger comum da guilda autorizada.
- Um polvo é fonte de ocorrência de cadáver, latente antes da derrota confirmada. Gatilho interno de derrota ativa a ocorrência uma vez, sem recriar cadáver/recursos após retentativa ou esgotamento. A ocorrência não é um drop final nem representa o mesh real. O chefe abre janela por evento interno de teste, não por timer. Antes da janela e depois do fechamento o laboratório não aceita novas reservas, inclusive de recursos ambientais; isso **não** decide quando/como será possível coletar diretamente pelo jogador.
- Veio, concha e estante elegível são ocorrências ambientais; `enfeite-1` é objeto explicitamente decorativo e **não** gera ocorrência, material ou despacho. Minerador e sushiman são exemplos confirmados de especialização; `AmbientalDeTeste` é apenas um rótulo de fixture para mostrar compatibilidade de concha/estante, não profissão ou regra de recrutamento nova. Cada ocorrência entrega um **marcador** sintético indivisível; nada define quantidade, drops, preços, chances ou duração da produção.
- Fluxo: latente (cadáver) → disponível → reserva / em extração → conclusão autoritativa / esgotado → entrega confirmada. Uma reserva não é resultado, uma extração confirmada não é estoque. A identidade natural do efeito de entrega é o ID único do despacho associado à ocorrência e à guilda. O resultado confirmado entra no ledger e estoque de teste uma única vez. Não criar resultados pela ação do cliente: `derrotar_polvo`, `derrotar_chefe`, `concluir`, `morte`, `fechar` simulam **eventos internos da autoridade**, não comandos que um cliente remoto poderia chamar.
- Especialidade, pertencimento, disponibilidade, fase e referência de instância são validados antes de reservar. A primeira reserva possível disputa a ocorrência e a disponibilidade do trabalhador; outros pedidos intercalados são rejeitados. Isso é simultaneidade **lógica/sequencial**, não prova de paralelismo real. O teste usa um despacho por trabalhador como hipótese para não duplicar presença; não fixa quantidade total ou capacidade de proteção.
- Retentativa de mesma chave/intenção na guilda devolve resultado histórico, inclusive após trocar avatar ou perder conexão; não confundir isso com presença atual. O estado consultado é canônico. Mesma chave com intenção conflitante é rejeitada; novo recebimento após entrega, mesmo com outra chave, não produz segundo efeito. Uma intenção distinta requer chave distinta. Chave de operação da guilda é consultada depois de autorização. O ID de recurso/despacho não é autorização. Sessões são contextos sintéticos já fornecidos pelo harness, não login real.
- Morte confirmada do NPC marca identidade do trabalhador + instância e impede reenvio nessa execução, mesmo após troca de personagem, retry, nova chave ou tentativa de concluir o despacho interrompido. Ausência/quebra de transporte não equivale a morte. A disponibilidade fora desta execução fica explicitamente pendente; o fixture não inventa respawn, volta automática, perda permanente ou exclusão de contrato.
- Fechamento irreversível da janela para a mesma identidade da execução bloqueia novas reservas e conclusão não confirmada. **Hipóteses exclusivas deste ensaio**: liberar uma reserva ainda não confirmada ao interromper; deixar resultado já confirmado aguardando entrega mesmo após morte/fechamento para provar reconciliação. Não fixar como regra final a devolução de reserva, coleta parcial, perdas, recuperação após morte/fechamento ou recompensa. Não criar entrega de coleta interrompida. Cada execução guarda histórico distinto; encerrar sem despachar ninguém também funciona e não cria loot artificial.

## Ponto futuro de integração com a sede

[Laboratório da sede #32](../sede/README.md) é isolado. Aqui `Entrega{despacho,guilda,recurso,material,marcadores}` representa o efeito autorizado de retorno; futuros adaptadores podem converter IDs de catálogo aprovados a entradas de insumo e conferir a identidade da guilda, sem publicar contrato/estoque privado no site. A chave natural da transferência deve incluir identidade de execução+despacho (não somente ID local de ocorrência), titular e material. Origem e efeito de consumo/produção devem ser reconciliados atomicamente ou por mecanismo durável equivalente sob autoridade real. Atualizar deduplicação e estoque de forma consistente; resposta perdida exige consultar situação e não repetir crédito. Nesta prova `Estado` é local, sequencial, em memória; copiar estado + registrar pedido juntos não demonstra transação durável entre processos. Não altera API/arquivos da sede e não promete integração já realizada. Material do laboratório não é uma receita oficial.

## Evidências e próximos gates

`teste.cpp` contém nove grupos X01–X09 **deste recorte**, incluindo:
- origens e ativação por derrota, janela, decoração sem recurso;
- acesso entre conta/guilda/instância, referência de recurso/despacho de outra execução, trabalhador inválido/indisponível/incompatível;
- disputa de ocorrência/trabalhador, retry/troca de avatar, conclusão e entrega repetidas, estoque igual ao ledger;
- morte versus ausência/retry, vedação de reentrada, fechamento com despacho pendente ou resultado confirmado, recuperação de resposta perdida, isolamento mesmo após fechamento e ausência de geração de recursos em abandono.

G++ 14.2.0 (Debian 14.2.0-19), C++20, `-Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all`: execução local em cloud isolado, exit 0. `X01-X09: OK` e `Demo: OK`; o roteiro demonstra que disputa é recusada, coleta interrompida não gera crédito, tentativa de reenvio do coletor morto é rejeitada, e uma entrega de tentáculo confirmada antes do fechamento permanece **um** marcador apesar dos retries. O segundo mapa da mesma guilda conserva suas próprias ocorrências. Nenhum build/visual Unreal foi executado nesta tarefa.

A #25 deve integrar e validar o fluxo com corpos e objetos visíveis, eventos autorizados, proteção dos NPCs e retorno à sede na futura build; uma primeira sessão humana deverá verificar se o jogador diferencia vivo/cadáver/objeto decorativo/recurso esgotado e entende a escolha de quais trabalhadores protege. Ainda decidir duração, acesso, coleta direta, cooperação/partilha, loot/respawn, perda após morte e fechamento, evolução/estado do contratado pós-instância e interação real com a sede. Nenhuma regra final, mais-valia, quantidade, experiência ou economia de produção foi escolhida. Reverter os commits do recorte remove somente `prototipos/extracao/` e as duas notas estreitas de conceito/plano.
