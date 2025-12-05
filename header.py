# Importar librería necesaria
import csv

# Función para escribir en el archivo csv
def write_to_csv(filename):
    with open(filename, 'w', newline='') as csvfile: # Abrir el archivo
        writer = csv.writer(csvfile) # Escribir en el archivo
        writer.writerow(['threads', 'nodes', 'time'])  # Colocar los encabezados


filename = 'output.csv' # Nombre del archivo
write_to_csv(filename) # Ejecutar la función
print(f'Data written to {filename}') # Mostrar en la terminal
