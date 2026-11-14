**Xenia UWP 1.1.7.11** recuperou os efeitos de Battle of Z no teste no Xbox Series X. Consulte a [Release uwp-v1.1.7.11](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/uwp-v1.1.7.11) e as [instruções de instalação](docs/v11/README.md).

<p align="center">
  <img src="docs/rb2/images/banner.svg" alt="Xenia UWP — efeitos de Ki de Raging Blast 2" width="100%">
</p>

<p align="center">
  <strong>Correção experimental de partículas de Ki e oclusão no Xbox Series X.</strong><br>
  <a href="https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/rb2-v1.1.7.4">Baixar 1.1.7.4</a> ·
  <a href="docs/rb2/INSTALL.md">Instalação</a> ·
  <a href="docs/rb2/BUILDING.md">Compilação</a> ·
  <a href="README.md">English</a>
</p>

## O que foi corrigido

Este fork comunitário de [danprice142/xenia-canary-uwp](https://github.com/danprice142/xenia-canary-uwp) acrescenta um contorno para efeitos de Ki ausentes em **Dragon Ball: Raging Blast 2**.

O teste B recuperou as partículas desativando o teste de profundidade, mas permitiu que atravessassem o corpo e o cenário. O **perfil C** compara a profundidade das partículas com a textura da cena principal para recuperar a oclusão.

**A ativação do perfil C foi confirmada no log de um Xbox Series X, e o testador relatou que o problema de oclusão aparentemente foi corrigido.** A validação cobre as situações testadas; ainda não há confirmação de todos os personagens, golpes e cenários. Esta é uma build comunitária experimental, não uma versão oficial do Xenia.

| Item | Configuração validada |
| --- | --- |
| Aplicativo | Xenia GPU Trace **1.1.7.4**, UWP x64 |
| Console | Xbox Series X em Developer Mode |
| Title ID | `4E4D0826` |
| Hash do executável | `6FA562FD88CA8A6B` |
| Escala interna | **1×1** |
| Comparação manual | `rb2_particle_manual_depth = true` |
| Bypass simples | `rb2_particle_depth_bypass = false` |

## Imagens da investigação

As imagens abaixo são reais, extraídas das capturas A/B, em instantes diferentes. **Não representam uma comparação visual do perfil C.**

| A — aura ausente | B — aura recuperada com bypass |
| --- | --- |
| ![A: Goku carregando Ki sem aura volumétrica](docs/rb2/images/baseline-no-aura.png) | ![B: aura recuperada antes da comparação manual de profundidade](docs/rb2/images/bypass-restored-aura.png) |

O resultado de C foi confirmado pelo relato do testador e pela linha de ativação no log:

```text
RB2 experiment v4: manual particle depth applied (tf1 17D70000, 1280x720)
```

Ainda não foi fornecida uma captura de tela de C. Veja os [registros de validação](docs/rb2/VALIDATION.md).

## Instalação

1. Baixe **`RB2-UWP-1.1.7.4-community.zip`** em [Releases](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/rb2-v1.1.7.4).
2. Feche o aplicativo e instale ou atualize o `.appxbundle` pelo Xbox Device Portal. O certificado público e a dependência VCLibs estão no ZIP, caso sejam solicitados.
3. Guarde sua configuração atual. No `LocalState` do **Xenia GPU Trace**, edite o arquivo `xenia-canary.config.toml` com o aplicativo fechado:

```toml
[D3D12]
rb2_particle_manual_depth = true
rb2_particle_depth_bypass = false

[GPU]
draw_resolution_scale_x = 1
draw_resolution_scale_y = 1
```

Edite as seções existentes para não criar seções TOML duplicadas. Há perfis completos em [`configs/rb2`](configs/rb2), caso prefira substituir o arquivo após fazer backup das suas preferências.

O aplicativo usa a identidade `XeniaUWP.GPUTrace`, separada do Xenia original. Quem já usa a build diagnóstica pode atualizar sem desinstalar. Veja o [guia de instalação e retorno ao perfil B](docs/rb2/INSTALL.md).

## Compatibilidade

- A configuração C **depende desta build modificada**. Copiar o TOML para o Canary padrão não implementa a correção.
- A mudança está no código do emulador; não é um `.patch.toml` de memória do jogo.
- O alvo é um shader e passe de partículas identificados nas capturas. Outros efeitos podem usar caminhos diferentes.
- Mantenha a escala interna em **1×1**. Outras escalas, outros consoles, Vulkan e a versão de PC não foram validados para esta mudança.
- Parte da aura deve aparecer à frente do personagem, pois envolve seu corpo. Bloom também pode deixar um halo nas bordas.
- As capturas anteriores não isolaram o feixe ativo do Kamehameha; a cobertura específica do feixe ainda precisa de uma verificação visual bem posicionada.

Se houver regressão, feche o aplicativo e use [`bypass-fallback.toml`](configs/rb2/bypass-fallback.toml). Isso retorna ao perfil B, com a limitação conhecida de atravessar a geometria. Para desativar os dois contornos, deixe ambas as opções em `false`.

## Desenvolvimento

O repositório mantém o código do emulador e as referências fixadas das dependências. A build publicada usa o commit base `f9ed10f332e7d56c2f3bd16e591b93164428366e` com as alterações funcionais desta branch. A documentação e os scripts portáteis foram adicionados depois; o manifesto da release registra a origem do binário.

```powershell
git clone --branch rb2-ki-occlusion https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2.git
cd xenia-canary-uwp-rb2
python tools/rb2/prepare_uwp.py
python tools/rb2/build_uwp.py
```

São necessários Windows, Visual Studio com C++/UWP, SDK **10.0.22621.0**, Python, Git e CMake/Ninja. Os scripts preparam dependências, geram a solução e aplicam os ajustes de compatibilidade descritos no [guia de compilação](docs/rb2/BUILDING.md). A saída é sem assinatura; cada desenvolvedor usa seu próprio certificado.

A preparação dos projetos foi verificada, mas uma compilação limpa completa pelo novo script comunitário ainda não foi executada. O binário disponibilizado é o que foi testado no Xbox. Os detalhes da correção estão em [TECHNICAL.md](docs/rb2/TECHNICAL.md).

## Relatos, créditos e licença

Abra uma [issue](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/issues) informando console, versão da build, hash do executável, escala, personagem, cenário e golpe. Inclua uma imagem e a linha de ativação do log. Antes de anexar logs completos, remova dados de conta e caminhos pessoais.

Créditos ao [Xenia Project](https://github.com/xenia-project/xenia), [Xenia Canary](https://github.com/xenia-canary/xenia-canary) e [danprice142](https://github.com/danprice142/xenia-canary-uwp) pelo emulador e port UWP. **mateusmol-bruh** realizou os testes no Xbox, as capturas e a publicação comunitária; as alterações foram desenvolvidas com assistência do Codex.

O emulador preserva a [licença BSD 3-Clause](LICENSE), e cada dependência mantém sua licença. As imagens do jogo pertencem aos respectivos titulares e ilustram testes de compatibilidade. Veja os [avisos de terceiros](docs/rb2/THIRD-PARTY.md) e o [README original](docs/upstream/README.md).

Este fork não é afiliado à Microsoft, aos mantenedores oficiais do Xenia nem aos titulares do jogo. Não inclui jogo, executável do jogo ou captura GPU.
