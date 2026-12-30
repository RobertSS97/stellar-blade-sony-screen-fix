# Stellar Blade: fix para travamento na tela da Sony (CPU de 2 núcleos)

*[English below](#english)*

Se o **Stellar Blade** trava na tela da Sony, logo ao abrir, e o seu processador tem **menos de 4 núcleos físicos**, este fix pode resolver. Ele informa 4 núcleos físicos ao jogo, sem alterar o Windows nem os arquivos do jogo.

Faz no Windows o mesmo que `WINE_CPU_TOPOLOGY=4:0,1,2,3` faz no Linux (Wine/Proton).

## Instalação

1. Baixe a [`dwmapi.dll`](../../raw/HEAD/dwmapi.dll).
2. Na Steam: Stellar Blade > Gerenciar > Explorar arquivos locais.
3. Copie a DLL para `SB\Binaries\Win64`, onde fica o `SB-Win64-Shipping.exe`. **Não coloque na System32.**
4. Abra o jogo pela Steam.

Se deu certo, aparece um `nucleos_fake.log` na mesma pasta, com uma linha assim:

```
real: 2 nucleos / 4 threads -> informado ao jogo: 4 nucleos fisicos / 4 threads
```

**Para remover**, apague `dwmapi.dll`, `nucleos_fake.log` e `nucleos_fake.ini`.

## Avisos

- **Processador com 4 núcleos ou mais:** o fix não faz nada; a causa do travamento é outra.
- **UE4SS:** também usa uma `dwmapi.dll` nessa pasta. Não substitua; os dois não funcionam juntos.
- **Antivírus:** pode dar alerta falso, porque a DLL não é assinada e intercepta funções do Windows. Se preferir, compile você mesmo.
- **Desempenho:** o processador continua o mesmo, então pode haver travadinhas.
- **Testes:** confirmado em um PC com Windows. Pode não funcionar em todos.

## Configuração (opcional)

Crie `nucleos_fake.ini` na mesma pasta:

```ini
[cpu]
nucleos=4
ntdll=1
```

`nucleos` é a quantidade informada (2 a 64). Use `ntdll=0` se o jogo fechar logo ao iniciar com o fix.

## Como funciona

A DLL é carregada pelo jogo no lugar da `dwmapi.dll` e repassa as chamadas para a original do Windows. Com o [MinHook](https://github.com/TsudaKageyu/minhook), ela altera, só dentro do processo do jogo, as respostas sobre a CPU nas funções comuns do Windows e na `ntdll`. Não altera a instrução CPUID.

## Compilar

Com `git` e `mingw-w64` instalados: `./build.sh`. O resultado fica em `build/dwmapi.dll`.

---

## English

If **Stellar Blade** freezes on the Sony logo screen right at startup and your CPU has **fewer than 4 physical cores**, this fix may help. It reports 4 physical cores to the game only, without changing Windows or the game files.

1. Download [`dwmapi.dll`](../../raw/HEAD/dwmapi.dll).
2. Copy it to `SB\Binaries\Win64`, next to `SB-Win64-Shipping.exe`. **Not to System32.**
3. Launch the game from Steam. A `nucleos_fake.log` file should appear in the same folder.

To uninstall, delete `dwmapi.dll`, `nucleos_fake.log` and `nucleos_fake.ini`.

- Does nothing on CPUs with 4 or more cores.
- Conflicts with UE4SS, which uses the same DLL name. Don't overwrite it.
- Antivirus software may raise a false positive: the DLL is unsigned and hooks Windows functions. You can build it yourself with `./build.sh`.
- If the game closes at startup with the fix, create `nucleos_fake.ini` with `[cpu]` and `ntdll=0` on separate lines.
- Confirmed on one Windows PC so far.

---

Projeto não oficial, sem vínculo com a Shift Up ou a Sony. / Unofficial, not affiliated with Shift Up or Sony.

Licença [MIT](LICENSE). Usa o MinHook, que tem [licença própria](LICENSE-MinHook.txt).
