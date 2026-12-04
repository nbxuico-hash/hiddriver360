# Direwolf360 — plano de desenvolvimento do plugin (Xbox 360 + BadUpdate)

Status em 2026-12-02: protocolo USB/XUSB identificado por captura em Windows; **nenhum novo XEX funcional do dongle foi testado no console**.

## Hardware e restricoes conhecidas
- Xbox 360 Super Slim, retail 17559 se confirmado na execucao. Homebrew via exploit BadUpdate/Avatar, **nao assumir RGH/JTAG, DashLaunch, plugin no boot ou kernel persistente**.
- Controle Flydigi Direwolf 1 usando **dongle 2.4 GHz original**. Cabo/mode Switch e um caminho separado.
- PC Windows 10 para compilar e investigar; FTP para copiar arquivos ao Xbox.
- Manter versao anterior do hiddriver.xex e arquivos de configuracao, nunca sobrescrever o unico backup.
- Escolher uma forma de carregar o XEX dentro da sessao do exploit; qualquer plugin temporario pode nao persistir em reboot.

## Evidencias ja obtidas
- VID/PID `045E:028E` e XUSB interface `FF/5D/01`. Esse VID/PID e compartilhado por controles oficiais; **nao usar so esses bytes como assinatura exclusiva**.
- Endpoint interrupt IN `0x81`, OUT `0x02`, max packet 64 bytes. Captura Windows observou transferencias IN de 32 bytes, report prefix `00 14`, estado do botao A `0x1000`, analogicos e gatilhos.
- Windows realizou control IN requests `C1 01 00 01 00 00 14 00` e `C1 01 00 00 00 00 08 00` e interrupt OUT `02 08 03`, entre outras trocas. **A finalidade causal nao e estabelecida unicamente pela captura**.
- `hiddriver/main.cpp` `HidAddDeviceHook` processa apenas classe HID `03/00/00`, entao o dongle usa outro caminho (XUSB / Wgc no Xbox). Um mapping JSON HID nao resolve sozinho.
- O codigo `hiddriver/direwolf_xusb.h` **ja** decodifica um report `00 14` de 20 bytes em transferencias de >=20 bytes; os testes de 32 bytes pertencem ao ramo de investigacao, nao estao integrados a um hook USB.
- O console indicar jogador 1 **nao prova** que esta recebendo input valido. O problema pode ser autenticacao, enumeracao incompleta, tamanho de endpoint, falta de handshake, polling ou rejeicao de reports.

## Implementacao em fases, com gates

### Fase 1 — Diagnostico nao destrutivo no console
Meta: descobrir **onde o fluxo para**, antes de aplicar patches.
- Preparar XEX experimental, opt-in, separado do XEX do usuário.
- Verificar build do kernel/dash no carregamento e encerrar com notificacao se nao suportado.
- Coletar informacoes de inicializacao USB e identificar **com seguranca** o dongle (comparar interface, descritores, endpoints, e quando possivel strings, nao so VID/PID).
- Registrar eventos: conectado, configurado, autenticado/recusado, endpoint aberto/recusado, polling ativo/inativo, pacotes contabilizados, reports validos/invalidos.
- Log legivel por FTP em local de escrita ja testado; nao depender apenas de DbgPrint e nem bloquear callbacks de kernel com IO sincrono.
- Testar com dongle presente e ausente; confirmar que os controles oficiais seguem normais.

Gate: dizer em qual das etapas o Xbox perde o dispositivo. Se nao for possivel instrumentar o caminho nativo XUSB com seguranca, investigar pontos de hook/retorno sem ativar uma interceptacao global.

