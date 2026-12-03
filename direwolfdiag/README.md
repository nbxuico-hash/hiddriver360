# Direwolf360 Diagnostic v0.1 — primeiro teste no Xbox 360

Este é um **plugin experimental de diagnostico**, nao um driver funcional do dongle.
A versao 0.1 mede **exclusivamente a camada XInput visivel para os jogos**.

## O que esta versao faz
- Le `XInputGetState` dos slots 0, 1, 2 e 3 a cada 100 ms por 5 minutos.
- Registra transicoes de estado, botoes, gatilhos, analogicos, pacotes XInput e respostas `ERROR_SUCCESS` / `ERROR_DEVICE_NOT_CONNECTED`.
- Escreve um log `direwolf360-diag-v01.txt` preferencialmente no alias `HDD:\\` (com tentativas de `Hdd1:\\`, `USB0:\\`, `GAME:\\`).
- Restringe-se a chamadas padrao de XInput; **nao altera kernel, Wgc, XSM3, USB, autenticacao, enderecos de memoria ou hooks**.
- O projeto fonte esta isolado do HidDriver360 e nao altera `master`.

### Limite importante
Este teste **nao prova** que o console enumerou o dongle, abriu endpoints USB ou enviou handshake. Um jogador 1 aceso tambem nao prova isso. A versao 0.1 mostra apenas o que a API XInput ja enxerga; se houver `ERROR_SUCCESS` mas tudo zerado, ainda nao distingue entre problema de inicializacao USB, verificacao, polling e parser. Esses serao passos posteriores.

## Compilar no computador
Requer um ambiente de desenvolvimento Xbox 360 devidamente configurado (XEDK + suporte Xbox 360 para Visual Studio). **Nao existe SDK Xbox no ambiente de geracao desta versao; nao foi compilado um .xex aqui.**

1. Baixe/clone a branch `feature/direwolf360-diag-v01`.
2. Abra **`direwolfdiag.sln`** em Visual Studio com suporte Xbox 360.
3. Em Configuration escolha **Release Retail** e Platform **Xbox 360**.
4. Compilar -> **Build Solution**.
5. Confirme que o arquivo de saida se chama **`direwolf360-diag-v01.xex`** e foi realmente criado, nao apenas renomeado.
6. Se Visual Studio exibir erros, copiar a lista inteira de erros (principalmente os primeiros que mencionam header, toolset ou linker), em vez de instalar SDK de origem desconhecida.

Os arquivos `direwolfdiag/main.cpp`, `direwolfdiag/direwolfdiag.vcxproj` e `direwolfdiag/xex.xml` sao exclusivos do diagnostico. A versao anterior `hiddriver.xex` continua inalterada.

## Testar de forma reversivel no Xbox 360 usando BadUpdate
1. Fazer backup dos arquivos atuais do HidDriver360 e de suas configuracoes.
2. Nao substituir `hiddriver.xex` e nao mexer em `launch.ini`, nem carregar outro patch de autenticacao USB ao mesmo tempo.
3. Copiar **`direwolf360-diag-v01.xex`**, se compilado, para uma pasta separada no HDD por FTP.
4. Configurar o novo XEX **no mesmo carregador de plugins que ja funciona** no ambiente BadUpdate/BadAvatar, sem substituir o antigo. Se for DashLaunch/launch.ini, a alteracao normalmente so tem efeito depois de reiniciar e executar o exploit novamente. Evitar que o diagnostico e o HidDriver360 disputem o mesmo slot ou que coexistam sem necessidade. Este arquivo é DLL/plugin, nao um jogo ou um `default.xex` independente; a forma exata de carregamento depende do loader instalado.
5. Iniciar o teste com dongle desconectado, sem outros controles USB (use controle legitimo necessario para abrir o loader, mas desconecte-o quando possivel; isso pode contaminar o slot).
6. Depois de iniciar o exploit com o plugin ja configurado e carregado, aguardar a dashboard/Aurora estabilizar. Dentro dos 5 minutos da ativacao, conectar o receptor e parear o Direwolf. Se o loader so aplica plugins apos reiniciar, reiniciar o Xbox, executar BadUpdate de novo e entao iniciar o teste.
7. Aguardar 5 segundos, pressionar o A por tres vezes, depois mover o analogico esquerdo e acionar LT/RT separadamente. Toda a sessao dura 5 minutos.
8. Esperar o diagnostico terminar. Pelo FTP, procurar `direwolf360-diag-v01.txt` na raiz de HDD (ou USB / GAME de acordo com os aliases existentes).
9. Enviar **o arquivo de texto** resultante para analise. Se nao existir log, informar o comportamento, local do carregamento e caminhos montados; nesse caso a escrita falhou ou a rotina nem chegou a rodar.

### Interpretacao esperada
- `status=0x00000000`, botoes mudam -> entrada chega ao XInput. Rastrear conflitos em Aurora/jogos.
- `status=0x00000000`, botoes sempre 0 e sticks imoveis -> dispositivo/slot pode existir, mas sem input; diagnosticar USB/XUSB numa v0.2.
- `status=0x0000048F` (`1167`, `ERROR_DEVICE_NOT_CONNECTED`) -> XInput nao apresenta controle no slot; **nao prova sozinho** que o dongle nao foi enumerado.
- Uma mudanca de estado em outro slot indica que ele deve ser considerado tambem.

## Riscos e rollback
O codigo usa apenas API padrao de entrada e grava um arquivo; e menos invasivo do que fazer patches no Wgc. Entretanto, executar um XEX experimental com um exploit ainda pode travar o aplicativo/sessao. Teste sem dados nao salvos e mantenha o plugin antigo e uma forma de iniciar o BadUpdate sem o novo plugin. Se travar, reinicie o console, nao carregue novamente o diagnostico e restaure a configuracao anterior.

## Futuro (fora do escopo da v0.1)
A versao 0.2, condicionada ao log, vai procurar um ponto **seguro, especifico do dispositivo** na enumeracao XUSB e medir abertura de endpoint e entrada de reports `00 14` sem desabilitar verificacoes globais. Dados de Wireshark existentes ja documentados em `docs/direwolf1-dongle.md`.


## Importante: reinicio e persistencia
No BadUpdate, desligar/reiniciar remove as alteracoes temporarias do exploit. Um XEX listado no launch.ini **so sera carregado apos o proximo boot do ambiente explorado**, se o payload realmente carregar DashLaunch e os plugins. O simples reinicio sem executar novamente BadUpdate nao ativa o diagnostico. O teste v0.1 fica ativo por **5 minutos a partir do carregamento**, para haver tempo de acessar Aurora e pressionar botoes. Ainda nao foi compilado nem validado no console.
