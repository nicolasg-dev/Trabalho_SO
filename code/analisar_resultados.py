import glob
import os
import sys
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt


def load_csvs(input_paths):
    frames = []
    for p in input_paths:
        if os.path.exists(p):
            df = pd.read_csv(p)
            frames.append(df)
    if not frames:
        raise FileNotFoundError("Nenhum arquivo CSV encontrado.")
    return pd.concat(frames, ignore_index=True)


def summarize(df):
    agg = (
        df.groupby(["os", "crit_label", "crit_us", "primitive", "threads"], as_index=False)
        .agg(
            reps=("rep", "count"),
            tempo_medio_s=("elapsed_sec", "mean"),
            tempo_dp_s=("elapsed_sec", "std"),
            vazao_media_ops_s=("throughput_ops_sec", "mean"),
            vazao_dp_ops_s=("throughput_ops_sec", "std"),
        )
        .sort_values(["os", "crit_us", "threads", "primitive"])
    )
    return agg


def find_crossovers(agg):
    """Identifica entre quais valores consecutivos de threads spinlock e mutex invertem a liderança."""
    thread_vals = sorted(agg["threads"].unique())
    rows = []

    for os_name, df_os in agg.groupby("os"):
        for (crit_label, crit_us), df_c in df_os.groupby(["crit_label", "crit_us"]):
            spin_map = df_c[df_c["primitive"] == "spinlock"].set_index("threads")["vazao_media_ops_s"].to_dict()
            mtx_map = df_c[df_c["primitive"] == "mutex"].set_index("threads")["vazao_media_ops_s"].to_dict()

            found = []
            for i in range(len(thread_vals) - 1):
                t1, t2 = thread_vals[i], thread_vals[i + 1]
                if t1 in spin_map and t2 in spin_map and t1 in mtx_map and t2 in mtx_map:
                    diff1 = spin_map[t1] - mtx_map[t1]
                    diff2 = spin_map[t2] - mtx_map[t2]
                    if diff1 == 0:
                        found.append(f"em N={t1}")
                    elif (diff1 > 0 and diff2 < 0) or (diff1 < 0 and diff2 > 0):
                        found.append(f"entre N={t1} e N={t2}")

            rows.append({
                "os": os_name,
                "cenario": f"{crit_label} ({crit_us:g} us)",
                "cruzamento": ", ".join(found) if found else "Sem cruzamento na faixa testada",
            })

    return pd.DataFrame(rows)


def plot_throughput_vs_threads(agg, out_dir):
    """Gráfico obrigatório (1): Vazão versus número de threads."""
    oses = sorted(agg["os"].unique())
    crits = agg[["crit_label", "crit_us"]].drop_duplicates().sort_values("crit_us").values.tolist()

    for os_name in oses:
        df_os = agg[agg["os"] == os_name]
        fig, axes = plt.subplots(1, len(crits), figsize=(5.5 * len(crits), 4.5), squeeze=False)

        for idx, (crit_label, crit_us) in enumerate(crits):
            ax = axes[0][idx]
            sub = df_os[(df_os["crit_label"] == crit_label) & (df_os["crit_us"] == crit_us)]

            for prim, marker in [("spinlock", "o"), ("mutex", "s")]:
                p_df = sub[sub["primitive"] == prim].sort_values("threads")
                ax.errorbar(
                    p_df["threads"],
                    p_df["vazao_media_ops_s"] / 1e6,
                    yerr=p_df["vazao_dp_ops_s"] / 1e6,
                    marker=marker,
                    capsize=4,
                    label=prim,
                )

            ax.set_title(f"{os_name} — Crítica {crit_label} ({crit_us:g} µs)")
            ax.set_xlabel("Número de threads (N)")
            ax.set_ylabel("Vazão média (M ops/s)")
            ax.set_xticks([1, 2, 4, 8, 16])
            ax.grid(True, linestyle="--", alpha=0.5)
            ax.legend()

        plt.tight_layout()
        out_file = os.path.join(out_dir, f"vazao_vs_threads_{os_name.lower()}.png")
        plt.savefig(out_file, dpi=200)
        plt.close(fig)


