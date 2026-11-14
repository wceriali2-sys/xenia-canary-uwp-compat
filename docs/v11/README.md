## Português

Build comunitária do Xenia UWP para Xbox Series X em Modo Desenvolvedor. O teste em **Dragon Ball Z: Battle of Z** confirmou a recuperação dos efeitos visuais. O ajuste omite a saída `SV_Coverage` redundante em desenhos compatíveis e preserva a profundidade real. A seleção usa o estado gráfico. Outros jogos ainda precisam de validação.

1. Feche o Xenia GPU Trace no console. Pelo Xbox Device Portal, instale ou atualize com `xenia-canary-uwp_1.1.7.11_x64.appxbundle`.
2. Se o portal solicitar a dependência, inclua `Microsoft.VCLibs.x64.14.00.appx` (x64, versão 14.0.33519.0). O arquivo `XeniaUWPTrace.cer` é o certificado público de desenvolvimento usado para assinar o bundle. Forneça-o se o instalador pedir o certificado.
3. Após a primeira abertura, feche o aplicativo e faça backup da configuração em `LocalState` de `XeniaUWP.GPUTrace`. Aplique o `xenia-canary.config.toml` incluído e reabra o jogo. Para preservar seus caminhos e preferências, copie somente as opções necessárias para as seções existentes da sua configuração.

O perfil incluído ativa `d3d12_depth_export_omit_coverage = true` em `[D3D12]`, com os diagnósticos de profundidade desativados. Use `SHA256SUMS.txt` para verificar os downloads.

## English

Community Xenia UWP build for Xbox Series X in Developer Mode. A console test confirmed that the missing effects returned in **Dragon Ball Z: Battle of Z**. The change omits redundant `SV_Coverage` output in eligible draws and preserves scene depth. Compatibility with other titles still needs testing.

1. Close Xenia GPU Trace and deploy the `.appxbundle` via Xbox Device Portal. Add the included x64 Microsoft VCLibs `.appx` if prompted. `XeniaUWPTrace.cer` is the public development signing certificate.
2. Back up your config in the `LocalState` of `XeniaUWP.GPUTrace`. With the app closed, apply the included `xenia-canary.config.toml` or merge the relevant settings into your existing config. Restart the app.

The Git tag contains the corresponding emulator source and existing build tools. The downloadable installer is the same signed binary used in the successful console test. The full clean build of this tagged source remains unverified. Microsoft VCLibs retains Microsoft's publisher signature and component terms.

Build preparation and compiler commands are in [the existing UWP build guide](../rb2/BUILDING.md). Use this release tag with those commands. Its current manifest version is `1.1.7.11`.
