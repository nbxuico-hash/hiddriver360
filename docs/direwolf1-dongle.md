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


## Wireshark / USBPcap: captura real concluida em 2026-12-02
**Apenas dados tecnicos depurados**; NAO subir o PCAP original ao repositorio, pois pode conter identificadores USB/seriais.

- 35.638 registros (97,07 segundos). Duas enumeracoes do mesmo dispositivo no barramento 1: enderecos USB 8 e 9.
- Ambos os `Device Descriptors`: `VID:PID = 045E:028E`, produto `Flydigi Direwolf` (string USB).
- `Configuration Descriptor` = **48 bytes**, com exatamente **1 interface USB fisica**: `bInterfaceClass FF`, `bInterfaceSubClass 5D`, `bInterfaceProtocol 01` (XUSB). Os itens HID visiveis no Windows podem ser interfaces logicas criadas pelo xusb22/HidUsb e NAO comprovam uma segunda interface fisica HID no dongle.
- Endpoint **IN 0x81**: interrupt, `wMaxPacketSize=0x0040` (64 bytes), intervalo 4 ms.
- Endpoint **OUT 0x02**: interrupt, `wMaxPacketSize=0x0040` (64 bytes), intervalo 8 ms.
- Descritor XUSB tipo 0x21 declara `bLength=0x10` (16 bytes), diferente do formato 0x11 de 17 bytes ilustrado na especificacao Microsoft; confirmar tolerancia e formato alternativo antes de alterar o console.
- 17.784 transferencias IN de **32 bytes**, todas com prefixo `00 14`: 1.098 no endereco USB 8 e 16.686 no endereco 9. Isto e compativel com o **relatorio XUSB 0x00 de 20 bytes dentro de transferencia de 32 bytes**. Portanto, o decodificador existente aceita o pacote com `length >= 20` e ignora o restante.
- No segundo ciclo, o botao A surge **tres vezes** como `bmButtons=0x1000` (tempos aproximados desde inicio: 49,598 s, 50,798 s, 52,158 s). Outro botao `0x0040` (L3) aparece por volta de 87,314 s. Gatilhos LT/RT atingem 255. Analogicos variam.
- **Ressalva**: bytes 14-19 (reservados no relatorio padrao Microsoft) NAO permanecem zero em todos os pacotes. Portanto, isso nao prova conformidade estrita; o decodificador usa apenas campos documentados ate offset 13.

### Sequencia observada na enumeracao do Windows
Em ambas as enumeracoes:
- `EP 0x02` OUT: `01 03 02` (controle/LED)
- Control SETUP IN `C1 01 00 01 00 00 14 00` (pedido do host de 20 bytes)
- Control SETUP IN `C1 01 00 00 00 00 08 00` (pedido do host de 8 bytes)
- `EP 0x02` OUT: `02 08 03` (interpretado por pesquisas externas como inicializacao de radio)
- `EP 0x81` IN: relatorios de estado a cada ~4 ms.

A captura documenta o comportamento do **driver Windows**, nao demonstra que o Xbox executa os mesmos pedidos nem o efeito individual de cada comando; ha operacoes assincronas em sequencia. Alguns dados retornados pelos pedidos vendor sao identificadores e nao devem ser copiados a documentos publicos.

### Implicacoes para a implementacao do Xbox 360
1. O `HidAddDeviceHook` existente atua somente na interface HID fisica `03/00/00`; nao cobre esta interface USB real `FF/5D/01`. Um mapeamento JSON de botoes nao basta.
2. O `VID:PID 045E:028E` e generico de controle Xbox 360. **Nao** aplicar hooks/regras globalmente por VID/PID, para nao interferir nos controles oficiais.
3. Verificar primeiro a camada nativa XUSB/Wgc, tamanho de max packet (64), descritor XUSB (16 bytes), requisitos de autenticacao e inicializacao. So reproduzir pedidos vendor/OUT em momento apropriado **apos** validar parametros e evitar hooks que causariam travamentos no console.
4. Os 32 bytes por transferencia, mesmo com maximo anunciado de 64 bytes, indicam que NAO basta aumentar o tamanho do buffer indiscriminadamente.
5. Os testes em `tests/test_direwolf_xusb.cpp` incluem vetores reais de 32 bytes para A, LT, RT, alem do report sintetico de 20 bytes.
6. **Nao ha plugin .xex funcional ainda**. Faltam implementacao USB/XUSB na console, compilacao XEDK e testes controlados.

Fontes:
- Especificacao Microsoft dos reports: https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-xusbi/e79d4543-9614-4db7-9321-f018575e30e3
- Especificacao Microsoft XUSB dos endpoints: https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-xusbi/12a8ed64-e02f-46d6-8fcd-70a5d3eaff54
- Projeto experimental 64XInputPatch: https://github.com/memon4ik/64XInputPatch (outro Flydigi, nao validado no Direwolf 1)
