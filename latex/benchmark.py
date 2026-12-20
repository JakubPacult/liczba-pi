"""Uruchamia pi_integral dla roznych N i liczby watkow, rysuje wykres czas(watki).

Uzycie:  python3 benchmark.py [--exe ./pi_integral] [--max-threads 50]
                              [--n 100000000 1000000000 3000000000] [--repeat 1]
Wyniki zapisuje do results.csv oraz wykres do wykres.png
"""
import argparse, csv, re, subprocess
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def run(exe, n, t):
    out = subprocess.run([exe, str(n), str(t)], capture_output=True, text=True, check=True).stdout
    return float(re.search(r"czas\[s\]=([\d.eE+-]+)", out).group(1)), \
           float(re.search(r"PI=([\d.]+)", out).group(1))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default="./pi_integral")
    ap.add_argument("--max-threads", type=int, default=50)
    ap.add_argument("--n", type=int, nargs="+", default=[100_000_000, 1_000_000_000, 3_000_000_000])
    ap.add_argument("--repeat", type=int, default=1, help="powtorzenia (bierzemy minimum)")
    a = ap.parse_args()

    results = {n: [] for n in a.n}
    with open("results.csv", "w", newline="") as fh:
        w = csv.writer(fh); w.writerow(["N", "watki", "czas_s", "pi"])
        for n in a.n:
            for t in range(1, a.max_threads + 1):
                best, pi = min((run(a.exe, n, t) for _ in range(a.repeat)), key=lambda x: x[0])
                results[n].append(best); w.writerow([n, t, best, pi])
                print(f"N={n} watki={t} czas={best:.4f}s PI={pi:.12f}", flush=True)

    plt.figure(figsize=(9, 5.5))
    for n, ys in results.items():
        plt.plot(range(1, a.max_threads + 1), ys, marker="o", ms=3, label=f"N = {n:,}".replace(",", " "))
    plt.xlabel("Liczba watkow"); plt.ylabel("Czas obliczen [s]")
    plt.title("Czas obliczania PI w zaleznosci od liczby watkow")
    plt.grid(True, alpha=.3); plt.legend(); plt.tight_layout()
    plt.savefig("wykres.png", dpi=200)

if __name__ == "__main__":
    main()
