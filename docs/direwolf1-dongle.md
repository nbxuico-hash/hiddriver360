# Flydigi Direwolf 1 — dongle 2,4 GHz no Xbox 360

## Objetivo
Fazer o **receptor USB original 2,4 GHz** funcionar no Xbox 360, sem cabo.
Este trabalho e independente do suporte ao controle por cabo em modo Switch.

## Evidencias reais (2/12/2026)
- Relatorio Windows com dongle conectado: `XInputGetState` retornou alteracoes de botoes (ex. 0x5000, 0xD000), analogicos e gatilhos para o jogador 0.
- **Nao foi demonstrado ainda** que esses eventos pertencem exclusivamente ao dongle; testar sem outros controles conectados.
- O primeiro diagnostico identificou 136 dispositivos como novos e mostrou os 16 primeiros, sobretudo dispositivos do sistema. Portanto, NAO identificou o receptor nem seu VID/PID.

## Revisao do codigo existente
- `hiddriver/main.cpp` -> `HidAddDeviceHook` so intercepta USB HID classe 0x03 / subclasse 0 / protocolo 0. Interfaces diferentes passam ao handler original.
- O registro do controle virtual no XAM e a traducao final a `XINPUT_GAMEPAD` podem ser reaproveitados **apos confirmar o protocolo USB do dongle**.
- Interfaces de controle XUSB padrao podem usar `FF/5D/01` (controle com fio) ou `FF/5D/81` (receptores sem fio); isso **nao comprova** a classe USB do Flydigi.

## Proximo experimento
1. Deixar **apenas** o receptor Flydigi para detectar, sem outros controles; desligar/desconectar o dongle no inicio.
2. Comparar a enumeracao PnP **antes e depois na mesma execucao**; registrar os novos nos com VID, PID, hardware IDs, compatible IDs e driver. Nao divulgar series do hardware.
3. Obter **Device Descriptor, Configuration, Interface(s) e Endpoints** via USB Device Tree Viewer: https://www.uwe-sieber.de/usbtreeview_e.html
4. Se for XUSB/vendor-specific, capturar pacotes somente do receptor (sem outros dispositivos) com USBPcap/Wireshark em conexao, repouso e 1 botao por vez; se for HID, capturar o report descriptor e os input reports.
5. Implementar um handler opt-in, especifico ao receptor e com validacao de comprimentos, inicializacao e desconexao. Nao forcar o parser HID sobre bytes XUSB.
6. Compilar .xex somente apos os dados estarem claros. **Nenhum .xex testado ou funcional foi entregue nesta etapa.**

## Fontes tecnicas
- Base: https://github.com/EinTim23/hiddriver360
- Discussao Direwolf: https://github.com/EinTim23/hiddriver360/issues/49
- Microsoft XUSB: https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-xusbi/bc2aa162-123f-4895-a8cd-d4a5c54b223e

## Status
Investigacao com diagnostico iniciado. VID/PID e interface USB do receptor fisico ainda desconhecidos.


## Confirmacao do receptor (2026-12-02, teste no Windows 10)
Relatorio `direwolf-usb-identificacao.txt` identifica **tres entradas PnP** ao conectar o dongle:
- `USB\\VID_045E&PID_028E` — nome `Flydigi Direwolf`, driver `xusb22`; compatible IDs `USB\\MS_COMP_XUSB10` e `USB\\Class_FF&SubClass_5D&Prot_01`.
- `USB\\VID_045E&PID_028E&IG_01` — `Controller (Flydigi Direwolf)`, driver `HidUsb`; compatible ID `USB\\Class_03&Subclass_00&Prot_00`.
- `HID\\VID_045E&PID_028E&IG_01` — controle de jogo compativel com HID (usage 01:05).
- GamepadTester identifica `Xbox 360 Controller`, `XInput`, `STANDARD GAMEPAD`; isso valida a integracao no Windows, NAO a compatibilidade com Xbox 360.
- `VID/PID = 045E:028E` e um identificador XUSB comum, e **nao distingue** o Flydigi de um controle Microsoft usando apenas esses valores; conferir nome e interfaces, nao interceptar indiscriminadamente.
- Drivers do Windows podem expor HID como adaptacao de XUSB para DirectInput; para distinguir interfaces e endpoints fisicos, coletar descritores com USB Device Tree Viewer. Nunca assumir que todo HID visto no Windows transmite reports HID diretamente pelo USB.

**Confirmacao de XUSB nao e confirmacao de protocolo de entrada real nem de inicializacao no 360.** O Windows pode negociar/inicializar o receptor diferentemente. Prioridade e capturar a enumeracao e o trafego do proprio dongle (USBPcap/Wireshark) e comparar com a rota de inicializacao e dados no Xbox 360.

## Codigo inicial (sem ativar no console)
- `hiddriver/direwolf_xusb.h`: decodificador puro do **report XUSB padrao de 20 bytes** (ID 0x00, tamanho 0x14), com checagem de limites e eixos little-endian. Nao comunica com USB, nao faz bypass de autenticacao e nao foi ligado a hooks.
- `tests/test_direwolf_xusb.cpp`: testes de botoes, gatilhos, sinais dos analogicos, reports curtos, nulos, ID/tamanho incorretos. Testado no host com `g++ -std=c++11 -Wall -Wextra -Werror`, aprovado.
- Codigo de hook XUSB so depois da captura do protocolo real.

Referencia de formato: https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-xusbi/e79d4543-9614-4db7-9321-f018575e30e3

## Captura pedida
1. Windows: Wireshark + USBPcap (se ainda nao instalado). Capturar somente o hub com o dongle conectado, idealmente sem outros dispositivos na mesma porta/hub.
2. Iniciar captura, **entao** conectar dongle com controle ligado; repouso 3 segundos, apertar A tres vezes, mover o analogico esquerdo e parar. Parar captura e salvar `.pcapng`.
3. Enviar o arquivo da captura; revisar dados sensiveis, pois pacotes de outros dispositivos USB podem ter sido registrados.
4. Preferencialmente enviar tambem exportacao de descritores do USB Device Tree Viewer (sem seriais pessoais).