def plot_crossover_comparison(agg, out_dir):
    """Gráfico obrigatório (2): Para cada plataforma, onde spinlock e mutex se cruzam."""
    oses = sorted(agg["os"].unique())
    crits = agg[["crit_label", "crit_us"]].drop_duplicates().sort_values("crit_us").values.tolist()

    for os_name in oses:
        df_os = agg[agg["os"] == os_name]
        fig, axes = plt.subplots(1, len(crits), figsize=(5.5 * len(crits), 4.5), squeeze=False)

        for idx, (crit_label, crit_us) in enumerate(crits):
            ax = axes[0][idx]
            sub = df_os[(df_os["crit_label"] == crit_label) & (df_os["crit_us"] == crit_us)]

            spin_df = sub[sub["primitive"] == "spinlock"].sort_values("threads")
            mtx_df = sub[sub["primitive"] == "mutex"].sort_values("threads")

            ax.plot(spin_df["threads"], spin_df["vazao_media_ops_s"] / 1e6, "o-", label="spinlock")
            ax.plot(mtx_df["threads"], mtx_df["vazao_media_ops_s"] / 1e6, "s--", label="mutex")

            # Destaca intervalos onde há inversão de sinal entre spinlock e mutex
            merged = pd.merge(
                spin_df[["threads", "vazao_media_ops_s"]],
                mtx_df[["threads", "vazao_media_ops_s"]],
                on="threads",
                suffixes=("_spin", "_mtx"),
            ).sort_values("threads")

            t_vals = merged["threads"].tolist()
            diffs = (merged["vazao_media_ops_s_spin"] - merged["vazao_media_ops_s_mtx"]).tolist()

            labeled = False
            for i in range(len(t_vals) - 1):
                if (diffs[i] > 0 and diffs[i + 1] < 0) or (diffs[i] < 0 and diffs[i + 1] > 0):
                    ax.axvspan(
                        t_vals[i],
                        t_vals[i + 1],
                        color="gold",
                        alpha=0.28,
                        label="Faixa de cruzamento" if not labeled else "",
                    )
                    labeled = True

            ax.set_title(f"{os_name} — Cruzamento ({crit_label}, {crit_us:g} µs)")
            ax.set_xlabel("Número de threads (N)")
            ax.set_ylabel("Vazão média (M ops/s)")
            ax.set_xticks([1, 2, 4, 8, 16])
            ax.grid(True, linestyle="--", alpha=0.5)
            ax.legend()

        plt.tight_layout()
        out_file = os.path.join(out_dir, f"cruzamento_spin_mutex_{os_name.lower()}.png")
        plt.savefig(out_file, dpi=200)
        plt.close(fig)


def main():
    if len(sys.argv) > 1:
        csv_files = sys.argv[1:]
    else:
        csv_files = sorted(glob.glob("C:\\Users\\julia\\OneDrive\\Documentos\\dados\\*.csv"))

    out_dir = "C:\\Users\\julia\\OneDrive\\Documentos\\experimentos"
    os.makedirs(out_dir, exist_ok=True)

    df = load_csvs(csv_files)
    agg = summarize(df)
    cross = find_crossovers(agg)

    resumo_csv = os.path.join(out_dir, "resumo_estatistico.csv")
    agg.to_csv(resumo_csv, index=False)

    print("=== RESUMO ESTATISTICO (MEDIA E DESVIO PADRAO) ===")
    print(agg.to_string(index=False))
    print("\n=== PONTOS DE CRUZAMENTO (SPINLOCK vs MUTEX) ===")
    print(cross.to_string(index=False))

    plot_throughput_vs_threads(agg, out_dir)
    plot_crossover_comparison(agg, out_dir)
    print(f"\nResumo salvo em: {resumo_csv}")
    print(f"Graficos salvos em: {out_dir}")


if __name__ == "__main__":
    main()