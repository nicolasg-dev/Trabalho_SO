<h1 align="center">🖥️ Trabalho de Sistemas Operacionais</h1>

<p align="center">
  <img src="https://img.shields.io/badge/Linguagem-C-blue?logo=c&logoColor=white" alt="C">
  <img src="https://img.shields.io/badge/Compilador-GCC-orange?logo=gnu&logoColor=white" alt="GCC">
  <img src="https://img.shields.io/badge/Plataformas-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey" alt="Plataformas">
  <img src="https://img.shields.io/badge/C%C3%B3digo-Gerado%20por%20IA-red" alt="Código gerado por IA">
</p>

> ⚠️ **Aviso:** o código-fonte deste projeto (`benchmark.c`, `platform_thread.c` e `test_sync.c`) foi **gerado por inteligência artificial**.

---

## 👥 Alunos

| Nome                                      | Matrícula     |
| ----------------------------------------- | ------------- |
| Julia Marques Santos                      | 12411BCC080   |
| Maria Cecília Rodrigues Oliveira Rosa     | 12321BCC044   |
| Nicolas Garcia de Souza Rodrigues         | 12421BCC019   |

---

## 🤖 Uso de Inteligência Artificial

Todo o código C presente neste repositório foi gerado por uma ferramenta de inteligência artificial. Os integrantes do grupo utilizaram o código gerado para compilar, executar e analisar os resultados, mas **não são os autores da implementação**.

---

## 📁 Estrutura do projeto

```
.
├── code/
│   ├── benchmark.c
│   └── platform_thread.c
├── dados/
├── experimentos/
├── testes/
│   └── test_sync.c
├── video/
│   └── link_video.txt
├── README.md
└── Relatorio-SO.pdf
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
