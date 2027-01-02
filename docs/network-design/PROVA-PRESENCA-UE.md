# #27 — recorte 1A: presença nativa Unreal em loopback

**Rascunho; build e execução UE pendentes.** Este modo independente prova somente a primeira comunicação real quando executado com sucesso. Não é o Cais jogável, nem autenticação, party, combate, reconexão ou MMO funcional. Não altera Iniciar.bat, GameMode padrão ou arquivos da rota.

## Como funciona

`AProvaPresencaMode` é selecionado por URL de mapa somente no processo servidor. Cria cada Character por meio da ligação/posse já estabelecida pelo Unreal e atribui um ID fictício de presença replicado exclusivamente pelo servidor. O cliente usa WASD apenas para a intenção do próprio personagem; a nossa implementação não faz RPC próprio, não aceita identidade da aplicação por payload, e usa CharacterMovement/replicação nativos. O HUD desenha a posição dos atores reais de cada mundo cliente; não simula a posição remota por conta própria. IDs são identificadores efêmeros de presença, **não** identidade de conta/guilda/sessão. A apresentação 2D é um diagnóstico, não arte final.

## Execução autorizada (Windows, Unreal 5.9)

Só iniciar depois de autorização para usar o computador e processos. Em clone isolado, executar `powershell -NoProfile -File .\tools\ProvaPresencaLocal.ps1 -UE "<pasta UE 5.9>"`. O script compila o mesmo alvo Editor que Iniciar.bat usa, abre servidor separado sem renderização com bind solicitado em 127.0.0.1, aguarda verificação por PID de UDP exclusivo 127.0.0.1 na porta 17777 e ausência de outros endpoints não-loopback, depois abre os dois clientes UE, um de cada vez. Todos os três processos solicitam bind em 127.0.0.1; cada cliente precisa apresentar endpoint UDP exclusivamente local antes de prosseguir. O monitor inspeciona os PIDs de todos os processos ativos durante o ensaio e aborta se encontrar endpoint local não-loopback, conexão TCP externa ou perda do endpoint esperado. Se houver bloqueio de firewall, cancelar e interromper, nunca criar regra. Se o Editor não suportar servidor separado nesta instalação, parar; não substituir por listen server e chamar de prova de três processos. Não executar em rede pública; não autorizar qualquer encaminhamento de porta. A inspeção é por amostragem **após iniciar** cada processo: não prova ausência de bind transitório entre amostras/início, nem destinos de UDP, nem substitui isolamento de rede. A execução só é admitida em ambiente de teste local autorizado; se a engine não conseguir respeitar o bind exclusivo ou o ambiente exigir garantia de ausência de escuta transitória, o gate fica bloqueado. Não há alternativa por firewall nem liberação de acesso. No encerramento o script espera até 10 segundos por cada processo próprio e exige confirmação; se não confirmar, falha e exige verificação manual antes de nova execução. Logs ficam em Saved/ProvaPresenca.

| Passo manual | Evidência esperada |
|---|---|
| A. Execução do script | build exit 0, três PIDs distintos, bind do servidor 127.0.0.1 verificado antes dos clientes e bind de cada cliente verificado após iniciar, log de servidor com dois eventos de entrada, HUD dos clientes mostra duas presenças |
| B. Foco A, WASD | posição própria muda, B vê a posição remota mudar; repetir na outra direção |
| C. Fechar A | log do servidor registra saída e B deixa de mostrar aquela presença; B continua movendo |
| D. Fechar B | script confirma encerramento de todos os seus processos; confirmar que o jogo normal ainda abre via Iniciar.bat |

Anotar commit, resultado observado, PIDs, captura das duas janelas e tempos de movimento observados. Não anexar caminhos pessoais nem demais dados do log. Para repetir A–D, executar de novo em clone separado. Não alegar correspondência de sessão após fechar o processo. Latência, perda e desconexão abrupta com retomada precisam de ensaio próprio.

## Limites deliberados

`Porta.h`, `Mensagem.h`, `Rede.h` e o laboratório de cidade continuam inalterados e testados separadamente; **não** são adaptados a este recorte ainda. A posse nativa UE não substitui o handshake de negócio (bilhete/desafio/tentativa/sessão), identidade esperada, autorização, confirmação idempotente e reconexão. Ainda faltam mapa/cidade com seus componentes reais, ligação da autoridade de luta à sessão, party (1–4), isolamento de instâncias, retorno ao hub, recompensa, teste de latência/perda, persistência, segurança e validação de escala. A #27 continua incompleta até os gates de aceite restantes. Nenhum serviço, porta pública, firewall ou credencial foi habilitado pelo código.
