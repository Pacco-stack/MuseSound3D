# Como subir este projeto no GitHub e baixar o .asi pronto

> Você não precisa instalar nada nem usar o terminal. Dá para fazer tudo
> pelo site do GitHub, no navegador. O build acontece na nuvem, no
> GitHub Actions, e o `.asi` sai como artefato para download.

## 1. Criar o repositório (5 min)

1. Abra https://github.com/new no navegador e faça login na sua conta
   do GitHub (crie uma se não tiver — é grátis).
2. **Repository name:** `MuseSound3D`.
3. **Public** (público — o código é GPL-3.0, tem que ser público para
   manter a licença dos projetos dos quais ele deriva).
4. **NÃO** marque "Add a README file", "Add .gitignore" ou "Choose a
   license" — os arquivos já estão nesta pasta.
5. Clique em **Create repository**.

## 2. Enviar os arquivos desta pasta (upload pelo site)

1. Na página do repositório vazio, clique em **"uploading an existing
   file"** (ou **Add file > Upload files**).
2. Selecione **todos** os arquivos e pastas desta pasta
   (`github-repo/`), **incluindo a pasta oculta `.github/`**:
   - `src/` (incluindo `src/mp3/`), `CMakeLists.txt`, `MuseSound3DBox.ini`,
     `MuseSound3D.luau`, `README.md`, `LICENSE`, `.gitignore`,
     `README-BUILD.md`, `BUILD-STATUS.md`, `GITHUB-SETUP.md` (este
     arquivo), `VISE-SDK.md`, `.github/workflows/build-windows.yml`
   - ⚠️ Se o upload pelo site não mostrar a pasta `.github`, envie os
     arquivos dela separadamente: **Add file > Create new file**, digite
     `.github/workflows/build-windows.yml` como nome e cole o conteúdo
     do arquivo.
3. Clique em **Commit changes**.

> Alternativa (se você usa git): `git clone` o repositório vazio,
> copie os arquivos para dentro, `git add .`, `git commit -m "v0.3.1"`,
> `git push`. O resultado é o mesmo.

## 3. Rodar o build

1. No repositório, clique na aba **Actions** (no topo).
2. Na esquerda, clique em **"Build Windows .asi"**.
3. Clique em **Run workflow** (botão à direita) > **Run workflow**.
   - O build também roda sozinho a cada push na branch `main`.
4. Aguarde a execução terminar (alguns minutos). O status fica verde
   ✅ se passou, vermelho ❌ se falhou.
   - Se falhar, clique na execução, depois no job **build**, e leia o
     log do passo que falhou (geralmente `Build (Release)` — erro de
     compilação — ou `Offline test`). Copie o erro e mande para o Muse.

## 4. Baixar o .asi

1. Na execução verde, role até o fim da página: em **Artifacts** vai
   estar **MuseSound3DBox-v0.3.1-windows-x64**.
2. Clique para baixar o `.zip` e extraia. Dentro tem:
   - `MuseSound3DBox.asi`
   - `MuseSound3DBox.ini`
   - `MuseSound3D.luau` (v5.1)
   - `README-BUILD.md`, `BUILD-STATUS.md`

## 5. Instalar para testar (jogo fechado)

Detalhes em `README-BUILD.md` §5 e `BUILD-STATUS.md` (seção v0.3.1). Resumo:

1. Copie o `.asi` + `.ini` para `plugins\` e o `MuseSound3D.luau` v5.1
   para `scripts\` (substituindo o v4, se estiver lá).
2. **Remova o `GraveLivreMusic.asi` de `plugins\`** — o motor MP3
   agora é interno; se ele ficar, os dois tocam por cima um do outro.
3. Crie a pasta `MuseSound3D-Musicas\` ao lado da pasta do jogo e
   coloque MP3s dentro (pastas = álbuns).
4. Spotify desktop aberto e tocando (para testar a fonte Spotify).
   Jogo aberto, caixa na caçamba, menu **F4** > fonte **Pasta** ou
   **Spotify**.
5. Depois do teste, mande `plugins\MuseSound3DBox.log` e
   `vise.log` para o Muse.

## Avisos importantes

- O `.asi` **não é assinado**: o Windows Defender / SmartScreen pode
  sinalizar o download ou o arquivo. Isso é esperado para um plugin
  compilado por você mesmo — só instale se você confiou no código-fonte.
- O artefato é **não testado em jogo**: o Actions só garante que
  compilou e passou no teste offline do SDK. O teste de verdade é no
  seu PC, seguindo o plano em `BUILD-STATUS.md` / `PLAN.md` §4.
- O build baixa o SDK da VISE **v1.1.0** da release oficial
  (URL fixada + SHA-256 conferido no workflow). Se a VISE lançar uma
  versão nova, o workflow continua usando a v1.1.0 até alguém atualizar
  `VISE_SDK_VERSION` / `VISE_SDK_URL` / `VISE_SDK_SHA256` no
  `.github/workflows/build-windows.yml`.