### Fase 2 — Compatibilidade e inicializacao XUSB
Escolher a menor correção baseada no gate:
- Auth: tratar recusa de autenticacao **somente no dispositivo alvo**, nunca desabilitar verificacao para todas as portas.
- Max packet: aceitar endpoint de 64 bytes se o kernel estiver recusando, mesmo com transfers de 32 bytes.
- Handshake: reproduzir sequencia Windows apenas se evidencia mostrar que esta faltando. Usar fila de transfers assincronos e timeouts; nao adivinhar campos.
- Polling/parser: receber o IN `0x81` e validar header `00 14` e tamanho antes de interpretar os 14 bytes de entrada.
- Nao concatenar dados indiscriminadamente nem aceitar eventos de outros controladores com mesmo VID/PID.

Gate: relatorio de A, D-pad, sticks, LT e RT varia corretamente no proprio Xbox.

### Fase 3 — Integracao de jogabilidade
- Reaproveitar tradutor `DirewolfXusbState` -> `XINPUT_GAMEPAD` caso seja necessario registrar controlador virtual. Se o nativo funcionar, **preferir nao duplicar** jogador.
- Testar input na Aurora, dashboard e em jogo. Garantir numero de jogador correto, hotplug e detach.
- Testar desconectar dongle no meio da partida; nao deixar slot ocupado nem leitura presa.
- Rumble e LED ficam para depois da entrada funcionar.

Gate: teclado virtual/menu, jogo, segundo controle e reconexao testados sem travamento.

### Fase 4 — Compilar, distribuir e permitir rollback
- Compilar XEX usando ambiente Xbox SDK compatível; validar arquivo realmente gerado e SHA-256, nao trocar apenas extensao.
- Transferir por FTP para arquivo com nome novo, e **carregar temporariamente via exploit** em vez de mexer no plugin funcional.
- Guardar backups em ambos os pendrives e uma forma de iniciar o exploit sem o novo plugin.
- Se falhar/travar, desconectar dongle, reiniciar sessao e retornar a versao anterior.
- Antes de release, checar comportamento nas builds suportadas, startup/shutdown e varios ciclos de hotplug.

## Referencias de codigo (nao sao plugins confirmados para esse hardware)
- https://github.com/EinTim23/hiddriver360 : HID + virtualizacao XInput no XAM
- https://github.com/memon4ik/64XInputPatch : pesquisa sobre kernel 16537/17559, Wgc, autenticacao e endpoint de 64 bytes; documenta que o Flydigi Dune Fox **ainda nao transmite botoes** apos os patches. Foco em RGH/JTAG, **nao instalar como se fosse compatível com BadUpdate**.
- https://github.com/nbxuico-hash/hiddriver360/blob/feature/direwolf1-usb-diagnostics/docs/direwolf1-dongle.md : resultados da captura especifica do Direwolf 1.

## Proxima entrega concreta
**Primeiro XEX de diagnostico somente-leitura (Fase 1)** apos confirmar interface do ponto de hook XUSB e ambiente de compilacao. Nao aplicar patch cego no `Wgc`, nao alterar launch.ini, nao substituir hiddriver.xex.


## Atualizacao 2026-12-04 — confirmado funcionamento via AnyController no PS4
O usuario confirmou que Flydigi Direwolf 1 com dongle 2.4 GHz funciona no PS4 Fat (FW 12.00, BD-JB), usando AnyController v1.2.0-beta.2. O fonte daquela tag usa interface XUSB `FF/5D/01`, interrupt IN do descritor (fallback `0x81`), reports `00 14` com `len>=20`, sem handshake especial para familia Xbox 360. Consultar `docs/anycontroller-ps4-comparison.md`.

**Nova ordem sugerida apos o diagnostico v0.1:** instrumentar a enumeracao Wgc/XUSB e tamanho de endpoint (64), diferenciar polling/transferencia recebida de parser/estado XInput, e **so depois** verificar se handshake vendor Windows precisa ser reproduzido. A implementacao AnyController PS4 indica que um handshake explicito nao e necessariamente obrigatorio em todos os anfitrioes. Nao transportar codigo `sceUsbd` ou pad virtual Sony para Xbox.
