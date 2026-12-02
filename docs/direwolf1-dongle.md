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
