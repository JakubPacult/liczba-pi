"""Generuje tabele LaTeX (tabela_wyniki.tex, tabela_najlepsze.tex) z results.csv.

Uzycie (w katalogu doc/):  python3 make_table.py ../results.csv
"""
import csv, sys
from collections import defaultdict

path = sys.argv[1] if len(sys.argv) > 1 else "../results.csv"
data = defaultdict(dict)                       # data[N][watki] = czas
with open(path) as fh:
    for r in csv.DictReader(fh):
        data[int(r["N"])][int(r["watki"])] = float(r["czas_s"])

Ns = sorted(data)
wanted = [1, 2, 3, 4, 6, 8, 10, 12, 16, 20, 24, 32, 40, 50]
threads = [t for t in wanted if all(t in data[n] for n in Ns)]
def fmt(n):
    """100000000 -> 10^{8}; 3000000000 -> 3\\cdot10^{9}; inne liczby ze spacjami cienkimi."""
    s = str(n); k = len(s) - len(s.rstrip("0")); d = s.rstrip("0")
    if k >= 3 and len(d) == 1:
        return f"10^{{{k}}}" if d == "1" else f"{d}\\cdot10^{{{k}}}"
    return f"{n:,}".replace(",", "\\,")

with open("tabela_wyniki.tex", "w") as o:
    o.write("\\begin{table}[H]\\centering\\small\n\\begin{tabular}{r" + "rr" * len(Ns) + "}\\toprule\n")
    o.write("Wątki" + "".join(f" & \\multicolumn{{2}}{{c}}{{$N={fmt(n)}$}}" for n in Ns) + " \\\\\n")
    o.write("".join(f"\\cmidrule(lr){{{2+2*i}-{3+2*i}}}" for i in range(len(Ns))) + "\n")
    o.write(" " + "".join(" & $t$ [s] & $S$" for _ in Ns) + " \\\\\\midrule\n")
    for t in threads:
        row = [str(t)]
        for n in Ns:
            row += [f"{data[n][t]:.3f}", f"{data[n][1] / data[n][t]:.2f}"]
        o.write(" & ".join(row) + " \\\\\n")
    o.write("\\bottomrule\\end{tabular}\n")
    o.write("\\caption{Czas obliczeń $t$ i przyspieszenie $S=t_1/t_p$ dla wybranych liczb wątków.}"
            "\\label{tab:wyniki}\n\\end{table}\n")

with open("tabela_najlepsze.tex", "w") as o:
    o.write("\\begin{table}[H]\\centering\n\\begin{tabular}{rrrrrr}\\toprule\n")
    o.write("$N$ & $t_1$ [s] & $t_{\\min}$ [s] & $p_{opt}$ & $S_{\\max}$ & $E=S_{\\max}/p_{opt}$ \\\\\\midrule\n")
    for n in Ns:
        p = min(data[n], key=data[n].get)
        s = data[n][1] / data[n][p]
        o.write(f"${fmt(n)}$ & {data[n][1]:.3f} & {data[n][p]:.3f} & {p} & {s:.2f} & {s/p:.2f} \\\\\n")
    o.write("\\bottomrule\\end{tabular}\n")
    o.write("\\caption{Najlepszy uzyskany czas i liczba wątków, przy której wystąpił.}"
            "\\label{tab:najlepsze}\n\\end{table}\n")
print("OK:", threads)
