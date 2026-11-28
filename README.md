<h1 align="center">🖥️ Trabalho de Sistemas Operacionais</h1>

<p align="center">
  <img src="https://img.shields.io/badge/Linguagem-C-blue?logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Compilador-GCC-orange?logo=gnu&logoColor=white" alt="GCC">
  <img src="https://img.shields.io/badge/Plataformas-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey" alt="Plataformas">
  <img src="https://img.shields.io/badge/C%C3%B3digo-Gerado%20por%20IA-red" alt="Código gerado por IA">
</p>

> ⚠️ **Aviso:** a versão final do código deste repositório (`benchmark.c`, `platform_thread.c`, `test_sync.c` e `analisar_resultados.py`) foi **gerada por inteligência artificial**, a partir de uma tentativa de implementação feita pelo grupo. Veja a seção [Uso de Inteligência Artificial](#-uso-de-inteligência-artificial).

---

## 👥 Alunos

| Nome                                      | Matrícula     |
| ----------------------------------------- | ------------- |
| Julia Marques Santos                      | 12411BCC080   |
| Maria Cecília Rodrigues Oliveira Rosa     | 12321BCC044   |
| Nicolas Garcia de Souza Rodrigues         | 12421BCC019   |

---

## 🤖 Uso de Inteligência Artificial

O grupo começou a implementação do **mutex** e do **spin-lock** por conta própria. Essa tentativa está registrada em um repositório separado:

👉 **[github.com/nicolasg-dev/Mutex-Spin](https://github.com/nicolasg-dev/Mutex-Spin)**

Como o tempo disponível foi curto, o grupo recorreu a uma ferramenta de inteligência artificial para **gerar a versão final do código**, unindo as implementações de **mutex** e **spin-lock** em um único benchmark. Todo o código C e o script em Python presentes neste repositório vieram dessa geração.

Os integrantes utilizaram esse código para compilar, executar os experimentos e analisar os resultados apresentados no relatório.

---

## 📁 Estrutura do projeto

```
.
├── code/
│   ├── analisar_resultados.py    # Script de análise e geração dos gráficos
│   ├── benchmark.c               # Código-fonte do benchmark
│   ├── benchmark                 # Executável (Linux)
│   ├── benchmark.exe             # Executável (Windows)
│   ├── platform_thread.c         # Camada de abstração de threads (implementação)
│   └── platform_thread.h         # Camada de abstração de threads (header)
├── dados/
│   ├── resultados_linux.csv      # Resultados brutos no Linux
│   └── resultados_windows.csv    # Resultados brutos no Windows
├── experimentos/
│   ├── cruzamento_spin_mutex_linux.png
│   ├── cruzamento_spin_mutex_windows.png
│   ├── vazao_vs_threads_linux.png
│   ├── vazao_vs_threads_windows.png
│   └── resumo_estatistico.csv    # Resumo estatístico dos resultados
├── testes/
│   ├── test_sync.c               # Código-fonte do teste de sincronização
│   ├── test_sync                 # Executável (Linux)
│   └── test_sync.exe             # Executável (Windows)
├── video/
│   └── link_video.txt            # Link do vídeo de apresentação
├── README.md
└── Relatorio-SO.pdf              # Relatório do trabalho
```

---

## 🔗 Material no Drive

- [📄 Visualizar no Drive](https://drive.google.com/file/d/16tAeGy0EL7t8oRUasqCOIShVBSubgZWc/view?usp=sharing)
- [⬇️ Baixar direto](https://drive.google.com/uc?export=download&id=16tAeGy0EL7t8oRUasqCOIShVBSubgZWc)

---

## ⚙️ Regras de compilação

### 🚀 Benchmark

Dentro da pasta `code`, compile o benchmark:

**🐧 Linux / 🍎 macOS**

```bash
gcc benchmark.c platform_thread.c -o benchmark -pthread
./benchmark
```

**🪟 Windows (MinGW)**

```bash
gcc benchmark.c platform_thread.c -o benchmark.exe
./benchmark.exe
```

---

### 🧪 Teste de sincronização

Dentro da pasta `testes`, compile o arquivo `test_sync`:

**🐧 Linux / 🍎 macOS**

```bash
gcc -I../code test_sync.c ../code/platform_thread.c -o test_sync -pthread
./test_sync
```

**🪟 Windows (MinGW)**

```bash
gcc -I../code test_sync.c ../code/platform_thread.c -o test_sync.exe
./test_sync.exe
```

---

> 💡 **Dica:** a flag `-I../code` indica ao compilador onde encontrar os headers da pasta `code`.
