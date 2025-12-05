import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from collections import OrderedDict
import math

# Función para calcular proporción serial (s)
def amdahl_s(threads_array, times_array, T1):
    p = threads_array.astype(float) # Procesos
    y = times_array.astype(float) / float(T1) # Tiempos normalizados
    x = 1.0 / p
    A = (1.0 - x)
    b = (y - x)
    denom = np.sum(A * A)
    if denom == 0:
        return 0.0  # No considerar denominador = 0
    s = np.sum(A * b) / denom # Estimación de s
    s = max(0.0, min(1.0, s)) # Mantener los valores entre 0 y 1
    return s

# Cargar csv
df = pd.read_csv("output.csv")

# Corroborar encabezados 
required = {"threads", "nodes", "time"}
if not required.issubset(df.columns):
    raise ValueError(f"El archivo CSV debe contener las columnas: {required}")

# Ordenar valores
df = df.astype({"threads": int, "nodes": int, "time": float})
df = df.sort_values(["nodes", "threads"]).reset_index(drop=True)

# Variable para almacenamiento de resultados
results = OrderedDict()

# Iterar por tamaño de problema (nodos)
for n in sorted(df["nodes"].unique()):
    subset = df[df["nodes"] == n].sort_values("threads") 
    threads = subset["threads"].values
    times = subset["time"].values

    # Verificar que exista registro del tiempo serial
    mask_p1 = threads == 1
    if not np.any(mask_p1):
        print(f"Advertencia: no hay medición con 1 thread para nodes={n}. Se omite.")
        continue
    T1 = times[mask_p1][0]

    # Cálculo de speedup y eficiencia
    speedup = T1 / times
    efficiency = speedup / threads

    # Tiempo teórico ideal
    T_ideal = T1 / threads

    # Tiempo teórico con Ahmdal
    s = amdahl_s(threads, times, T1) # Cálculo de s
    T_amdahl = T1 * (s + (1.0 - s) / threads) # Tiempo teórico

    limit_indices = np.where(efficiency < 0.5)[0]
    if len(limit_indices) > 0:
        p_limit = threads[limit_indices[0]]
    else:
        p_limit = threads[-1]

    eff_drop = 1 - efficiency[-1]

    # Almacenar los reultados obtenidos
    results[n] = {
        "threads": threads,
        "time": times,
        "speedup": speedup,
        "efficiency": efficiency,
        "scalability_limit": p_limit,
        "eff_drop": eff_drop,
        "T1": T1,
        "T_ideal": T_ideal,
        "s_amdahl": s,
        "T_amdahl": T_amdahl
    }

## Gráfico de resultados 

## Gráficos de tiempo medido, tiempo teórico ideal y tiempo con Ahmdal
num_nodes = len(results)
cols = 2
rows = math.ceil(num_nodes / cols)

plt.figure(figsize=(12, 5 * rows))
for idx, (n, data) in enumerate(results.items(), start=1):
    t = data["threads"]
    measured = data["time"]
    T_ideal = data["T_ideal"]
    T_amdahl = data["T_amdahl"]
    s = data["s_amdahl"]

    ax = plt.subplot(rows, cols, idx)
    ax.plot(t, measured, 'o-', label="Experimental")
    ax.plot(t, T_ideal, '--', linewidth=1, label="Teórico ideal")
    ax.plot(t, T_amdahl, '-', linewidth=1, label=f"Teórico con Ahmdal (s={s:.3f})")
    ax.set_xlim(0.8,25)
    ax.set_title(f"Tiempo de ejecución para {n} nodos")
    ax.set_xlabel("p (# de procesos)")
    ax.set_ylabel("Tiempo de ejecución (s)")
    ax.grid(True)
    ax.legend()

plt.tight_layout()
plt.savefig("Tiempo_ejecucion.png", dpi=200)
#plt.show()

# Gráfico de speedup
plt.figure(figsize=(8,5))
for n, data in results.items():
    t = data["threads"]
    speedup = data["speedup"]
    plt.plot(t, speedup, 'o-', label=f"Nodos={n}")

plt.plot(data["threads"], data["threads"], 'k--', label="Speeup teórico")
plt.xlabel("p (# de procesos)")
plt.ylabel("Speedup")
plt.title("Speedup experimental vs teórico")
plt.xlim(0.8,25)
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("speedup", dpi=200)
#plt.show()


# Gráfico de eficiencia
plt.figure(figsize=(8,5))
for n, data in results.items():
    t = data["threads"]
    efficiency = data["efficiency"]
    plt.plot(t, efficiency, 'o-', label=f"Nodes={n}")
plt.axhline(1, color='black', linestyle='--', label="Teórico")
plt.axhline(0.8, color='gray', linestyle='--')
plt.axhline(0.6, color='gray', linestyle='--')
plt.axhline(0.5, color='red', linestyle='--', label="Umbral 0.5")
plt.axhline(0.3, color='orange', linestyle='--')
plt.xlabel("p(# de procesos)")
plt.ylabel("Eficiencia")
plt.title("Eficiencia experimental vs teórica")
plt.xlim(0.8,25)
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.savefig("eficiencia.png", dpi=200)
plt.close()

# Obtención de valores de hilos
threads_unique = sorted(df["threads"].unique())

# Almacenar los resultados
weak_scaling_report = {}

# Guardar reporte de escalabilidad
with open("reporte_escalabilidad.txt", "w") as f:
    print("\n=== Análisis de escalabilidad fuerte ===\n", file=f)
    for n, info in results.items():
        print(f"---- Nodos: {n} ----", file=f)
        print(f"Fracción serial (Amdahl): s = {info['s_amdahl']:.3f}", file=f)
        print(f"Hilo para límite de escalabilidad: p ≈ {info['scalability_limit']}", file=f)
        print(f"Caída de eficiencia: {info['eff_drop']*100:.1f}%\n", file=f)

        if info["scalability_limit"] <= 4:
            print("Resultado: escasa escalabilidad, alto overhead.\n", file=f)
        elif info["scalability_limit"] <= 8:
            print("Resultado: escalabilidad moderada.\n", file=f)
        else:
            print("Resultado: buena escalabilidad para este tamaño.\n", file=f)



    print("\n\n=== Análisis de escalabilidad débil ===\n", file=f)

    for p in threads_unique:
        subset = df[df["threads"] == p]

        if len(subset) < 2:
            continue

        n_values = subset["nodes"].values
        t_values = subset["time"].values

        t_min = t_values[0]          # menor tiempo por hilo
        t_max = t_values[-1]         # mayor tiempo por hilo
        factor = t_max / t_min       # factor de crecimiento simple

        # Clasificación de escalabilidad débil
        if factor <= 1.5:
            result = "Buena escalabilidad débil"
        elif factor <= 3.0:
            result = "Moderada escalabilidad débil"
        else:
            result = "Mala escalabilidad débil"

        weak_scaling_report[p] = (factor, result)

        print(f"\nTHREAD = {p}", file=f)
        print(f"N_min={n_values[0]}, T_min={t_min:.5f}s", file=f)
        print(f"N_max={n_values[-1]}, T_max={t_max:.5f}s", file=f)
        print(f"Factor de crecimiento = {factor:.2f}", file=f)
        print(f"Clasificación: {result}", file=f)


print("\n =====    Análisis finalizado    =====")