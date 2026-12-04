# Jogo da Memória — Algoritmos II

O jogo tem duas versões:

| Arquivo | Versão | Precisa de Allegro? |
|---|---|---|
| `main_terminal.c` | Jogo no terminal | Não, só o gcc |
| `main_interface.c` | Jogo com janela (Allegro 5) | Sim |

Este guia mostra como instalar o **gcc** e o **Allegro 5** no Windows, colocar os dois no **PATH** e compilar.

---

## 1. Instalar o MSYS2

O MSYS2 instala o gcc e o Allegro juntos, com versões compatíveis entre si.

**Opção A, pelo PowerShell:**

```powershell
winget install MSYS2.MSYS2
```

**Opção B, pelo site:** baixe o instalador em <https://www.msys2.org> e instale na pasta padrão, `C:\msys64`.

> Se você instalar em outra pasta, troque `C:\msys64` pelo caminho certo em todos os passos abaixo.

---

## 2. Instalar o gcc e o Allegro

1. Abra o menu Iniciar e procure **"MSYS2 UCRT64"**. Use exatamente esse terminal, e não o "MSYS2 MSYS", o "MINGW64" nem o "CLANG64".
2. Atualize o MSYS2:

   ```bash
   pacman -Syu
   ```

   Se o terminal fechar sozinho no fim, abra o **MSYS2 UCRT64** de novo e rode `pacman -Syu` mais uma vez.

3. Instale o gcc, o Allegro e o pkg-config:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf
   ```

   Aperte **Enter** para aceitar e **Y** para confirmar.

4. Confira se instalou:

   ```bash
   gcc --version
   pkg-config --modversion allegro-5
   ```

   O primeiro comando mostra a versão do gcc e o segundo mostra a versão do Allegro, por exemplo `5.2.11`.

---

## 3. Colocar no PATH do Windows

Isso deixa o `gcc` funcionar no PowerShell, no CMD e no VS Code. Também faz o `.exe` encontrar as DLLs do Allegro quando você abre com clique duplo.

A pasta que vai no PATH é:

```
C:\msys64\ucrt64\bin
```

**Opção A, pelo PowerShell:** cole o comando abaixo. Ele coloca a pasta **no começo** do PATH do seu usuário.

```powershell
$novo = 'C:\msys64\ucrt64\bin'; $atual = [Environment]::GetEnvironmentVariable('PATH','User'); if (($atual -split ';') -notcontains $novo) { [Environment]::SetEnvironmentVariable('PATH', "$novo;$atual", 'User') }
```

**Opção B, pela interface do Windows:**

1. Aperte **Win**, digite **"variáveis de ambiente"** e abra **"Editar as variáveis de ambiente para sua conta"**.
2. Em **"Variáveis de usuário"**, selecione **Path** e clique em **Editar**.
3. Clique em **Novo** e escreva `C:\msys64\ucrt64\bin`.
4. Use **Mover para cima** até ela ficar **acima** de qualquer outro gcc ou Allegro que já esteja na lista.
5. Clique em **OK** em todas as janelas.

**Depois:** feche e abra de novo **todos** os terminais e o VS Code, porque eles só leem o PATH ao abrir. Para conferir:

```powershell
where.exe gcc
```

O primeiro resultado tem que ser `C:\msys64\ucrt64\bin\gcc.exe`.

---

## 4. Compilar e rodar

Abra o terminal na pasta do projeto.

### Versão com janela (`main_interface.c`)

**No PowerShell ou no CMD:**

```powershell
gcc main_interface.c -o main_interface.exe -lallegro_acodec -lallegro_audio -lallegro_primitives -lallegro_image -lallegro_ttf -lallegro_font -lallegro_main -lallegro
```

**No terminal MSYS2 UCRT64 ou no Linux** (o mesmo comando, usando o pkg-config):

```bash
gcc main_interface.c -o main_interface $(pkg-config --cflags --libs allegro-5 allegro_main-5 allegro_font-5 allegro_ttf-5 allegro_image-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5)
```

**Rodar:**

```powershell
.\main_interface.exe
```

Aperte **Esc** ou feche a janela para sair.

### Versão de terminal (`main_terminal.c`)

```powershell
gcc main_terminal.c -o main_terminal.exe
```

```powershell
.\main_terminal.exe
```

---

## Problemas comuns

**"Não foi possível localizar o ponto de entrada do procedimento ... allegro_acodec-5.2.dll"**
O Windows carregou um Allegro ou um `libstdc++-6.dll` de outra instalação, feito para outra biblioteca de C (MSVCRT em vez de UCRT). Confira se `C:\msys64\ucrt64\bin` está **acima** dessa outra instalação no PATH (passo 3). Depois feche e abra o terminal de novo.

**`gcc` não é reconhecido como comando**
O PATH não foi configurado, ou o terminal foi aberto antes da mudança. Refaça o passo 3 e abra um terminal novo.

**`allegro5/allegro.h: No such file or directory`**
Você está usando um gcc que não é o do MSYS2 UCRT64. Rode `where.exe gcc` e confira se o primeiro resultado é `C:\msys64\ucrt64\bin\gcc.exe`.

**O jogo fecha sozinho ao abrir a janela (segmentation fault)**
No Windows, o Direct3D do Allegro trava nesse build. Por isso o `main_interface.c` já pede OpenGL (`al_set_new_display_flags(ALLEGRO_OPENGL)`) quando compila no Windows. Não remova esse trecho.

**Vai rodar o `.exe` em outro computador sem MSYS2?**
Copie para a mesma pasta do `.exe` as DLLs de que ele precisa. Para ver a lista, rode `ldd main_interface.exe` no terminal MSYS2 UCRT64 e copie as que vêm de `/ucrt64/bin`.
