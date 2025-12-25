#!/usr/bin/env python3
import os
import sys
import subprocess

def run(cmd):
    """
    Ejecuta un comando dado como argumento utilizando `subprocess`

    - Maneja posibles errores y excepciones que puedan ocurrir.
    - Devuelve el código de estado devuelto por el comando
    
    :param cmd: Comando a ejecutar
    """
    try:
        process = subprocess.run(cmd)
    except FileNotFoundError:
        print(f"Error al ejecutar el comando -> {cmd[0]}")
        sys.exit(1)

    if process.returncode != 0:
        sys.exit(process.returncode)

def find_exe(build_dir, target):
    """
    Encuentra el ejecutable una vez compilado el programa

    Nota: Esta función tiene en cuenta las posibles diferencias en el nombre
          del ejecutable debidas a los diferentes sistemas operativos.
    
    :param build_dir
    :param target: Nombre del ejecutable
    """
    # Linux / macOS
    p1 = os.path.join(build_dir, target)
    # Windows
    p2 = os.path.join(build_dir, target + ".exe")
    # Multi-config (a veces): build/Release/...
    p3 = os.path.join(build_dir, "Release", target)
    p4 = os.path.join(build_dir, "Release", target + ".exe")

    # Recorremos todas las posibles opciones definidas para el ejecutable
    for p in (p1, p2, p3, p4):  
        if os.path.exists(p):
            # Hemos encontrado el ejecutable
            return p

    print("Error: no se ha encontrado el ejecutable compilado")
    sys.exit(1)

def main():
    """
    Función principal del script.

    Compila el programa de c++23 dado en la carpeta programa/ que debe de estar
    en el mismo directorio de este script.

    El programa es compilado en un directorio llamado build/ en version Release. Dicho
    directorio build/ no tiene por qué existir al momento de ejecutar este script.

    Finalmente, busca y ejecuta el binario compilado pasándole los argumentos correspondientes
    que se deberán de pasar a este script.

    # Uso del script: ./parte-2 origen destino mapa salida
    """
    # Directorios necesarios
    root_dir = os.path.dirname(os.path.abspath(__file__))
    program_dir = os.path.join(root_dir, "programa")
    build_dir = os.path.join(program_dir, "build")

    # Comprobamos que existe el directorio llamado programa
    if not os.path.isdir(program_dir):
        print("Error: no se ha encontrado el directorio programa/")
        sys.exit(1)

    os.makedirs(build_dir, exist_ok=True)

    # Nombre del binario que genera cmake
    target = "parte-2"

    # Recogemos los argumentos que necesitamos para el binario de C++
    args = sys.argv[1:]
    if not args:
        print(f"Uso: {sys.argv[0]} <origen> <destino> <mapa> <salida>")
        sys.exit(1)

    # Preparamos el directorio build/ para cmake
    run(["cmake", "-S", program_dir, "-B", build_dir, "-DCMAKE_BUILD_TYPE=Release"])

    # Compilamos en versión Release
    jobs = str(os.cpu_count() or 1)
    run(["cmake", "--build", build_dir, "--config", "Release", "-j", jobs])

    # Buscamos el ejecutable
    exe = find_exe(build_dir, target)
    # Ejecutamos el binario con los argumentos necesarios
    run([exe] + args)

if __name__ == "__main__":
    main()