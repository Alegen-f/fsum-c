import sys
import os

# Используем генератор таблицы, чтобы код был полным
def generate_crc32_table():
    table = []
    for i in range(256):
        c = i
        for _ in range(8):
            if c & 1: c = 0xedb88320 ^ (c >> 1)
            else: c >>= 1
        table.append(c)
    return table

CRC32_TABLE = generate_crc32_table()

def calculate_file_crc(filepath):
    crc = 0xFFFFFFFF
    try:
        with open(filepath, 'rb') as f:
            while chunk := f.read(8192):
                for byte in chunk:
                    crc = (crc >> 8) ^ CRC32_TABLE[(crc ^ byte) & 0xFF]
        return crc ^ 0xFFFFFFFF
    except Exception:
        return None

def process_path(path):
    # Рекурсивная функция обхода
    if os.path.isfile(path):
        res = calculate_file_crc(path)
        if res is not None:
            print(f"{res:08x} \t {path}")
    elif os.path.isdir(path):
        try:
            # Рекурсивный вызов для каждого элемента в директории
            for item in os.listdir(path):
                full_path = os.path.join(path, item)
                process_path(full_path) 
        except PermissionError:
            pass # Игнорируем системные папки без доступа

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: fsum.exe <path_to_dir_or_file>")
    else:
        process_path(sys.argv[1])
