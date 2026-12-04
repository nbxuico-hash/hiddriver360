# Estudo do AnyController PS4 v1.2.0-beta.2 — aplicacao ao Direwolf360

Data: 2026-12-04. Fonte: repositorio publico ElZeeky/PS4-AnyController, **tag v1.2.0-beta.2**, nao versao main mais recente.

## Novo teste fornecido pelo usuario

Flydigi Direwolf 1 funciona via dongle 2,4 GHz no PS4 Fat, firmware 12.00, com exploit BD-JB e AnyController v1.2.0-beta.2, em XInput. Essa e uma confirmacao de uso pratico, diferente de supor compatibilidade pela etiqueta "Xbox 360 Controller" do navegador. Nao confirma individualmente vibracao, guia, reconexao ou AutoRun.

## Caminho de funcionamento no PS4 (verificado no fonte)

1. `ps4/src/usb_sceusbd.c`: enumeracao pelo `sceUsbdGetDeviceList` e leitura de config/descritores; `core/src/report.c`: o VID/PID Microsoft `045e:028e` identifica a familia XUSB/Xbox 360.
2. `sceusbd_choose_iface()`: seleciona o melhor interrupt IN preferindo classe/subclasse/protocolo `FF/5D/01` para Xbox 360; `sceusbd_claim_input()` busca o endpoint via descriptor e chama `sceUsbdClaimInterface`.
3. `sceusbd_start()`: **para Xbox 360 nao envia um handshake especifico** — apenas retorna sucesso. O handshake OUT do codigo e para Xbox One/Series GIP ou Switch Pro. Isso contrasta com os pedidos vendor `C1 01` e OUT `02 08 03` que vimos na captura Windows, que podem nao ser obrigatorios nesta configuracao PS4, embora o fonte sozinho nao prove a necessidade individual de cada comando.
4. `sceusbd_read()`: usa interrupt IN do descritor (fallback `0x81` para Xbox 360), via `sceUsbdInterruptTransfer`.
5. `core/src/translate.c`: valida `len >= 20`, `buf[0] == 0x00`, `buf[1] == 0x14`, decodifica os 14 primeiros bytes para botoes, analogicos e gatilhos. Aceita transferencias maiores que 20 (como as de 32 bytes do dongle).
6. `ps4/payload/main.c`: apos primeiro relatorio valido, oferece um controle DS4 virtual ao PS4. O DS4 virtual e API da Sony e **nao pode ser copiado para o Xbox 360**; o que pode ser portado e a logica de identificar dispositivo, ler endpoint e interpretar reports.

## Comparacao com os dados do Direwolf 1

| Item | USBPcap Windows | AnyController PS4 |
| --- | --- | --- |
| VID/PID | 045E:028E | reconhece como Xbox 360 |
| Interface real | FF/5D/01 | exatamente a interface preferida |
| Entrada | EP 0x81, max packet 64 | le EP IN indicado pelo descriptor |
| Reports | USB transfers de 32 bytes, com prefixo 00 14 | aceita reports de comprimento >=20 com prefixo 00 14 |
| Comandos Windows | vendor IN C1 01 e interrupt OUT 02 08 03 | caminho Xbox 360 `start()` **nao manda** handshake especifico |
| Fim | XInput no Windows | Virtual DS4 no PS4 |

## Implicacao para Xbox 360

- Hipotese forte: o receptor ja pode transmitir reports XUSB sem handshake extra depois de a interface estar ativa, como acontece com o PS4. A causa do problema no Xbox 360 pode ser **controle nativo Wgc/XUSB, autenticacao, descritor 0x21 diferente, max packet 64 ou sequencia de polling**, nao falta de mapeamento.
- **Nao** descartar completamente o handshake vendor so porque o AnyController nao o envia; sistemas anfitrioes podem usar caminhos/estados diferentes.
- **Nao** empregar unicamente `045E:028E` para interceptar: e o VID/PID de controles Xbox oficiais e clones. Confrontar descriptors/interfaces e, se acessivel, string de produto.
- Evitar copiar APIs `sceUsbd*` e DS4 virtual no Xbox 360; adaptar o **comportamento**, nao o binario PS4 nem as bibliotecas do PS4.
- Nao aplicar patches globais que retirem autenticacao XSM3 para todos os dispositivos ou desativem verificacoes do kernel.

## Prioridades revisadas

1. **Manter fase 1** `direwolf360-diag-v01`: confirma se `XInputGetState` enxerga mudancas em alguma das quatro portas do Xbox, em paralelo aos testes com e sem dongle. A compilacao e teste em hardware ainda sao pendentes.
2. Se status conectado mas botoes zerados, a fase 2 devera instrumentar o caminho **Wgc/XUSB** em vez de o parser de HID.
3. Checar se a enumeracao nativa esta recusando o descriptor de 16 bytes, ou endpoint de 64 bytes; depois se o interrupt IN `0x81` tem transferencias e como Wgc interpreta `00 14`.
4. Se o endpoint nao recebe reports no Xbox, considerar inicializacao vendor **somente apos evidencia**. Se recebe, depurar o parser/disparo do estado XInput.
5. Testar hotplug e remocao/reinicio do exploit BadUpdate sem substituir os arquivos do HidDriver360.

## Fontes (codigo na tag especifica)

- https://github.com/ElZeeky/PS4-AnyController/blob/v1.2.0-beta.2/ps4/src/usb_sceusbd.c
- https://github.com/ElZeeky/PS4-AnyController/blob/v1.2.0-beta.2/core/src/report.c
- https://github.com/ElZeeky/PS4-AnyController/blob/v1.2.0-beta.2/core/src/translate.c
- https://github.com/ElZeeky/PS4-AnyController/blob/v1.2.0-beta.2/ps4/payload/main.c
- https://github.com/ElZeeky/PS4-AnyController/blob/v1.2.0-beta.2/LICENSE — MIT; manter atribuicoes se alguma parte for reutilizada diretamente.
- https://github.com/memon4ik/64XInputPatch — investigacao Xbox 360: patches experimentais para Wgc/OHCI/XSM3, **nao** prova de funcionamento do Direwolf no Xbox.

## Estado

Estudo e comparacao de fonte concluidos. Nenhum novo .xex funcional criado ou validado com o dongle no Xbox 360 nesta fase.
